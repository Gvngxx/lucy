#include "game/ui/debug_overlay.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <sstream>

#include <GLFW/glfw3.h>

#include "engine/core/game_engine.h"
#include "engine/core/scene.h"
#include "engine/graphics/ascii/ascii_renderer.h"
#include "engine/graphics/camera.h"
#include "game/characters/player/axel.h"
#include "game/rendering/atmosphere.h"
#include "oglwrap/smart_enums.h"

DebugOverlay::DebugOverlay(
    engine::GameObject* parent, axel* player,
    engine::graphics::ascii::AsciiRenderer* ascii_renderer)
    : engine::GameObject(parent), player_(player),
      ascii_renderer_(ascii_renderer), panel_(nullptr), title_(nullptr),
      center_(0.64f, -0.55f), extent_(0.33f, 0.41f), drag_offset_(0.0f),
      last_mouse_(0.0f), player_position_(0.0f), camera_position_(0.0f),
      width_(0), height_(0), scroll_offset_(0.0f), line_step_(0.0f),
      last_refresh_time_(glfwGetTime()),
      frame_count_(0), fps_(0.0f), visible_(false), dragging_(false) {
  std::ifstream version_file("src/res/version.txt");
  if (version_file) {
    std::getline(version_file, version_);
  }
  const GLubyte* version = glGetString(GL_VERSION);
  gl_version_ = version ? reinterpret_cast<const char*>(version) : "unknown";

  engine::gui::BoxParams params;
  params.center = center_;
  params.extent = extent_;
  params.bg_color = glm::vec4(0.025f, 0.035f, 0.035f, 0.94f);
  params.border_color = glm::vec4(0.55f, 0.59f, 0.54f, 1.0f);
  params.border_width = 1.0f;
  params.roundness = 7.0f;
  panel_ = addComponent<engine::gui::Box>(params);

  engine::gui::Font title_font(
      "src/res/fonts/VeraMoBd.ttf", 13, glm::vec4(0.88f, 0.91f, 0.86f, 1),
      engine::gui::Font::HorizontalAlignment::kLeft,
      engine::gui::Font::VerticalAlignment::kCenter);
  title_ = addComponent<engine::gui::Label>(
      L"GREYHAVEN ENGINE  [DRAG / SCROLL]", glm::vec2(0.0f), title_font);

  engine::gui::Font line_font(
      "src/res/fonts/VeraMono.ttf", 11, glm::vec4(0.78f, 0.82f, 0.78f, 1),
      engine::gui::Font::HorizontalAlignment::kLeft,
      engine::gui::Font::VerticalAlignment::kCenter);
  const wchar_t* empty_line = L"";
  for (size_t i = 0; i < 8; ++i) {
    lines_.push_back(addComponent<engine::gui::Label>(
        empty_line, glm::vec2(0.0f), line_font));
  }
}

void DebugOverlay::update() {
  if (player_) {
    player_position_ = player_->transform()->pos();
  }
  if (scene_->camera()) {
    camera_position_ = scene_->camera()->transform()->pos();
  }
}

void DebugOverlay::screenResized(size_t width, size_t height) {
  width_ = width;
  height_ = height;
  center_.x = glm::clamp(center_.x, -1.0f + extent_.x, 1.0f - extent_.x);
  center_.y = glm::clamp(center_.y, -1.0f + extent_.y, 1.0f - extent_.y);
  updateLayout();
}

void DebugOverlay::render2D() {
  ++frame_count_;
  const double now = glfwGetTime();
  const double elapsed = now - last_refresh_time_;
  if (elapsed < 0.25) {
    return;
  }
  fps_ = elapsed > 0.0f ? static_cast<float>(frame_count_ / elapsed) : 0.0f;
  frame_count_ = 0;
  last_refresh_time_ = now;

  std::ostringstream text;
  text << std::fixed << std::setprecision(1);
  lines_[0]->set_text(L"FPS: " + std::to_wstring(static_cast<int>(fps_)));

  std::string version_line = "VERSION: " + (version_.empty() ? "unknown" : version_);
  lines_[1]->set_text(std::wstring(version_line.begin(), version_line.end()));
  std::string gl_line = "OPENGL: " + gl_version_;
  const float content_width =
      (extent_.x * 2.0f - 0.07f) * static_cast<float>(width_) * 0.5f;
  const size_t max_gl_chars = static_cast<size_t>(
      std::max(1.0f, content_width / (11.0f * 0.65f)));
  if (gl_line.size() > max_gl_chars) {
    gl_line.resize(max_gl_chars > 3 ? max_gl_chars - 3 : max_gl_chars);
    if (max_gl_chars > 3) {
      gl_line += "...";
    }
  }
  lines_[2]->set_text(std::wstring(gl_line.begin(), gl_line.end()));

  text << "PLAYER: " << player_position_.x << ", " << player_position_.y
       << ", " << player_position_.z;
  const std::string player_line = text.str();
  lines_[3]->set_text(std::wstring(player_line.begin(), player_line.end()));
  text.str("");
  text.clear();
  text << std::fixed << std::setprecision(1)
       << "CAMERA: " << camera_position_.x << ", " << camera_position_.y
       << ", " << camera_position_.z;
  const std::string camera_line = text.str();
  lines_[4]->set_text(std::wstring(camera_line.begin(), camera_line.end()));

  text.str("");
  text.clear();
  text << std::fixed << std::setprecision(3)
       << (scene_->paused() ? "PAUSED " : "RUNNING ")
       << "DT: " << scene_->game_time().dt
       << "  ENV: " << scene_->environment_time().current;
  const std::string timer_line = text.str();
  lines_[5]->set_text(std::wstring(timer_line.begin(), timer_line.end()));

  const std::string ascii_line =
      std::string("ASCII: ") + (ascii_renderer_->enabled() ? "ON " : "OFF ") +
      std::to_string(ascii_renderer_->gridWidth()) + "x" +
      std::to_string(ascii_renderer_->gridHeight());
  lines_[6]->set_text(std::wstring(ascii_line.begin(), ascii_line.end()));

  const std::string options_line =
      std::string("BG ") + (ascii_renderer_->backgroundEnabled() ? "ON" : "OFF") +
      "  BOLD " + (ascii_renderer_->boldGlyphs() ? "ON" : "OFF") +
      "  ECHO " + (game::EchoVisionEnabled() ? "ON" : "OFF");
  lines_[7]->set_text(std::wstring(options_line.begin(), options_line.end()));

  for (size_t i = 0; i < lines_.size(); ++i) {
    lines_[i]->set_position(lines_[i]->position());
  }
  title_->set_position(title_->position());
}

void DebugOverlay::render2DAll() {
  if (!visible_) {
    return;
  }
  render2D();
  panel_->render2DAll();
  title_->render2DAll();

  const GLint left = static_cast<GLint>(
      std::max(0.0f, (center_.x - extent_.x + 0.025f + 1.0f) *
                         static_cast<float>(width_) * 0.5f));
  const GLint bottom = static_cast<GLint>(
      std::max(0.0f, (center_.y - extent_.y + 0.025f + 1.0f) *
                         static_cast<float>(height_) * 0.5f));
  const GLint right = static_cast<GLint>(
      std::min(static_cast<float>(width_),
               (center_.x + extent_.x - 0.025f + 1.0f) *
                   static_cast<float>(width_) * 0.5f));
  const GLint top = static_cast<GLint>(
      std::min(static_cast<float>(height_),
               (center_.y + extent_.y - 0.10f + 1.0f) *
                   static_cast<float>(height_) * 0.5f));
  const GLsizei clip_width = std::max(0, right - left);
  const GLsizei clip_height = std::max(0, top - bottom);
  const GLboolean scissor_was_enabled = glIsEnabled(GL_SCISSOR_TEST);
  GLint previous_scissor[4];
  glGetIntegerv(GL_SCISSOR_BOX, previous_scissor);
  glEnable(GL_SCISSOR_TEST);
  glScissor(left, bottom, clip_width, clip_height);
  for (engine::gui::Label* line : lines_) {
    line->render2DAll();
  }
  glScissor(previous_scissor[0], previous_scissor[1],
            previous_scissor[2], previous_scissor[3]);
  if (!scissor_was_enabled) {
    glDisable(GL_SCISSOR_TEST);
  }
}

void DebugOverlay::mouseScrolled(double, double yoffset) {
  if (!visible_ || line_step_ <= 0.0f) {
    return;
  }
  if (!cursorOverPanel()) {
    return;
  }

  const float first_line =
      (center_.y + extent_.y - 0.14f) * static_cast<float>(height_) * 0.5f;
  const float content_bottom =
      (center_.y - extent_.y + 0.035f) * static_cast<float>(height_) * 0.5f;
  const float last_line = first_line -
      static_cast<float>(lines_.size() - 1) * line_step_;
  const float max_scroll = std::max(0.0f, content_bottom - last_line);
  scroll_offset_ = glm::clamp(
      scroll_offset_ - static_cast<float>(yoffset) * line_step_,
      0.0f, max_scroll);
  updateLayout();
}

bool DebugOverlay::cursorOverPanel() const {
  if (!visible_ || width_ == 0 || height_ == 0) {
    return false;
  }
  double xpos = 0.0;
  double ypos = 0.0;
  glfwGetCursorPos(scene_->window(), &xpos, &ypos);
  const glm::vec2 mouse = mouseToNdc(xpos, ypos);
  return mouse.x >= center_.x - extent_.x &&
         mouse.x <= center_.x + extent_.x &&
         mouse.y >= center_.y - extent_.y &&
         mouse.y <= center_.y + extent_.y;
}

void DebugOverlay::mouseScrolledAll(double xoffset, double yoffset) {
  if (visible_) {
    GameObject::mouseScrolledAll(xoffset, yoffset);
  }
}

void DebugOverlay::mouseMoved(double xpos, double ypos) {
  last_mouse_ = mouseToNdc(xpos, ypos);
  if (dragging_) {
    center_ = last_mouse_ + drag_offset_;
    center_.x = glm::clamp(center_.x, -1.0f + extent_.x,
                           1.0f - extent_.x);
    center_.y = glm::clamp(center_.y, -1.0f + extent_.y,
                           1.0f - extent_.y);
    updateLayout();
  }
}

void DebugOverlay::mouseMovedAll(double xpos, double ypos) {
  if (visible_) {
    GameObject::mouseMovedAll(xpos, ypos);
  }
}

void DebugOverlay::mouseButtonPressed(int button, int action, int) {
  if (button != GLFW_MOUSE_BUTTON_LEFT) {
    return;
  }
  if (action == GLFW_RELEASE) {
    dragging_ = false;
    return;
  }
  if (action != GLFW_PRESS) {
    return;
  }
  double xpos = 0.0;
  double ypos = 0.0;
  glfwGetCursorPos(scene_->window(), &xpos, &ypos);
  last_mouse_ = mouseToNdc(xpos, ypos);
  const glm::vec2 top_left(center_.x - extent_.x, center_.y + extent_.y);
  const glm::vec2 bottom_right(center_.x + extent_.x,
                               center_.y + extent_.y - 0.09f);
  if (last_mouse_.x >= top_left.x && last_mouse_.x <= bottom_right.x &&
      last_mouse_.y <= top_left.y && last_mouse_.y >= bottom_right.y) {
    dragging_ = true;
    drag_offset_ = center_ - last_mouse_;
  }
}

void DebugOverlay::mouseButtonPressedAll(int button, int action, int mods) {
  if (visible_) {
    GameObject::mouseButtonPressedAll(button, action, mods);
  }
}

void DebugOverlay::updateLayout() {
  if (width_ == 0 || height_ == 0) {
    return;
  }
  engine::gui::BoxParams params;
  params.center = center_;
  params.extent = extent_;
  params.bg_color = glm::vec4(0.025f, 0.035f, 0.035f, 0.94f);
  params.border_color = glm::vec4(0.55f, 0.59f, 0.54f, 1.0f);
  params.border_width = 1.0f;
  params.roundness = 7.0f;
  panel_->set_position(center_);
  const float x = (center_.x - extent_.x + 0.035f) *
                  static_cast<float>(width_) * 0.5f;
  const float top = (center_.y + extent_.y - 0.045f) *
                    static_cast<float>(height_) * 0.5f;
  title_->set_position(glm::vec2(x, top));
  const float first_line = (center_.y + extent_.y - 0.14f) *
                           static_cast<float>(height_) * 0.5f;
  line_step_ = static_cast<float>(height_) * 0.075f;
  const float content_bottom =
      (center_.y - extent_.y + 0.035f) * static_cast<float>(height_) * 0.5f;
  const float last_line = first_line -
      static_cast<float>(lines_.size() - 1) * line_step_;
  scroll_offset_ = glm::clamp(scroll_offset_, 0.0f,
                              std::max(0.0f, content_bottom - last_line));
  for (size_t i = 0; i < lines_.size(); ++i) {
    lines_[i]->set_position(glm::vec2(
        x, first_line - static_cast<float>(i) * line_step_ + scroll_offset_));
  }
}

glm::vec2 DebugOverlay::mouseToNdc(double xpos, double ypos) const {
  const glm::vec2 window_size = engine::GameEngine::window_size();
  if (window_size.x <= 0.0f || window_size.y <= 0.0f) {
    return glm::vec2(0.0f);
  }
  glm::vec2 result =
      (glm::vec2(static_cast<float>(xpos), static_cast<float>(ypos)) -
       window_size * 0.5f) / (window_size * 0.5f);
  result.y *= -1.0f;
  return result;
}
