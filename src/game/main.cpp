#include "engine/core/game_engine.h"
#include "scenes/main_scene.h"
#include "scenes/gui_test_scene.h"
#include "scenes/bullet_basics_scene.h"
// #include "scenes/bullet_height_field_scene.h"

#include <chrono>
#include <thread>
#include <iostream>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdexcept>
#include <string>
#include <vector>

static void ConfigurePortableWindowsRuntime() {
  std::vector<wchar_t> executable_path(32768);
  const DWORD path_length = GetModuleFileNameW(
      nullptr, &executable_path[0],
      static_cast<DWORD>(executable_path.size()));
  if (path_length == 0 || path_length >= executable_path.size()) {
    throw std::runtime_error("Unable to resolve the Game.exe path.");
  }

  std::wstring executable_directory(&executable_path[0], path_length);
  const size_t separator = executable_directory.find_last_of(L"\\/");
  if (separator == std::wstring::npos) {
    throw std::runtime_error("Game.exe has no parent directory.");
  }
  executable_directory.resize(separator);

  if (!SetCurrentDirectoryW(executable_directory.c_str())) {
    throw std::runtime_error("Unable to set the game directory as working directory.");
  }

  const std::wstring image_magick_directory =
      executable_directory + L"\\ImageMagick";
  const DWORD attributes = GetFileAttributesW(image_magick_directory.c_str());
  if (attributes == INVALID_FILE_ATTRIBUTES ||
      !(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
    return;
  }

  const std::wstring module_directory =
      image_magick_directory + L"\\modules";
  const std::wstring config_directory =
      image_magick_directory + L"\\config";
  const std::wstring configure_path =
      config_directory + L";" + image_magick_directory + L"\\etc";
  if (_wputenv_s(L"MAGICK_HOME", image_magick_directory.c_str()) != 0 ||
      _wputenv_s(L"MAGICK_CODER_MODULE_PATH",
                 (module_directory + L"\\coders").c_str()) != 0 ||
      _wputenv_s(L"MAGICK_FILTER_MODULE_PATH",
                 (module_directory + L"\\filters").c_str()) != 0 ||
      _wputenv_s(L"MAGICK_CONFIGURE_PATH", configure_path.c_str()) != 0) {
    throw std::runtime_error("Unable to configure the bundled ImageMagick runtime.");
  }
}
#endif

using engine::GameEngine;

int main(int argc, char* argv[]) {
#ifdef _WIN32
  try {
    ConfigurePortableWindowsRuntime();
  } catch (const std::exception& err) {
    std::cerr << err.what() << std::endl;
    return 1;
  }
#endif

  try {
    GameEngine::InitContext();
    GameEngine::LoadScene<MainScene>();
    std::this_thread::sleep_for(std::chrono::seconds(5)); // esperar pa que la cpu y gpu calienten bro relajate
    
    // GameEngine::LoadScene<GuiTestScene>();
    // GameEngine::LoadScene<BulletHeightFieldScene>();
    // GameEngine::LoadScene<BulletBasicsScene>();

    GameEngine::Run();
  } catch(const std::exception& err) {
    std::cerr << err.what();
    GameEngine::Destroy();
    std::terminate();
  }
}
