#include "engine/input/input_manager.h"

#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include <SDL.h>

#include <algorithm>
#include <cmath>
#include <iostream>

namespace engine {
namespace {

float NormalizeAxis(Sint16 value) {
  return value < 0 ? static_cast<float>(value) / 32768.0f
                   : static_cast<float>(value) / 32767.0f;
}

glm::vec2 ApplyDeadzone(const glm::vec2& value) {
  const float magnitude = glm::length(value);
  const float deadzone = 0.18f;
  if (magnitude <= deadzone) {
    return glm::vec2(0.0f);
  }

  const float scaled_magnitude =
      (std::min(magnitude, 1.0f) - deadzone) / (1.0f - deadzone);
  return value * (scaled_magnitude / magnitude);
}

const char* ControllerTypeName(SDL_GameControllerType type) {
  switch (type) {
    case SDL_CONTROLLER_TYPE_XBOX360:
      return "Xbox 360";
    case SDL_CONTROLLER_TYPE_XBOXONE:
      return "Xbox One/Series";
    case SDL_CONTROLLER_TYPE_PS4:
      return "PlayStation 4";
    case SDL_CONTROLLER_TYPE_PS5:
      return "PlayStation 5 DualSense";
    default:
      return "Game controller";
  }
}

void LogController(SDL_GameController* controller) {
  const char* name = SDL_GameControllerName(controller);
  std::cout << "Controller connected: "
            << ControllerTypeName(SDL_GameControllerGetType(controller));
  if (name && name[0]) {
    std::cout << " (" << name << ')';
  }
  std::cout << std::endl;
}

}  // namespace

struct InputManager::State {
  State()
      : controller(nullptr),
        initialized(false),
        last_joystick_count(-1),
        movement(0.0f),
        camera(0.0f),
        running(false),
        jump_pressed(false),
        previous_jump(false) {}

  SDL_GameController* controller;
  bool initialized;
  int last_joystick_count;
  glm::vec2 movement;
  glm::vec2 camera;
  bool running;
  bool jump_pressed;
  bool previous_jump;
};

InputManager::State& InputManager::state() {
  static State instance;
  return instance;
}

bool InputManager::Initialize() {
  State& input = state();
  if (input.initialized) {
    return true;
  }

  SDL_SetMainReady();
  if (SDL_Init(SDL_INIT_GAMECONTROLLER) != 0) {
    std::cerr << "Controller support unavailable: " << SDL_GetError()
              << std::endl;
    return false;
  }

  input.initialized = true;
  Update();
  return true;
}

void InputManager::Shutdown() {
  State& input = state();
  if (input.controller) {
    SDL_GameControllerClose(input.controller);
    input.controller = nullptr;
  }
  if (input.initialized) {
    SDL_QuitSubSystem(SDL_INIT_GAMECONTROLLER);
    input.initialized = false;
  }
  input.last_joystick_count = -1;
  input.movement = glm::vec2(0.0f);
  input.camera = glm::vec2(0.0f);
  input.running = false;
  input.jump_pressed = false;
  input.previous_jump = false;
}

void InputManager::Update() {
  State& input = state();
  if (!input.initialized) {
    return;
  }

  SDL_GameControllerUpdate();
  if (input.controller && !SDL_GameControllerGetAttached(input.controller)) {
    std::cout << "Controller disconnected." << std::endl;
    SDL_GameControllerClose(input.controller);
    input.controller = nullptr;
    input.last_joystick_count = -1;
    input.previous_jump = false;
  }

  const int joystick_count = SDL_NumJoysticks();
  if (!input.controller && joystick_count != input.last_joystick_count) {
    input.last_joystick_count = joystick_count;
    for (int index = 0; index < joystick_count; ++index) {
      if (!SDL_IsGameController(index)) {
        continue;
      }

      input.controller = SDL_GameControllerOpen(index);
      if (input.controller) {
        LogController(input.controller);
        break;
      }

      std::cerr << "Unable to open controller: " << SDL_GetError()
                << std::endl;
    }
  }

  input.movement = glm::vec2(0.0f);
  input.camera = glm::vec2(0.0f);
  input.running = false;
  input.jump_pressed = false;
  if (!input.controller) {
    return;
  }

  input.movement = ApplyDeadzone(glm::vec2(
      NormalizeAxis(SDL_GameControllerGetAxis(
          input.controller, SDL_CONTROLLER_AXIS_LEFTX)),
      -NormalizeAxis(SDL_GameControllerGetAxis(
          input.controller, SDL_CONTROLLER_AXIS_LEFTY))));
  input.camera = ApplyDeadzone(glm::vec2(
      NormalizeAxis(SDL_GameControllerGetAxis(
          input.controller, SDL_CONTROLLER_AXIS_RIGHTX)),
      NormalizeAxis(SDL_GameControllerGetAxis(
          input.controller, SDL_CONTROLLER_AXIS_RIGHTY))));
  input.running =
      SDL_GameControllerGetButton(input.controller,
                                  SDL_CONTROLLER_BUTTON_LEFTSTICK) != 0;

  const bool jump = SDL_GameControllerGetButton(
      input.controller, SDL_CONTROLLER_BUTTON_A) != 0;
  input.jump_pressed = jump && !input.previous_jump;
  input.previous_jump = jump;
}

glm::vec2 InputManager::movement() {
  return state().movement;
}

glm::vec2 InputManager::camera() {
  return state().camera;
}

bool InputManager::runPressed() {
  return state().running;
}

bool InputManager::jumpPressed() {
  return state().jump_pressed;
}

}  // namespace engine
