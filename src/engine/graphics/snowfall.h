#ifndef ENGINE_GRAPHICS_SNOWFALL_H_
#define ENGINE_GRAPHICS_SNOWFALL_H_

#include <vector>

#include "engine/core/game_object.h"
#include "engine/graphics/shader_manager.h"
#include "oglwrap/buffer.h"
#include "oglwrap/uniform.h"

namespace engine {
namespace graphics {

class Snowfall : public GameObject {
 public:
  explicit Snowfall(GameObject* parent);

  void setFocus(Transform* focus) { focus_ = focus; }
  virtual void render() override;

 private:
  ShaderProgram program_;
  gl::VertexArray vao_;
  gl::ArrayBuffer vertex_buffer_;
  gl::LazyUniform<glm::mat4> u_view_projection_;
  gl::LazyUniform<glm::vec3> u_focus_position_;
  gl::LazyUniform<float> u_time_;
  gl::LazyUniform<float> u_opacity_;
  std::vector<glm::vec4> flakes_;
  Transform* focus_;
};

}  // namespace graphics
}  // namespace engine

#endif  // ENGINE_GRAPHICS_SNOWFALL_H_
