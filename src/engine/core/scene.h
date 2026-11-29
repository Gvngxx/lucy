

#ifndef ENGINE_SCENE_H_
#define ENGINE_SCENE_H_

#include <vector>
#include <memory>
#include <btBulletDynamicsCommon.h>

#include "engine/config/oglwrap_config.h"
#include "oglwrap/oglwrap.h"

#include "engine/core/timer.h"
#include "engine/graphics/ascii/ascii_renderer.h"
#include "engine/graphics/camera.h"
#include "engine/core/game_object.h"
#include "engine/graphics/shader_manager.h"
#include "engine/core/auto_reset_event.h"
#include "engine/graphics/shadow_map.h"

namespace engine {

class GameObject;

class Scene : public GameObject {
 public:
  Scene();
  virtual ~Scene() {
    // Stop physics before removing components that own Bullet bodies.
    physics_thread_should_quit_ = true;
    physics_can_run_.set();
    physics_thread_.join();

    // The GameObject's destructor has to run here as components use the scene.
    for (auto& comp_ptr : components_) {
      comp_ptr.reset();
    }
  }

  virtual float gravity() const { return 9.81f; }

  const btDynamicsWorld* world() const { return world_.get(); }
  btDynamicsWorld* world() { return world_.get(); }

  const Timer& game_time() const { return game_time_; }
  Timer& game_time() { return game_time_; }

  const Timer& environment_time() const { return environment_time_; }
  Timer& environment_time() { return environment_time_; }

  const Timer& camera_time() const { return camera_time_; }
  Timer& camera_time() { return camera_time_; }

  const Camera* camera() const { return camera_; }
  Camera* camera() { return camera_; }
  void set_camera(Camera* camera) { camera_ = camera; }

  const ShadowMap* shadow() const { return shadow_; }
  ShadowMap* shadow() { return shadow_; }
  void set_shadow(ShadowMap* shadow) { shadow_ = shadow; }
  void set_ascii_renderer(graphics::ascii::AsciiRenderer* renderer) {
    ascii_renderer_ = renderer;
  }
  bool paused() const { return paused_; }
  void setPaused(bool paused) {
    if (paused_ == paused) {
      return;
    }
    paused_ = paused;
    if (!paused_) {
      game_time_.synchronize();
      environment_time_.synchronize();
      camera_time_.synchronize();
    }
  }

  ShaderManager* shader_manager();

  GLFWwindow* window() const { return window_; }
  void set_window(GLFWwindow* window) { window_ = window; }

  virtual void keyAction(int key, int scancode, int action, int mods) override {
    if (action == GLFW_PRESS) {
      switch (key) {
        case GLFW_KEY_F1:
          game_time_.toggle();
          break;
        case GLFW_KEY_F2:
          environment_time_.toggle();
          break;
        case GLFW_KEY_F3:
          if (ascii_renderer_) {
            ascii_renderer_->setEnabled(!ascii_renderer_->enabled());
          }
          break;
        default:
          break;
      }
    }
  }

  virtual void turn() {
    if (physics_step_in_flight_) {
      physics_finished_.waitOne();
      physics_step_in_flight_ = false;
    }
    if (!paused_) {
      updateAll();
      physics_can_run_.set();
      physics_step_in_flight_ = true;
    }
    shadowRenderAll();
    if (camera_ && ascii_renderer_ && ascii_renderer_->enabled()) {
      ascii_renderer_->beginScene();
      renderAll();
      ascii_renderer_->renderFrame(*camera_);
    } else {
      renderAll();
    }
    render2DAll();
  }

  virtual void mouseScrolledAll(double xoffset, double yoffset) override {
    if (!paused_) {
      GameObject::mouseScrolledAll(xoffset, yoffset);
    }
  }

 protected:
  // Bullet classes
  std::unique_ptr<btCollisionConfiguration> collision_config_;
  std::unique_ptr<btDispatcher> dispatcher_;
  std::unique_ptr<btBroadphaseInterface> broadphase_;
  std::unique_ptr<btConstraintSolver> solver_;
  std::unique_ptr<btDynamicsWorld> world_;

  // physics thread data
  AutoResetEvent physics_can_run_{false}, physics_finished_{true};
  bool physics_thread_should_quit_;
  std::thread physics_thread_;
  bool physics_step_in_flight_;
  bool paused_;

  // Own data
  Camera* camera_;
  ShadowMap* shadow_;
  graphics::ascii::AsciiRenderer* ascii_renderer_;
  Timer game_time_, environment_time_, camera_time_;
  GLFWwindow* window_;

  virtual void updateAll() override {
    game_time_.tick();
    environment_time_.tick();
    camera_time_.tick();

    GameObject::updateAll();
  }

  virtual void shadowRenderAll() override {
    if (camera_ && shadow_) {
      shadow_->begin(); {
        GameObject::shadowRenderAll();
      } shadow_->end();
    }
  }

  virtual void renderAll() override {
    if (camera_) { GameObject::renderAll(); }
  }

  virtual void render2DAll() override {
    gl::TemporarySet capabilities{{{gl::kBlend, true},
                                   {gl::kCullFace, false},
                                   {gl::kDepthTest, false}}};
    gl::BlendFunc(gl::kSrcAlpha, gl::kOneMinusSrcAlpha);

    GameObject::render2DAll();
  }

  virtual void updatePhysics() {
    if (world_) {
      world_->stepSimulation(game_time().dt, 0);
    }
  }
};

}  // namespace engine


#endif
