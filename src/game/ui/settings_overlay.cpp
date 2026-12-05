#include "game/ui/settings_overlay.h"

#include <algorithm>
#include <vector>
#include <string>
#include "engine/config/oglwrap_config.h"
#include <GLFW/glfw3.h>

#include "engine/core/scene.h"
#include "engine/core/game_engine.h"
#include "engine/graphics/ascii/ascii_renderer.h"
#include "engine/graphics/shader_manager.h"
#include "engine/gui/box.h"
#include "engine/gui/button.h"
#include "engine/gui/label.h"
#include "game/ui/debug_overlay.h"
#include "game/rendering/atmosphere.h"
#include "oglwrap/shapes/rectangle_shape.h"
#include "oglwrap/smart_enums.h"

class PausePanel : public engine::GameObject {
 public:
  PausePanel(engine::GameObject* parent, SettingsOverlay* owner,
             engine::graphics::ascii::AsciiRenderer* ascii_renderer)
      : engine::GameObject(parent), owner_(owner),
        ascii_renderer_(ascii_renderer), debug_overlay_(nullptr),
        ascii_enabled_(ascii_renderer->enabled()),
        width_(0), height_(0),
        capture_texture_(0),
        program_(scene_->shader_manager()->get("ascii.vert"),
                 scene_->shader_manager()->get("pause_filter.frag")),
        uScreenSize_(program_, "uScreenSize"),
        uTime_(program_, "uTime"),
        rectangle_({gl::RectangleShape::kPosition}), animation_start_(0.0),
        animation_progress_(1.0f) {
    gl::Use(program_);
    (program_ | "aPosition").bindLocation(rectangle_.kPosition);
    gl::UniformSampler(program_, "uScene").set(0);
    program_.validate();
    glGenTextures(1, &capture_texture_);

    engine::gui::BoxParams panel;
    panel.center = glm::vec2(0.0f);
    panel.extent = glm::vec2(0.49f, 0.77f);
    panel.bg_color = glm::vec4(0.025f, 0.022f, 0.042f, 0.96f);
    panel.border_color = glm::vec4(0.38f, 0.28f, 0.52f, 1.0f);
    panel.border_width = 1.5f;
    panel.roundness = 8.0f;
    panel_box_ = addComponent<engine::gui::Box>(panel);

    engine::gui::Font title_font(
        "src/res/fonts/VeraMoBd.ttf", 22, glm::vec4(0.92f, 0.87f, 1.0f, 1),
        engine::gui::Font::HorizontalAlignment::kCenter,
        engine::gui::Font::VerticalAlignment::kCenter);
    title_ = addComponent<engine::gui::Label>(
        L"OPTIONS", glm::vec2(0.0f), title_font);
    title_color_ = title_->color();

    engine::gui::Font section_font(
        "src/res/fonts/VeraMoBd.ttf", 15, glm::vec4(0.77f, 0.72f, 0.86f, 1),
        engine::gui::Font::HorizontalAlignment::kCenter,
        engine::gui::Font::VerticalAlignment::kCenter);
    const wchar_t* controls[] = {
        L"CONTROLS",
        L"WASD - MOVE / SHIFT - RUN",
        L"SPACE - JUMP (JUMP 2)",
        L"= / - / MOUSE WHEEL - ZOOM",
        L"F3 - ASCII / 3D VHS",
        L"ESC / BACKSPACE / DELETE - RESUME",
        L"RMB ACTIONS / F ADV / Y-N CHOICE / F6 LANG",
        L"P Y YES / N NO ",
        L"C PREY C / Z SIT",
        L"1 CAST",
        L" - ALT INJURED WALK - "
    };
    for (size_t i = 0; i < sizeof(controls) / sizeof(controls[0]); ++i) {
      engine::gui::Label* label = addComponent<engine::gui::Label>(
          controls[i], glm::vec2(0.0f), section_font);
      labels_.push_back(label);
      label_colors_.push_back(label->color());
    }

    background_ = addComponent<engine::gui::Button>(
        glm::vec2(-0.38f, -0.48f), glm::vec2(0.085f, 0.06f), L"BG ON",
        glm::vec4(0.17f, 0.12f, 0.25f, 1.0f),
        glm::vec4(0.96f, 0.97f, 0.92f, 1.0f));
    bold_ = addComponent<engine::gui::Button>(
        glm::vec2(-0.19f, -0.48f), glm::vec2(0.085f, 0.06f), L"BOLD OFF",
        glm::vec4(0.17f, 0.12f, 0.25f, 1.0f),
        glm::vec4(0.96f, 0.97f, 0.92f, 1.0f));
    debug_ = addComponent<engine::gui::Button>(
        glm::vec2(0.0f, -0.48f), glm::vec2(0.085f, 0.06f), L"DBG OFF",
        glm::vec4(0.17f, 0.12f, 0.25f, 1.0f),
        glm::vec4(0.96f, 0.97f, 0.92f, 1.0f));
    ascii_ = addComponent<engine::gui::Button>(
        glm::vec2(0.19f, -0.48f), glm::vec2(0.085f, 0.06f),
        ascii_renderer_->enabled() ? L"ASCII ON" : L"ASCII OFF",
        glm::vec4(0.17f, 0.12f, 0.25f, 1.0f),
        glm::vec4(0.96f, 0.97f, 0.92f, 1.0f));
    echo_vision_enabled_ = game::EchoVisionEnabled();
    echo_vision_ = addComponent<engine::gui::Button>(
        glm::vec2(0.38f, -0.48f), glm::vec2(0.085f, 0.06f),
        echo_vision_enabled_ ? L"ECHO ON" : L"ECHO OFF",
        glm::vec4(0.17f, 0.12f, 0.25f, 1.0f),
        glm::vec4(0.96f, 0.97f, 0.92f, 1.0f));
    resume_ = addComponent<engine::gui::Button>(
        glm::vec2(0.0f, -0.66f), glm::vec2(0.19f, 0.06f), L"RESUME",
        glm::vec4(0.21f, 0.14f, 0.31f, 1.0f),
        glm::vec4(0.96f, 0.97f, 0.92f, 1.0f));
    background_->addPressCallback([this]() {
      const bool enabled = !ascii_renderer_->backgroundEnabled();
      ascii_renderer_->setBackgroundEnabled(enabled);
      background_->set_text(enabled ? L"BG ON" : L"BG OFF");
    });
    bold_->addPressCallback([this]() {
      const bool enabled = !ascii_renderer_->boldGlyphs();
      ascii_renderer_->setBoldGlyphs(enabled);
      bold_->set_text(enabled ? L"BOLD ON" : L"BOLD OFF");
    });
    debug_->addPressCallback([this]() {
      if (!debug_overlay_) {
        return;
      }
      const bool visible = !debug_overlay_->visible();
      debug_overlay_->setVisible(visible);
      debug_->set_text(visible ? L"DBG ON" : L"DBG OFF");
    });
    ascii_->addPressCallback([this]() {
      const bool enabled = !ascii_renderer_->enabled();
      ascii_renderer_->setEnabled(enabled);
      ascii_enabled_ = enabled;
      ascii_->set_text(enabled ? L"ASCII ON" : L"ASCII OFF");
    });
    echo_vision_->addPressCallback([this]() {
      game::EchoVisionEnabled() = !game::EchoVisionEnabled();
      echo_vision_enabled_ = game::EchoVisionEnabled();
      echo_vision_->set_text(echo_vision_enabled_ ? L"ECHO ON" : L"ECHO OFF");
    });
    resume_->addPressCallback([owner]() { owner->setOpen(false); });
    background_->set_text(ascii_renderer_->backgroundEnabled()
                              ? L"BG ON"
                              : L"BG OFF");
    bold_->set_text(ascii_renderer_->boldGlyphs() ? L"BOLD ON" : L"BOLD OFF");
  }

  ~PausePanel() {
    if (capture_texture_ != 0) {
      glDeleteTextures(1, &capture_texture_);
    }
  }

  void setDebugOverlay(DebugOverlay* overlay) {
    debug_overlay_ = overlay;
    if (debug_overlay_) {
      debug_overlay_->setVisible(false);
    }
    debug_->set_text(L"DBG OFF");
  }

  void startOpenAnimation() {
    animation_start_ = glfwGetTime();
    animation_progress_ = 0.0f;
    updateAnimatedLayout(animation_progress_);
  }

  virtual void screenResized(size_t width, size_t height) override {
    width_ = static_cast<GLsizei>(width);
    height_ = static_cast<GLsizei>(height);
    if (width_ <= 0 || height_ <= 0) {
      return;
    }
    gl::Use(program_);
    uScreenSize_ = glm::vec2(width_, height_);

    glBindTexture(GL_TEXTURE_2D, capture_texture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width_, height_, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, nullptr);
    glBindTexture(GL_TEXTURE_2D, 0);

    updateAnimatedLayout(animation_progress_);
  }

  virtual void render2DAll() override {
    if (owner_->isOpen()) {
      GameObject::render2DAll();
    }
  }

  virtual void mouseMovedAll(double xpos, double ypos) override {
    if (owner_->isOpen()) {
      GameObject::mouseMovedAll(xpos, ypos);
    }
  }

  virtual void mouseButtonPressedAll(int button, int action,
                                     int mods) override {
    if (owner_->isOpen()) {
      GameObject::mouseButtonPressedAll(button, action, mods);
    }
  }

 private:
  SettingsOverlay* owner_;
  engine::graphics::ascii::AsciiRenderer* ascii_renderer_;
  DebugOverlay* debug_overlay_;
  bool ascii_enabled_;
  GLsizei width_;
  GLsizei height_;
  GLuint capture_texture_;
  engine::ShaderProgram program_;
  gl::LazyUniform<glm::vec2> uScreenSize_;
  gl::LazyUniform<float> uTime_;
  gl::RectangleShape rectangle_;
  engine::gui::Box* panel_box_;
  engine::gui::Label* title_;
  std::vector<engine::gui::Label*> labels_;
  std::vector<glm::vec4> label_colors_;
  engine::gui::Button* background_;
  engine::gui::Button* bold_;
  engine::gui::Button* debug_;
  engine::gui::Button* ascii_;
  engine::gui::Button* echo_vision_;
  engine::gui::Button* resume_;
  bool echo_vision_enabled_;
  glm::vec4 title_color_;
  double animation_start_;
  float animation_progress_;

  void updateAnimatedLayout(float progress) {
    if (width_ <= 0 || height_ <= 0) {
      return;
    }
    const float t = glm::clamp(progress, 0.0f, 1.0f);
    const float offset_y = -0.075f * (1.0f - t);
    const float scale = 0.94f + 0.06f * t;
    panel_box_->set_position(glm::vec2(0.0f, offset_y));
    panel_box_->set_extent(glm::vec2(0.49f, 0.77f) * scale);
    panel_box_->set_opacity(t);

    title_->set_position(glm::vec2(
        0.0f, (0.61f + offset_y) * static_cast<float>(height_) * 0.5f));
    glm::vec4 title_color = title_color_;
    title_color.a *= t;
    title_->set_color(title_color);

    for (size_t i = 0; i < labels_.size(); ++i) {
      const float y = i == 0 ? 0.36f : 0.25f - (i - 1) * 0.042f;
      labels_[i]->set_position(glm::vec2(
          0.0f, (y + offset_y) * static_cast<float>(height_) * 0.5f));
      glm::vec4 color = label_colors_[i];
      color.a *= t;
      labels_[i]->set_color(color);
    }

    const float button_scale = scale;
    background_->set_position(
        glm::vec2(-0.38f, -0.48f + offset_y),
        glm::vec2(0.085f, 0.06f) * button_scale);
    bold_->set_position(
        glm::vec2(-0.19f, -0.48f + offset_y),
        glm::vec2(0.085f, 0.06f) * button_scale);
    debug_->set_position(
        glm::vec2(0.0f, -0.48f + offset_y),
        glm::vec2(0.085f, 0.06f) * button_scale);
    ascii_->set_position(
        glm::vec2(0.19f, -0.48f + offset_y),
        glm::vec2(0.085f, 0.06f) * button_scale);
    echo_vision_->set_position(
        glm::vec2(0.38f, -0.48f + offset_y),
        glm::vec2(0.085f, 0.06f) * button_scale);
    resume_->set_position(
        glm::vec2(0.0f, -0.66f + offset_y),
        glm::vec2(0.19f, 0.06f) * button_scale);
    background_->set_opacity(t);
    bold_->set_opacity(t);
    debug_->set_opacity(t);
    ascii_->set_opacity(t);
    echo_vision_->set_opacity(t);
    resume_->set_opacity(t);
  }

  virtual void render2D() override {
    if (!owner_->isOpen() || width_ <= 0 || height_ <= 0 ||
        !ascii_renderer_) {
      return;
    }

    if (echo_vision_enabled_ != game::EchoVisionEnabled()) {
      echo_vision_enabled_ = game::EchoVisionEnabled();
      echo_vision_->set_text(echo_vision_enabled_ ? L"ECHO ON" : L"ECHO OFF");
    }
    if (ascii_renderer_->enabled() != ascii_enabled_) {
      ascii_enabled_ = ascii_renderer_->enabled();
      ascii_->set_text(ascii_enabled_ ? L"ASCII ON" : L"ASCII OFF");
    }

    if (animation_progress_ < 1.0f) {
      const float animation_time = static_cast<float>(
          (glfwGetTime() - animation_start_) / 0.32);
      const float linear_progress = glm::clamp(animation_time, 0.0f, 1.0f);
      animation_progress_ = 1.0f -
          (1.0f - linear_progress) * (1.0f - linear_progress) *
          (1.0f - linear_progress);
      updateAnimatedLayout(animation_progress_);
    }

    glBindTexture(GL_TEXTURE_2D, capture_texture_);
    glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, width_, height_);
    gl::Use(program_);
    uTime_ = static_cast<float>(glfwGetTime());
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, capture_texture_);
    gl::DepthMask(false);
    rectangle_.render();
    gl::DepthMask(true);
    glBindTexture(GL_TEXTURE_2D, 0);
  }
};

class QuickSettings : public engine::GameObject {
 public:
  QuickSettings(engine::GameObject* parent, SettingsOverlay* owner)
      : engine::GameObject(parent), owner_(owner) {
    menu_ = addComponent<engine::gui::Button>(
        glm::vec2(0.79f, 0.90f), glm::vec2(0.18f, 0.055f), L"OPTIONS",
        glm::vec4(0.16f, 0.11f, 0.23f, 0.92f),
        glm::vec4(0.94f, 0.95f, 0.91f, 1.0f));
    menu_->addPressCallback([this]() { owner_->toggle(); });
  }

  void updateMenuLabel(bool open) {
    menu_->set_text(open ? L"RESUME" : L"OPTIONS");
  }

 private:
  SettingsOverlay* owner_;
  engine::gui::Button* menu_;
};

SettingsOverlay::SettingsOverlay(
    engine::GameObject* parent,
    engine::graphics::ascii::AsciiRenderer* ascii_renderer)
    : engine::GameObject(parent), open_(false), pause_panel_(nullptr),
      quick_settings_(nullptr) {
  pause_panel_ = addComponent<PausePanel>(this, ascii_renderer);
  quick_settings_ = addComponent<QuickSettings>(this);
}

void SettingsOverlay::setOpen(bool open) {
  if (open_ == open) {
    return;
  }
  open_ = open;
  scene_->setPaused(open_);
  if (open_ && pause_panel_) {
    pause_panel_->startOpenAnimation();
  }
  if (quick_settings_) {
    quick_settings_->updateMenuLabel(open_);
  }
}

void SettingsOverlay::setDebugOverlay(DebugOverlay* debug_overlay) {
  pause_panel_->setDebugOverlay(debug_overlay);
}

void SettingsOverlay::keyAction(int key, int, int action, int) {
  if (action != GLFW_PRESS) {
    return;
  }
  if (key == GLFW_KEY_ESCAPE) {
    toggle();
  } else if (open_ &&
             (key == GLFW_KEY_BACKSPACE || key == GLFW_KEY_DELETE)) {
    setOpen(false);
  }
}
