#include "game/characters/bullet_character_body.h"

#include <stdexcept>

#include "engine/core/scene.h"

namespace engine {

BulletCharacterBody::BulletCharacterBody(GameObject* parent, float radius,
                                         float height, float mass)
    : GameObject(parent), body_center_offset_(height * 0.5f),
      has_pending_transform_(false) {
  if (!scene_->world()) {
    throw std::logic_error("A Bullet world must exist before adding the player body.");
  }
  if (radius <= 0.0f || height <= radius * 2.0f || mass <= 0.0f) {
    throw std::invalid_argument("Invalid Bullet character capsule dimensions or mass.");
  }

  shape_.reset(new btCapsuleShape(radius, height - 2.0f * radius));
  btVector3 inertia(0.0f, 0.0f, 0.0f);
  shape_->calculateLocalInertia(mass, inertia);

  btRigidBody::btRigidBodyConstructionInfo info(mass, this, shape_.get(),
                                                inertia);
  body_.reset(new btRigidBody(info));
  body_->setAngularFactor(0.0f);
  body_->setFriction(0.8f);
  body_->setRestitution(0.0f);
  body_->setCcdMotionThreshold(radius);
  body_->setCcdSweptSphereRadius(radius * 0.75f);
  body_->setActivationState(DISABLE_DEACTIVATION);
  body_->setUserPointer(parent);
  scene_->world()->addRigidBody(body_.get());
}

BulletCharacterBody::~BulletCharacterBody() {
  if (scene_ && scene_->world() && body_) {
    scene_->world()->removeRigidBody(body_.get());
  }
}

void BulletCharacterBody::setHorizontalVelocity(const glm::vec2& velocity) {
  btVector3 current = body_->getLinearVelocity();
  current.setX(velocity.x);
  current.setZ(velocity.y);
  body_->setLinearVelocity(current);
  body_->activate(true);
}

void BulletCharacterBody::setVerticalVelocity(float velocity) {
  btVector3 current = body_->getLinearVelocity();
  current.setY(velocity);
  body_->setLinearVelocity(current);
  body_->activate(true);
}

float BulletCharacterBody::verticalVelocity() const {
  return static_cast<float>(body_->getLinearVelocity().y());
}

bool BulletCharacterBody::isGrounded() const {
  btDispatcher* dispatcher = scene_->world()->getDispatcher();
  for (int i = 0; i < dispatcher->getNumManifolds(); ++i) {
    const btPersistentManifold* manifold =
        dispatcher->getManifoldByIndexInternal(i);
    const bool player_is_a = manifold->getBody0() == body_.get();
    const bool player_is_b = manifold->getBody1() == body_.get();
    if (!player_is_a && !player_is_b) {
      continue;
    }

    for (int j = 0; j < manifold->getNumContacts(); ++j) {
      const btManifoldPoint& contact = manifold->getContactPoint(j);
      if (contact.getDistance() > 0.05f) {
        continue;
      }

      const float normal_y =
          static_cast<float>(contact.m_normalWorldOnB.y());
      if ((player_is_a && normal_y > 0.5f) ||
          (player_is_b && normal_y < -0.5f)) {
        return true;
      }
    }
  }
  return false;
}

void BulletCharacterBody::getWorldTransform(btTransform& transform) const {
  const glm::vec3 position = parent_->transform()->pos();
  transform.setIdentity();
  transform.setOrigin(btVector3(position.x, position.y + body_center_offset_,
                                position.z));
}

void BulletCharacterBody::setWorldTransform(const btTransform& transform) {
  pending_transform_ = transform;
  has_pending_transform_ = true;
}

void BulletCharacterBody::update() {
  if (!has_pending_transform_) {
    return;
  }

  const btVector3& origin = pending_transform_.getOrigin();
  parent_->transform()->set_pos(
      glm::vec3(static_cast<float>(origin.x()),
                static_cast<float>(origin.y()) - body_center_offset_,
                static_cast<float>(origin.z())));
  has_pending_transform_ = false;
}

}  // namespace engine
