#ifndef LOD_GAME_SCENES_INTERIOR_SCENE_H_
#define LOD_GAME_SCENES_INTERIOR_SCENE_H_

#include "engine/core/scene.h"

class axel;
class ContextMenu;
class DebugOverlay;
class InventoryOverlay;
class SettingsOverlay;
class ScreenFade;

class InteriorScene : public engine::Scene {
 public:
  InteriorScene(bool player_has_key, bool silvia_has_key,
                bool silvia_intro_done,
                double elapsed_world_seconds = 0.0);

  virtual float gravity() const override { return 18.0f; }
  virtual void keyAction(int key, int scancode, int action, int mods) override;
  virtual void keyActionAll(int key, int scancode, int action,
                            int mods) override;
  virtual void mouseMovedAll(double xpos, double ypos) override;
  virtual void mouseButtonPressedAll(int button, int action,
                                     int mods) override;

 private:
  bool cursorFloorPosition(glm::vec3* position) const;
  void leaveHouse();

  axel* player_;
  DebugOverlay* debug_overlay_;
  InventoryOverlay* inventory_overlay_;
  ContextMenu* context_menu_;
  SettingsOverlay* settings_overlay_;
  ScreenFade* screen_fade_;
  bool silvia_has_key_;
  bool silvia_intro_done_;
};

#endif  // LOD_GAME_SCENES_INTERIOR_SCENE_H_
