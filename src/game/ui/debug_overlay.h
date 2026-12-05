#ifndef LOD_GAME_UI_DEBUG_OVERLAY_H_
#define LOD_GAME_UI_DEBUG_OVERLAY_H_

#include <string>
#include <vector>

#include "engine/core/game_object.h"
#include "engine/gui/box.h"
#include "engine/gui/label.h"

namespace engine {
namespace graphics {
namespace ascii {
class AsciiRenderer;
}
}
}

class axel;

class DebugOverlay : public engine::GameObject {
 public:
  DebugOverlay(engine::GameObject* parent, axel* player,
               engine::graphics::ascii::AsciiRenderer* ascii_renderer);

  bool visible() const { return visible_; }
  void setVisible(bool visible) { visible_ = visible; }
  bool cursorOverPanel() const;

  virtual void update() override;
  virtual void screenResized(size_t width, size_t height) override;
  virtual void render2D() override;
  virtual void render2DAll() override;
  virtual void mouseScrolled(double xoffset, double yoffset) override;
  virtual void mouseScrolledAll(double xoffset, double yoffset) override;
  virtual void mouseMoved(double xpos, double ypos) override;
  virtual void mouseMovedAll(double xpos, double ypos) override;
  virtual void mouseButtonPressed(int button, int action, int mods) override;
  virtual void mouseButtonPressedAll(int button, int action,
                                     int mods) override;

 private:
  axel* player_;
  engine::graphics::ascii::AsciiRenderer* ascii_renderer_;
  engine::gui::Box* panel_;
  engine::gui::Label* title_;
  std::vector<engine::gui::Label*> lines_;
  glm::vec2 center_;
  glm::vec2 extent_;
  glm::vec2 drag_offset_;
  glm::vec2 last_mouse_;
  glm::vec3 player_position_;
  glm::vec3 camera_position_;
  std::string version_;
  std::string gl_version_;
  size_t width_;
  size_t height_;
  float scroll_offset_;
  float line_step_;
  double last_refresh_time_;
  unsigned frame_count_;
  float fps_;
  bool visible_;
  bool dragging_;

  void updateLayout();
  glm::vec2 mouseToNdc(double xpos, double ypos) const;
};

#endif  // LOD_GAME_UI_DEBUG_OVERLAY_H_
