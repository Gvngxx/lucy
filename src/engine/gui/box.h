#ifndef ENGINE_GUI_BOX_H_
#define ENGINE_GUI_BOX_H_

#include <string>
#include "./label.h"
#include "oglwrap/shapes/rectangle_shape.h"

namespace engine {
namespace gui {

struct BoxParams {
  glm::vec2 center, extent;
  std::wstring label_text = L"";
  Font label_font = Font{};
  glm::vec2 label_pos;
  size_t label_cursor_pos = -1;
  enum class Style {kFlat, kShaded} style = Style::kFlat;
  glm::vec4 bg_color = glm::vec4{0.5f};
  glm::vec4 bg_top_color = glm::vec4{0.3f, 0.3f, 0.3f, 1};
  glm::vec4 bg_top_mid_color = glm::vec4{0.6f, 0.6f, 0.6f, 1};
  glm::vec4 bg_bottom_mid_color = glm::vec4{0.04f, 0.1f, 0.2f, 1};
  glm::vec4 bg_bottom_color = glm::vec4{0.01f, 0.025f, 0.05f, 1};
  float transition_height = 0.75f;
  glm::vec4 border_color = glm::vec4{1.0f};
  float border_width = 1;
  float roundness = 10;
};

class Box : public engine::GameObject {
 public:
  Box(GameObject* parent, const BoxParams& params)
      : engine::GameObject(parent), params_(params), label_(nullptr)
      , width_(0), height_(0), opacity_(1.0f), hover_mix_(0.0f)
      , rect_({gl::RectangleShape::kPosition, gl::RectangleShape::kTexCoord}) {
    gl::VertexShader vs("engine/box.vert");
    gl::FragmentShader fs("engine/box.frag");
    (prog_ << vs << fs).link();
    gl::Use(prog_);

    (prog_ | "aPosition").bindLocation(rect_.kPosition);
    (prog_ | "aTexCoord").bindLocation(rect_.kTexCoord);
    gl::Uniform<glm::vec2>(prog_, "uOffset") = params_.center;
    gl::Uniform<glm::vec2>(prog_, "uScale") = params_.extent;
    gl::Uniform<glm::vec4>(prog_, "uBorderColor") = params_.border_color;
    gl::Uniform<float>(prog_, "uBorderPixels") = params_.border_width;
    gl::Uniform<float>(prog_, "uRoundness") = params_.roundness;

    if (params_.style == BoxParams::Style::kShaded) {
      gl::Uniform<glm::vec4>(prog_, "uBgTopColor") = params_.bg_top_color;
      gl::Uniform<glm::vec4>(prog_, "uBgTopMidColor") = params_.bg_top_mid_color;
      gl::Uniform<glm::vec4>(prog_, "uBgBottomMidColor") = params_.bg_bottom_mid_color;
      gl::Uniform<glm::vec4>(prog_, "uBgBottomColor") = params_.bg_bottom_color;
      gl::Uniform<float>(prog_, "uTransitionHeight") = params_.transition_height;
    } else {
      gl::Uniform<glm::vec4>(prog_, "uBgColor") = params_.bg_color;
      gl::Uniform<float>(prog_, "uTransitionHeight") = -1.0f;
    }

    if(!params_.label_text.empty()) {
      label_ = addComponent<Label>(params_.label_text, params_.label_pos,
                                   params_.label_font, params_.label_cursor_pos);
    }
  }

  void set_inverted(bool value) {
    set_hover_mix(value ? 1.0f : 0.0f);
  }

  void set_hover_mix(float amount) {
    hover_mix_ = glm::clamp(amount, 0.0f, 1.0f);
    updateBackgroundColors();
  }

  void set_opacity(float opacity) {
    opacity_ = glm::clamp(opacity, 0.0f, 1.0f);
    updateBackgroundColors();
    if (label_) {
      glm::vec4 color = params_.label_font.color();
      color.a *= opacity_;
      label_->set_color(color);
    }
  }

  void set_extent(const glm::vec2& extent) {
    params_.extent = extent;
    gl::Use(prog_);
    gl::Uniform<glm::vec2>(prog_, "uScale") = extent;
    updateCorners();
  }

  std::wstring text() const {
    return label_ ? label_->text() : L"";
  }

  void set_text(const std::wstring& text, size_t cursor_pos = -1) {
    if (label_) {
      label_->set_text(text, cursor_pos);
    } else {
      label_ = addComponent<Label>(text, params_.label_pos,
                                   params_.label_font, cursor_pos);
      set_opacity(opacity_);
    }
  }

  void set_label_position(const glm::vec2& position) {
    params_.label_pos = position;
    if (label_) {
      label_->set_position(position);
    }
  }

  void set_position(const glm::vec2& center) {
    params_.center = center;
    gl::Use(prog_);
    gl::Uniform<glm::vec2>(prog_, "uOffset") = center;
    if (width_ > 0 && height_ > 0) {
      updateCorners();
    }
  }

 private:
  BoxParams params_;
  Label *label_;
  size_t width_;
  size_t height_;
  float opacity_;
  float hover_mix_;

  gl::RectangleShape rect_;
  gl::Program prog_;

  virtual void screenResized(size_t width, size_t height) override {
    width_ = width;
    height_ = height;
    glm::vec2 border_width = params_.border_width /
        (params_.extent * glm::vec2(0.99f * width, 0.99f * height));

    gl::Use(prog_);
    gl::Uniform<glm::vec2>(prog_, "uBorderWidth") = border_width;

    updateCorners();
  }

  void updateCorners() {
    glm::vec2 corners[4] = {glm::vec2{-1, -1}, glm::vec2{-1, +1},
                            glm::vec2{+1, -1}, glm::vec2{+1, +1}};

    for (int i = 0; i < 4; ++i) {
      glm::vec2 corner = params_.extent * corners[i] + params_.center;
      corner = (1.0f + corner) * 0.5f;  // [-1, 1] -> [0, 1]
      corner *= glm::vec2(width_, height_);

      // offset it with 'roundness' px towards the center
      corner -= corners[i] * glm::vec2(params_.roundness);

      // and upload the uniform
      std::string name = "uCorners[" + std::to_string(i) + "]";
      gl::Uniform<glm::vec2>(prog_, name) = corner;
    }
  }

  void updateBackgroundColors() {
    gl::Use(prog_);
    glm::vec4 border = params_.border_color;
    border.a *= opacity_;
    gl::Uniform<glm::vec4>(prog_, "uBorderColor") = border;

    if (params_.style == BoxParams::Style::kShaded) {
      glm::vec4 top = glm::mix(
          params_.bg_top_color, params_.bg_top_mid_color, hover_mix_);
      glm::vec4 top_mid = glm::mix(
          params_.bg_top_mid_color, params_.bg_top_color, hover_mix_);
      glm::vec4 bottom_mid = glm::mix(
          params_.bg_bottom_mid_color, params_.bg_bottom_color, hover_mix_);
      glm::vec4 bottom = glm::mix(
          params_.bg_bottom_color, params_.bg_bottom_mid_color, hover_mix_);
      top.a *= opacity_;
      top_mid.a *= opacity_;
      bottom_mid.a *= opacity_;
      bottom.a *= opacity_;
      gl::Uniform<glm::vec4>(prog_, "uBgTopColor") = top;
      gl::Uniform<glm::vec4>(prog_, "uBgTopMidColor") = top_mid;
      gl::Uniform<glm::vec4>(prog_, "uBgBottomMidColor") = bottom_mid;
      gl::Uniform<glm::vec4>(prog_, "uBgBottomColor") = bottom;
    } else {
      glm::vec4 color = params_.bg_color;
      color.a *= opacity_;
      gl::Uniform<glm::vec4>(prog_, "uBgColor") = color;
    }
  }

  virtual void render2D() override {
    gl::Use(prog_);
    rect_.render();
  }
};

}  // namespace gui
}  // namespace engine

#endif
