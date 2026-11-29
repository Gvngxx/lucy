#include "./main_scene.h"

#include <iostream>
#include <string>

#include "engine/debug/debug_shape.h"
#include "engine/core/misc.h"
#include "engine/core/game_engine.h"
#include "engine/graphics/shader_manager.h"
#include "engine/graphics/ascii/ascii_renderer.h"
#include "engine/physics/bullet_static_body.h"

#include "game/characters/charmove.h"
#include "game/characters/bullet_character_body.h"
#include "game/rendering/atmosphere.h"
#include "game/rendering/skybox.h"
#include "game/world/terrain.h"
#include "game/characters/ayumi.h"
#include "game/ui/version_display.h"
#include "game/ui/debug_overlay.h"
#include "game/ui/settings_overlay.h"

#include "game/ui/loading_screen.h"

static double last_debug_time = 0;

static void PrintDebugText(const std::string& str) {
  std::cout << str << ": ";
}

static void PrintDebugTime() {
  double curr_time = glfwGetTime();
  std::cout << curr_time - last_debug_time << " s" << std::endl;
  last_debug_time = curr_time;
}

MainScene::MainScene() : settings_overlay_(nullptr), debug_overlay_(nullptr) {
  GLFWwindow* window = this->window();

  // The isometric camera uses the mouse wheel for zoom; keep the cursor visible.
#if !ENGINE_NO_FULLSCREEN
  glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
#endif

  // The scene builds quite slow, put some picture for the user.
  last_debug_time = glfwGetTime();
  PrintDebugText("Drawing the loading screen");
    LoadingScreen().render();
    glfwSwapBuffers(window);
  PrintDebugTime();

  gl::ClearColor(0.20f, 0.22f, 0.21f, 1.0f);
  addComponent<Skybox>(false);

  PrintDebugText("Initializing the terrain");
    Terrain *terrain = addComponent<Terrain>();
  PrintDebugTime();
  const engine::HeightMapInterface& height_map = terrain->height_map();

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

  addComponent<engine::BulletStaticBody>(
      engine::make_unique<btStaticPlaneShape>(btVector3(0, 1, 0), 0),
      glm::vec3(0.0f));

  PrintDebugText("Initializing Ayumi");
    Ayumi *ayumi = addComponent<Ayumi>();
    const glm::vec2 center = height_map.center();
    ayumi->transform()->set_local_pos(
        glm::vec3{center.x, height_map.heightAt(center.x, center.y), center.y});
    engine::BulletCharacterBody* player_body =
        ayumi->addComponent<engine::BulletCharacterBody>();
    terrain->set_focus(ayumi);

    CharacterMovement *charmove = ayumi->addComponent<CharacterMovement>();
    ayumi->charmove(charmove);
    charmove->setAnimation(&ayumi->getAnimation());
    charmove->setPhysicsBody(player_body);
  PrintDebugTime();

  PrintDebugText("Initializing the camera");
    engine::debug::Cube* crate =
        addComponent<engine::debug::Cube>(glm::vec3{0.72f, 0.43f, 0.20f});
    crate->transform()->set_local_pos(
        ayumi->transform()->pos() + glm::vec3{-3.0f, 0.4f, -2.0f});
    crate->transform()->set_scale(glm::vec3{0.8f});
    addComponent<engine::BulletStaticBody>(
        engine::make_unique<btBoxShape>(btVector3(0.4f, 0.4f, 0.4f)),
        crate->transform()->pos());

    engine::IsometricCamera *cam =
        addComponent<engine::IsometricCamera>(ayumi->transform(), 32.0f);

    set_camera(cam);
    charmove->setCamera(cam);
  PrintDebugTime();

  PrintDebugText("Initializing the version text");
    addComponent<verDisplay>();
  PrintDebugTime();

  engine::graphics::ascii::AsciiRenderer* ascii_renderer =
      addComponent<engine::graphics::ascii::AsciiRenderer>();
  ascii_renderer->setFocus(ayumi->transform());
  set_ascii_renderer(ascii_renderer);
  ascii_renderer->setCellSize(20, 32);

  settings_overlay_ = addComponent<SettingsOverlay>(ascii_renderer);
  debug_overlay_ =
      addComponent<DebugOverlay>(ayumi, ascii_renderer);
  settings_overlay_->setDebugOverlay(debug_overlay_);
}

void MainScene::keyAction(int key, int scancode, int action, int mods) {
  engine::Scene::keyAction(key, scancode, action, mods);
  if (key == GLFW_KEY_F9 && action == GLFW_PS) {
    game::EchoVisionEnabled() = !game::EchoVisionEnabled();
  }
}

void MainScene::keyActionAll(int key, int scancode, int action, int mods) {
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

void MainScene::mouseButtonPsedAll(int button, int action, int mods) {
  if (!paused()) {
    engine::Scene::mouseButtonPsedAll(button, action, mods);
    return;
  }
  if (settings_overlay_) {
    settings_overlay_->mouseButtonPsedAll(button, action, mods);
  }
  if (debug_overlay_) {
    debug_overlay_->mouseButtonPsedAll(button, action, mods);
  }
}
