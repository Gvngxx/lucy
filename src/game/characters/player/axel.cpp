#include "./axel.h"

#include <string>
#include <cmath>
#include <glm/gtc/matrix_inverse.hpp>
#include "engine/config/oglwrap_config.h"
#include <GLFW/glfw3.h>

#include "engine/core/scene.h"
#include "engine/graphics/weather.h"
#include "engine/input/input_manager.h"
#include "game/rendering/atmosphere.h"
#include "game/rendering/magic_spell_effect.h"

using engine::AnimParams;

namespace {

const char* kaxelModel = "src/res/models/player/axel.glb";

struct AnimationAsset {
  const char* source_name;
  const char* name;
  gl::Bitfield<engine::AnimFlag> flags;
};

const AnimationAsset kAnimationAssets[] = {
    {"Idle_A", "Idle A",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Interact", "Interact", engine::AnimFlag::None},
    {"Jump_2", "Jump 2",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Open_Door", "Open Door", engine::AnimFlag::None},
    {"Pray", "Pray", engine::AnimFlag::None},
    {"Reject", "Reject", engine::AnimFlag::None},
    {"Sprint", "Run Female",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Salute", "Salute", engine::AnimFlag::None},
    {"Sit_Ground_Crying", "Sit Ground Crying", engine::AnimFlag::None},
    {"Sit_Ground_Idle", "Sit Ground Idle",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Sleeping", "Sleeping",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Spell_Simple_Enter", "Spell Simple Enter", engine::AnimFlag::None},
    {"Spell_Simple_Exit", "Spell Simple Exit", engine::AnimFlag::None},
    {"Spell_Simple_Idle", "Spell Simple Idle",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Spell_Simple_Shoot", "Spell Simple Shoot", engine::AnimFlag::None},
    {"Tired_Hunched", "Tired Hunched",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Walk_Injured", "Walk Injured",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Walk", "Walk Large",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Yes", "Yes", engine::AnimFlag::None},
    {"Zombie_Rise", "Zombie Rise", engine::AnimFlag::None},
};

constexpr float kWalkSpeed = 2.4f;
constexpr float kRunSpeed = 8.4f;

bool IsRunPressed(GLFWwindow* window) {
  return glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS ||
         glfwGetKey(window, GLFW_KEY_RIGHT_SHIFT) == GLFW_PRESS ||
         engine::InputManager::runPressed();
}

}  // namespace

engine::ShaderFile* axel::loadVertexShader(engine::ShaderManager* manager) {
  gl::ShaderSource vs_src("abuelita.vert");
  vs_src.insertMacroValue("BONE_ATTRIB_NUM", mesh_.getBoneAttribNum());
  vs_src.insertMacroValue("BONE_NUM", mesh_.getNumBones());
  return manager->publish("axel.vert", vs_src);
}

axel::axel(engine::GameObject* parent)
    : engine::GameObject(parent)
    , mesh_(kaxelModel,
            aiProcessPreset_TargetRealtime_Quality | aiProcess_FlipUVs)
    , anim_(mesh_.getAnimData())
    , prog_(loadVertexShader(scene_->shader_manager()),
            scene_->shader_manager()->get("abuelita.frag"))
    , uProjectionMatrix_(prog_, "uProjectionMatrix")
    , uCameraMatrix_(prog_, "uCameraMatrix")
    , uModelMatrix_(prog_, "uModelMatrix")
    , uBones_(prog_, "uBones")
    , uEchoVision_(prog_, "uEchoVision")
    , charmove_(nullptr)
    , spell_effect_(nullptr)
    , action_animation_()
    , spell_state_(SpellState::Inactive)
    , spell_button_held_(false)
    , injured_walk_mode_(false)
    , externally_locked_(false)
    , conversation_target_(nullptr)
    , cursor_x_(0.0)
    , cursor_y_(0.0)
    , cursor_initialized_(false) {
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

  for (const AnimationAsset& animation : kAnimationAssets) {
    mesh_.addAnimation(kaxelModel, animation.source_name, animation.name,
                       animation.flags);
  }

  spell_effect_ = addComponent<MagicSpellEffect>();

  anim_.setDefaultAnimation("Idle A", 0.3f);
  anim_.forceAnimToDefault(0);

  anim_.setAnimationEndedCallback(
    [this](const std::string& str){return animationEndedCallback(str);});
}

engine::AnimatedMeshRenderer& axel::getMesh() {
  return mesh_;
}

engine::Animation& axel::getAnimation() {
  return anim_;
}

void axel::setConversationTarget(const engine::Transform* target) {
  conversation_target_ = target;
  if (!charmove_) {
    return;
  }
  if (target) {
    charmove_->setLookTarget(target->pos() + glm::vec3(0.0f, 2.8f, 0.0f));
  } else {
    charmove_->clearLookTarget();
  }
  charmove_->setMovementLocked(
      target != nullptr || spell_state_ != SpellState::Inactive);
}

bool axel::playOneShotAnimation(const std::string& name,
                                 float transition_time) {
  if (name.empty() || !mesh_.getAnimData().canFind(name) ||
      !anim_.isInterrupable() ||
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

void axel::keyAction(int key, int, int action, int) {
  if (conversation_target_) {
    return;
  }

  if (key == GLFW_KEY_1 && action == GLFW_RELEASE) {
    if (spell_button_held_) {
      spell_button_held_ = false;
      if (spell_effect_) {
        spell_effect_->release();
      }
      if (spell_state_ == SpellState::Holding) {
        startSpellExit();
      }
    }
    return;
  }

  if (action != GLFW_PRESS) {
    return;
  }

  if (key == GLFW_KEY_1) {
    if (spell_state_ == SpellState::Inactive &&
        playOneShotAnimation("Spell Simple Enter", 0.12f)) {
      spell_state_ = SpellState::Entering;
      spell_button_held_ = true;
      if (spell_effect_) {
        spell_effect_->cast();
      }
    }
    return;
  }

  if (spell_state_ != SpellState::Inactive) {
    return;
  }

  if (key == GLFW_KEY_RIGHT_ALT) {
    injured_walk_mode_ = !injured_walk_mode_;
    action_animation_.clear();
    return;
  }

  const char* animation = nullptr;
  switch (key) {
    //case GLFW_KEY_O: animation = "Open Door"; break;
    case GLFW_KEY_C: animation = "Pray"; break;
    case GLFW_KEY_H: animation = "Salute"; break;
    // case GLFW_KEY_C: animation = "Sit Ground Crying"; break;
    case GLFW_KEY_Z: animation = "Sit Ground Idle"; break;
    // case GLFW_KEY_Z: animation = "Sleeping"; break;
    // case GLFW_KEY_X: animation = "Spin Death"; break;
    case GLFW_KEY_T: animation = "Tired Hunched"; break;
    case GLFW_KEY_Y: animation = "Rejected"; break;
    case GLFW_KEY_N: animation = "Yes"; break;
    // case GLFW_KEY_U: animation = "Zombie Rise"; break;
    default: break;
  }
  if (animation) {
    playOneShotAnimation(animation);
  }
}

void axel::startSpellExit() {
  if (spell_state_ != SpellState::Holding) {
    return;
  }

  spell_state_ = SpellState::Exiting;
  action_animation_ = "Spell Simple Exit";
  anim_.forceCurrentAnimation(
      AnimParams("Spell Simple Exit", 0.12f),
      scene_->game_time().current);
}

void axel::stopSpell() {
  if (spell_state_ == SpellState::Inactive) {
    return;
  }

  spell_state_ = SpellState::Inactive;
  spell_button_held_ = false;
  action_animation_.clear();
  if (spell_effect_) {
    spell_effect_->release();
  }
}

void axel::mouseMoved(double xpos, double ypos) {
  cursor_x_ = xpos;
  cursor_y_ = ypos;
  cursor_initialized_ = true;
}

void axel::update() {
  float time = scene_->game_time().current;

  if (!cursor_initialized_) {
    glfwGetCursorPos(scene_->window(), &cursor_x_, &cursor_y_);
    cursor_initialized_ = true;
  }

  int window_width = 0;
  int window_height = 0;
  glfwGetWindowSize(scene_->window(), &window_width, &window_height);
  if (window_width > 0 && window_height > 0) {
    const engine::Camera& camera = *scene_->camera();
    const glm::vec3 head_position =
        transform()->pos() + glm::vec3(0.0f, 2.8f, 0.0f);
    const glm::vec4 clip_position =
        camera.projectionMatrix() * camera.cameraMatrix() *
        glm::vec4(head_position, 1.0f);
    if (clip_position.w > 0.0f) {
      const glm::mat4 view_projection =
          camera.projectionMatrix() * camera.cameraMatrix();
      const glm::mat4 inverse_view_projection = glm::inverse(view_projection);
      const glm::vec4 cursor_clip(
          static_cast<float>(2.0 * cursor_x_ / window_width - 1.0),
          static_cast<float>(1.0 - 2.0 * cursor_y_ / window_height),
          clip_position.z / clip_position.w, 1.0f);
      glm::vec4 cursor_world = inverse_view_projection * cursor_clip;
      if (std::abs(cursor_world.w) > 1e-6f) {
        cursor_world /= cursor_world.w;
        const glm::vec3 screen_offset =
            glm::vec3(cursor_world) - head_position;
        charmove_->setLookScreenOffset(screen_offset);
      }
    }
  }

  if (conversation_target_) {
    charmove_->setLookTarget(
        conversation_target_->pos() + glm::vec3(0.0f, 2.8f, 0.0f));
  }

  std::string curr_anim = anim_.getCurrentAnimation();

  using engine::AnimParams;

  if (spell_state_ != SpellState::Inactive && charmove_->isJumping()) {
    stopSpell();
  }
  charmove_->setMovementLocked(
      spell_state_ != SpellState::Inactive || conversation_target_ != nullptr ||
      externally_locked_ || action_animation_ == "Open Door" ||
      action_animation_ == "Reject");
  charmove_->setHorizontalSpeed(
      IsRunPressed(scene_->window()) ? kRunSpeed : kWalkSpeed);

  const bool action_is_looping =
      anim_.getCurrentAnimFlags().test(engine::AnimFlag::Repeat);
  const bool keep_action =
      !action_animation_.empty() && curr_anim == action_animation_ &&
      !charmove_->isJumping() &&
      (!charmove_->isWalking() || !action_is_looping);
  if (spell_state_ != SpellState::Inactive) {
    // Keep the spell clips active throughout the cast sequence.
  } else if (keep_action) {
    // Let one-shot actions finish before returning to locomotion.
  } else if (charmove_->isJumping()) {
    action_animation_.clear();
    if (mesh_.getAnimData().canFind("Jump 2")) {
      anim_.setCurrentAnimation(AnimParams("Jump 2", 0.15f), time);
    }
  } else {
    if (!action_animation_.empty() && curr_anim == action_animation_) {
      action_animation_.clear();
    }
    if (charmove_->isWalking()) {
      const char* movement_animation = nullptr;
      if (IsRunPressed(scene_->window()) &&
          mesh_.getAnimData().canFind("Run Female")) {
        movement_animation = "Run Female";
      } else if (injured_walk_mode_ &&
                 mesh_.getAnimData().canFind("Walk Injured")) {
        movement_animation = "Walk Injured";
      } else if (mesh_.getAnimData().canFind("Walk Large")) {
        movement_animation = "Walk Large";
      } else if (mesh_.getAnimData().canFind("Walk Injured")) {
        movement_animation = "Walk Injured";
      }
      if (movement_animation) {
        anim_.setCurrentAnimation(AnimParams(movement_animation, 0.3f), time);
      }
    } else {
      anim_.setAnimToDefault(time);
    }
  }

}

void axel::render() {
  gl::Use(prog_);
  prog_.update();
  const auto& cam = *scene_->camera();
  uCameraMatrix_ = cam.cameraMatrix();
  uProjectionMatrix_ = cam.projectionMatrix();
  glm::mat4 model_matrix = transform()->matrix() * mesh_.worldTransform();
  model_matrix[3].y -=
      0.12f * engine::graphics::SnowCoverAmount(scene_->game_time().current);
  uModelMatrix_ = model_matrix;
  uEchoVision_ = game::EchoVisionEnabled() ? 1.0f : 0.0f;

  const float neck_yaw = charmove_ ? charmove_->headLookYaw() * 0.35f : 0.0f;
  const float neck_pitch = charmove_ ? charmove_->headLookPitch() * 0.35f : 0.0f;
  const float head_yaw = charmove_ ? charmove_->headLookYaw() * 0.65f : 0.0f;
  const float head_pitch = charmove_ ? charmove_->headLookPitch() * 0.65f : 0.0f;
  mesh_.setBoneLocalRotation("neck_01",
                             glm::vec3(neck_pitch, neck_yaw, 0.0f));
  mesh_.setBoneLocalRotation("head",
                             glm::vec3(head_pitch, head_yaw, 0.0f));
  mesh_.updateBoneInfo(anim_, scene_->game_time().current);

  if (spell_effect_) {
    const glm::mat4 hand_transform =
        transform()->matrix() * mesh_.worldTransform() *
        mesh_.getBoneGlobalTransform("hand_r");
    const glm::vec4 hand_position = hand_transform * glm::vec4(0, 0, 0, 1);
    spell_effect_->setHandPosition(glm::vec3(hand_position) / hand_position.w);
  }

  mesh_.uploadBoneInfo(uBones_);

  gl::FrontFace(gl::kCcw);
  gl::TemporaryEnable cullface{gl::kCullFace};

  mesh_.render();
}

bool axel::canJump() {
  return spell_state_ == SpellState::Inactive && anim_.isInterrupable();
}

bool axel::canFlip() {
  return spell_state_ == SpellState::Inactive && anim_.isInterrupable();
}

AnimParams axel::animationEndedCallback(const std::string& current_anim) {
  if (current_anim == "Spell Simple Enter" &&
      spell_state_ == SpellState::Entering) {
    if (spell_button_held_) {
      spell_state_ = SpellState::Holding;
      action_animation_ = "Spell Simple Idle";
      return AnimParams("Spell Simple Idle", 0.12f);
    }
    spell_state_ = SpellState::Exiting;
    action_animation_ = "Spell Simple Exit";
    return AnimParams("Spell Simple Exit", 0.12f);
  }

  if (current_anim == "Spell Simple Exit" &&
      spell_state_ == SpellState::Exiting) {
    spell_state_ = SpellState::Inactive;
    spell_button_held_ = false;
    if (spell_effect_) {
      spell_effect_->release();
    }
  }

  if (current_anim == action_animation_) {
    action_animation_.clear();
  }

  if (charmove_->isJumping()) {
    if (mesh_.getAnimData().canFind("Jump 2")) {
      return AnimParams("Jump 2", 0.15f);
    }
  } else if (charmove_->isWalking()) {
    AnimParams params;
    params.transition_time = 0.3f;
    if (IsRunPressed(scene_->window()) &&
        mesh_.getAnimData().canFind("Run Female")) {
      params.name = "Run Female";
    } else if (injured_walk_mode_ &&
               mesh_.getAnimData().canFind("Walk Injured")) {
      params.name = "Walk Injured";
    } else if (mesh_.getAnimData().canFind("Walk Large")) {
      params.name = "Walk Large";
    } else if (mesh_.getAnimData().canFind("Walk Injured")) {
      params.name = "Walk Injured";
    }
    if (!params.name.empty()) {
      return params;
    }
  }
  return AnimParams("Idle A", 0.2f);
}
