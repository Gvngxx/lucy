

#ifndef ENGINE_SHADOW_MAP_H_
#define ENGINE_SHADOW_MAP_H_

#include <cstddef>
#include <vector>
#include <glm/glm.hpp>

#include "oglwrap/textures/texture_2D.h"

namespace engine {

class ShadowMap {
 public:
  virtual ~ShadowMap() {}

  virtual glm::mat4 modelCamProjMat(glm::vec4 targetBSphere,
                                   glm::mat4 modelMatrix,
                                   glm::mat4 worldTransform = glm::mat4()) = 0;
  virtual const std::vector<glm::mat4>& shadowCPs() const = 0;
  virtual const gl::Texture2D& shadowTex() const = 0;
  virtual glm::ivec2 getAtlasDimensions() const = 0;
  virtual std::size_t getDepth() const = 0;
  virtual std::size_t getMaxDepth() const = 0;
  virtual void begin() = 0;
  virtual void push() = 0;
  virtual void end() = 0;
};

}  // namespace engine

#endif  // ENGINE_SHADOW_MAP_H_
