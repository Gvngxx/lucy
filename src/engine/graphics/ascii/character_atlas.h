#ifndef ENGINE_GRAPHICS_ASCII_CHARACTER_ATLAS_H_
#define ENGINE_GRAPHICS_ASCII_CHARACTER_ATLAS_H_

#include <string>
#include <vector>

#include "engine/gui/font.h"

namespace engine {
namespace graphics {
namespace ascii {

struct CharacterGlyph {
  glm::vec4 uv;
  glm::vec4 bounds;
};

class CharacterAtlas {
 public:
  CharacterAtlas();

  void resizeCells(size_t width, size_t height);
  void bind() const;

  const std::string& characters() const { return characters_; }
  const std::vector<CharacterGlyph>& glyphs() const { return glyphs_; }

 private:
  struct SourceGlyph {
    glm::vec4 uv;
    float width;
    float height;
  };

  engine::gui::Font font_;
  std::string characters_;
  std::vector<SourceGlyph> source_glyphs_;
  std::vector<CharacterGlyph> glyphs_;
  size_t cell_width_;
  size_t cell_height_;
};

}  // namespace ascii
}  // namespace graphics
}  // namespace engine

#endif  // ENGINE_GRAPHICS_ASCII_CHARACTER_ATLAS_H_
