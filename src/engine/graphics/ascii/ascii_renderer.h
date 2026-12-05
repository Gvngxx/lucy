#ifndef ENGINE_GRAPHICS_ASCII_RENDERER_H_
#define ENGINE_GRAPHICS_ASCII_RENDERER_H_

#include <vector>

#include "engine/core/game_object.h"
#include "engine/graphics/ascii/character_atlas.h"
#include "engine/graphics/ascii/depth_buffer.h"
#include "engine/graphics/shader_manager.h"
#include "oglwrap/shapes/rectangle_shape.h"
#include "oglwrap/uniform.h"

namespace engine {
class Camera;
class Scene;

namespace graphics {
namespace ascii {

class AsciiRenderer : public GameObject {
 public:
  explicit AsciiRenderer(GameObject* parent);

  void beginScene();
  void renderFrame(const Camera& camera);
  void setFocus(Transform* focus) { focus_ = focus; }
  void addDetailFocus(Transform* focus);
  bool enabled() const { return enabled_; }
  void setEnabled(bool enabled);
  bool backgroundEnabled() const { return background_enabled_; }
  void setBackgroundEnabled(bool enabled);
  bool boldGlyphs() const { return bold_glyphs_; }
  void setBoldGlyphs(bool enabled);
  size_t gridWidth() const { return depth_buffer_.width(); }
  size_t gridHeight() const { return depth_buffer_.height(); }
  void setCellSize(size_t width, size_t height);

  virtual void screenResized(size_t width, size_t height) override;

 private:
  ShaderProgram program_;
  gl::RectangleShape rectangle_;
  DepthBuffer depth_buffer_;
  CharacterAtlas character_atlas_;
  gl::LazyUniform<glm::vec2> uRenderGridSize_;
  gl::LazyUniform<glm::vec2> uCoarseGridSize_;
  gl::LazyUniform<glm::vec2> uScreenSize_;
  gl::LazyUniform<glm::vec2> uFocusUV_;
  gl::LazyUniform<int> uDetailFocusCount_;
  gl::LazyUniform<glm::vec4> uDetailFocuses_;
  gl::LazyUniform<glm::mat4> uInverseProjection_;
  gl::LazyUniform<int> uShowBackground_;
  gl::LazyUniform<int> uBoldGlyphs_;
  gl::LazyUniform<int> uAsciiEnabled_;
  gl::LazyUniform<int> uGlyphCount_;
  gl::LazyUniform<float> uFogStrength_;
  gl::LazyUniform<float> uDetailRadiusPixels_;
  gl::LazyUniform<float> uTime_;
  gl::LazyUniform<float> uNightAmount_;
  gl::LazyUniform<float> uNightFog_;
  Transform* focus_;
  std::vector<Transform*> detail_focuses_;
  GLuint width_;
  GLuint height_;
  size_t cell_width_;
  size_t cell_height_;
  bool enabled_;
  bool background_enabled_;
  bool bold_glyphs_;
};

}  // namespace ascii
}  // namespace graphics
}  // namespace engine

#endif  // ENGINE_GRAPHICS_ASCII_RENDERER_H_
