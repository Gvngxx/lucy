#include "./terrain.h"
#include <string>
#include <glm/gtc/matrix_transform.hpp>

#include "engine/core/scene.h"
#include "engine/graphics/weather.h"
#include "game/rendering/atmosphere.h"

Terrain::Terrain(engine::GameObject* parent)
    : engine::GameObject(parent)
    , height_map_("src/res/terrain/flat.png")
    , prog_(scene_->shader_manager()->get("terrain.vert"),
            scene_->shader_manager()->get("terrain.frag"))
    , focus_(nullptr)
    , footprint_texture_(nullptr)
    , uProjectionMatrix_(prog_, "uProjectionMatrix")
    , uCameraMatrix_(prog_, "uCameraMatrix")
    , uModelMatrix_(prog_, "uModelMatrix")
    , uPlayerPosition_(prog_, "uPlayerPosition")
    , uEchoVision_(prog_, "uEchoVision")
    , uSnowAmount_(prog_, "uSnowAmount") {
  gl::Use(prog_);
  (prog_ | "aPosition").bindLocation(plane_.kPosition);
  gl::UniformSampler(prog_, "uGrassMap").set(2);
  gl::UniformSampler(prog_, "uSnowFootprints").set(1);
  gl::Bind(grassMap_);
  grassMap_.loadTexture("src/res/textures/grass.jpg", "CSRGB");
  grassMap_.generateMipmap();
  grassMap_.minFilter(gl::kLinearMipmapLinear);
  grassMap_.magFilter(gl::kLinear);
  grassMap_.wrapS(gl::kRepeat);
  grassMap_.wrapT(gl::kRepeat);
  gl::Unbind(grassMap_);

  prog_.validate();
}

void Terrain::render() {
  const engine::Camera& cam = *scene_->camera();

  gl::Use(prog_);
  prog_.update();
  uCameraMatrix_ = cam.cameraMatrix();
  uProjectionMatrix_ = cam.projectionMatrix();
  uEchoVision_ = game::EchoVisionEnabled() ? 1.0f : 0.0f;
  uSnowAmount_ = engine::graphics::SnowCoverAmount(
      scene_->game_time().current);
  if (focus_) {
    uPlayerPosition_ = focus_->transform()->pos();
  }
  const glm::vec2 terrain_size = height_map_.extent();
  const glm::vec2 terrain_center = height_map_.center();
  uModelMatrix_ = glm::translate(glm::mat4(1.0f),
      glm::vec3(terrain_center.x, 0.0f, terrain_center.y)) *
      glm::scale(glm::mat4(1.0f),
      glm::vec3(terrain_size.x * 0.5f, 1.0f, terrain_size.y * 0.5f));
  gl::BindToTexUnit(grassMap_, 2);
  if (footprint_texture_) {
    gl::BindToTexUnit(*footprint_texture_, 3);
  }

  plane_.render();

  if (footprint_texture_) {
    gl::UnbindFromTexUnit(*footprint_texture_, 3);
  }
  gl::UnbindFromTexUnit(grassMap_, 2);
}