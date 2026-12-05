#ifndef LOD_GAME_UI_CONTEXT_MENU_H_
#define LOD_GAME_UI_CONTEXT_MENU_H_

#include <functional>
#include <string>
#include <vector>

#include "engine/core/game_object.h"

namespace engine {
namespace gui {
class Box;
class Button;
}
}

class ContextMenu : public engine::GameObject {
 public:
  using Action = std::function<void(const glm::vec3&, bool)>;

  struct OptionDefinition {
    std::wstring label;
    Action action;
  };

  explicit ContextMenu(engine::GameObject* parent);

  void setOptions(const std::vector<OptionDefinition>& options);
  void open(double cursor_x, double cursor_y, const glm::vec3& world_position,
            bool has_world_position);
  void close();
  bool visible() const { return visible_; }
  bool handleMouseButtonPressed(int button, int action, int mods);
  virtual void mouseMovedAll(double xpos, double ypos) override;
  virtual void screenResized(size_t width, size_t height) override;

 private:
  struct Option {
    engine::gui::Button* button;
    Action action;
  };

  engine::gui::Box* panel_;
  std::vector<Option> options_;
  glm::vec3 world_position_;
  double cursor_x_;
  double cursor_y_;
  size_t width_;
  size_t height_;
  bool has_world_position_;
  bool visible_;
  glm::vec2 center_;
  glm::vec2 extent_;

  void updateLayout();
  bool contains(double cursor_x, double cursor_y) const;
};

#endif  // LOD_GAME_UI_CONTEXT_MENU_H_
