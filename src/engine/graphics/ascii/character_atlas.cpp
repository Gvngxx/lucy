#include "engine/graphics/ascii/character_atlas.h"

#include <algorithm>
#include <stdexcept>

#include "oglwrap/smart_enums.h"

namespace engine {
namespace graphics {
namespace ascii {

CharacterAtlas::CharacterAtlas()
    : font_("src/res/fonts/Vera.ttf", 20.0f),
      characters_(" .,:;irsXA253hMHGS#9B&@"),
      cell_width_(8),
      cell_height_(13) {
  source_glyphs_.reserve(characters_.size());
  for (size_t i = 0; i < characters_.size(); ++i) {
    texture_glyph_t* glyph =
        font_.get_glyph(static_cast<wchar_t>(characters_[i]));
    if (!glyph) {
      throw std::runtime_error("Missing glyph in ASCII character atlas.");
    }

    SourceGlyph source;
    source.uv = glm::vec4(glyph->s0, glyph->t0, glyph->s1, glyph->t1);
    source.width = static_cast<float>(glyph->width);
    source.height = static_cast<float>(glyph->height);
    source_glyphs_.push_back(source);
  }
  resizeCells(cell_width_, cell_height_);
}

void CharacterAtlas::resizeCells(size_t width, size_t height) {
  cell_width_ = std::max<size_t>(width, 1);
  cell_height_ = std::max<size_t>(height, 1);
  glyphs_.clear();
  glyphs_.reserve(source_glyphs_.size());

  for (size_t i = 0; i < source_glyphs_.size(); ++i) {
    const SourceGlyph& source = source_glyphs_[i];
    const float glyph_width = std::max(source.width, 1.0f);
    const float glyph_height = std::max(source.height, 1.0f);
    const float scale = std::min(
        static_cast<float>(cell_width_) * 0.9f / glyph_width,
        static_cast<float>(cell_height_) * 0.9f / glyph_height);
    const float width_fraction =
        glyph_width * scale / static_cast<float>(cell_width_);
    const float height_fraction =
        glyph_height * scale / static_cast<float>(cell_height_);

    CharacterGlyph glyph;
    glyph.uv = source.uv;
    glyph.bounds = glm::vec4(
        0.5f - width_fraction * 0.5f,
        0.5f - height_fraction * 0.5f,
        0.5f + width_fraction * 0.5f,
        0.5f + height_fraction * 0.5f);
    glyphs_.push_back(glyph);
  }
}

void CharacterAtlas::bind() const {
  font_.bindTexture();
}

}  // namespace ascii
}  // namespace graphics
}  // namespace engine
