#ifndef LOD_GAME_UI_INVENTORY_OVERLAY_H_
#define LOD_GAME_UI_INVENTORY_OVERLAY_H_

#include <array>
#include <string>

#include "engine/core/game_object.h"

namespace engine {
namespace gui {
class Box;
class Label;
}
}

class InventoryOverlay : public engine::GameObject {
 public:
  explicit InventoryOverlay(engine::GameObject* parent);

  bool addItem(const std::wstring& item);
  bool hasSpace() const;
  bool containsItem(const std::wstring& item) const;
  bool moveItemBetweenPockets(size_t source, size_t destination);
  bool takeItemFromPocket(size_t pocket, std::wstring* item);
  bool isOpen() const { return open_; }
  void setOpen(bool open) { open_ = open; }

  virtual void render2DAll() override;
  virtual void screenResized(size_t width, size_t height) override;

 private:
  engine::gui::Box* panel_;
  engine::gui::Label* title_;
  std::array<engine::gui::Label*, 2> pocket_labels_;
  engine::gui::Label* hint_;
  std::array<std::wstring, 2> pockets_;
  bool open_;

  void updateLabels();
};

#endif  // LOD_GAME_UI_INVENTORY_OVERLAY_H_
