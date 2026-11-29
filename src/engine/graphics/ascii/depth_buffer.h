#ifndef ENGINE_GRAPHICS_ASCII_DEPTH_BUFFER_H_
#define ENGINE_GRAPHICS_ASCII_DEPTH_BUFFER_H_

#include "engine/config/oglwrap_config.h"
#include "oglwrap/framebuffer.h"
#include "oglwrap/textures/texture_2D.h"

namespace engine {
namespace graphics {
namespace ascii {

class DepthBuffer {
 public:
  DepthBuffer();

  void resize(size_t width, size_t height);
  void begin();
  void end();

  const gl::Texture2D& colorTexture() const { return color_; }
  const gl::Texture2D& depthTexture() const { return depth_; }
  size_t width() const { return width_; }
  size_t height() const { return height_; }

 private:
  gl::Framebuffer framebuffer_;
  gl::Texture2D color_;
  gl::Texture2D depth_;
  size_t width_;
  size_t height_;
};

}  // namespace ascii
}  // namespace graphics
}  // namespace engine

#endif  // ENGINE_GRAPHICS_ASCII_DEPTH_BUFFER_H_
