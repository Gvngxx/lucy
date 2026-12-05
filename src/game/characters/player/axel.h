#ifndef LOD_INCLUDE_AYUMI_H_
#define LOD_INCLUDE_AYUMI_H_

#include <string>

#include "engine/core/game_object.h"
#include "engine/graphics/shader_manager.h"
#include "engine/mesh/animation/animated_mesh_renderer.h"

#include "../charmove.h"

class MagicSpellEffect;

class axel : public engine::GameObject {
 public:
  explicit axel(GameObject* parent);
  virtual ~axel() {}

  engine::AnimatedMeshRenderer& getMesh();
  engine::Animation& getAnimation();
  bool playOneShotAnimation(const std::string& name,
                            float transition_time = 0.15f);
  bool isActionAnimationPlaying(const std::string& name) const {
    return action_animation_ == name;
  }
  void lockMovement(bool locked) { externally_locked_ = locked; }
  void setConversationTarget(const engine::Transform* target);
  virtual void keyAction(int key, int scancode, int action,
                         int mods) override;
  virtual void mouseMoved(double xpos, double ypos) override;

  void charmove(CharacterMovement* charmove) {
    if (!charmove) return;
    charmove_ = charmove;
    charmove_->setCanJumpCallback(std::bind(&axel::canJump, this));
    charmove_->setCanFlipCallback(std::bind(&axel::canFlip, this));
  }

 private:
  enum class SpellState {
    Inactive,
    Entering,
    Holding,
    Exiting,
  };

  engine::AnimatedMeshRenderer mesh_;
  engine::Animation anim_;
  engine::ShaderProgram prog_;

  gl::LazyUniform<glm::mat4> uProjectionMatrix_, uCameraMatrix_,
                             uModelMatrix_, uBones_;
  gl::LazyUniform<float> uEchoVision_;

  CharacterMovement *charmove_;
  MagicSpellEffect* spell_effect_;
  std::string action_animation_;
  SpellState spell_state_;
  bool spell_button_held_;
  bool injured_walk_mode_;
  bool externally_locked_;
  const engine::Transform* conversation_target_;
  double cursor_x_, cursor_y_;
  bool cursor_initialized_;

  CharacterMovement::CanDoCallback canJump;
  CharacterMovement::CanDoCallback canFlip;
  engine::Animation::AnimationEndedCallback animationEndedCallback;

  engine::ShaderFile* loadVertexShader(engine::ShaderManager* manager);
  void startSpellExit();
  void stopSpell();

  virtual void update() override;
  virtual void render() override;
};

#endif  // LOD_INCLUDE_AYUMI_H_
