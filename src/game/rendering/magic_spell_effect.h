#ifndef LOD_GAME_RENDERING_MAGIC_SPELL_EFFECT_H_
#define LOD_GAME_RENDERING_MAGIC_SPELL_EFFECT_H_

#include <vector>

#include "engine/core/game_object.h"
#include "engine/graphics/shader_manager.h"
#include "oglwrap/buffer.h"
#include "oglwrap/uniform.h"

class MagicSpellEffect : public engine::GameObject {
 public:
  explicit MagicSpellEffect(engine::GameObject* parent);

  void cast();
  void release();
  void setHandPosition(const glm::vec3& position) {
    hand_position_ = position;
  }
  virtual void render() override;

 private:
  struct Vertex {
    glm::vec3 position;
    glm::vec4 color;
  };

  engine::ShaderProgram program_;
  gl::VertexArray vao_;
  gl::ArrayBuffer vertices_buffer_;
  gl::LazyUniform<glm::mat4> uViewProjection_;
  std::vector<Vertex> vertices_;
  glm::vec3 hand_position_;
  float cast_started_at_;
  float release_started_at_;
  bool active_;
  bool releasing_;

  void addSegment(const glm::vec3& center, const glm::vec3& right,
                  const glm::vec3& up, const glm::vec2& start,
                  const glm::vec2& end, float width, const glm::vec4& color);
  void addTriangle(const glm::vec3& center, const glm::vec3& right,
                   const glm::vec3& up, const glm::vec2& a,
                   const glm::vec2& b, const glm::vec2& c,
                   const glm::vec4& color);
  void addDiamond(const glm::vec3& center, const glm::vec3& right,
                  const glm::vec3& up, const glm::vec2& position,
                  float size, const glm::vec4& color);
};

#endif  // LOD_GAME_RENDERING_MAGIC_SPELL_EFFECT_H_
