#ifndef ENGINE_GRAPHICS_ASCII_ASCII_CELL_H_
#define ENGINE_GRAPHICS_ASCII_ASCII_CELL_H_

#include <glm/glm.hpp>

namespace engine {
namespace graphics {
namespace ascii {

struct AsciiCell {
  float depth;
  glm::vec3 foreground;
  glm::vec3 background;
  glm::vec3 normal;
  float luminance;
  unsigned int object_id;
  unsigned int glyph_index;

  AsciiCell()
      : depth(1.0f), foreground(1.0f), background(0.0f),
        normal(0.0f, 1.0f, 0.0f), luminance(0.0f), object_id(0),
        glyph_index(0) {}
};

}  // namespace ascii
}  // namespace graphics
}  // namespace engine

#endif  // ENGINE_GRAPHICS_ASCII_ASCII_CELL_H_
