#include "engine/physics/bullet_static_body.h"

#include <stdexcept>

#include "engine/core/scene.h"

namespace engine {

BulletStaticBody::BulletStaticBody(
    GameObject* parent, std::unique_ptr<btCollisionShape>&& shape,
    const glm::vec3& position)
    : GameObject(parent), shape_(std::move(shape)), in_world_(false) {
  if (!scene_->world()) {
    throw std::logic_error("A Bullet world must exist before adding static bodies.");
  }

  btTransform transform;
  transform.setIdentity();
  transform.setOrigin(btVector3(position.x, position.y, position.z));
  motion_state_.reset(new btDefaultMotionState(transform));

  btRigidBody::btRigidBodyConstructionInfo info{
      0.0f, motion_state_.get(), shape_.get()};
  body_.reset(new btRigidBody(info));
  scene_->world()->addRigidBody(body_.get());
  in_world_ = true;
}

BulletStaticBody::~BulletStaticBody() {
  removeFromWorld();
}

void BulletStaticBody::removeFromWorld() {
  if (in_world_ && scene_ && scene_->world() && body_) {
    scene_->world()->removeRigidBody(body_.get());
    in_world_ = false;
  }
}

}  // namespace engine
