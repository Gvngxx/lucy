#include "./main_scene.h"

#include <algorithm>
#include <iostream>
#include <cmath>
#include <string>
#include <thread>
#include <glm/gtc/matrix_inverse.hpp>

#include "engine/debug/debug_shape.h"
#include "engine/mesh/models/key.h"
#include "engine/core/misc.h"
#include "engine/core/game_engine.h"
#include "engine/graphics/shader_manager.h"
#include "engine/graphics/ascii/ascii_renderer.h"
#include "engine/physics/bullet_static_body.h"

#include "game/characters/charmove.h"
#include "game/characters/bullet_character_body.h"
#include "game/rendering/atmosphere.h"
#include "game/rendering/skybox.h"
#include "engine/graphics/snowfall.h"
#include "game/world/terrain.h"
#include "game/world/neighborhood.h"
#include "game/scenes/interior_scene.h"
#include "game/characters/player/axel.h"
#include "game/characters/npc/silvia.h"
#include "game/ui/version_display.h"
#include "game/ui/debug_overlay.h"
#include "game/ui/settings_overlay.h"
#include "game/ui/dialogue_system.h"
#include "game/ui/context_menu.h"
#include "game/ui/inventory_overlay.h"

#include "game/ui/loading_screen.h"
#include "game/rendering/screen_fade.h"

namespace {

bool IsNearObject(const glm::vec3& point, const engine::Transform* object,
                  float radius) {
  const glm::vec3 object_position = object->pos();
  const glm::vec2 offset(point.x - object_position.x,
                         point.z - object_position.z);
  return glm::dot(offset, offset) <= radius * radius;
}

void AddObjectCoordsOption(
    const std::wstring& label, const std::string& object_name,
    const glm::vec3& object_position,
    std::vector<ContextMenu::OptionDefinition>* options) {
  options->push_back({label, [object_name, object_position](
      const glm::vec3&, bool) {
    std::cout << object_name << " coordinates: x=" << object_position.x
              << ", y=" << object_position.y << ", z="
              << object_position.z << std::endl;
  }});
}

}  // namespace

static double last_debug_time = 0;

static void PrintDebugText(const std::string& str) {
  std::cout << str << ": ";
}

static void PrintDebugTime() {
  double curr_time = glfwGetTime();
  std::cout << curr_time - last_debug_time << " s" << std::endl;
  last_debug_time = curr_time;
}

MainScene::MainScene(bool player_has_key, bool silvia_has_key,
                     bool silvia_intro_done, double elapsed_world_seconds)
    : settings_overlay_(nullptr)
    , debug_overlay_(nullptr)
    , context_menu_(nullptr)
    , inventory_overlay_(nullptr)
    , crate_(nullptr)
    , key_(nullptr)
    , key_body_(nullptr)
    , neighborhood_(nullptr)
    , screen_fade_(nullptr)
    , player_(nullptr)
    , silvia_(nullptr)
    , charmove_(nullptr)
    , dialogue_system_(nullptr)
    , silvia_has_key_(silvia_has_key)
    , silvia_intro_done_(silvia_intro_done)
    , door_action_state_(DoorActionState::Idle)
    , terrain_extent_(0.0f) {
  game_time_.current = std::max(0.0, elapsed_world_seconds);
  GLFWwindow* window = this->window();

  // The isometric camera uses the mouse wheel for zoom; keep the cursor visible.
#if !ENGINE_NO_FULLSCREEN
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
#endif

  // The scene builds quite slow, put some picture for the user.
  last_debug_time = glfwGetTime();
  PrintDebugText("[+] Drawing the loading screen");
  LoadingScreen().render();
  glfwSwapBuffers(window);
  PrintDebugTime();

  // Sky config
  gl::ClearColor(0.20f, 0.22f, 0.21f, 1.0f);
  addComponent<Skybox>(true);

  PrintDebugText("[+] Initializing the terrain");
  Terrain *terrain = addComponent<Terrain>();
  PrintDebugTime();
  const engine::HeightMapInterface& height_map = terrain->height_map();
  terrain_extent_ = height_map.extent();

  collision_config_ = engine::make_unique<btDefaultCollisionConfiguration>();
  dispatcher_ =
      engine::make_unique<btCollisionDispatcher>(collision_config_.get());
  broadphase_ =
      engine::make_unique<btDbvtBroadphase>();
  solver_ =
      engine::make_unique<btSequentialImpulseConstraintSolver>();
  world_ = engine::make_unique<btDiscreteDynamicsWorld>(
      dispatcher_.get(), broadphase_.get(), solver_.get(),
      collision_config_.get());
  world_->setGravity(btVector3(0.0f, -gravity(), 0.0f));
  world_->getSolverInfo().m_numIterations = 6;

  addComponent<engine::BulletStaticBody>(
      engine::make_unique<btStaticPlaneShape>(btVector3(0, 1, 0), 0),
      glm::vec3(0.0f));

  PrintDebugText("[+] Building the neighborhood");
  Neighborhood* neighborhood =
      addComponent<Neighborhood>(height_map, height_map.center());
  neighborhood_ = neighborhood;
  terrain->setFootprintTexture(&neighborhood->footprintTexture());
  PrintDebugTime();

  PrintDebugText("[+] Initializing axel");
  axel* player = addComponent<axel>();
  player_ = player;
  const glm::vec2 center = height_map.center();
  player->transform()->set_local_pos(
      glm::vec3{center.x, height_map.heightAt(center.x, center.y), center.y});
  player->transform()->set_scale(glm::vec3(2.0f));
  neighborhood->setGrassFocus(player->transform());
  engine::BulletCharacterBody* player_body =
      player->addComponent<engine::BulletCharacterBody>();
  terrain->set_focus(player);
  PrintDebugTime();

  PrintDebugText("[+] Initializing Silvia");
  Silvia* silvia = addComponent<Silvia>();
  silvia_ = silvia;
  //x=76.9717, y=-2.38419e-07, z=55.9896
  const glm::vec2 silvia_position(center.x + 13.0f, center.y - 7.0f);
  silvia->transform()->set_local_pos(glm::vec3{
      silvia_position.x,
      height_map.heightAt(silvia_position.x, silvia_position.y),
      silvia_position.y});
  silvia->transform()->set_scale(glm::vec3(2.2f));
  if (silvia_has_key_ && !silvia_->inventory().addItem(L"Key")) {
    std::cerr << "Unable to initialize Silvia's key pocket." << std::endl;
  }

  CharacterMovement* charmove =
      player->addComponent<CharacterMovement>();
  charmove_ = charmove;
  player->charmove(charmove);
  charmove->setAnimation(&player->getAnimation());
  charmove->setPhysicsBody(player_body);
  PrintDebugTime();

  // Nieve is a snow effect that follows the player around.
  engine::graphics::Snowfall* snowfall =
      addComponent<engine::graphics::Snowfall>();
  snowfall->setFocus(player->transform());

  PrintDebugText("[+] Initializing the Cube");
  engine::debug::Cube* crate =
      addComponent<engine::debug::Cube>(glm::vec3{0.72f, 0.43f, 0.20f});
  crate_ = crate;
  crate->transform()->set_local_pos(
      crate->transform()->pos() + glm::vec3{-4.0f, 0.4f, 14.0f});
  crate->transform()->set_scale(glm::vec3{6.0f});
  addComponent<engine::BulletStaticBody>(
      engine::make_unique<btBoxShape>(btVector3(3.0f, 3.0f, 3.0f)),
      crate->transform()->pos());
  PrintDebugTime();

  PrintDebugText("[+] Initializing the camera");
  engine::IsometricCamera *cam =
      addComponent<engine::IsometricCamera>(player->transform(), 32.0f);
  set_camera(cam);
  charmove->setCamera(cam);
  PrintDebugTime();

  PrintDebugText("[+] Reading the version text");
  addComponent<verDisplay>();
  PrintDebugTime();

  engine::graphics::ascii::AsciiRenderer* ascii_renderer =
      addComponent<engine::graphics::ascii::AsciiRenderer>();
  ascii_renderer->setFocus(player->transform());
  ascii_renderer->addDetailFocus(silvia->transform());
  set_ascii_renderer(ascii_renderer);
  ascii_renderer->setCellSize(11, 17);

  dialogue_system_ = addComponent<DialogueSystem>();
  settings_overlay_ = addComponent<SettingsOverlay>(ascii_renderer);
  debug_overlay_ =
      addComponent<DebugOverlay>(player, ascii_renderer);
  settings_overlay_->setDebugOverlay(debug_overlay_);
  context_menu_ = addComponent<ContextMenu>();
  inventory_overlay_ = addComponent<InventoryOverlay>();
  if (player_has_key && !inventory_overlay_->addItem(L"Key")) {
    std::cerr << "Unable to restore the player's key to the inventory."
              << std::endl;
  }
  screen_fade_ = addComponent<ScreenFade>();
}

void MainScene::update() {
  if (door_action_state_ == DoorActionState::Rejecting &&
      player_ && !player_->isActionAnimationPlaying("Reject")) {
    player_->lockMovement(false);
    door_action_state_ = DoorActionState::Idle;
  }
}

void MainScene::keyAction(int key, int scancode, int action, int mods) {
  if (key == GLFW_KEY_LEFT_ALT && inventory_overlay_) {
    if (action == GLFW_PRESS && !paused() &&
        door_action_state_ == DoorActionState::Idle &&
        (!dialogue_system_ || !dialogue_system_->active()) &&
        (!context_menu_ || !context_menu_->visible())) {
      inventory_overlay_->setOpen(true);
      setPaused(true);
    } else if (action == GLFW_RELEASE && inventory_overlay_->isOpen()) {
      inventory_overlay_->setOpen(false);
      setPaused(false);
    }
    return;
  }

  const bool left_alt_shortcut =
      action == GLFW_PRESS &&
      glfwGetKey(window(), GLFW_KEY_LEFT_ALT) == GLFW_PRESS &&
      (key == GLFW_KEY_A || key == GLFW_KEY_D || key == GLFW_KEY_3 ||
       key == GLFW_KEY_Q);
  if (inventory_overlay_ && inventory_overlay_->isOpen() &&
      !left_alt_shortcut) {
    return;
  }
  engine::Scene::keyAction(key, scancode, action, mods);
  if (left_alt_shortcut && inventory_overlay_) {
    if (key == GLFW_KEY_1) {
      inventory_overlay_->moveItemBetweenPockets(1, 0);
    } else if (key == GLFW_KEY_2) {
      inventory_overlay_->moveItemBetweenPockets(0, 1);
    } else if (key == GLFW_KEY_Q) {
      dropRightPocketItem();
    }
    return;
  }
  if (key == GLFW_KEY_F9 && action == GLFW_PRESS) {
    game::EchoVisionEnabled() = !game::EchoVisionEnabled();
  }
  if (key == GLFW_KEY_F6 && action == GLFW_PRESS && dialogue_system_) {
    dialogue_system_->toggleLanguage();
  }
  if (action == GLFW_PRESS && dialogue_system_ &&
      !paused() && dialogue_system_->active() &&
      dialogue_system_->awaitingChoice()) {
    if (key == GLFW_KEY_Y) {
      PrintDebugText("[/] Player chose Yes");
      PrintDebugTime();
      dialogue_system_->choose(true);
    } else if (key == GLFW_KEY_N) {
      PrintDebugText("[/] Player chose No");
      PrintDebugTime();
      dialogue_system_->choose(false);
    }
    return;
  }
  if (key != GLFW_KEY_F || action != GLFW_PRESS || paused() ||
      !dialogue_system_) {
    return;
  }
  if (dialogue_system_->active()) {
    if (!dialogue_system_->advance()) {
      finishConversation();
    }
  }
}

bool MainScene::startSilviaConversation() {
  if (!player_ || !silvia_ || !charmove_ || !dialogue_system_ ||
      dialogue_system_->active() || charmove_->isJumping()) {
    return false;
  }

  const glm::vec3 player_position = player_->transform()->pos();
  const glm::vec3 silvia_position = silvia_->transform()->pos();
  const glm::vec2 separation(silvia_position.x - player_position.x,
                             silvia_position.z - player_position.z);
  if (glm::length(separation) > 3.2f ||
      !silvia_->playAnimation("Idle Talking")) {
    return false;
  }
  const bool player_has_key =
      inventory_overlay_ && inventory_overlay_->containsItem(L"Key");
  const bool first_meeting = !silvia_intro_done_;
  const bool player_has_space =
      inventory_overlay_ && inventory_overlay_->hasSpace();
  dialogue_system_->setChoiceCallback(DialogueSystem::ChoiceCallback());
  if (!dialogue_system_->setSilviaConversation(
          player_has_key, first_meeting,
          silvia_->inventory().containsItem(L"Key"), player_has_space)) {
    silvia_->playDefaultAnimation();
    return false;
  }
  if (!first_meeting && !player_has_key &&
      silvia_->inventory().containsItem(L"Key") && player_has_space) {
    dialogue_system_->setChoiceCallback([this](bool yes) {
      if (player_ &&
          !player_->playOneShotAnimation(yes ? "Yes" : "Reject")) {
        std::cerr << "Unable to play the player's dialogue response animation."
                  << std::endl;
      }
      if (silvia_) {
        if (!silvia_->playAnimation(yes ? "Yes" : "Reject")) {
          std::cerr << "Unable to play Silvia's dialogue response animation."
                    << std::endl;
        }
      }
      if (!yes || !silvia_ || !inventory_overlay_) {
        return;
      }
      std::wstring key;
      if (!silvia_->inventory().takeItem(L"Key", &key)) {
        std::cerr << "Silvia no longer has the key to give." << std::endl;
        return;
      }
      if (!inventory_overlay_->addItem(key)) {
        silvia_->inventory().addItem(key);
        std::cerr << "Unable to add Silvia's key to the player's inventory."
                  << std::endl;
        return;
      }
      silvia_has_key_ = false;
    });
  }
  if (!player_->playOneShotAnimation("Interact")) {
    silvia_->playDefaultAnimation();
    return false;
  }
  silvia_->setLookTarget(player_position + glm::vec3(0.0f, 2.8f, 0.0f));
  player_->setConversationTarget(silvia_->transform());
  charmove_->setMovementLocked(true);
  dialogue_system_->startConversation(player_->transform(),
                                     silvia_->transform());
  if (first_meeting) {
    silvia_intro_done_ = true;
  }
  return true;
}

void MainScene::tryEnterHouse(const glm::vec3& door_position) {
  if (!player_ || door_action_state_ != DoorActionState::Idle ||
      (dialogue_system_ && dialogue_system_->active())) {
    return;
  }
  glm::vec3 direction = door_position - player_->transform()->pos();
  direction.y = 0.0f;
  if (glm::length(direction) > 0.001f) {
    player_->transform()->set_forward(glm::normalize(direction));
  }

  const bool has_key =
      inventory_overlay_ && inventory_overlay_->containsItem(L"Key");
  if (!has_key) {
    if (!player_->playOneShotAnimation("Reject")) {
      std::cerr << "Unable to play the door rejection animation."
                << std::endl;
      return;
    }
    player_->lockMovement(true);
    door_action_state_ = DoorActionState::Rejecting;
    return;
  }
  if (!player_->playOneShotAnimation("Open Door")) {
    std::cerr << "Unable to play the door interaction animation: "
              << "Open Door" << std::endl;
    return;
  }
  player_->lockMovement(true);
  door_action_state_ = DoorActionState::Transitioning;
  screen_fade_->fadeOut(0.65f, [this]() { enterHouseAfterFade(); });
}

void MainScene::enterHouseAfterFade() {
  if (!inventory_overlay_ || !inventory_overlay_->containsItem(L"Key")) {
    std::cerr << "House entry was cancelled because the key is missing."
              << std::endl;
    if (player_) {
      player_->lockMovement(false);
    }
    door_action_state_ = DoorActionState::Idle;
    return;
  }
  engine::GameEngine::LoadScene<InteriorScene>(
      true, silvia_has_key_, silvia_intro_done_, game_time_.current);
}

void MainScene::finishConversation() {
  if (player_) {
    player_->setConversationTarget(nullptr);
  }
  if (silvia_) {
    silvia_->clearLookTarget();
    silvia_->playDefaultAnimation();
  }
}

void MainScene::dropRightPocketItem() {
  if (!inventory_overlay_ || !player_ || key_ || key_body_) {
    std::cout << "Cannot drop an item here." << std::endl;
    return;
  }

  std::wstring item;
  if (!inventory_overlay_->takeItemFromPocket(1, &item)) {
    std::cout << "Right pocket is empty." << std::endl;
    return;
  }
  if (item != L"Key") {
    inventory_overlay_->addItem(item);
    std::cout << "That item cannot be dropped here." << std::endl;
    return;
  }

  key_ = addComponent<engine::mesh::models::key>(
      glm::vec3{0.55f, 0.30f, 0.14f});
  glm::vec3 key_position = player_->transform()->pos();
  key_position.y += 0.04f;
  key_->transform()->set_local_pos(key_position);
  key_->transform()->set_scale(glm::vec3{3.0f});
  key_body_ = addComponent<engine::BulletStaticBody>(
      engine::make_unique<btBoxShape>(btVector3(0.1f, 0.03f, 0.15f)),
      key_position + glm::vec3(0.0f, 0.05f, 0.0f));
  std::cout << "Dropped key at player's position." << std::endl;
}

void MainScene::keyActionAll(int key, int scancode, int action, int mods) {
  if (action == GLFW_PRESS && inventory_overlay_ &&
      glfwGetKey(window(), GLFW_KEY_LEFT_ALT) == GLFW_PRESS &&
      (key == GLFW_KEY_1 || key == GLFW_KEY_2 || key == GLFW_KEY_3 ||
       key == GLFW_KEY_Q)) {
    keyAction(key, scancode, action, mods);
    return;
  }
  if (inventory_overlay_ && inventory_overlay_->isOpen()) {
    keyAction(key, scancode, action, mods);
    return;
  }
  if (!paused()) {
    engine::Scene::keyActionAll(key, scancode, action, mods);
    return;
  }
  keyAction(key, scancode, action, mods);
  if (settings_overlay_) {
    settings_overlay_->keyActionAll(key, scancode, action, mods);
  }
}

void MainScene::mouseMovedAll(double xpos, double ypos) {
  if (inventory_overlay_ && inventory_overlay_->isOpen()) {
    return;
  }
  if (context_menu_ && context_menu_->visible()) {
    context_menu_->mouseMovedAll(xpos, ypos);
    return;
  }
  if (!paused()) {
    engine::Scene::mouseMovedAll(xpos, ypos);
    return;
  }
  if (settings_overlay_) {
    settings_overlay_->mouseMovedAll(xpos, ypos);
  }
  if (debug_overlay_) {
    debug_overlay_->mouseMovedAll(xpos, ypos);
  }
}

void MainScene::mouseScrolledAll(double xoffset, double yoffset) {
  if (inventory_overlay_ && inventory_overlay_->isOpen()) {
    return;
  }
  if (debug_overlay_ && debug_overlay_->cursorOverPanel()) {
    debug_overlay_->mouseScrolledAll(xoffset, yoffset);
    return;
  }
  if (!paused()) {
    engine::Scene::mouseScrolledAll(xoffset, yoffset);
    return;
  }
  if (debug_overlay_) {
    debug_overlay_->mouseScrolledAll(xoffset, yoffset);
  }
}

void MainScene::mouseButtonPressedAll(int button, int action, int mods) {
  if (door_action_state_ != DoorActionState::Idle) {
    return;
  }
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
    double xpos = 0.0;
    double ypos = 0.0;
    glfwGetCursorPos(window(), &xpos, &ypos);
    glm::vec3 position(0.0f);
    const bool valid_position = cursorTerrainPosition(&position);
    glm::vec3 clicked_door(0.0f);
    if (valid_position && neighborhood_ && player_ &&
        neighborhood_->findDoor(position, 4.5f, &clicked_door)) {
      const glm::vec2 player_to_door(
          player_->transform()->pos().x - clicked_door.x,
          player_->transform()->pos().z - clicked_door.z);
      if (glm::dot(player_to_door, player_to_door) <= 4.2f * 4.2f) {
        const bool has_key =
            inventory_overlay_ && inventory_overlay_->containsItem(L"Key");
        if (!has_key) {
          tryEnterHouse(clicked_door);
          return;
        }
        std::vector<ContextMenu::OptionDefinition> door_options;
        door_options.push_back({
            L"Open Door",
            [this, clicked_door](const glm::vec3&, bool) {
              tryEnterHouse(clicked_door);
            }});
        if (context_menu_) {
          context_menu_->setOptions(door_options);
          context_menu_->open(xpos, ypos, clicked_door, true);
        }
        return;
      }
    }
    if (context_menu_) {
      std::vector<ContextMenu::OptionDefinition> options;
      options.push_back({L"Get coords", [](const glm::vec3& point, bool valid) {
        if (!valid) {
          std::cout << "No terrain point at cursor." << std::endl;
          return;
        }
        std::cout << "Terrain coordinates: x=" << point.x
                  << ", y=" << point.y << ", z=" << point.z
                  << std::endl;
      }});

      if (player_ && IsNearObject(position, player_->transform(), 2.0f)) {
        AddObjectCoordsOption(L"Get player coords", "Player",
                              player_->transform()->pos(), &options);
      }
      if (silvia_ && IsNearObject(position, silvia_->transform(), 2.0f)) {
        AddObjectCoordsOption(L"Get Silvia coords", "Silvia",
                              silvia_->transform()->pos(), &options);
        if (!dialogue_system_->active() && charmove_ &&
            !charmove_->isJumping() && player_ &&
            glm::length(glm::vec2(
                player_->transform()->pos().x - silvia_->transform()->pos().x,
                player_->transform()->pos().z - silvia_->transform()->pos().z))
                <= 3.2f) {
          options.push_back({L"Talk to Silvia", [this](const glm::vec3&, bool) {
            startSilviaConversation();
          }});
        }
      }
      if (crate_ && IsNearObject(position, crate_->transform(), 4.5f)) {
        AddObjectCoordsOption(L"Get crate coords", "Crate",
                              crate_->transform()->pos(), &options);
      }
      if (key_ && IsNearObject(position, key_->transform(), 2.0f)) {
        AddObjectCoordsOption(L"Get key coords", "Key",
                              key_->transform()->pos(), &options);
        if (player_ &&
            IsNearObject(player_->transform()->pos(), key_->transform(), 2.5f)) {
          options.push_back({L"Get key", [this](const glm::vec3&, bool) {
            if (!key_ || !key_body_ || !player_ ||
                !IsNearObject(player_->transform()->pos(), key_->transform(),
                              2.5f)) {
              return;
            }
            if (!inventory_overlay_ ||
                !inventory_overlay_->addItem(L"Key")) {
              std::cout << "Both pockets are full." << std::endl;
              return;
            }
            key_body_->removeFromWorld();
            removeComponent(key_body_);
            removeComponent(key_);
            key_body_ = nullptr;
            key_ = nullptr;
            std::cout << "Key collected." << std::endl;
          }});
        }
      }
      context_menu_->setOptions(options);
      context_menu_->open(xpos, ypos, position, valid_position);
    }
    return;
  }
  if (context_menu_ &&
      context_menu_->handleMouseButtonPressed(button, action, mods)) {
    return;
  }
  engine::Scene::mouseButtonPressedAll(button, action, mods);
}

bool MainScene::cursorTerrainPosition(glm::vec3* position) const {
  if (!position || !camera() || terrain_extent_.x <= 0.0f ||
      terrain_extent_.y <= 0.0f) {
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
  const glm::vec3 ray_origin(near_point);
  const glm::vec3 ray_direction =
      glm::vec3(far_point - near_point);
  if (std::abs(ray_direction.y) < 1e-6f) {
    return false;
  }
  const float distance = -ray_origin.y / ray_direction.y;
  if (distance < 0.0f) {
    return false;
  }
  *position = ray_origin + ray_direction * distance;
  position->y = 0.0f;
  return position->x >= 0.0f && position->x <= terrain_extent_.x &&
         position->z >= 0.0f && position->z <= terrain_extent_.y;
}
