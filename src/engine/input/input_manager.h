#ifndef ENGINE_INPUT_INPUT_MANAGER_H_
#define ENGINE_INPUT_INPUT_MANAGER_H_

#include <glm/glm.hpp>

namespace engine {

class InputManager {
 public:
  static bool Initialize();
  static void Shutdown();
  static void Update();

  static glm::vec2 movement();
  static glm::vec2 camera();
  static bool runPressed();
  static bool jumpPressed();

 private:
  struct State;
  static State& state();
};

}  // namespace engine

#endif  // ENGINE_INPUT_INPUT_MANAGER_H_
