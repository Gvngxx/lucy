#ifndef ENGINE_MESH_MODELS_KEY_H_
#define ENGINE_MESH_MODELS_KEY_H_

#include "engine/core/game_object.h"
#include "engine/graphics/shader_manager.h"
#include "engine/mesh/rendering/mesh_renderer.h"

namespace engine {
namespace mesh {
namespace models {

class key : public GameObject {
 public:
  key(GameObject* parent, const glm::vec3& color = glm::vec3(0.55f, 0.30f, 0.14f));

  virtual void render() override;

 private:
  MeshRenderer mesh_;
  ShaderProgram program_;
  gl::LazyUniform<glm::mat4> uProjectionMatrix_;
  gl::LazyUniform<glm::mat4> uCameraMatrix_;
  gl::LazyUniform<glm::mat4> uModelMatrix_;
  gl::LazyUniform<glm::vec3> uColor_;
  glm::vec3 color_;
};

}  // namespace models
}  // namespace mesh
}  // namespace engine

#endif  // ENGINE_MESH_MODELS_KEY_H_