#include "animated_mesh_renderer.h"

namespace engine {

AnimatedMeshRenderer::AnimatedMeshRenderer(
                                  const std::string& filename,
                                  gl::Bitfield<aiPostProcessSteps> flags)
  : MeshRenderer(filename, flags)
  , skinning_data_(scene_->mNumMeshes) {
}

void AnimatedMeshRenderer::addAnimation(const std::string& filename,
                                        const std::string& anim_name,
                                        gl::Bitfield<AnimFlag> flags,
                                        float speed) {
  const std::shared_ptr<Assimp::Importer> importer =
      getAnimationImporter(filename);
  const aiScene* handle = importer->GetScene();
  if (!handle || handle->mNumAnimations == 0) {
    throw std::runtime_error(
        "Animation file '" + filename + "' contains no animations.");
  }
  registerAnimation(filename, importer, handle, handle->mNumAnimations - 1,
                    anim_name, flags, speed);
}

void AnimatedMeshRenderer::addAnimation(
    const std::string& filename,
    const std::string& source_anim_name,
    const std::string& anim_name,
    gl::Bitfield<AnimFlag> flags,
    float speed) {
  const std::shared_ptr<Assimp::Importer> importer =
      getAnimationImporter(filename);
  const aiScene* handle = importer->GetScene();
  if (!handle) {
    throw std::runtime_error("Unable to read animations from " + filename);
  }

  for (size_t i = 0; i < handle->mNumAnimations; ++i) {
    if (handle->mAnimations[i]->mName.C_Str() == source_anim_name) {
      registerAnimation(filename, importer, handle, i, anim_name, flags,
                        speed);
      return;
    }
  }
  throw std::runtime_error("Animation '" + source_anim_name +
                           "' not found in '" + filename + "'.");
}

std::shared_ptr<Assimp::Importer> AnimatedMeshRenderer::getAnimationImporter(
    const std::string& filename) {
  const auto found = animation_importers_.find(filename);
  if (found != animation_importers_.end()) {
    return found->second;
  }

  std::shared_ptr<Assimp::Importer> importer(new Assimp::Importer{});
  if (!importer->ReadFile(filename, aiProcess_Debone)) {
    throw std::runtime_error("Error parsing " + filename + " : " +
                             importer->GetErrorString());
  }
  animation_importers_[filename] = importer;
  return importer;
}

void AnimatedMeshRenderer::registerAnimation(
    const std::string& filename,
    const std::shared_ptr<Assimp::Importer>& importer,
    const aiScene* handle,
    size_t animation_index,
    const std::string& anim_name,
    gl::Bitfield<AnimFlag> flags,
    float speed) {
  if (anims_.canFind(anim_name)) {
    throw std::runtime_error(
        "Animation name '" + anim_name + "' isn't unique for '" + filename +
        "'");
  }
  if (!handle || animation_index >= handle->mNumAnimations) {
    throw std::runtime_error("Invalid animation index for '" + filename +
                             "'.");
  }

  AnimInfo animation;
  animation.importer = importer;
  animation.handle = handle;
  animation.animation_index = animation_index;
  animation.name = anim_name;
  auto node = getRootBone(scene_->mRootNode, handle, animation_index,
                          animation.root_bone);
  if (!node) {
    throw std::runtime_error(
        "Animation error: The mesh's skeleton, and the animated skeleton '" +
        anim_name + "' doesn't have a single bone in common.");
  }
  if (node->mNumPositionKeys == 0) {
    throw std::runtime_error("Animation '" + anim_name +
                             "' has no root translation keys.");
  }

  aiVector3D v = node->mPositionKeys[0].mValue;
  animation.start_offset = glm::vec3(v.x, v.y, v.z);
  v = node->mPositionKeys[node->mNumPositionKeys - 1].mValue;
  animation.end_offset = glm::vec3(v.x, v.y, v.z);
  animation.flags = flags;
  animation.speed = speed;

  const size_t idx = anims_.data.size();
  anims_.data.push_back(std::move(animation));
  anims_.names[anim_name] = idx;
}

} // namespace engine
