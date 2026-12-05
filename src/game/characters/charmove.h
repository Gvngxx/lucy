#ifndef LOD_CHARMOVE_H_
#define LOD_CHARMOVE_H_

#include "engine/config/oglwrap_config.h"
#include "engine/core/scene.h"
#include "engine/graphics/camera.h"
#include "engine/math/transform.h"
#include "engine/core/game_object.h"
#include "engine/mesh/animation/animation.h"

#include "game/world/terrain.h"

namespace engine {
class BulletCharacterBody;
}

class CharacterMovement : public engine::GameObject {
 public:
  CharacterMovement(engine::GameObject *parent,
                    float horizontal_speed = 10.0f,
                    float rotationSpeed_PerSec = M_PI);

  using CanDoCallback = bool();
  void setCanJumpCallback(std::function<bool()> can_jump_functor) {
    can_jump_functor_ = can_jump_functor;
  }
  void setCanFlipCallback(std::function<bool()> can_flip_functor) {
    can_flip_functor_ = can_flip_functor;
  }

  void handleSpacePressed();
  void updateHeight(float time);
  bool isJumping() const;
  bool isJumpingRise() const;
  bool isJumpingFall() const;
  bool isDoingFlip() const;
  void setFlip(bool flip);
  bool isWalking() const;
  void setAnimation(engine::Animation* anim) { anim_ = anim; }
  void setHorizontalSpeed(float speed) { horiz_speed_ = speed; }
  void setMovementLocked(bool locked) { movement_locked_ = locked; }
  void setCamera(engine::Camera* cam) { camera_ = cam; }
  void setLookScreenOffset(const glm::vec3& offset) {
    look_screen_offset_ = offset;
    has_look_input_ = true;
  }
  void setLookTarget(const glm::vec3& target) {
    look_world_target_ = target;
    has_look_target_ = true;
  }
  void clearLookTarget() { has_look_target_ = false; }
  float headLookYaw() const { return head_look_yaw_; }
  float headLookPitch() const { return head_look_pitch_; }
  void setPhysicsBody(engine::BulletCharacterBody* body) {
    physics_body_ = body;
  }

 private:
  engine::Transform& transform_;

  // Current and destination rotation angles.
  double curr_rot_, dest_rot_;
  double look_reference_rot_;
  glm::vec3 look_screen_offset_;
  glm::vec3 look_world_target_;
  float head_look_yaw_, head_look_pitch_;

  // Moving speed per second in OpenGL units.
  float rot_speed_, vert_speed_, horiz_speed_, horiz_speed_factor_;

  bool walking_, jumping_, flip_, can_flip_, transition_, has_look_input_;
  bool has_look_target_;
  bool movement_locked_;

  engine::Animation *anim_;
  engine::Camera *camera_;
  engine::BulletCharacterBody* physics_body_;

  std::function<bool()> can_jump_functor_;
  std::function<bool()> can_flip_functor_;

  virtual void update() override;
  virtual void keyAction(int key, int scancode, int action, int mods) override;
};

#endif  // LOD_CHARMOVE_H_
