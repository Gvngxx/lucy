#include "engine/config/oglwrap_config.h"

#include <cmath>
#include <stdexcept>

#include <glm/gtc/matrix_transform.hpp>

#include "engine/core/scene.h"
#include "engine/graphics/weather.h"
#include "engine/mesh/static_model_batch.h"
#include "oglwrap/smart_enums.h"

namespace engine {
namespace mesh {

StaticModelBatch::StaticModelBatch(
    GameObject* parent, const std::string& fallback_texture_directory)
    : GameObject(parent)
    , assets_()
    , fallback_texture_directory_(fallback_texture_directory)
    , program_(scene_->shader_manager()->get("static_model.vert"),
               scene_->shader_manager()->get("static_model.frag"))
    , u_projection_matrix_(program_, "uProjectionMatrix")
    , u_model_matrix_(program_, "uModelMatrix")
    , u_model_camera_matrix_(program_, "uModelCameraMatrix")
    , u_normal_matrix_(program_, "uNormalMatrix")
    , u_snow_amount_(program_, "uSnowAmount") {
  gl::Use(program_);
  gl::UniformSampler(program_, "uDiffuseTexture").set(0);
  program_.validate();
}

BoundingBox StaticModelBatch::addInstance(const std::string& model_path,
                                         const glm::vec3& position,
                                         float yaw_degrees,
                                         const glm::vec3& scale) {
  if (model_path.empty() || !std::isfinite(position.x) ||
      !std::isfinite(position.y) || !std::isfinite(position.z) ||
      !std::isfinite(yaw_degrees) || !std::isfinite(scale.x) ||
      !std::isfinite(scale.y) || !std::isfinite(scale.z) ||
      scale.x <= 0.0f || scale.y <= 0.0f || scale.z <= 0.0f) {
    throw std::invalid_argument("Invalid static model instance");
  }

  auto asset_it = assets_.find(model_path);
  if (asset_it == assets_.end()) {
    std::unique_ptr<ModelAsset> asset(new ModelAsset);
    asset->mesh.reset(new MeshRenderer(
        model_path,
        aiProcessPreset_TargetRealtime_Quality | aiProcess_FlipUVs |
            aiProcess_PreTransformVertices));
    asset->mesh->setupPositions(program_ | "aPosition");
    asset->mesh->setupTexCoords(program_ | "aTexCoord");
    asset->mesh->setupNormals(program_ | "aNormal");
    asset->mesh->setupDiffuseTextures(
        0, true, fallback_texture_directory_);
    asset_it = assets_.emplace(model_path, std::move(asset)).first;
  }

  const glm::mat4 transform =
      glm::translate(glm::mat4(1.0f), position) *
      glm::rotate(glm::mat4(1.0f), glm::radians(yaw_degrees),
                  glm::vec3(0.0f, 1.0f, 0.0f)) *
      glm::scale(glm::mat4(1.0f), scale);
  const glm::mat4 model_matrix =
      transform * asset_it->second->mesh->worldTransform();
  const BoundingBox bounds = asset_it->second->mesh->boundingBox(model_matrix);
  asset_it->second->instances.push_back({model_matrix, bounds});
  return bounds;
}

void StaticModelBatch::render() {
  if (!scene_->camera()) {
    return;
  }

  const Camera& camera = *scene_->camera();
  gl::Use(program_);
  program_.update();
  u_projection_matrix_ = camera.projectionMatrix();
  u_snow_amount_ = graphics::SnowCoverAmount(scene_->game_time().current);

  gl::TemporarySet capabilities{{{gl::kBlend, true},
                                 {gl::kCullFace, false}}};
  gl::BlendFunc(gl::kSrcAlpha, gl::kOneMinusSrcAlpha);

  for (auto& asset_entry : assets_) {
    ModelAsset& asset = *asset_entry.second;
    for (const Instance& instance : asset.instances) {
      if (!instance.bounds.collidesWithFrustum(camera.frustum())) {
        continue;
      }
      u_model_camera_matrix_ =
          camera.cameraMatrix() * instance.model_matrix;
      u_model_matrix_ = instance.model_matrix;
      u_normal_matrix_ = glm::inverse(glm::mat3(instance.model_matrix));
      asset.mesh->render();
    }
  }
}

}  // namespace mesh
}  // namespace engine
