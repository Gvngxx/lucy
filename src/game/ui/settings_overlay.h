#ifndef LOD_GAME_UI_SETTINGS_OVERLAY_H_
#define LOD_GAME_UI_SETTINGS_OVERLAY_H_

#include "engine/core/game_object.h"

namespace engine {
namespace graphics {
namespace ascii {
class AsciiRenderer;
}
}
}

class DebugOverlay;
class PausePanel;
class QuickSettings;

class SettingsOverlay : public engine::GameObject {
 public:
  SettingsOverlay(engine::GameObject* parent,
                  engine::graphics::ascii::AsciiRenderer* ascii_renderer);

  bool isOpen() const { return open_; }
  void setOpen(bool open);
  void toggle() { setOpen(!open_); }
  void setDebugOverlay(DebugOverlay* debug_overlay);

  virtual void keyAction(int key, int scancode, int action,
                         int mods) override;

 private:
  bool open_;
  PausePanel* pause_panel_;
  QuickSettings* quick_settings_;
};

#endif  // LOD_GAME_UI_SETTINGS_OVERLAY_H_
