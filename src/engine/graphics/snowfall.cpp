#include "engine/config/oglwrap_config.h"

#include <cstddef>
#include <random>

#include "engine/core/scene.h"
#include "engine/graphics/snowfall.h"
#include "engine/graphics/weather.h"
#include "oglwrap/smart_enums.h"

namespace engine {
namespace graphics {

Snowfall::Snowfall(GameObject* parent)
    : GameObject(parent)
    , program_(scene_->shader_manager()->get("snowfall.vert"),
               scene_->shader_manager()->get("snowfall.frag"))
    , u_view_projection_(program_, "uViewProjection")
    , u_focus_position_(program_, "uFocusPosition")
    , u_time_(program_, "uTime")
    , u_opacity_(program_, "uOpacity")
    , focus_(nullptr) {
  std::mt19937 random(0x534e4f57u);
  std::uniform_real_distribution<float> horizontal(-24.0f, 24.0f);
  std::uniform_real_distribution<float> vertical(0.0f, 30.0f);
  std::uniform_real_distribution<float> seed(0.0f, 1.0f);
  flakes_.reserve(1200);
  for (int i = 0; i < 1200; ++i) {
    flakes_.push_back(
        glm::vec4(horizontal(random), vertical(random), horizontal(random),
                  seed(random)));
  }

  gl::Use(program_);
  program_.validate();
  gl::Bind(vao_);
  gl::Bind(vertex_buffer_);
  vertex_buffer_.data(flakes_);
  (program_ | "aOffset").pointer(
      4, gl::kFloat, false, sizeof(glm::vec4), nullptr).enable();
  gl::Unbind(vao_);
}

void Snowfall::render() {
  const float elapsed = static_cast<float>(scene_->game_time().current);
  const float opacity = SnowfallAmount(elapsed);
  if (!focus_ || !scene_->camera() || opacity <= 0.0f) {
    return;
  }

  const Camera& camera = *scene_->camera();
  gl::Use(program_);
  program_.update();
  u_view_projection_ = camera.projectionMatrix() * camera.cameraMatrix();
  u_focus_position_ = focus_->pos();
  u_time_ = elapsed;
  u_opacity_ = opacity;

  const bool depth_write = gl::DepthMask();
  gl::DepthMask(false);
  {
    gl::TemporarySet capabilities{{{gl::kBlend, true},
                                   {gl::kCullFace, false},
                                   {gl::kProgramPointSize, true}}};
    gl::BlendFunc(gl::kSrcAlpha, gl::kOneMinusSrcAlpha);
    gl::Bind(vao_);
    gl::DrawArrays(gl::kPoints, 0, flakes_.size());
    gl::Unbind(vao_);
  }
  gl::DepthMask(depth_write);
}

}  // namespace graphics
}  // namespace engine
