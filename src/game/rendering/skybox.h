#ifndef LOD_SKYBOX_H_
#define LOD_SKYBOX_H_

#include "engine/config/oglwrap_config.h"
#include "oglwrap/shader.h"
#include "oglwrap/uniform.h"
#include "oglwrap/shapes/cube_shape.h"
#include "oglwrap/textures/texture_cube.h"

#include "engine/core/scene.h"
#include "engine/core/game_object.h"

class Skybox : public engine::GameObject {
 public:
  explicit Skybox(engine::GameObject* parent, bool render_sky = true);
  virtual ~Skybox() {}

  glm::vec3 getSunPos() const;
  glm::vec3 getLightSourcePos() const;

  virtual void render() override;
  virtual void update() override;

 private:
  float time_;
  bool render_sky_;
  gl::CubeShape cube_;

  engine::ShaderProgram prog_;

  gl::LazyUniform<glm::mat4> uProjectionMatrix_;
  gl::LazyUniform<glm::mat3> uCameraMatrix_;
};


#endif  // LOD_SKYBOX_H_
