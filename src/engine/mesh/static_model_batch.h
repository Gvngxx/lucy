#ifndef ENGINE_MESH_STATIC_MODEL_BATCH_H_
#define ENGINE_MESH_STATIC_MODEL_BATCH_H_

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "engine/core/game_object.h"
#include "engine/graphics/shader_manager.h"
#include "engine/mesh/rendering/mesh_renderer.h"

namespace engine {
namespace mesh {

class StaticModelBatch : public GameObject {
 public:
  explicit StaticModelBatch(
      GameObject* parent,
      const std::string& fallback_texture_directory = "");

  BoundingBox addInstance(const std::string& model_path,
                          const glm::vec3& position, float yaw_degrees,
                          const glm::vec3& scale);
  virtual void render() override;

 private:
  struct Instance {
    glm::mat4 model_matrix;
    BoundingBox bounds;
  };

  struct ModelAsset {
    std::unique_ptr<MeshRenderer> mesh;
    std::vector<Instance> instances;
  };

  std::map<std::string, std::unique_ptr<ModelAsset>> assets_;
  std::string fallback_texture_directory_;
  ShaderProgram program_;
  gl::LazyUniform<glm::mat4> u_projection_matrix_, u_model_matrix_;
  gl::LazyUniform<glm::mat4> u_model_camera_matrix_;
  gl::LazyUniform<glm::mat3> u_normal_matrix_;
  gl::LazyUniform<float> u_snow_amount_;
};

}  // namespace mesh
}  // namespace engine

#endif  // ENGINE_MESH_STATIC_MODEL_BATCH_H_
