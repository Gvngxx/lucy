#ifndef LOD_GAME_UI_DIALOGUE_SYSTEM_H_
#define LOD_GAME_UI_DIALOGUE_SYSTEM_H_

#include <cstddef>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "engine/core/game_object.h"

namespace engine {
namespace gui {
class Box;
}
}

class DialogueSystem : public engine::GameObject {
 public:
  using ChoiceCallback = std::function<void(bool)>;
  enum class Language {
    Português,
    English,
    Spanish,
  };

  enum class Speaker {
    Player,
    Silvia,
  };

  struct Line {
    Line()
        : speaker(Speaker::Player), choice(false) {}
    Line(Speaker line_speaker, const std::wstring& portuguese_text,
         const std::wstring& english_text, const std::wstring& spanish_text)
        : speaker(line_speaker)
        , português(portuguese_text)
        , english(english_text)
        , spanish(spanish_text)
        , choice(false) {}

    static Line Choice(const Line& question,
                       const std::vector<Line>& yes_branch,
                       const std::vector<Line>& no_branch);

    Speaker speaker;
    std::wstring português;
    std::wstring english;
    std::wstring spanish;
    bool choice;
    std::vector<Line> yes_branch;
    std::vector<Line> no_branch;
  };

  explicit DialogueSystem(engine::GameObject* parent);

  bool active() const { return active_; }
  Language language() const { return language_; }
  void setLanguage(Language language);
  void toggleLanguage();
  bool setConversation(std::vector<Line> lines);
  bool setSilviaConversation(bool player_has_key, bool first_meeting,
                             bool silvia_has_key, bool player_has_space);
  void setChoiceCallback(ChoiceCallback callback) {
    choice_callback_ = std::move(callback);
  }
  bool awaitingChoice() const { return awaiting_choice_; }
  bool choose(bool yes);
  void startConversation(const engine::Transform* player,
                         const engine::Transform* Silvia);
  bool advance();
  void endConversation();

  virtual void update() override;

 private:
  engine::gui::Box* bubble_;
  engine::gui::Box* tail_large_;
  engine::gui::Box* tail_small_;
  const engine::Transform* player_;
  const engine::Transform* npc_;
  std::vector<Line> conversation_;
  std::vector<Line> active_conversation_;
  std::size_t line_index_;
  Language language_;
  bool active_;
  bool awaiting_choice_;
  ChoiceCallback choice_callback_;

  static bool validateLines(const std::vector<Line>& lines);
  void showCurrentLine();
};

#endif  // LOD_GAME_UI_DIALOGUE_SYSTEM_H_
