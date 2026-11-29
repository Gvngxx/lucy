

#include "engine/core/scene.h"
#include "engine/core/game_engine.h"

namespace engine {

Scene::Scene()
    : GameObject(nullptr)
    , physics_thread_should_quit_(false)
    , physics_thread_{[this](){
      while (true) {
        physics_can_run_.waitOne();
        if (physics_thread_should_quit_) { return; }
        updatePhysics();
        physics_finished_.set();
      }
    }}
    , physics_step_in_flight_(false)
    , paused_(false)
    , camera_(nullptr), shadow_(nullptr), ascii_renderer_(nullptr),
      window_(GameEngine::window()) {
  set_scene(this);
}

ShaderManager* Scene::shader_manager() {
  return GameEngine::shader_manager();
}


}  // namespace engine
