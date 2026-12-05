#ifndef LOD_GAME_CHARACTERS_BULLET_CHARACTER_BODY_H_
#define LOD_GAME_CHARACTERS_BULLET_CHARACTER_BODY_H_

#include <memory>

#include <btBulletDynamicsCommon.h>

#include "engine/core/game_object.h"

namespace engine {

class BulletCharacterBody : public GameObject, public btMotionState {
 public:
  explicit BulletCharacterBody(GameObject* parent, float radius = 0.8f,
                               float height = 3.6f, float mass = 138.6f);
  virtual ~BulletCharacterBody();

  void setHorizontalVelocity(const glm::vec2& velocity);
  void setVerticalVelocity(float velocity);
  float verticalVelocity() const;
  bool isGrounded() const;

 private:
  std::unique_ptr<btCollisionShape> shape_;
  std::unique_ptr<btRigidBody> body_;
  float body_center_offset_;
  btTransform pending_transform_;
  bool has_pending_transform_;

  virtual void getWorldTransform(btTransform& transform) const override;
  virtual void setWorldTransform(const btTransform& transform) override;
  virtual void update() override;
};

}  // namespace engine

#endif
