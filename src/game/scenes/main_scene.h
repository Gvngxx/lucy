#ifndef LOD_SCENES_MAIN_SCENE_H_
#define LOD_SCENES_MAIN_SCENE_H_

#include "engine/core/scene.h"
#include "game/characters/charmove.h"

namespace engine {
namespace graphics {
namespace ascii {
class AsciiRenderer;
}
}
}

class DebugOverlay;
class SettingsOverlay;

class MainScene : public engine::Scene {
 public:
  MainScene();
  virtual float gravity() const override { return 18.0f; }
  virtual void keyAction(int key, int scancode, int action, int mods) override;
  virtual void keyActionAll(int key, int scancode, int action,
                            int mods) override;
  virtual void mouseMovedAll(double xpos, double ypos) override;
  virtual void mouseButtonPressedAll(int button, int action,
                                     int mods) override;

 private:
  SettingsOverlay* settings_overlay_;
  DebugOverlay* debug_overlay_;
};

#endif
