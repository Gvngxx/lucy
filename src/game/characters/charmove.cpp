#include "./charmove.h"
#include <cmath>
#include <GLFW/glfw3.h>
#include <algorithm>
#include "engine/core/game_engine.h"
#include "engine/input/input_manager.h"
#include "game/characters/bullet_character_body.h"

namespace {

constexpr double kMaxHeadYaw = M_PI / 3.0;
constexpr float kLookRecenterDeadzone = 0.15f;
constexpr float kLookTargetDistance = 8.0f;
constexpr float kMaxHeadPitch = static_cast<float>(M_PI) / 6.0f;

}  // namespace

CharacterMovement::CharacterMovement(engine::GameObject *parent,
                                     float horizontal_speed,
                                     float rotationSpeed_PerSec)
  : engine::GameObject(parent)
  , transform_(*parent->transform())
  , curr_rot_(0)
  , dest_rot_(0)
  , look_reference_rot_(0)
  , look_screen_offset_(0.0f)
  , look_world_target_(0.0f)
  , head_look_yaw_(0.0f)
  , head_look_pitch_(0.0f)
  , rot_speed_(rotationSpeed_PerSec)
  , vert_speed_(0)
  , horiz_speed_(horizontal_speed)
  , horiz_speed_factor_(1.0f)
  , walking_(false)
  , jumping_(false)
  , flip_(false)
  , can_flip_(true)
  , transition_(false)
  , has_look_input_(false)
  , has_look_target_(false)
  , movement_locked_(false)
  , anim_(nullptr)
  , camera_(nullptr)
  , physics_body_(nullptr)
  , can_jump_functor_(nullptr)
  , can_flip_functor_(nullptr)
{ }

void CharacterMovement::handleSpacePressed() {
  if (movement_locked_) {
    return;
  }

  if (!jumping_) {
    if (physics_body_ && !physics_body_->isGrounded()) {
      return;
    }
    if (can_jump_functor_ == nullptr || can_jump_functor_()) {
      jumping_ = true;
      flip_ = false;
      vert_speed_ = 10.0f;
      horiz_speed_factor_ = 1.0f;
      if (physics_body_) {
        physics_body_->setVerticalVelocity(vert_speed_);
      }
    }
  } else if (can_flip_) {
    if (can_flip_functor_ == nullptr || can_flip_functor_()) {
      can_flip_ = false;
      flip_ = true;
      vert_speed_ = 11.0f;
      horiz_speed_factor_ = 1.3f;
      if (physics_body_) {
        physics_body_->setVerticalVelocity(vert_speed_);
      }
    }
  }
}

void CharacterMovement::update() {
  if (engine::InputManager::jumpPressed()) {
    handleSpacePressed();
  }

  float time = scene_->game_time().current;
  const engine::Camera& cam = *camera_;
  glm::vec2 character_offset = anim_->offsetSinceLastFrame();

  static float prevTime = 0;
  float dt =  time - prevTime;
  prevTime = time;

  const bool w = glfwGetKey(scene_->window(), GLFW_KEY_W) == GLFW_PRESS;
  const bool a = glfwGetKey(scene_->window(), GLFW_KEY_A) == GLFW_PRESS;
  const bool s = glfwGetKey(scene_->window(), GLFW_KEY_S) == GLFW_PRESS;
  const bool d = glfwGetKey(scene_->window(), GLFW_KEY_D) == GLFW_PRESS;
  const glm::vec2 controller_move = engine::InputManager::movement();
  glm::vec2 move_dir(static_cast<float>(d) - static_cast<float>(a) +
                         controller_move.x,
                     static_cast<float>(w) - static_cast<float>(s) +
                         controller_move.y);
  if (movement_locked_) {
    move_dir = glm::vec2(0.0f);
  }
  const float move_magnitude = glm::length(move_dir);
  if (move_magnitude > 1.0f) {
    move_dir /= move_magnitude;
  }

  const bool was_walking = move_magnitude > 0.1f;
  if (!was_walking && !jumping_) {
    character_offset = glm::vec2(0.0f);
  }
  if (was_walking && dt > 1e-5f &&
      glm::length(character_offset) < horiz_speed_ * dt * 0.1f) {
    character_offset = glm::vec2(0.0f, horiz_speed_ * dt);
  }

  const bool last_walking = walking_;
  glm::vec2 facing_direction(0.0f);
  if (was_walking) {
    facing_direction = glm::normalize(move_dir);
  }

  static glm::vec2 last_move_dir(0.0f);
  walking_ = was_walking;
  transition_ = transition_ || (walking_ != last_walking) ||
      (walking_ && last_walking &&
       glm::dot(last_move_dir, facing_direction) < 0.98f);
  last_move_dir = facing_direction;

  if (walking_) {
    glm::vec3 fwd = cam.transform()->forward();
    double cameraRot = -atan2(fwd.z, fwd.x);
    double moveRot = atan2(facing_direction.y, facing_direction.x);
    dest_rot_ = cameraRot + moveRot;
    dest_rot_ = fmod(dest_rot_, 2*M_PI);

    double diff = dest_rot_ - curr_rot_;
    double sign = diff / fabs(diff);

    // Take the shorter path.
    while (fabs(diff) > M_PI) {
      dest_rot_ -= sign * 2*M_PI;

      diff = dest_rot_ - curr_rot_;
      sign = diff / fabs(diff);
    }

    if (transition_) {
      if (fabs(diff) > rot_speed_ / 20.0f) {
        curr_rot_ += sign * dt * rot_speed_;
        curr_rot_ = fmod(curr_rot_, 2*M_PI);
      } else {
        transition_ = false;
      }
    } else {
      curr_rot_ = fmod(dest_rot_, 2*M_PI);
    }
  }

  if (walking_) {
    look_reference_rot_ = curr_rot_;
  }

  if (has_look_target_) {
    const glm::vec3 head_position =
        transform_.pos() + glm::vec3(0.0f, 2.8f, 0.0f);
    const glm::vec3 look_direction = look_world_target_ - head_position;
    const float horizontal_distance =
        glm::length(glm::vec2(look_direction.x, look_direction.z));
    const float yaw = std::atan2(
        glm::dot(look_direction, transform_.right()),
        glm::dot(look_direction, transform_.forward()));
    const float max_head_yaw = static_cast<float>(kMaxHeadYaw);
    head_look_yaw_ = static_cast<float>(
        glm::clamp(yaw, -max_head_yaw, max_head_yaw));
    head_look_pitch_ = glm::clamp(
        -std::atan2(look_direction.y, horizontal_distance),
        -kMaxHeadPitch, kMaxHeadPitch);
  } else if (has_look_input_) {
    if (glm::length(look_screen_offset_) < kLookRecenterDeadzone) {
      look_reference_rot_ = curr_rot_;
    }

    const glm::vec3 reference_forward(
        std::sin(look_reference_rot_), 0.0f,
        std::cos(look_reference_rot_));
    const glm::vec3 look_direction =
        reference_forward * kLookTargetDistance + look_screen_offset_;
    const double target_rot =
        std::atan2(look_direction.x, look_direction.z);
    double look_diff = std::remainder(target_rot - curr_rot_, 2.0 * M_PI);
    if (!walking_ && std::abs(look_diff) > kMaxHeadYaw) {
      const double excess = std::abs(look_diff) - kMaxHeadYaw;
      const double turn_step =
          std::min(excess, static_cast<double>(std::max(dt, 0.0f) * rot_speed_));
      curr_rot_ += std::copysign(turn_step, look_diff);
      curr_rot_ = std::fmod(curr_rot_, 2.0 * M_PI);
      look_diff = std::remainder(target_rot - curr_rot_, 2.0 * M_PI);
    }

    head_look_yaw_ = static_cast<float>(
        glm::clamp(look_diff, -kMaxHeadYaw, kMaxHeadYaw));
    const float horizontal_distance =
        glm::length(glm::vec2(look_direction.x, look_direction.z));
    const float pitch = -std::atan2(look_direction.y, horizontal_distance);
    head_look_pitch_ = glm::clamp(pitch, -kMaxHeadPitch, kMaxHeadPitch);
  } else {
    head_look_yaw_ = 0.0f;
    head_look_pitch_ = 0.0f;
  }

  glm::mat4 rotation = glm::rotate(glm::mat4(),
                                   static_cast<float>(fmod(curr_rot_, 2*M_PI)),
                                   glm::vec3(0, 1, 0));
  transform_.set_rot(glm::quat_cast(rotation));

  glm::vec3 displacement =
      glm::mat3(rotation) *
      glm::vec3(character_offset.x, 0, character_offset.y);
  if (jumping_) {
    displacement += glm::mat3(rotation) *
        glm::vec3(0, 0, horiz_speed_ * horiz_speed_factor_ * dt);
  }
  const float max_displacement =
      horiz_speed_ * horiz_speed_factor_ * std::max(dt, 0.0f);
  const float displacement_length = glm::length(displacement);
  if (displacement_length > max_displacement && displacement_length > 0.0f) {
    displacement *= max_displacement / displacement_length;
  }

  if (physics_body_) {
    if (dt > 1e-5f) {
      physics_body_->setHorizontalVelocity(
          glm::vec2(displacement.x / dt, displacement.z / dt));
    } else {
      physics_body_->setHorizontalVelocity(glm::vec2(0.0f));
    }

    vert_speed_ = physics_body_->verticalVelocity();
    if (jumping_ && vert_speed_ <= 0.0f && physics_body_->isGrounded()) {
      jumping_ = false;
      flip_ = false;
      can_flip_ = true;
      vert_speed_ = 0.0f;
      horiz_speed_factor_ = 1.0f;
    }
    return;
  }

  const glm::vec3 previous_position = transform_.pos();
  glm::vec3 pos = transform_.pos();
  pos += displacement;
  transform_.set_pos(pos);

  updateHeight(time);

  glm::vec3 resolved_position = transform_.pos();
  constexpr float kCollisionRadius = 0.4f;
  constexpr float kCollisionHeight = 1.8f;
  scene_->forEachCollisionSurface(
      [&](const engine::BoundingBox& bounds) {
        const glm::vec3 mins = bounds.mins();
        const glm::vec3 maxes = bounds.maxes();
        const bool overlaps_x =
            resolved_position.x + kCollisionRadius > mins.x &&
            resolved_position.x - kCollisionRadius < maxes.x;
        const bool overlaps_z =
            resolved_position.z + kCollisionRadius > mins.z &&
            resolved_position.z - kCollisionRadius < maxes.z;

        if (overlaps_x && overlaps_z && jumping_ && vert_speed_ < 0.0f &&
            previous_position.y >= maxes.y &&
            resolved_position.y <= maxes.y) {
          resolved_position.y = maxes.y;
          jumping_ = false;
          flip_ = false;
          can_flip_ = true;
          vert_speed_ = 0.0f;
        } else if (overlaps_x && overlaps_z && !jumping_ &&
                   previous_position.y >= maxes.y - 0.1f &&
                   resolved_position.y < maxes.y) {
          resolved_position.y = maxes.y;
        }

        const bool overlaps_y =
            resolved_position.y < maxes.y &&
            resolved_position.y + kCollisionHeight > mins.y;
        if (!overlaps_y || (!overlaps_x && !overlaps_z)) {
          return;
        }

        const auto intersects = [&](const glm::vec3& position) {
          return position.x + kCollisionRadius > mins.x &&
                 position.x - kCollisionRadius < maxes.x &&
                 position.z + kCollisionRadius > mins.z &&
                 position.z - kCollisionRadius < maxes.z;
        };
        if (intersects(resolved_position)) {
          glm::vec3 x_only = resolved_position;
          x_only.z = previous_position.z;
          glm::vec3 z_only = resolved_position;
          z_only.x = previous_position.x;
          if (!intersects(x_only)) {
            resolved_position.z = previous_position.z;
          } else if (!intersects(z_only)) {
            resolved_position.x = previous_position.x;
          } else {
            resolved_position.x = previous_position.x;
            resolved_position.z = previous_position.z;
          }
        }
      });
  transform_.set_pos(resolved_position);
}

void CharacterMovement::keyAction(int key, int scancode, int action, int mods) {
  if (key == GLFW_KEY_SPACE && action == GLFW_PRESS) {
    handleSpacePressed();
  }
}

void CharacterMovement::updateHeight(float time) {
  glm::vec3 local_pos = transform_.local_pos();

  static float prevTime = 0;
  float diff_time = time - prevTime;
  prevTime = time;

  while (diff_time > 0) {
    float time_step = 0.01f;
    float dt = std::min(time_step, diff_time);
    diff_time -= time_step;

    if (local_pos.y < 0 && jumping_ && vert_speed_ < 0) {
      jumping_ = false;
      flip_ = false;
      can_flip_ = true;
      local_pos.y = 0;
      return;
    }

    if (!jumping_) {
      const float offs =
          std::max<float>(fabs(local_pos.y / 2.0f), 0.05f) * dt * 20.0f;
      if (fabs(local_pos.y) > offs) {
        local_pos.y -= local_pos.y / fabs(local_pos.y) * offs;
      }
    } else {
      if (local_pos.y < 0) {
        local_pos.y += std::max(local_pos.y, vert_speed_) * dt;
      } else {
        local_pos.y += vert_speed_ * dt;
      }
      vert_speed_ -= dt * scene_->gravity();
    }
  }

  transform_.set_local_pos(local_pos);
}

bool CharacterMovement::isJumping() const {
  return jumping_;
}

bool CharacterMovement::isJumpingRise() const {
  return jumping_ && !flip_ && vert_speed_ > 0;
}

bool CharacterMovement::isJumpingFall() const {
  return jumping_ && !flip_ && vert_speed_ < 0;
}

bool CharacterMovement::isDoingFlip() const {
  return flip_;
}

void CharacterMovement::setFlip(bool flip) {
  flip_ = flip;
}

bool CharacterMovement::isWalking() const {
  return walking_;
}
