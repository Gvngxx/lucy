

#ifndef LOD_TERRAIN_H_
#define LOD_TERRAIN_H_

#include "engine/config/oglwrap_config.h"

#include "engine/terrain/height_map.h"
#include "engine/core/game_object.h"
#include "engine/graphics/shader_manager.h"
#include "oglwrap/shapes/rectangle_shape.h"

class Terrain : public engine::GameObject {
 public:
  explicit Terrain(engine::GameObject* parent);
  virtual ~Terrain() {}

  const engine::HeightMapInterface& height_map() { return height_map_; }
  void set_focus(engine::GameObject* focus) { focus_ = focus; }

 private:
  engine::HeightMap<GLubyte> height_map_;
  gl::RectangleShape plane_;
  engine::ShaderProgram prog_;
  engine::GameObject* focus_;

  gl::Texture2D grassMap_;
  gl::LazyUniform<glm::mat4> uProjectionMatrix_, uCameraMatrix_,
                             uModelMatrix_;
  gl::LazyUniform<glm::vec3> uPlayerPosition_;
  gl::LazyUniform<float> uEchoVision_;

  virtual void render() override;
};

#endif  // LOD_TERRAIN_H_
