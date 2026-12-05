#ifndef ENGINE_PHYSICS_BULLET_STATIC_BODY_H_
#define ENGINE_PHYSICS_BULLET_STATIC_BODY_H_

#include <memory>

#include <btBulletDynamicsCommon.h>

#include "engine/core/game_object.h"

namespace engine {

class BulletStaticBody : public GameObject {
 public:
  BulletStaticBody(GameObject* parent,
                   std::unique_ptr<btCollisionShape>&& shape,
                   const glm::vec3& position);
  virtual ~BulletStaticBody();

  void removeFromWorld();
  btRigidBody* body() { return body_.get(); }

 private:
  std::unique_ptr<btCollisionShape> shape_;
  std::unique_ptr<btDefaultMotionState> motion_state_;
  std::unique_ptr<btRigidBody> body_;
  bool in_world_;
};

}  // namespace engine

#endif
