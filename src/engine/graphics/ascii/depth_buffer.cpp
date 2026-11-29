#include "engine/graphics/ascii/depth_buffer.h"

#include <algorithm>

#include "oglwrap/context.h"
#include "oglwrap/smart_enums.h"

namespace engine {
namespace graphics {
namespace ascii {

DepthBuffer::DepthBuffer() : width_(0), height_(0) {}

void DepthBuffer::resize(size_t width, size_t height) {
  width = std::max<size_t>(width, 1);
  height = std::max<size_t>(height, 1);
  if (width == width_ && height == height_) {
    return;
  }

  width_ = width;
  height_ = height;

  gl::Bind(color_);
  color_.upload(gl::kRgba8, width_, height_, gl::kRgba,
                gl::kUnsignedByte, nullptr);
  color_.minFilter(gl::kNearest);
  color_.magFilter(gl::kNearest);
  color_.wrapS(gl::kClampToEdge);
  color_.wrapT(gl::kClampToEdge);
  gl::Unbind(color_);

  gl::Bind(depth_);
  depth_.upload(gl::kDepthComponent, width_, height_, gl::kDepthComponent,
                gl::kFloat, nullptr);
  depth_.minFilter(gl::kNearest);
  depth_.magFilter(gl::kNearest);
  depth_.wrapS(gl::kClampToEdge);
  depth_.wrapT(gl::kClampToEdge);
  gl::Unbind(depth_);

  gl::Bind(framebuffer_);
  framebuffer_.attachTexture(gl::kColorAttachment0, color_);
  framebuffer_.attachTexture(gl::kDepthAttachment, depth_);
  framebuffer_.validate();
  gl::Unbind(framebuffer_);
}

void DepthBuffer::begin() {
  gl::Bind(framebuffer_);
  gl::Viewport(0, 0, static_cast<GLsizei>(width_),
               static_cast<GLsizei>(height_));
  gl::Clear().Color().Depth();
}

void DepthBuffer::end() {
  gl::Unbind(framebuffer_);
}

}  // namespace ascii
}  // namespace graphics
}  // namespace engine
