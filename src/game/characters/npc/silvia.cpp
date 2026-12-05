#include "game/characters/npc/silvia.h"

#include <cmath>
#include <string>

#include "engine/config/oglwrap_config.h"
#include "engine/core/scene.h"
#include "engine/graphics/weather.h"
#include "game/rendering/atmosphere.h"

namespace {

const char* kSilviaModel = "src/res/models/npc/Silvia.glb";

struct AnimationAsset {
  const char* source_name;
  const char* name;
  gl::Bitfield<engine::AnimFlag> flags;
};

const AnimationAsset kAnimationAssets[] = {
    {"Clapping", "Clapping", engine::AnimFlag::None},
    {"Confused", "Confused", engine::AnimFlag::None},
    {"Consume", "Consume", engine::AnimFlag::None},
    {"Consume_Item", "Consume Item", engine::AnimFlag::None},
    {"Death_A", "Death A", engine::AnimFlag::None},
    {"Idle_Listening", "Idle Listening",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Idle_ShakeOff", "Idle ShakeOff",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Idle_Talking", "Idle Talking",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Idle_TalkingPhone", "Idle TalkingPhone",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Reject", "Reject", engine::AnimFlag::None},
    {"Walk_Female", "Walk Female",
     {engine::AnimFlag::Repeat, engine::AnimFlag::Interruptable}},
    {"Yes", "Yes", engine::AnimFlag::None},
    {"Zombie_Rise", "Zombie Rise", engine::AnimFlag::None},
};

}  // namespace

engine::ShaderFile* Silvia::loadVertexShader(
    engine::ShaderManager* manager) {
  gl::ShaderSource vertex_source("abuelita.vert");
  vertex_source.insertMacroValue("BONE_ATTRIB_NUM", mesh_.getBoneAttribNum());
  vertex_source.insertMacroValue("BONE_NUM", mesh_.getNumBones());
  return manager->publish("silvia.vert", vertex_source);
}

Silvia::Silvia(engine::GameObject* parent)
    : engine::GameObject(parent)
    , mesh_(kSilviaModel,
            aiProcessPreset_TargetRealtime_Quality | aiProcess_FlipUVs)
    , anim_(mesh_.getAnimData())
    , prog_(loadVertexShader(scene_->shader_manager()),
            scene_->shader_manager()->get("abuelita.frag"))
    , uProjectionMatrix_(prog_, "uProjectionMatrix")
    , uCameraMatrix_(prog_, "uCameraMatrix")
    , uModelMatrix_(prog_, "uModelMatrix")
    , uBones_(prog_, "uBones")
    , uEchoVision_(prog_, "uEchoVision")
    , action_animation_()
    , default_animation_("Idle Listening")
    , look_target_(0.0f)
    , has_look_target_(false) {
  gl::Use(prog_);

  mesh_.setupPositions(prog_ | "aPosition");
  mesh_.setupTexCoords(prog_ | "aTexCoord");
  mesh_.setupNormals(prog_ | "aNormal");
  gl::LazyVertexAttrib bone_ids(prog_, "aBoneIDs", false);
  gl::LazyVertexAttrib weights(prog_, "aWeights", false);
  mesh_.setupBones(bone_ids, weights, false);

  mesh_.setupDiffuseTextures(1);
  gl::UniformSampler(prog_, "uDiffuseTexture").set(1);
  prog_.validate();

  for (const AnimationAsset& animation : kAnimationAssets) {
    mesh_.addAnimation(kSilviaModel, animation.source_name, animation.name,
                       animation.flags);
  }

  setDefaultAnimation("Idle Listening");
  anim_.setAnimationEndedCallback(
      [this](const std::string& name) { return animationEndedCallback(name); });
}

bool Silvia::setDefaultAnimation(const std::string& name,
                                 float transition_time) {
  const engine::AnimData& animations = mesh_.getAnimData();
  if (!animations.canFind(name) ||
      !animations[name].flags.test(engine::AnimFlag::Repeat)) {
    return false;
  }
  anim_.setDefaultAnimation(name, transition_time);
  default_animation_ = name;
  playDefaultAnimation();
  return true;
}

void Silvia::playDefaultAnimation() {
  action_animation_.clear();
  anim_.forceAnimToDefault(scene_->game_time().current);
}

bool Silvia::playAnimation(const std::string& name, float transition_time) {
  if (!mesh_.getAnimData().canFind(name) || !anim_.isInterrupable()) {
    return false;
  }

  anim_.setCurrentAnimation(engine::AnimParams(name, transition_time),
                            scene_->game_time().current);
  if (anim_.getCurrentAnimation() != name) {
    return false;
  }
  action_animation_ = name;
  return true;
}

void Silvia::update() {
  glm::vec3 target_angles(0.0f);
  if (has_look_target_) {
    const glm::vec3 head_position =
        transform()->pos() + glm::vec3(0.0f, 2.8f, 0.0f);
    const glm::vec3 direction = look_target_ - head_position;
    const float horizontal_distance =
        glm::length(glm::vec2(direction.x, direction.z));
    const float yaw = std::atan2(
        glm::dot(direction, transform()->right()),
        glm::dot(direction, transform()->forward()));
    const float pitch = -std::atan2(direction.y, horizontal_distance);
    target_angles = glm::vec3(
        glm::clamp(pitch, -0.35f, 0.35f),
        glm::clamp(yaw, -0.65f, 0.65f), 0.0f);
  }
  mesh_.setBoneLocalRotation("neck_01", target_angles * 0.35f);
  mesh_.setBoneLocalRotation("head", target_angles * 0.65f);
  mesh_.updateBoneInfo(anim_, scene_->game_time().current);
}

void Silvia::render() {
  gl::Use(prog_);
  prog_.update();
  const engine::Camera& camera = *scene_->camera();
  uCameraMatrix_ = camera.cameraMatrix();
  uProjectionMatrix_ = camera.projectionMatrix();
  glm::mat4 model_matrix = transform()->matrix() * mesh_.worldTransform();
  model_matrix[3].y -=
      0.12f * engine::graphics::SnowCoverAmount(scene_->game_time().current);
  uModelMatrix_ = model_matrix;
  uEchoVision_ = game::EchoVisionEnabled() ? 1.0f : 0.0f;
  mesh_.uploadBoneInfo(uBones_);

  gl::FrontFace(gl::kCcw);
  gl::TemporaryEnable cullface{gl::kCullFace};
  mesh_.render();
}

engine::AnimParams Silvia::animationEndedCallback(const std::string& name) {
  if (name == action_animation_) {
    action_animation_.clear();
  }
  return engine::AnimParams(default_animation_, 0.2f);
}
