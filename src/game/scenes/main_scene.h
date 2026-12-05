#ifndef LOD_SCENES_MAIN_SCENE_H_
#define LOD_SCENES_MAIN_SCENE_H_

#include "engine/core/scene.h"
#include "game/characters/charmove.h"

namespace engine {
class BulletStaticBody;
namespace graphics {
namespace ascii {
  class AsciiRenderer;
}
}
}

class DebugOverlay;
class SettingsOverlay;
class axel;
class Silvia;
class DialogueSystem;
class ContextMenu;
class InventoryOverlay;
class Neighborhood;
class ScreenFade;

class MainScene : public engine::Scene {
 public:
  explicit MainScene(bool player_has_key = false,
                     bool silvia_has_key = true,
                     bool silvia_intro_done = false,
                     double elapsed_world_seconds = 0.0);
  virtual float gravity() const override { return 18.0f; }
  virtual void keyAction(int key, int scancode, int action, int mods) override;
  virtual void keyActionAll(int key, int scancode, int action,
                            int mods) override;
  virtual void mouseScrolledAll(double xoffset, double yoffset) override;
  virtual void mouseMovedAll(double xpos, double ypos) override;
  virtual void mouseButtonPressedAll(int button, int action,
                                     int mods) override;
  virtual void update() override;

 private:
  enum class DoorActionState {
    Idle,
    Rejecting,
    Transitioning,
  };

  void finishConversation();
  bool startSilviaConversation();
  bool cursorTerrainPosition(glm::vec3* position) const;
  void dropRightPocketItem();
  void tryEnterHouse(const glm::vec3& door_position);
  void enterHouseAfterFade();

  SettingsOverlay* settings_overlay_;
  DebugOverlay* debug_overlay_;
  ContextMenu* context_menu_;
  InventoryOverlay* inventory_overlay_;
  engine::GameObject* crate_;
  engine::GameObject* key_;
  engine::BulletStaticBody* key_body_;
  Neighborhood* neighborhood_;
  ScreenFade* screen_fade_;
  axel* player_;
  Silvia* silvia_;
  CharacterMovement* charmove_;
  DialogueSystem* dialogue_system_;
  bool silvia_has_key_;
  bool silvia_intro_done_;
  DoorActionState door_action_state_;
  glm::vec2 terrain_extent_;
};

#endif
