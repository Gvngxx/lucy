#include "engine/config/oglwrap_config.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

#include <GLFW/glfw3.h>

#include "game/ui/context_menu.h"
#include "engine/core/game_engine.h"
#include "engine/gui/box.h"
#include "engine/gui/button.h"

ContextMenu::ContextMenu(engine::GameObject* parent)
    : engine::GameObject(parent)
    , panel_(nullptr)
    , world_position_(0.0f)
    , cursor_x_(0.0)
    , cursor_y_(0.0)
    , width_(0)
    , height_(0)
    , has_world_position_(false)
    , visible_(false)
    , center_(0.0f)
    , extent_(0.0f) {
  engine::gui::BoxParams params;
  params.center = glm::vec2(0.0f);
  params.extent = glm::vec2(0.1f);
  params.bg_color = glm::vec4(0.035f, 0.035f, 0.045f, 0.97f);
  params.border_color = glm::vec4(0.42f, 0.42f, 0.5f, 1.0f);
  params.border_width = 1.0f;
  params.roundness = 3.0f;
  panel_ = addComponent<engine::gui::Box>(params);
  panel_->set_opacity(0.0f);
}

void ContextMenu::setOptions(
    const std::vector<OptionDefinition>& options) {
  for (const Option& option : options_) {
    removeComponent(option.button);
  }
  options_.clear();
  for (const OptionDefinition& definition : options) {
    if (!definition.action) {
      throw std::invalid_argument("Context menu option requires an action");
    }
    engine::gui::Button* button = addComponent<engine::gui::Button>(
        glm::vec2(0.0f), glm::vec2(0.08f, 0.025f), definition.label,
        glm::vec4(0.11f, 0.11f, 0.14f, 1.0f),
        glm::vec4(0.94f, 0.94f, 0.97f, 1.0f), 3);
    button->set_opacity(visible_ ? 1.0f : 0.0f);
    const Action action = definition.action;
    button->addPressCallback([this, action]() {
      const glm::vec3 position = world_position_;
      const bool valid = has_world_position_;
      close();
      action(position, valid);
    });
    options_.push_back({button, action});
  }
  updateLayout();
}

void ContextMenu::open(double cursor_x, double cursor_y,
                       const glm::vec3& world_position,
                       bool has_world_position) {
  cursor_x_ = cursor_x;
  cursor_y_ = cursor_y;
  world_position_ = world_position;
  has_world_position_ = has_world_position;
  visible_ = true;
  panel_->set_opacity(1.0f);
  for (const Option& option : options_) {
    option.button->set_opacity(1.0f);
  }
  updateLayout();
  mouseMovedAll(cursor_x_, cursor_y_);
}

void ContextMenu::close() {
  visible_ = false;
  panel_->set_opacity(0.0f);
  for (const Option& option : options_) {
    option.button->set_opacity(0.0f);
  }
}

bool ContextMenu::handleMouseButtonPressed(int button, int action, int) {
  if (!visible_) {
    return false;
  }
  if (action == GLFW_PRESS && button == GLFW_MOUSE_BUTTON_LEFT) {
    double xpos = 0.0;
    double ypos = 0.0;
    glfwGetCursorPos(scene_->window(), &xpos, &ypos);
    if (!contains(xpos, ypos)) {
      close();
      return true;
    }
    for (const Option& option : options_) {
      option.button->mouseMovedAll(xpos, ypos);
    }
    GameObject::mouseButtonPressedAll(button, action, 0);
  } else if (action == GLFW_PRESS) {
    close();
  }
  return true;
}

void ContextMenu::mouseMovedAll(double xpos, double ypos) {
  if (visible_) {
    GameObject::mouseMovedAll(xpos, ypos);
  }
}

void ContextMenu::screenResized(size_t width, size_t height) {
  width_ = width;
  height_ = height;
  if (visible_) {
    updateLayout();
  }
}

void ContextMenu::updateLayout() {
  if (width_ == 0 || height_ == 0 || options_.empty()) {
    return;
  }

  const glm::vec2 mouse_ndc(
      static_cast<float>(2.0 * cursor_x_ / width_ - 1.0),
      static_cast<float>(1.0 - 2.0 * cursor_y_ / height_));
  const float row_height = std::min(
      0.064f, 0.78f / static_cast<float>(options_.size()));
  const float panel_height =
      row_height * static_cast<float>(options_.size()) + 0.014f;
  extent_ = glm::vec2(0.19f, panel_height * 0.5f);
  const float center_x = mouse_ndc.x + extent_.x;
  const float center_y = mouse_ndc.y - extent_.y;
  center_ = glm::vec2(
      glm::clamp(center_x, -1.0f + extent_.x, 1.0f - extent_.x),
      glm::clamp(center_y, -1.0f + extent_.y, 1.0f - extent_.y));

  panel_->set_position(center_);
  panel_->set_extent(extent_);
  for (size_t i = 0; i < options_.size(); ++i) {
    const float y = center_.y + extent_.y - 0.007f -
                    row_height * (static_cast<float>(i) + 0.5f);
    options_[i].button->set_position(
        glm::vec2(center_.x, y),
        glm::vec2(extent_.x - 0.008f, row_height * 0.46f));
  }
}

bool ContextMenu::contains(double cursor_x, double cursor_y) const {
  if (width_ == 0 || height_ == 0) {
    return false;
  }
  const float x = static_cast<float>(2.0 * cursor_x / width_ - 1.0);
  const float y = static_cast<float>(1.0 - 2.0 * cursor_y / height_);
  return x >= center_.x - extent_.x && x <= center_.x + extent_.x &&
         y >= center_.y - extent_.y && y <= center_.y + extent_.y;
}
