#ifndef ENGINE_GRAPHICS_GRASS_RENDERER_H_
#define ENGINE_GRAPHICS_GRASS_RENDERER_H_

#include <cstdint>
#include <vector>

#include "engine/core/game_object.h"
#include "engine/graphics/shader_manager.h"
#include "engine/terrain/height_map_interface.h"
#include "oglwrap/buffer.h"
#include "oglwrap/textures/texture_2D.h"
#include "oglwrap/uniform.h"

namespace engine {
namespace graphics {

class GrassRenderer : public GameObject {
 public:
  GrassRenderer(GameObject* parent, const HeightMapInterface& height_map);

  void addExclusionArea(const glm::vec2& center,
                        const glm::vec2& half_extents);
  void setFocus(Transform* focus) { focus_ = focus; }
  gl::Texture2D& footprintTexture() { return footprint_texture_; }
  virtual void update() override;
  virtual void render() override;

 private:
  struct Vertex {
    glm::vec3 base;
    glm::vec2 axis;
    glm::vec2 shape;
    float height;
    float seed;
  };

  struct ExclusionArea {
    glm::vec2 center;
    glm::vec2 half_extents;
  };

  const HeightMapInterface& height_map_;
  ShaderProgram program_;
  gl::VertexArray vao_;
  gl::ArrayBuffer vertex_buffer_;
  gl::Texture2D footprint_texture_;
  gl::LazyUniform<glm::mat4> u_view_projection_;
  gl::LazyUniform<float> u_time_;
  gl::LazyUniform<float> u_snow_amount_;
  std::vector<Vertex> vertices_;
  std::vector<GLubyte> footprint_data_;
  std::vector<ExclusionArea> exclusion_areas_;
  Transform* focus_;
  glm::vec3 previous_player_position_;
  bool has_previous_player_position_;
  bool geometry_ready_;
  bool footprint_dirty_;

  bool isExcluded(float x, float z) const;
  void buildGeometry();
  void addBlade(const glm::vec3& base, float height, float angle,
                float seed);
  void stampFootprint(float x, float z);
};

}  // namespace graphics
}  // namespace engine

#endif  // ENGINE_GRAPHICS_GRASS_RENDERER_H_
