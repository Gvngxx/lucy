#include "engine/config/oglwrap_config.h"

#include "game/rendering/screen_fade.h"

#include <algorithm>
#include <utility>

#include "engine/core/scene.h"
#include "engine/gui/box.h"

ScreenFade::ScreenFade(engine::GameObject* parent)
    : engine::GameObject(parent)
    , overlay_(nullptr)
    , completed_()
    , alpha_(0.0f)
    , start_alpha_(0.0f)
    , target_alpha_(0.0f)
    , duration_(0.0f)
    , elapsed_(0.0f)
    , active_(false) {
  engine::gui::BoxParams params;
  params.center = glm::vec2(0.0f);
  params.extent = glm::vec2(1.0f);
  params.bg_color = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
  params.border_color = glm::vec4(0.0f);
  params.border_width = 0.0f;
  params.roundness = 0.0f;
  overlay_ = addComponent<engine::gui::Box>(params);
  overlay_->set_opacity(0.0f);
}

void ScreenFade::fadeIn(float duration) {
  alpha_ = 1.0f;
  overlay_->set_opacity(alpha_);
  begin(0.0f, duration, std::function<void()>());
}

void ScreenFade::fadeOut(float duration, std::function<void()> completed) {
  begin(1.0f, duration, std::move(completed));
}

void ScreenFade::begin(float target, float duration,
                       std::function<void()> completed) {
  start_alpha_ = alpha_;
  target_alpha_ = target;
  duration_ = std::max(0.0f, duration);
  elapsed_ = 0.0f;
  completed_ = std::move(completed);
  active_ = duration_ > 0.0f;
  if (!active_) {
    alpha_ = target_alpha_;
    overlay_->set_opacity(alpha_);
    std::function<void()> callback = std::move(completed_);
    if (callback) {
      callback();
    }
  }
}

void ScreenFade::update() {
  if (!active_) {
    return;
  }
  elapsed_ = std::min(
      elapsed_ + static_cast<float>(scene_->game_time().dt), duration_);
  const float progress = elapsed_ / duration_;
  const float eased = progress * progress * (3.0f - 2.0f * progress);
  alpha_ = glm::mix(start_alpha_, target_alpha_, eased);
  overlay_->set_opacity(alpha_);
  if (elapsed_ < duration_) {
    return;
  }

  active_ = false;
  std::function<void()> callback = std::move(completed_);
  if (callback) {
    callback();
  }
}

void ScreenFade::render2DAll() {
  if (alpha_ > 0.0f) {
    GameObject::render2DAll();
  }
}
