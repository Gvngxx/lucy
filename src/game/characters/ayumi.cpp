

#include "./ayumi.h"

#include <string>
#include "engine/config/oglwrap_config.h"
#include <GLFW/glfw3.h>

#include "engine/core/scene.h"
#include "engine/input/input_manager.h"
#include "game/rendering/atmosphere.h"

using engine::AnimParams;

namespace {

bool IsRunPressed(GLFWwindow* window) {
  return glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
         glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS ||
         engine::InputManager::runPressed();
}

}  // namespace

engine::ShaderFile* Ayumi::loadVertexShader(engine::ShaderManager* manager) {
  gl::ShaderSource vs_src("ayumi.vert");
  vs_src.insertMacroValue("BONE_ATTRIB_NUM", mesh_.getBoneAttribNum());
  vs_src.insertMacroValue("BONE_NUM", mesh_.getNumBones());
  return manager->publish("ayumi.vert", vs_src);
}

Ayumi::Ayumi(engine::GameObject* parent)
    : engine::GameObject(parent)
    , mesh_("src/res/models/ayumi/ayumi.dae",
            aiProcessPreset_TargetRealtime_Quality | aiProcess_FlipUVs)
    , anim_(mesh_.getAnimData())
    , prog_(loadVertexShader(scene_->shader_manager()),
            scene_->shader_manager()->get("ayumi.frag"))
    , uProjectionMatrix_(prog_, "uProjectionMatrix")
    , uCameraMatrix_(prog_, "uCameraMatrix")
    , uModelMatrix_(prog_, "uModelMatrix")
    , uBones_(prog_, "uBones")
    , uEchoVision_(prog_, "uEchoVision")
    , charmove_(nullptr)
    , action_animation_() {
  gl::Use(prog_);

  mesh_.setupPositions(prog_ | "aPosition");
  mesh_.setupTexCoords(prog_ | "aTexCoord");
  mesh_.setupNormals(prog_ | "aNormal");
  gl::LazyVertexAttrib boneIDs(prog_, "aBoneIDs", false);
  gl::LazyVertexAttrib weights(prog_, "aWeights", false);
  mesh_.setupBones(boneIDs, weights, false);

  mesh_.setupDiffuseTextures(1);
  gl::UniformSampler(prog_, "uDiffuseTexture").set(1);

  prog_.validate();

  using engine::AnimFlag;

  mesh_.addAnimation("src/res/models/ayumi/ayumi_idle.dae", "Stand",
                     {AnimFlag::Repeat, AnimFlag::Interruptable});

  mesh_.addAnimation("src/res/models/ayumi/ayumi_walk.dae", "Walk",
                     {AnimFlag::Repeat, AnimFlag::Interruptable});

  mesh_.addAnimation("src/res/models/ayumi/ayumi_walk.dae", "MoonWalk",
                     {AnimFlag::Repeat, AnimFlag::Mirrored,
                     AnimFlag::Interruptable});

  mesh_.addAnimation("src/res/models/ayumi/ayumi_run.dae", "Run",
                     {AnimFlag::Repeat, AnimFlag::Interruptable});

  mesh_.addAnimation("src/res/models/ayumi/ayumi_jump_rise.dae", "JumpRise",
                     {AnimFlag::MirroredRepeat, AnimFlag::Interruptable}, 0.5f);

  mesh_.addAnimation("src/res/models/ayumi/ayumi_jump_fall.dae", "JumpFall",
                     {AnimFlag::MirroredRepeat, AnimFlag::Interruptable}, 0.5f);

  mesh_.addAnimation("src/res/models/ayumi/ayumi_flip.dae", "Flip",
                     AnimFlag::None, 1.5f);

  anim_.setDefaultAnimation("Stand", 0.3f);
  anim_.forceAnimToDefault(0);

  anim_.setAnimationEndedCallback(
    [this](const std::string& str){return animationEndedCallback(str);});
}

engine::AnimatedMeshRenderer& Ayumi::getMesh() {
  return mesh_;
}

engine::Animation& Ayumi::getAnimation() {
  return anim_;
}

bool Ayumi::playOneShotAnimation(const std::string& name,
                                 float transition_time) {
  if (name.empty() || !anim_.isInterrupable() ||
      (charmove_ && charmove_->isJumping())) {
    return false;
  }

  anim_.setCurrentAnimation(AnimParams(name, transition_time),
                            scene_->game_time().current);
  if (anim_.getCurrentAnimation() != name) {
    return false;
  }
  action_animation_ = name;
  return true;
}

void Ayumi::update() {
  float time = scene_->game_time().current;

  std::string curr_anim = anim_.getCurrentAnimation();

  using engine::AnimParams;

  if (!action_animation_.empty() && curr_anim == action_animation_) {
    // Let one-shot actions finish before returning to locomotion.
  } else if (charmove_->isJumping()) {
    action_animation_.clear();
    if (charmove_->isDoingFlip()) {
      if (curr_anim == "JumpRise") {
        anim_.setCurrentAnimation(AnimParams("Flip", 0.05f), time);
      } else {
        anim_.setCurrentAnimation(AnimParams("Flip", 0.2f), time);
      }
    } else if (charmove_->isJumpingRise()) {
      anim_.setCurrentAnimation(AnimParams("JumpRise", 0.3f), time);
    } else {
      anim_.setCurrentAnimation(AnimParams("JumpFall", 0.3f), time);
    }
  } else {
    if (charmove_->isWalking()) {
      if (IsRunPressed(scene_->window())) {
        anim_.setCurrentAnimation(AnimParams("Run", 0.3f), time);
      } else {
        anim_.setCurrentAnimation(AnimParams("Walk", 0.3f), time);
      }
    } else {
      anim_.setAnimToDefault(time);
    }
  }

  mesh_.updateBoneInfo(anim_, time);
}

void Ayumi::render() {
  gl::Use(prog_);
  prog_.update();
  const auto& cam = *scene_->camera();
  uCameraMatrix_ = cam.cameraMatrix();
  uProjectionMatrix_ = cam.projectionMatrix();
  uModelMatrix_ = transform()->matrix() * mesh_.worldTransform();
  uEchoVision_ = game::EchoVisionEnabled() ? 1.0f : 0.0f;

  mesh_.uploadBoneInfo(uBones_);

  gl::FrontFace(gl::kCcw);
  gl::TemporaryEnable cullface{gl::kCullFace};

  mesh_.render();
}

bool Ayumi::canJump() {
  return anim_.isInterrupable();
}

bool Ayumi::canFlip() {
  return anim_.isInterrupable();
}

AnimParams Ayumi::animationEndedCallback(const std::string& current_anim) {
  if (current_anim == action_animation_) {
    action_animation_.clear();
  }

  if (current_anim == "Flip") {
    charmove_->setFlip(false);
    return AnimParams("JumpFall", 0.2f);
  }

  if (charmove_->isJumping()) {
    if (charmove_->isJumpingRise()) {
      return AnimParams("JumpRise", 0.3f);
    } else {
      return AnimParams("JumpFall", 0.3f);
    }
  } else if (charmove_->isWalking()) {
    AnimParams params;
    params.transition_time = 0.3f;
    if (IsRunPressed(scene_->window())) {
      params.name = "Run";
    } else {
      params.name = "Walk";
    }
    return params;
  } else {
    return AnimParams("Stand", 0.2f);
  }
}
