#include "engine/graphics/ascii/ascii_renderer.h"

#include <algorithm>
#include <stdexcept>
#include <vector>

#include "engine/core/scene.h"
#include "engine/graphics/camera.h"
#include "engine/graphics/weather.h"
#include "oglwrap/context.h"
#include "oglwrap/smart_enums.h"

namespace engine {
namespace graphics {
namespace ascii {

AsciiRenderer::AsciiRenderer(GameObject* parent)
    : GameObject(parent),
      program_(scene_->shader_manager()->get("ascii.vert"),
               scene_->shader_manager()->get("ascii.frag")),
      rectangle_({gl::RectangleShape::kPosition}),
      uRenderGridSize_(program_, "uRenderGridSize"),
      uCoarseGridSize_(program_, "uCoarseGridSize"),
      uScreenSize_(program_, "uScreenSize"),
      uFocusUV_(program_, "uFocusUV"),
      uDetailFocusCount_(program_, "uDetailFocusCount"),
      uDetailFocuses_(program_, "uDetailFocuses[0]"),
      uInverseProjection_(program_, "uInverseProjection"),
      uShowBackground_(program_, "uShowBackground"),
      uBoldGlyphs_(program_, "uBoldGlyphs"),
      uAsciiEnabled_(program_, "uAsciiEnabled"),
      uGlyphCount_(program_, "uGlyphCount"),
      uFogStrength_(program_, "uFogStrength"),
      uDetailRadiusPixels_(program_, "uDetailRadiusPixels"),
      uTime_(program_, "uTime"),
      uNightAmount_(program_, "uNightAmount"),
      uNightFog_(program_, "uNightFog"),
      focus_(nullptr),
      width_(0),
      height_(0),
      cell_width_(8),
      cell_height_(13),
      enabled_(true),
      background_enabled_(true),
      bold_glyphs_(false) {
  gl::Use(program_);
  (program_ | "aPosition").bindLocation(rectangle_.kPosition);
  gl::UniformSampler(program_, "uSceneColor").set(0);
  gl::UniformSampler(program_, "uSceneDepth").set(1);
  gl::UniformSampler(program_, "uGlyphAtlas").set(2);

  const std::vector<CharacterGlyph>& glyphs = character_atlas_.glyphs();
  std::vector<glm::vec4> glyph_uvs;
  std::vector<glm::vec4> glyph_bounds;
  glyph_uvs.reserve(glyphs.size());
  glyph_bounds.reserve(glyphs.size());
  for (size_t i = 0; i < glyphs.size(); ++i) {
    glyph_uvs.push_back(glyphs[i].uv);
    glyph_bounds.push_back(glyphs[i].bounds);
  }
  gl::Uniform<glm::vec4> glyph_uv_uniform(program_, "uGlyphUV[0]");
  gl::Uniform<glm::vec4> glyph_bounds_uniform(program_, "uGlyphBounds[0]");
  glyph_uv_uniform.set(glyph_uvs[0], static_cast<unsigned>(glyph_uvs.size()));
  glyph_bounds_uniform.set(glyph_bounds[0],
                           static_cast<unsigned>(glyph_bounds.size()));
  uGlyphCount_ = static_cast<int>(glyphs.size());
  uShowBackground_ = 1;
  uBoldGlyphs_ = 0;
  uAsciiEnabled_ = 1;
  uFogStrength_ = 0.012f;
  uDetailRadiusPixels_ = 180.0f;
  uTime_ = 0.0f;
  uNightAmount_ = 0.0f;
  uNightFog_ = 0.0f;
  program_.validate();
}

void AsciiRenderer::setBackgroundEnabled(bool enabled) {
  background_enabled_ = enabled;
  gl::Use(program_);
  uShowBackground_ = enabled ? 1 : 0;
}

void AsciiRenderer::setBoldGlyphs(bool enabled) {
  bold_glyphs_ = enabled;
  gl::Use(program_);
  uBoldGlyphs_ = enabled ? 1 : 0;
}

void AsciiRenderer::setEnabled(bool enabled) {
  if (enabled_ == enabled) {
    return;
  }
  enabled_ = enabled;
  if (width_ > 0 && height_ > 0) {
    screenResized(width_, height_);
  }
}

void AsciiRenderer::setCellSize(size_t width, size_t height) {
  cell_width_ = std::max<size_t>(width, 4);
  cell_height_ = std::max<size_t>(height, 6);
  character_atlas_.resizeCells(cell_width_, cell_height_);

  const std::vector<CharacterGlyph>& glyphs = character_atlas_.glyphs();
  std::vector<glm::vec4> glyph_bounds;
  glyph_bounds.reserve(glyphs.size());
  for (size_t i = 0; i < glyphs.size(); ++i) {
    glyph_bounds.push_back(glyphs[i].bounds);
  }
  gl::Use(program_);
  gl::Uniform<glm::vec4> glyph_bounds_uniform(program_, "uGlyphBounds[0]");
  glyph_bounds_uniform.set(glyph_bounds[0],
                           static_cast<unsigned>(glyph_bounds.size()));
  if (width_ > 0 && height_ > 0) {
    screenResized(width_, height_);
  }
}

void AsciiRenderer::screenResized(size_t width, size_t height) {
  width_ = static_cast<GLuint>(width);
  height_ = static_cast<GLuint>(height);
  if (width_ == 0 || height_ == 0) {
    return;
  }

  const size_t fine_cell_width = std::max<size_t>(cell_width_ / 2, 1);
  const size_t fine_cell_height = std::max<size_t>(cell_height_ / 2, 1);
  const size_t fine_grid_width =
      (width_ + fine_cell_width - 1) / fine_cell_width;
  const size_t fine_grid_height =
      (height_ + fine_cell_height - 1) / fine_cell_height;
  const size_t coarse_grid_width = (fine_grid_width + 1) / 2;
  const size_t coarse_grid_height = (fine_grid_height + 1) / 2;
  const size_t render_width = enabled_ ? fine_grid_width : width_;
  const size_t render_height = enabled_ ? fine_grid_height : height_;
  depth_buffer_.resize(render_width, render_height);
  gl::Use(program_);
  uRenderGridSize_ = glm::vec2(render_width, render_height);
  uCoarseGridSize_ = glm::vec2(coarse_grid_width, coarse_grid_height);
  uScreenSize_ = glm::vec2(width_, height_);
}

void AsciiRenderer::beginScene() {
  depth_buffer_.begin();
}

void AsciiRenderer::addDetailFocus(Transform* focus) {
  if (!focus ||
      std::find(detail_focuses_.begin(), detail_focuses_.end(), focus) !=
          detail_focuses_.end()) {
    return;
  }
  if (detail_focuses_.size() == 16) {
    throw std::length_error("ASCII renderer supports at most 16 detail foci");
  }
  detail_focuses_.push_back(focus);
}

void AsciiRenderer::renderFrame(const Camera& camera) {
  depth_buffer_.end();
  gl::Viewport(0, 0, static_cast<GLsizei>(width_),
               static_cast<GLsizei>(height_));

  gl::Use(program_);
  uInverseProjection_ = glm::inverse(camera.projectionMatrix());
  uAsciiEnabled_ = enabled_ ? 1 : 0;
  uTime_ = scene_->game_time().current;
  uNightAmount_ = NightAmount(scene_->game_time().current);
  uNightFog_ = NightFogAmount(scene_->game_time().current);
  glm::vec2 focus_uv(-1000.0f);
  if (focus_) {
    const glm::vec3 focus_position =
        focus_->pos() + glm::vec3(0.0f, 1.5f, 0.0f);
    const glm::vec4 clip_position =
        camera.projectionMatrix() * camera.cameraMatrix() *
        glm::vec4(focus_position, 1.0f);
    if (clip_position.w > 0.0001f) {
      const glm::vec3 ndc =
          glm::vec3(clip_position) / clip_position.w;
      focus_uv = glm::vec2(ndc) * 0.5f + 0.5f;
    }
  }
  uFocusUV_ = focus_uv;

  std::vector<glm::vec4> detail_focuses;
  detail_focuses.reserve(detail_focuses_.size());
  for (Transform* focus : detail_focuses_) {
    const glm::vec3 focus_position =
        focus->pos() + glm::vec3(0.0f, 1.5f, 0.0f);
    const glm::vec4 clip_position =
        camera.projectionMatrix() * camera.cameraMatrix() *
        glm::vec4(focus_position, 1.0f);
    if (clip_position.w <= 0.0001f) {
      continue;
    }
    const glm::vec3 ndc = glm::vec3(clip_position) / clip_position.w;
    if (ndc.z < -1.0f || ndc.z > 1.0f) {
      continue;
    }
    const glm::vec2 focus_uv = glm::vec2(ndc) * 0.5f + 0.5f;
    detail_focuses.push_back(glm::vec4(focus_uv, 64.0f, 0.0f));
  }
  uDetailFocusCount_ = static_cast<int>(detail_focuses.size());
  if (!detail_focuses.empty()) {
    uDetailFocuses_.set(detail_focuses[0],
                        static_cast<unsigned>(detail_focuses.size()));
  }

  gl::BindToTexUnit(depth_buffer_.colorTexture(), 0);
  gl::BindToTexUnit(depth_buffer_.depthTexture(), 1);
  gl::ActiveTexture(2);
  character_atlas_.bind();

  gl::TemporarySet capabilities{{{gl::kDepthTest, false},
                                 {gl::kBlend, false}}};
  gl::DepthMask(false);
  rectangle_.render();
  gl::DepthMask(true);

  gl::ActiveTexture(2);
  glBindTexture(GL_TEXTURE_2D, 0);
  gl::UnbindFromTexUnit(depth_buffer_.depthTexture(), 1);
  gl::UnbindFromTexUnit(depth_buffer_.colorTexture(), 0);
}

}  // namespace ascii
}  // namespace graphics
}  // namespace engine
