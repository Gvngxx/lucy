#ifndef LOD_VERSION_DISPLAY_H_
#define LOD_VERSION_DISPLAY_H_

#include "engine/core/scene.h"
#include "engine/core/game_object.h"
#include "engine/gui/label.h"

class verDisplay : public engine::GameObject {
 public:
  explicit verDisplay(engine::GameObject* parent)
      : engine::GameObject(parent), version() {
    label_ = addComponent<engine::gui::Label>(
        L"v", glm::vec2(0.0f),
        engine::gui::Font{
            "src/res/fonts/Vera.ttf", 18, glm::vec4(1.0f),
            engine::gui::Font::HorizontalAlignment::kLeft,
            engine::gui::Font::VerticalAlignment::kBottom});
    updateVersion();
  }

  ~verDisplay() {
    std::cout << "v" << version << std::endl;
  }

 private:
  engine::gui::Label *label_;
  std::string version;
  void updateVersion() {
    std::ifstream version_file("src/res/version.txt");
    if (!version_file.is_open()) {
      std::cerr << "Failed to open version file" << std::endl;
      return;
    }
    std::getline(version_file, version);
    label_->set_text(L"v" + std::wstring(version.begin(), version.end()));
  }

  virtual void screenResized(size_t width, size_t height) override {
    const float margin = 12.0f;
    label_->set_position(glm::vec2(
        -static_cast<float>(width) * 0.5f + margin,
        -static_cast<float>(height) * 0.49f + margin +
            label_->font_size() * 0.25f));
  }
};

#endif
