#ifndef LOD_GAME_CHARACTERS_NPC_NPC_INVENTORY_H_
#define LOD_GAME_CHARACTERS_NPC_NPC_INVENTORY_H_

#include <array>
#include <string>

class NpcInventory {
 public:
  bool addItem(const std::wstring& item) {
    if (item.empty()) {
      return false;
    }
    for (std::wstring& pocket : pockets_) {
      if (pocket.empty()) {
        pocket = item;
        return true;
      }
    }
    return false;
  }

  bool containsItem(const std::wstring& item) const {
    for (const std::wstring& pocket : pockets_) {
      if (pocket == item) {
        return true;
      }
    }
    return false;
  }

  bool takeItem(const std::wstring& item, std::wstring* result) {
    if (!result) {
      return false;
    }
    for (std::wstring& pocket : pockets_) {
      if (pocket == item) {
        *result = pocket;
        pocket.clear();
        return true;
      }
    }
    return false;
  }

 private:
  std::array<std::wstring, 2> pockets_{};
};

#endif  // LOD_GAME_CHARACTERS_NPC_NPC_INVENTORY_H_
