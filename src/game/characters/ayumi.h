

#ifndef LOD_INCLUDE_AYUMI_H_
#define LOD_INCLUDE_AYUMI_H_

#include <string>

#include "engine/core/game_object.h"
#include "engine/graphics/shader_manager.h"
#include "engine/mesh/animation/animated_mesh_renderer.h"

#include "./charmove.h"

class Ayumi : public engine::GameObject {
 public:
  explicit Ayumi(GameObject* parent);
  virtual ~Ayumi() {}

  engine::AnimatedMeshRenderer& getMesh();
  engine::Animation& getAnimation();
  bool playOneShotAnimation(const std::string& name,
                            float transition_time = 0.15f);

  void charmove(CharacterMovement* charmove) {
    if (!charmove) return;
    charmove_ = charmove;
    charmove_->setCanJumpCallback(std::bind(&Ayumi::canJump, this));
    charmove_->setCanFlipCallback(std::bind(&Ayumi::canFlip, this));
  }

 private:
  engine::AnimatedMeshRenderer mesh_;
  engine::Animation anim_;
  engine::ShaderProgram prog_;

  gl::LazyUniform<glm::mat4> uProjectionMatrix_, uCameraMatrix_,
                             uModelMatrix_, uBones_;
  gl::LazyUniform<float> uEchoVision_;

  CharacterMovement *charmove_;
  std::string action_animation_;

  CharacterMovement::CanDoCallback canJump;
  CharacterMovement::CanDoCallback canFlip;
  engine::Animation::AnimationEndedCallback animationEndedCallback;

  engine::ShaderFile* loadVertexShader(engine::ShaderManager* manager);

  virtual void update() override;
  virtual void render() override;
};

#endif  // LOD_INCLUDE_AYUMI_H_
