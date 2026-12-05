#include "engine/config/oglwrap_config.h"

#include "game/ui/inventory_overlay.h"

#include <utility>

#include "engine/core/game_engine.h"
#include "engine/gui/box.h"
#include "engine/gui/label.h"

InventoryOverlay::InventoryOverlay(engine::GameObject* parent)
    : engine::GameObject(parent)
    , panel_(nullptr)
    , title_(nullptr)
    , pocket_labels_{nullptr, nullptr}
    , hint_(nullptr)
    , pockets_{}
    , open_(false) {
  engine::gui::BoxParams params;
  params.center = glm::vec2(0.0f);
  params.extent = glm::vec2(0.31f, 0.34f);
  params.bg_color = glm::vec4(0.08f, 0.065f, 0.05f, 0.96f);
  params.border_color = glm::vec4(0.62f, 0.48f, 0.31f, 1.0f);
  params.border_width = 2.0f;
  params.roundness = 10.0f;
  panel_ = addComponent<engine::gui::Box>(params);

  const engine::gui::Font title_font(
      "src/res/fonts/VeraMoBd.ttf", 24, glm::vec4(0.96f, 0.83f, 0.61f, 1.0f),
      engine::gui::Font::HorizontalAlignment::kCenter,
      engine::gui::Font::VerticalAlignment::kCenter);
  const engine::gui::Font pocket_font(
      "src/res/fonts/VeraMoBd.ttf", 18, glm::vec4(0.94f, 0.92f, 0.86f, 1.0f),
      engine::gui::Font::HorizontalAlignment::kCenter,
      engine::gui::Font::VerticalAlignment::kCenter);
  const engine::gui::Font hint_font(
      "src/res/fonts/VeraMoBd.ttf", 14, glm::vec4(0.72f, 0.68f, 0.61f, 1.0f),
      engine::gui::Font::HorizontalAlignment::kCenter,
      engine::gui::Font::VerticalAlignment::kCenter);

  title_ = addComponent<engine::gui::Label>(
      L"POCKETS", glm::vec2(0.0f), title_font);
  pocket_labels_[0] = addComponent<engine::gui::Label>(
      L"", glm::vec2(0.0f), pocket_font);
  pocket_labels_[1] = addComponent<engine::gui::Label>(
      L"", glm::vec2(0.0f), pocket_font);
  hint_ = addComponent<engine::gui::Label>(
      L"HOLD LALT | LALT+1/2 MOVE | LALT+Q DROP RIGHT",
      glm::vec2(0.0f), hint_font);

  const glm::vec2 window_size = engine::GameEngine::window_size();
  screenResized(static_cast<size_t>(window_size.x),
                static_cast<size_t>(window_size.y));
  updateLabels();
}

bool InventoryOverlay::addItem(const std::wstring& item) {
  if (item.empty()) {
    return false;
  }
  for (std::wstring& pocket : pockets_) {
    if (pocket.empty()) {
      pocket = item;
      updateLabels();
      return true;
    }
  }
  return false;
}

bool InventoryOverlay::hasSpace() const {
  for (const std::wstring& pocket : pockets_) {
    if (pocket.empty()) {
      return true;
    }
  }
  return false;
}

bool InventoryOverlay::containsItem(const std::wstring& item) const {
  for (const std::wstring& pocket : pockets_) {
    if (pocket == item) {
      return true;
    }
  }
  return false;
}

bool InventoryOverlay::moveItemBetweenPockets(size_t source,
                                             size_t destination) {
  if (source >= pockets_.size() || destination >= pockets_.size() ||
      source == destination || pockets_[source].empty()) {
    return false;
  }
  std::swap(pockets_[source], pockets_[destination]);
  updateLabels();
  return true;
}

bool InventoryOverlay::takeItemFromPocket(size_t pocket,
                                          std::wstring* item) {
  if (!item || pocket >= pockets_.size() || pockets_[pocket].empty()) {
    return false;
  }
  *item = pockets_[pocket];
  pockets_[pocket].clear();
  updateLabels();
  return true;
}

void InventoryOverlay::render2DAll() {
  if (open_) {
    GameObject::render2DAll();
  }
}

void InventoryOverlay::screenResized(size_t width, size_t height) {
  const float half_height = static_cast<float>(height) * 0.5f;
  title_->set_position(glm::vec2(0.0f, half_height * 0.24f));
  pocket_labels_[0]->set_position(glm::vec2(0.0f, half_height * 0.06f));
  pocket_labels_[1]->set_position(glm::vec2(0.0f, -half_height * 0.08f));
  hint_->set_position(glm::vec2(0.0f, -half_height * 0.25f));
}

void InventoryOverlay::updateLabels() {
  for (size_t i = 0; i < pockets_.size(); ++i) {
    const std::wstring pocket_name =
        i == 0 ? L"LEFT POCKET: " : L"RIGHT POCKET: ";
    pocket_labels_[i]->set_text(
        pocket_name + (pockets_[i].empty() ? L"Empty" : pockets_[i]));
  }
}
