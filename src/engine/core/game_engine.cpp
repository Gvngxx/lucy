#include "engine/core/game_engine.h"

#include <cstdlib>
#include <string>
#include <GLFW/glfw3.h>
#include "oglwrap/smart_enums.h"

#include "engine/config/oglwrap_config.h"

static double last_debug_time = 0;
static void PrintDebugText(const std::string& str) {
  std::cout << str << ": ";
}

static void PrintDebugTime() {
  double curr_time = glfwGetTime();
  std::cout << curr_time - last_debug_time << " ms" << std::endl;
  last_debug_time = curr_time;
}

static void GlInit() {
  gl::ClearColor(0.52f, 0.72f, 0.90f, 1.0f);
  gl::Enable(gl::kDepthTest);
  gl::Hint(gl::kTextureCompressionHint, gl::kFastest);
}

namespace engine {

Scene *GameEngine::scene_ = nullptr;
Scene *GameEngine::new_scene_ = nullptr;
GLFWwindow *GameEngine::window_ = nullptr;
ShaderManager *GameEngine::shader_manager_ = new ShaderManager{};
bool GameEngine::remote_mouse_mode_ = false;
glm::dvec2 GameEngine::mouse_delta_(0.0);
bool GameEngine::persistent_mouse_capture_ = false;

void GameEngine::InitContext() {
  PrintDebugText("Creating the OpenGL context");
    const char* remote_mouse_mode = std::getenv("LOD_VNC_RELATIVE_MOUSE");
    remote_mouse_mode_ = remote_mouse_mode &&
                         std::string(remote_mouse_mode) == "1";
    glfwSetErrorCallback(ErrorCallback);

    if (!glfwInit()) {
      std::terminate();
    }

    InputManager::Initialize();

    // Window creation
    GLFWmonitor *monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode *vidmode = glfwGetVideoMode(monitor);
#if ENGINE_NO_FULLSCREEN
    window_ = glfwCreateWindow(vidmode->width, vidmode->height,
                               "Greyhaven", nullptr, nullptr);
#else
    window_ = glfwCreateWindow(vidmode->width, vidmode->height,
                               "Greyhaven", monitor, nullptr);
#endif

    if (!window_) {
      std::cerr << "FATAL: Couldn't create a glfw window. Aborting now." << std::endl;
      glfwTerminate();
      std::terminate();
    }
  PrintDebugTime();

  // Check the created OpenGL context's version
  int ogl_major_version = glfwGetWindowAttrib(window_, GLFW_CONTEXT_VERSION_MAJOR);
  int ogl_minor_version = glfwGetWindowAttrib(window_, GLFW_CONTEXT_VERSION_MINOR);
  std::cout << " - OpenGL version: "  << ogl_major_version << '.' << ogl_minor_version << std::endl;
  int width, height;
  glfwGetFramebufferSize(window_, &width, &height);
  std::cout << " - Resolution: "  << width << " x " << height << std::endl;

  if (ogl_major_version < 2 || (ogl_major_version == 2 && ogl_minor_version < 1)) {
    std::cerr << "At least OpenGL version 2.1 is required to run this program\n";
    std::terminate();
  }

  glfwMakeContextCurrent(window_);

  // GLEW init
  glewExperimental = GL_TRUE;
  GLenum err = glewInit();
  if (err != GLEW_OK) {
    std::cerr << "GlewInit error: " << glewGetErrorString(err) << std::endl;
    std::terminate();
  }
  gl::GetError();

  // No V-sync needed.
  glfwSwapInterval(0);

  GlInit();

  glfwSetKeyCallback(window_, KeyCallback);
  glfwSetCharCallback(window_, CharCallback);
  glfwSetFramebufferSizeCallback(window_, ScreenResizeCallback);
  glfwSetScrollCallback(window_, MouseScrolledCallback);
  glfwSetMouseButtonCallback(window_, MouseButtonPressed);
  glfwSetCursorPosCallback(window_, MouseMoved);
}

void GameEngine::Run() {
  while (!glfwWindowShouldClose(window_)) {
    if (new_scene_) {
      delete scene_;
      scene_ = new_scene_;
      new_scene_ = nullptr;
    }
    InputManager::Update();
    gl::Clear().Color().Depth();
    scene_->turn();

    glfwSwapBuffers(window_);
    glfwPollEvents();
  }

  Destroy();
}

void GameEngine::KeyCallback(GLFWwindow* window, int key, int scancode,
                             int action, int mods) {
  if (!scene_) {
    return;
  }
  if (action == GLFW_PRESS) {
    switch (key) {
      case GLFW_KEY_ESCAPE:
        break;
      case GLFW_KEY_LEFT_ALT:
      case GLFW_KEY_RIGHT_ALT:
      case GLFW_KEY_F11: {
        if (!scene_->camera() ||
            !scene_->camera()->requires_mouse_capture()) {
          break;
        }
        const bool capture =
            glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED;
        glfwSetInputMode(window, GLFW_CURSOR,
            capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
        persistent_mouse_capture_ = capture;
        mouse_delta_ = glm::dvec2(0.0);
        if (capture) {
          int width, height;
          glfwGetWindowSize(window, &width, &height);
          glfwSetCursorPos(window, width / 2.0, height / 2.0);
        }
        std::cout << (capture ? "Mouse captured; camera control enabled."
                              : "Mouse released; camera input paused.")
                  << std::endl;
      } break;
      default:
        break;
    }
  }

  scene_->keyActionAll(key, scancode, action, mods);
}

void GameEngine::MouseButtonPressed(GLFWwindow* window, int button,
                                    int action, int mods) {
  if (!scene_) {
    return;
  }
  if (button == GLFW_MOUSE_BUTTON_RIGHT && scene_->camera() &&
      scene_->camera()->requires_mouse_capture()) {
    if (action == GLFW_PRESS) {
      if (!persistent_mouse_capture_) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        mouse_delta_ = glm::dvec2(0.0);
        int width, height;
        glfwGetWindowSize(window, &width, &height);
        glfwSetCursorPos(window, width / 2.0, height / 2.0);
      }
    } else if (action == GLFW_RELEASE) {
      if (!persistent_mouse_capture_) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        mouse_delta_ = glm::dvec2(0.0);
      }
    }
  }

  scene_->mouseButtonPressedAll(button, action, mods);
}

void GameEngine::MouseMoved(GLFWwindow* window, double xpos, double ypos) {
  if (!scene_) {
    return;
  }
  if (remote_mouse_mode_ &&
      glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED) {
    int width, height;
    glfwGetWindowSize(window, &width, &height);
    const double center_x = width / 2.0;
    const double center_y = height / 2.0;
    mouse_delta_.x += xpos - center_x;
    mouse_delta_.y += ypos - center_y;
    glfwSetCursorPos(window, center_x, center_y);
  }

  scene_->mouseMovedAll(xpos, ypos);
}

}  // namespace engine
