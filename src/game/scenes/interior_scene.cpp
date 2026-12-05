#include "engine/config/oglwrap_config.h"

#include "game/scenes/interior_scene.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "engine/core/game_engine.h"
#include "engine/graphics/ascii/ascii_renderer.h"
#include "engine/mesh/static_model_batch.h"
#include "engine/physics/bullet_static_body.h"
#include "game/characters/charmove.h"
#include "game/characters/bullet_character_body.h"
#include "game/characters/player/axel.h"
#include "game/ui/debug_overlay.h"
#include "game/rendering/screen_fade.h"
#include "game/scenes/main_scene.h"
#include "game/ui/context_menu.h"
#include "game/ui/inventory_overlay.h"
#include "game/ui/settings_overlay.h"
#include "game/ui/version_display.h"

namespace {
static double last_debug_time = 0;

std::string InteriorModelPath(const char* model) {
  return std::string("src/res/terrain/inside/Models/") + model + ".glb";
}

static void PrintDebugText(const std::string& str) {
  std::cout << str << ": ";
}

static void PrintDebugTime() {
  double curr_time = glfwGetTime();
  std::cout << curr_time - last_debug_time << " s" << std::endl;
  last_debug_time = curr_time;
}

}  // namespace

InteriorScene::InteriorScene(bool player_has_key, bool silvia_has_key,
                             bool silvia_intro_done,
                             double elapsed_world_seconds)
    : engine::Scene()
    , player_(nullptr)
    , debug_overlay_(nullptr)
    , inventory_overlay_(nullptr)
    , context_menu_(nullptr)
    , settings_overlay_(nullptr)
    , screen_fade_(nullptr)
    , silvia_has_key_(silvia_has_key)
    , silvia_intro_done_(silvia_intro_done) {
  game_time_.current = std::max(0.0, elapsed_world_seconds);
  gl::ClearColor(0.13f, 0.15f, 0.17f, 1.0f);

  collision_config_ = engine::make_unique<btDefaultCollisionConfiguration>();
  dispatcher_ =
      engine::make_unique<btCollisionDispatcher>(collision_config_.get());
  broadphase_ = engine::make_unique<btDbvtBroadphase>();
  solver_ = engine::make_unique<btSequentialImpulseConstraintSolver>();
  world_ = engine::make_unique<btDiscreteDynamicsWorld>(
      dispatcher_.get(), broadphase_.get(), solver_.get(),
      collision_config_.get());
  world_->setGravity(btVector3(0.0f, -gravity(), 0.0f));
  world_->getSolverInfo().m_numIterations = 6;

  PrintDebugText("[+] InteriorScene initialization");
  PrintDebugTime();
  addComponent<engine::BulletStaticBody>(
      engine::make_unique<btBoxShape>(btVector3(5.2f, 0.25f, 5.2f)),
      glm::vec3(0.0f, -0.25f, 0.0f));

  engine::mesh::StaticModelBatch* models =
      addComponent<engine::mesh::StaticModelBatch>(
          "src/res/terrain/inside/Side");
  const glm::vec3 unit_scale(3.0f);
  for (int x = 0; x < 3; ++x) {
    for (int z = 0; z < 3; ++z) {
      models->addInstance(
          InteriorModelPath("floorFull"),
          //glm::vec3(-3.0f + x * 3.0f, 0.0f, 3.0f - z * 3.0f), 0.0f,
          glm::vec3(0.0f + x * 3.0f, 0.0f, 0.0f - z * 3.0f), 0.0f,
          unit_scale);
    }
  }

  const auto addWall = [this, models](const char* model,
                                      const glm::vec3& position, float yaw,
                                      const glm::vec3& half_extents,
                                      const glm::vec3& center) {
    models->addInstance(InteriorModelPath(model), position, yaw,
                        glm::vec3(3.0f));
    addComponent<engine::BulletStaticBody>(
        engine::make_unique<btBoxShape>(btVector3(
            half_extents.x, half_extents.y, half_extents.z)),
        center);
  };
  const float wall_center_y = 1.94f;
  const glm::vec3 horizontal_wall_half(1.5f, 1.95f, 0.18f);
  for (int segment = 0; segment < 3; ++segment) {
    const float x = -4.5f + segment * 3.0f;
    addWall("wall", glm::vec3(x, 0.0f, 4.5f), 0.0f,
            horizontal_wall_half,
            glm::vec3(x + 1.5f, wall_center_y, 4.5f));
    if (segment != 1) {
      addWall("wall", glm::vec3(x, 0.0f, -4.5f), 0.0f,
              horizontal_wall_half,
              glm::vec3(x + 1.5f, wall_center_y, -4.5f));
    }
  }
  models->addInstance(InteriorModelPath("wallDoorwayWide"),
                      glm::vec3(-1.5f, 0.0f, -4.5f), 0.0f, unit_scale);
  models->addInstance(InteriorModelPath("doorwayFront"),
                      glm::vec3(-0.73f, 0.0f, -4.5f), 0.0f, unit_scale);

  const glm::vec3 side_wall_half(0.18f, 1.95f, 1.5f);
  for (int segment = 0; segment < 3; ++segment) {
    const float z = 4.5f - segment * 3.0f;
    addWall("wall", glm::vec3(-4.5f, 0.0f, z), 90.0f, side_wall_half,
            glm::vec3(-4.5f, wall_center_y, z - 1.5f));
    addWall("wall", glm::vec3(4.5f, 0.0f, z), 90.0f, side_wall_half,
            glm::vec3(4.5f, wall_center_y, z - 1.5f));
  }

  const auto addFurniture =
      [this, models](const char* model, const glm::vec3& position, float yaw,
                     const glm::vec3& half_extents) {
        models->addInstance(InteriorModelPath(model), position, yaw,
                            glm::vec3(3.0f));
        addComponent<engine::BulletStaticBody>(
            engine::make_unique<btBoxShape>(btVector3(
                half_extents.x, half_extents.y, half_extents.z)),
            position + glm::vec3(0.0f, half_extents.y, 0.0f));
      };

  addFurniture("kitchenCabinet", glm::vec3(-3.45f, 0.0f, 3.0f), 90.0f,
               glm::vec3(0.7f, 0.8f, 0.7f));
  addFurniture("kitchenSink", glm::vec3(-3.45f, 0.0f, 1.0f), 90.0f,
               glm::vec3(0.7f, 0.8f, 0.7f));
  addFurniture("kitchenStove", glm::vec3(-3.45f, 0.0f, -1.0f), 90.0f,
               glm::vec3(0.7f, 0.8f, 0.7f));
  addFurniture("kitchenFridge", glm::vec3(-3.25f, 0.0f, -3.0f), 90.0f,
               glm::vec3(0.8f, 1.2f, 0.7f));
  addFurniture("cabinetTelevision", glm::vec3(3.35f, 0.0f, 3.0f), 270.0f,
               glm::vec3(0.8f, 0.8f, 0.7f));
  models->addInstance(InteriorModelPath("televisionVintage"),
                      glm::vec3(3.35f, 0.9f, 3.0f), 270.0f, unit_scale);
  addFurniture("table", glm::vec3(0.0f, 0.0f, 0.0f), 0.0f,
               glm::vec3(0.9f, 0.65f, 0.8f));
  addFurniture("chair", glm::vec3(-1.65f, 0.0f, 0.0f), 90.0f,
               glm::vec3(0.4f, 0.65f, 0.4f));
  addFurniture("chair", glm::vec3(1.65f, 0.0f, 0.0f), 270.0f,
               glm::vec3(0.4f, 0.65f, 0.4f));
  addFurniture("chair", glm::vec3(0.0f, 0.0f, 1.55f), 180.0f,
               glm::vec3(0.4f, 0.65f, 0.4f));
  addFurniture("chair", glm::vec3(0.0f, 0.0f, -1.55f), 0.0f,
               glm::vec3(0.4f, 0.65f, 0.4f));
  models->addInstance(InteriorModelPath("plantSmall1"),
                      glm::vec3(3.2f, 0.0f, -3.2f), 0.0f, unit_scale);
  models->addInstance(InteriorModelPath("rugRectangle"),
                      glm::vec3(0.0f, 0.015f, 0.0f), 0.0f,
                      glm::vec3(2.0f));
  models->addInstance(InteriorModelPath("rugDoormat"),
                      glm::vec3(0.0f, 0.02f, -3.8f), 0.0f, unit_scale);

  player_ = addComponent<axel>();
  player_->transform()->set_local_pos(glm::vec3(0.0f, 0.0f, -3.25f));
  player_->transform()->set_scale(glm::vec3(2.0f));
  engine::BulletCharacterBody* player_body =
      player_->addComponent<engine::BulletCharacterBody>();
  CharacterMovement* movement =
      player_->addComponent<CharacterMovement>();
  player_->charmove(movement);
  movement->setAnimation(&player_->getAnimation());
  movement->setPhysicsBody(player_body);
  engine::IsometricCamera* camera =
      addComponent<engine::IsometricCamera>(player_->transform(), 18.0f);
  set_camera(camera);
  movement->setCamera(camera);

  addComponent<verDisplay>();
  engine::graphics::ascii::AsciiRenderer* ascii_renderer =
      addComponent<engine::graphics::ascii::AsciiRenderer>();
  ascii_renderer->setFocus(player_->transform());
  ascii_renderer->setCellSize(11, 17);
  set_ascii_renderer(ascii_renderer);

  settings_overlay_ = addComponent<SettingsOverlay>(ascii_renderer);
  debug_overlay_ = addComponent<DebugOverlay>(player_, ascii_renderer);
  settings_overlay_->setDebugOverlay(debug_overlay_);
  inventory_overlay_ = addComponent<InventoryOverlay>();
  if (player_has_key && !inventory_overlay_->addItem(L"Key")) {
    std::cerr << "Unable to restore the player's key in the house."
              << std::endl;
  }
  context_menu_ = addComponent<ContextMenu>();
  screen_fade_ = addComponent<ScreenFade>();
  screen_fade_->fadeIn(0.75f);
}

void InteriorScene::keyAction(int key, int scancode, int action, int mods) {
  if (key == GLFW_KEY_LEFT_ALT && inventory_overlay_) {
    if (action == GLFW_PRESS && !paused() &&
        (!context_menu_ || !context_menu_->visible())) {
      inventory_overlay_->setOpen(true);
      setPaused(true);
    } else if (action == GLFW_RELEASE && inventory_overlay_->isOpen()) {
      inventory_overlay_->setOpen(false);
      setPaused(false);
    }
    return;
  }

  if (inventory_overlay_ && inventory_overlay_->isOpen() &&
      action == GLFW_PRESS &&
      glfwGetKey(window(), GLFW_KEY_LEFT_ALT) == GLFW_PRESS) {
    if (key == GLFW_KEY_1) {
      inventory_overlay_->moveItemBetweenPockets(1, 0);
    } else if (key == GLFW_KEY_2) {
      inventory_overlay_->moveItemBetweenPockets(0, 1);
    }
    return;
  }
  engine::Scene::keyAction(key, scancode, action, mods);
}

void InteriorScene::keyActionAll(int key, int scancode, int action, int mods) {
  const bool pocket_shortcut =
      action == GLFW_PRESS &&
      glfwGetKey(window(), GLFW_KEY_LEFT_ALT) == GLFW_PRESS &&
      (key == GLFW_KEY_1 || key == GLFW_KEY_2);
  if (inventory_overlay_ && inventory_overlay_->isOpen() && !pocket_shortcut) {
    keyAction(key, scancode, action, mods);
    return;
  }
  if (!paused()) {
    engine::Scene::keyActionAll(key, scancode, action, mods);
  } else {
    keyAction(key, scancode, action, mods);
  }
}

void InteriorScene::mouseMovedAll(double xpos, double ypos) {
  if (inventory_overlay_ && inventory_overlay_->isOpen()) {
    return;
  }
  if (context_menu_ && context_menu_->visible()) {
    context_menu_->mouseMovedAll(xpos, ypos);
    return;
  }
  if (paused()) {
    if (settings_overlay_) {
      settings_overlay_->mouseMovedAll(xpos, ypos);
    }
    if (debug_overlay_) {
      debug_overlay_->mouseMovedAll(xpos, ypos);
    }
    return;
  }
  engine::Scene::mouseMovedAll(xpos, ypos);
}

void InteriorScene::mouseButtonPressedAll(int button, int action, int mods) {
  if (inventory_overlay_ && inventory_overlay_->isOpen()) {
    return;
  }
  if (paused()) {
    if (context_menu_) {
      context_menu_->close();
    }
    if (settings_overlay_) {
      settings_overlay_->mouseButtonPressedAll(button, action, mods);
    }
    if (debug_overlay_) {
      debug_overlay_->mouseButtonPressedAll(button, action, mods);
    }
    return;
  }
  if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) {
    double cursor_x = 0.0;
    double cursor_y = 0.0;
    glfwGetCursorPos(window(), &cursor_x, &cursor_y);
    glm::vec3 position(0.0f);
    const bool valid_position = cursorFloorPosition(&position);
    std::vector<ContextMenu::OptionDefinition> options;
    const glm::vec2 exit_door(0.0f, -4.5f);
    if (valid_position && player_ &&
        glm::length(glm::vec2(position.x - exit_door.x,
                              position.z - exit_door.y)) <= 2.5f &&
        glm::length(glm::vec2(player_->transform()->pos().x - exit_door.x,
                              player_->transform()->pos().z - exit_door.y)) <=
            3.5f) {
      options.push_back({L"Leave house",
                         [this](const glm::vec3&, bool) { leaveHouse(); }});
    }
    if (options.empty()) {
      context_menu_->close();
      return;
    }
    context_menu_->setOptions(options);
    context_menu_->open(cursor_x, cursor_y, position, valid_position);
    return;
  }
  if (context_menu_ &&
      context_menu_->handleMouseButtonPressed(button, action, mods)) {
    return;
  }
  engine::Scene::mouseButtonPressedAll(button, action, mods);
}

bool InteriorScene::cursorFloorPosition(glm::vec3* position) const {
  if (!position || !camera()) {
    return false;
  }
  int width = 0;
  int height = 0;
  glfwGetWindowSize(window(), &width, &height);
  if (width <= 0 || height <= 0) {
    return false;
  }
  double cursor_x = 0.0;
  double cursor_y = 0.0;
  glfwGetCursorPos(window(), &cursor_x, &cursor_y);
  const glm::vec2 ndc(
      static_cast<float>(2.0 * cursor_x / width - 1.0),
      static_cast<float>(1.0 - 2.0 * cursor_y / height));
  const glm::mat4 inverse_view_projection =
      glm::inverse(camera()->projectionMatrix() * camera()->cameraMatrix());
  glm::vec4 near_point = inverse_view_projection * glm::vec4(ndc, -1.0f, 1.0f);
  glm::vec4 far_point = inverse_view_projection * glm::vec4(ndc, 1.0f, 1.0f);
  if (std::abs(near_point.w) < 1e-6f || std::abs(far_point.w) < 1e-6f) {
    return false;
  }
  near_point /= near_point.w;
  far_point /= far_point.w;
  const glm::vec3 origin(near_point);
  const glm::vec3 direction = glm::vec3(far_point - near_point);
  if (std::abs(direction.y) < 1e-6f) {
    return false;
  }
  const float distance = -origin.y / direction.y;
  if (distance < 0.0f) {
    return false;
  }
  *position = origin + direction * distance;
  position->y = 0.0f;
  return position->x >= -4.5f && position->x <= 4.5f &&
         position->z >= -4.5f && position->z <= 4.5f;
}

void InteriorScene::leaveHouse() {
  if (!screen_fade_) {
    std::cerr << "Cannot leave the house without a fade transition."
              << std::endl;
    return;
  }
  screen_fade_->fadeOut(0.75f, [this]() {
    const bool player_has_key =
        inventory_overlay_ && inventory_overlay_->containsItem(L"Key");
    engine::GameEngine::LoadScene<MainScene>(
        player_has_key, silvia_has_key_, silvia_intro_done_,
        game_time_.current);
  });
}
