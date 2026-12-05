#ifndef LOD_GAME_CHARACTERS_SILVIA_H_
#define LOD_GAME_CHARACTERS_SILVIA_H_

#include <string>

#include "engine/core/game_object.h"
#include "engine/graphics/shader_manager.h"
#include "engine/mesh/animation/animated_mesh_renderer.h"
#include "engine/mesh/animation/animation.h"
#include "game/characters/npc/npc_inventory.h"

class Silvia : public engine::GameObject {
 public:
  explicit Silvia(engine::GameObject* parent);

  bool setDefaultAnimation(const std::string& name,
                           float transition_time = 0.25f);
  void playDefaultAnimation();
  bool playAnimation(const std::string& name,
                     float transition_time = 0.2f);
  NpcInventory& inventory() { return inventory_; }
  void setLookTarget(const glm::vec3& target) {
    look_target_ = target;
    has_look_target_ = true;
  }
  void clearLookTarget() { has_look_target_ = false; }
  bool isActionAnimationPlaying(const std::string& name) const {
    return action_animation_ == name;
  }

  virtual void update() override;
  virtual void render() override;

 private:
  engine::AnimatedMeshRenderer mesh_;
  engine::Animation anim_;
  engine::ShaderProgram prog_;
  gl::LazyUniform<glm::mat4> uProjectionMatrix_, uCameraMatrix_,
                             uModelMatrix_, uBones_;
  gl::LazyUniform<float> uEchoVision_;
  std::string action_animation_;
  std::string default_animation_;
  glm::vec3 look_target_;
  bool has_look_target_;
  NpcInventory inventory_;

  engine::ShaderFile* loadVertexShader(engine::ShaderManager* manager);
  engine::AnimParams animationEndedCallback(const std::string& animation);
};

#endif  // LOD_GAME_CHARACTERS_SILVIA_H_
