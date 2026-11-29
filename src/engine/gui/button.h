

#ifndef ENGINE_GUI_BUTTON_H_
#define ENGINE_GUI_BUTTON_H_

#include <algorithm>
#include <cmath>
#include <vector>
#include "engine/core/game_object.h"
#include "./box.h"

namespace engine {
namespace gui {

class Button : public GameObject {
 public:
  Button(GameObject* parent, glm::vec2 pos, glm::vec2 extent,
         const std::wstring& text, glm::vec4 color, glm::vec4 font_color,
         int roundness = 7)
      : GameObject(parent), pos_(pos)
      , extent_(extent), mouse_over_(false), hover_progress_(0.0f)
      , hover_target_(0.0f), last_applied_hover_(-1.0f)
      , last_render_time_(glfwGetTime()) {
    BoxParams params;
    params.center = pos;
    params.extent = extent;
    params.style = engine::gui::BoxParams::Style::kShaded;

    glm::vec3 top = glm::sqrt(glm::vec3(color));
    params.bg_top_color = glm::vec4{top/3.0f, color.a};
    params.bg_top_mid_color = glm::vec4{top, color.a};
    params.bg_bottom_mid_color = color;
    params.label_text = text;
    params.label_font = Font{"src/res/fonts/VeraMoBd.ttf", 15};
    params.label_font.set_vertical_alignment(Font::VerticalAlignment::kCenter);
    params.label_font.set_color(font_color);
    params.label_pos = glm::vec2(0.0f);
    params.bg_bottom_color = glm::vec4{glm::vec3(color)/3.0f, color.a};
    params.transition_height = 0.85f;
    params.border_color = glm::vec4{0, 0, 0, 1};
    params.border_width = 2;
    params.roundness = roundness;
    box_ = addComponent<Box>(params);
  }

  void addPressCallback(const std::function<void()>& func) {
    on_press_callback_.push_back(func);
  }
  void set_text(const std::wstring& text) { box_->set_text(text); }
  void set_opacity(float opacity) { box_->set_opacity(opacity); }
  void set_position(const glm::vec2& pos, const glm::vec2& extent) {
    pos_ = pos;
    extent_ = extent;
    box_->set_position(pos_);
    box_->set_extent(extent_);
    updateLabelPosition(GameEngine::window_size().x,
                       GameEngine::window_size().y);
  }

 private:
  glm::vec2 pos_, extent_;
  Box *box_;
  bool mouse_over_;
  float hover_progress_;
  float hover_target_;
  float last_applied_hover_;
  double last_render_time_;

  std::vector<std::function<void()>> on_press_callback_;

  virtual void screenResized(size_t width, size_t height) override {
    updateLabelPosition(static_cast<float>(width), static_cast<float>(height));
  }

  virtual void render2D() override {
    const double now = glfwGetTime();
    const float dt = static_cast<float>(now - last_render_time_);
    last_render_time_ = now;
    const float step = dt / 0.14f;
    hover_progress_ = hover_target_ > hover_progress_
        ? std::min(1.0f, hover_progress_ + step)
        : std::max(0.0f, hover_progress_ - step);
    const float eased = hover_progress_ * hover_progress_ *
                        (3.0f - 2.0f * hover_progress_);
    if (std::fabs(eased - last_applied_hover_) > 0.001f) {
      box_->set_hover_mix(eased);
      last_applied_hover_ = eased;
    }
  }

  virtual void mouseMoved(double xpos, double ypos) override {
    glm::vec2 window_size_2 = GameEngine::window_size() / 2.0f;
    glm::vec2 ndc_pos = (glm::vec2(xpos, ypos) - window_size_2) / window_size_2;
    ndc_pos.y *= -1;

    if (pos_.x - extent_.x < ndc_pos.x && ndc_pos.x < pos_.x + extent_.x &&
       pos_.y - extent_.y < ndc_pos.y && ndc_pos.y < pos_.y + extent_.y) {
      mouse_over_ = true;
      hover_target_ = 1.0f;
    } else {
      mouse_over_ = false;
      hover_target_ = 0.0f;
    }
  }

  virtual void mouseButtonPressed(int button, int action, int mods) override {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && mouse_over_) {
      for (const auto& callback : on_press_callback_) {
        callback();
      }
    }
  }

  void updateLabelPosition(float width, float height) {
    box_->set_label_position(glm::vec2(
        pos_.x * width * 0.5f, pos_.y * height * 0.5f));
  }
};

}  // namespace gui
}  // namespace engine

#endif
