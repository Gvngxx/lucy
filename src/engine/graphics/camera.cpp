

#include "engine/graphics/camera.h"
#include "engine/core/scene.h"
#include "engine/core/game_engine.h"
#include "engine/input/input_manager.h"

#include <algorithm>

namespace engine {

namespace {

// Tune these values to adjust mouse and right-stick camera sensitivity.
constexpr float kMouseRadiansPerPixel = 0.00075f;
constexpr float kGamepadYawRadiansPerSecond = 2.4f;
constexpr float kGamepadPitchRadiansPerSecond = 2.0f;

float SmoothDamp(float current, float target, float& velocity,
                 float smooth_time, float dt) {
  const float omega = 2.0f / std::max(smooth_time, 0.0001f);
  const float x = omega * dt;
  const float decay = 1.0f /
      (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
  const float change = current - target;
  const float temp = (velocity + omega * change) * dt;
  velocity = (velocity - omega * temp) * decay;
  return target + (change + temp) * decay;
}

float SmoothDampAngle(float current, float target, float& velocity,
                      float smooth_time, float dt) {
  const float two_pi = 2.0f * static_cast<float>(M_PI);
  target = current + std::remainder(target - current, two_pi);
  return SmoothDamp(current, target, velocity, smooth_time, dt);
}

glm::vec3 SmoothDampVector(const glm::vec3& current,
                           const glm::vec3& target,
                           glm::vec3& velocity,
                           float smooth_time, float dt) {
  const float omega = 2.0f / std::max(smooth_time, 0.0001f);
  const float x = omega * dt;
  const float decay = 1.0f /
      (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
  const glm::vec3 change = current - target;
  const glm::vec3 temp = (velocity + omega * change) * dt;
  velocity = (velocity - omega * temp) * decay;
  return target + (change + temp) * decay;
}

}  // namespace

void FreeFlyCamera::update() {
  glm::dvec2 cursor_pos;
  GLFWwindow* window = scene_->window();
  glfwGetCursorPos(window, &cursor_pos.x, &cursor_pos.y);
  static glm::dvec2 prev_cursor_pos;
  glm::dvec2 diff = cursor_pos - prev_cursor_pos;
  prev_cursor_pos = cursor_pos;

  // We get invalid diff values at the startup
  if (first_call_) {
    diff = glm::dvec2(0, 0);
    first_call_ = false;
  }

  const float dt = scene_->camera_time().dt;

  // Mouse movement - update the coordinate system
  if (diff.x || diff.y) {
    float dx(diff.x * mouse_sensitivity_ * dt / 16);
    float dy(-diff.y * mouse_sensitivity_ * dt / 16);

    // If we are looking up / down, we don't want to be able
    // to rotate to the other side
    float dot_up_fwd = glm::dot(transform()->up(), transform()->forward());
    if (dot_up_fwd > cos_max_pitch_angle_ && dy > 0) {
      dy = 0;
    }
    if (dot_up_fwd < -cos_max_pitch_angle_ && dy < 0) {
      dy = 0;
    }

    transform()->set_forward(transform()->forward() +
                             transform()->right()*dx +
                             transform()->up()*dy);
  }

  // Update the position
  float ds = dt * speed_per_sec_;
  glm::vec3 local_pos = transform()->local_pos();
  if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
    local_pos += transform()->forward() * ds;
  }
  if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
    local_pos -= transform()->forward() * ds;
  }
  if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
    local_pos += transform()->right() * ds;
  }
  if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
    local_pos -= transform()->right() * ds;
  }
  transform()->set_local_pos(local_pos);

  update_cache();
}

void ThirdPersonalCamera::update() {
  static glm::dvec2 prev_cursor_pos;
  glm::dvec2 cursor_pos;
  GLFWwindow* window = scene_->window();
  const bool cursor_captured =
      glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
  glm::dvec2 diff(0.0);
  if (cursor_captured && GameEngine::remoteMouseMode()) {
    diff = GameEngine::ConsumeMouseDelta();
    first_call_ = false;
  } else if (cursor_captured) {
    glfwGetCursorPos(window, &cursor_pos.x, &cursor_pos.y);
    diff = cursor_pos - prev_cursor_pos;
    prev_cursor_pos = cursor_pos;

    if (first_call_) {
      diff = glm::dvec2(0, 0);
      first_call_ = false;
    }
  } else {
    glfwGetCursorPos(window, &prev_cursor_pos.x, &prev_cursor_pos.y);
    first_call_ = true;
  }

  const float dt = scene_->camera_time().dt;
  const float max_pitch = std::asin(cos_max_pitch_angle_);
  const float camera_dt = std::min(dt, 0.05f);
  const glm::vec2 gamepad_look = InputManager::camera();

  if (diff.x || diff.y) {
    const float mouse_radians_per_pixel =
        mouse_sensitivity_ * kMouseRadiansPerPixel;
    float dx(diff.x * mouse_radians_per_pixel);
    float dy(-diff.y * mouse_radians_per_pixel);
    orbit_yaw_ -= dx;
    orbit_yaw_ = std::remainder(orbit_yaw_, 2.0f * static_cast<float>(M_PI));
    pitch_ = glm::clamp(pitch_ + dy, -max_pitch, max_pitch);
    cursor_idle_time_ = 0.0f;
  } else if (cursor_captured) {
    cursor_idle_time_ += dt;
  }

  if (gamepad_look.x != 0.0f || gamepad_look.y != 0.0f) {
    orbit_yaw_ -= gamepad_look.x * camera_dt *
                  kGamepadYawRadiansPerSecond;
    orbit_yaw_ = std::remainder(orbit_yaw_, 2.0f * static_cast<float>(M_PI));
    pitch_ = glm::clamp(
        pitch_ - gamepad_look.y * camera_dt * kGamepadPitchRadiansPerSecond,
        -max_pitch, max_pitch);
    cursor_idle_time_ = 0.0f;
  }

  const bool moving =
      glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS ||
      glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS ||
      glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS ||
      glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS ||
      glm::length(InputManager::movement()) > 0.1f;
  if (moving) {
    auto_center_pending_ = true;
  }
  if (cursor_captured && auto_center_pending_ && !moving &&
      cursor_idle_time_ > 0.65f) {
    const glm::vec3 player_back = target_->forward();
    const float behind_yaw = std::atan2(player_back.x, player_back.z);
    const float yaw_delta = std::atan2(std::sin(behind_yaw - orbit_yaw_),
                                       std::cos(behind_yaw - orbit_yaw_));
    orbit_yaw_ += yaw_delta * (1.0f - std::exp(-3.5f * dt));
    if (std::fabs(yaw_delta) < 0.01f) {
      orbit_yaw_ = behind_yaw;
      auto_center_pending_ = false;
    }
  }

  view_yaw_ = SmoothDampAngle(view_yaw_, orbit_yaw_, yaw_velocity_,
                              0.09f, camera_dt);
  view_pitch_ = SmoothDamp(view_pitch_, pitch_, pitch_velocity_,
                           0.09f, camera_dt);
  smoothed_target_ = SmoothDampVector(smoothed_target_, target_->pos(),
                                      target_velocity_, 0.10f, camera_dt);

  const float zoom_step = dt * mouse_scroll_sensitivity_;
  const float zoom_delta = dest_dist_mod_ - curr_dist_mod_;
  curr_dist_mod_ += glm::clamp(zoom_delta, -zoom_step, zoom_step);

  const float cos_pitch = std::cos(view_pitch_);
  const float distance = initial_distance_ * curr_dist_mod_;
  const glm::vec3 desired_position = smoothed_target_ + distance *
      glm::vec3(std::sin(view_yaw_) * cos_pitch,
                std::sin(view_pitch_),
                std::cos(view_yaw_) * cos_pitch);
  smoothed_position_ = SmoothDampVector(smoothed_position_, desired_position,
                                        position_velocity_, 0.14f, camera_dt);

  glm::vec3 camera_position = smoothed_position_;
  if (height_map_.valid(camera_position.x, camera_position.z)) {
    const float sample_x = glm::clamp(camera_position.x, 0.0f,
                                      static_cast<float>(height_map_.w()) - 1.001f);
    const float sample_z = glm::clamp(camera_position.z, 0.0f,
                                      static_cast<float>(height_map_.h()) - 1.001f);
    const float min_height =
        static_cast<float>(height_map_.heightAt(sample_x, sample_z)) + 1.2f;
    if (camera_position.y < min_height) {
      camera_position.y = min_height;
      smoothed_position_.y = min_height;
      position_velocity_.y = std::max(0.0f, position_velocity_.y);
    }
  }

  const glm::vec3 look_direction = smoothed_target_ - camera_position;
  if (glm::dot(look_direction, look_direction) > 1e-6f) {
    transform()->set_forward(glm::normalize(look_direction));
  }
  transform()->set_pos(camera_position);

  update_cache();
}

void IsometricCamera::updatePosition(float dt) {
  const float follow = 1.0f - std::exp(-8.0f * dt);
  smoothed_target_ += (target_->pos() - smoothed_target_) * follow;

  const glm::vec3 focus = smoothed_target_ + glm::vec3(0.0f, 1.2f, 0.0f);
  const glm::vec3 camera_offset =
      glm::normalize(glm::vec3(1.0f, 1.35f, 1.0f)) *
      (orthographic_height_ * 1.35f);
  transform()->set_pos(focus + camera_offset);
  transform()->set_forward(glm::normalize(focus - transform()->pos()));
  update_cache();
}

void IsometricCamera::update() {
  const float dt = glm::clamp(
      static_cast<float>(scene_->camera_time().dt), 0.0f, 0.05f);
  float zoom_input = InputManager::camera().y;
  GLFWwindow* window = scene_->window();
  if (glfwGetKey(window, GLFW_KEY_EQUAL) == GLFW_PRESS) {
    zoom_input -= 1.0f;
  }
  if (glfwGetKey(window, GLFW_KEY_MINUS) == GLFW_PRESS) {
    zoom_input += 1.0f;
  }
  if (std::fabs(zoom_input) > 0.1f) {
    orthographic_height_ = glm::clamp(
        orthographic_height_ *
            std::exp(zoom_input * dt * 1.5f),
        12.0f, 72.0f);
    set_orthographic_height(orthographic_height_);
  }
  updatePosition(dt);
}

}  // namespace engine
