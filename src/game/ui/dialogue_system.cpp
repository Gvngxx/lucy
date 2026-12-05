#include "engine/config/oglwrap_config.h"

#include "game/ui/dialogue_system.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <GLFW/glfw3.h>

#include "engine/core/game_engine.h"
#include "engine/core/scene.h"
#include "engine/gui/box.h"

DialogueSystem::Line DialogueSystem::Line::Choice(
    const Line& question, const std::vector<Line>& yes_branch,
    const std::vector<Line>& no_branch) {
  Line line = question;
  line.choice = true;
  line.yes_branch = yes_branch;
  line.no_branch = no_branch;
  return line;
}

DialogueSystem::DialogueSystem(engine::GameObject* parent)
    : engine::GameObject(parent)
    , bubble_(nullptr)
    , tail_large_(nullptr)
    , tail_small_(nullptr)
    , player_(nullptr)
    , npc_(nullptr)
    , conversation_()
    , active_conversation_()
    , line_index_(0)
    , language_(Language::English)
    , active_(false)
    , awaiting_choice_(false)
    , choice_callback_() {
  engine::gui::BoxParams params;
  params.center = glm::vec2(0.0f);
  params.extent = glm::vec2(0.16f, 0.075f);
  params.bg_color = glm::vec4(0.16f, 0.065f, 0.23f, 1.0f);
  params.border_color = glm::vec4(0.88f, 0.48f, 1.0f, 1.0f);
  params.border_width = 2.5f;
  params.roundness = 22.0f;
  params.label_pos = glm::vec2(0.0f);
  params.label_font = engine::gui::Font(
      "src/res/fonts/VeraMoBd.ttf", 17, glm::vec4(0.98f, 0.94f, 1.0f, 1.0f),
      engine::gui::Font::HorizontalAlignment::kCenter,
      engine::gui::Font::VerticalAlignment::kCenter);
  bubble_ = addComponent<engine::gui::Box>(params);
  bubble_->set_text(L" ");
  bubble_->set_opacity(0.0f);

  engine::gui::BoxParams tail_params;
  tail_params.center = glm::vec2(0.0f);
  tail_params.extent = glm::vec2(0.011f);
  tail_params.bg_color = params.bg_color;
  tail_params.border_color = params.border_color;
  tail_params.border_width = 1.5f;
  tail_params.roundness = 6.0f;
  tail_large_ = addComponent<engine::gui::Box>(tail_params);
  tail_large_->set_opacity(0.0f);
  tail_params.extent = glm::vec2(0.007f);
  tail_params.border_width = 1.0f;
  tail_params.roundness = 4.0f;
  tail_small_ = addComponent<engine::gui::Box>(tail_params);
  tail_small_->set_opacity(0.0f);

}

void DialogueSystem::setLanguage(Language language) {
  language_ = language;
  if (active_) {
    showCurrentLine();
  }
}

void DialogueSystem::toggleLanguage() {
  switch (language_) {
    case Language::English:
      setLanguage(Language::Spanish);
      break;
    case Language::Spanish:
      setLanguage(Language::Português);
      break;
    case Language::Português:
      setLanguage(Language::English);
      break;
  }
}

bool DialogueSystem::setConversation(std::vector<Line> lines) {
  if (active_ || lines.empty() || !validateLines(lines)) {
    return false;
  }
  conversation_ = std::move(lines);
  line_index_ = 0;
  return true;
}

bool DialogueSystem::setSilviaConversation(bool player_has_key,
                                           bool first_meeting,
                                           bool silvia_has_key,
                                           bool player_has_space) {
  if (first_meeting) {
    return setConversation({
        Line(Speaker::Player, L"Oi, como você se chama?",
             L"Hi, whats your name?", L"Hola, ¿cómo te llamas?"),
        Line(Speaker::Silvia, L"Sou sua namorada não se lembra de mim?",
             L"Im ur gf... Dont u remember me dummy?",
             L"Soy tu novia... No te acuerdas de mí ;("),
        Line(Speaker::Player, L"Desculpe meu amor, estava distraído",
             L"My fault shawty I was spaced out.",
             L"Perdona mi amor, estaba distraído"),
        Line(Speaker::Silvia, L"Tudo bem, meu amor.",
             L"Its all right, love.",
             L"Está bien, mi amor."),
    });
  }

  const std::vector<Line> greeting{
      Line(Speaker::Player, L"O que você está fazendo?", L"Wyd babe?",
           L"Klk reina."),
      Line(Speaker::Silvia, L"Tentando abrir a porta!", L"Trying to open the door!",
           L"¡Intentando abrir la puerta!"),
  };
  if (player_has_key) {
    return setConversation(greeting);
  }
  if (silvia_has_key && player_has_space) {
    std::vector<Line> lines = greeting;
    lines.push_back(Line::Choice(
        Line(Speaker::Silvia, 
             L"Você me ajuda a abrir a porta? (Y ou N)",
             L"Will u help me open the door? (Y or N)",
             L"¿Me ayudas a abrir la puerta? (Y o N)"),
        {
            Line(Speaker::Player, 
                 L"Sim", 
                 L"Yes",
                 L"Sí"),
            Line(Speaker::Silvia, 
                 L"Aqui está a chave.",
                 L"Heres the key.",
                 L"Aquí tienes la llave."),
            Line(Speaker::Player, 
                 L"Obrigado, meu amor.",
                 L"Thank you, love.", 
                 L"Gracias, mi amor."),
        },
        {
            Line(Speaker::Player, 
                 L"Agora não, obrigado.",
                 L"Not rn, thanks.", 
                 L"Ahora nel, gracias."),
        }));
    return setConversation(std::move(lines));
  }
  if (silvia_has_key && !player_has_space) {
    std::vector<Line> lines = greeting;
    lines.push_back(Line(Speaker::Silvia, 
                         L"Seus bolsos estão cheios.",
                         L"Your pockets are full.",
                         L"Tienes los bolsillos llenos."));
    return setConversation(std::move(lines));
  }
  return setConversation({
      greeting[0], greeting[1],
      Line(Speaker::Silvia, 
           L"Não encontrei a chave ainda.",
           L"I haven't found the key yet.",
           L"Todavía no he encontrado la llave."),
  });
}

bool DialogueSystem::validateLines(const std::vector<Line>& lines) {
  for (const Line& line : lines) {
    if (line.choice &&
        (line.yes_branch.empty() || line.no_branch.empty() ||
         !validateLines(line.yes_branch) || !validateLines(line.no_branch))) {
      return false;
    }
    if (!line.choice && (!line.yes_branch.empty() || !line.no_branch.empty())) {
      return false;
    }
  }
  return true;
}

void DialogueSystem::startConversation(const engine::Transform* player,
                                       const engine::Transform* Silvia) {
  if (!player || !Silvia || conversation_.empty()) {
    return;
  }
  player_ = player;
  npc_ = Silvia;
  active_conversation_ = conversation_;
  line_index_ = 0;
  active_ = true;
  awaiting_choice_ = false;
  showCurrentLine();
}

bool DialogueSystem::advance() {
  if (!active_) {
    return false;
  }
  if (awaiting_choice_) {
    return true;
  }
  if (++line_index_ >= active_conversation_.size()) {
    endConversation();
    return false;
  }
  showCurrentLine();
  return true;
}

bool DialogueSystem::choose(bool yes) {
  if (!active_ || !awaiting_choice_ ||
      line_index_ >= active_conversation_.size()) {
    return false;
  }

  const Line& choice = active_conversation_[line_index_];
  const std::vector<Line> branch = yes ? choice.yes_branch : choice.no_branch;
  if (choice_callback_) {
    choice_callback_(yes);
    choice_callback_ = ChoiceCallback();
  }
  active_conversation_.erase(active_conversation_.begin() + line_index_);
  active_conversation_.insert(active_conversation_.begin() + line_index_,
                              branch.begin(), branch.end());
  awaiting_choice_ = false;
  if (line_index_ >= active_conversation_.size()) {
    endConversation();
    return true;
  }
  showCurrentLine();
  return true;
}

void DialogueSystem::endConversation() {
  active_ = false;
  awaiting_choice_ = false;
  player_ = nullptr;
  npc_ = nullptr;
  active_conversation_.clear();
  bubble_->set_opacity(0.0f);
  tail_large_->set_opacity(0.0f);
  tail_small_->set_opacity(0.0f);
}

void DialogueSystem::showCurrentLine() {
  const Line& line = active_conversation_[line_index_];
  const std::wstring& text =
      language_ == Language::Português ? line.português
      : language_ == Language::English ? line.english
                                       : line.spanish;
  bubble_->set_text(text);
  const float extent_x = std::max(
      0.16f, std::min(0.30f, static_cast<float>(text.size()) * 0.0065f +
                                 0.035f));
  bubble_->set_extent(glm::vec2(extent_x, 0.075f));
  bubble_->set_opacity(1.0f);
  awaiting_choice_ = line.choice;
}

void DialogueSystem::update() {
  if (!active_) {
    return;
  }

  const Line& line = active_conversation_[line_index_];
  const engine::Transform* speaker =
      line.speaker == Speaker::Player ? player_ : npc_;
  if (!speaker || !scene_->camera()) {
    bubble_->set_opacity(0.0f);
    tail_large_->set_opacity(0.0f);
    tail_small_->set_opacity(0.0f);
    return;
  }

  const float head_height =
      line.speaker == Speaker::Player ? 2.8f : 3.1f;
  const glm::vec3 head_position =
      speaker->pos() + glm::vec3(0.0f, head_height, 0.0f);
  const glm::vec4 clip_position =
      scene_->camera()->projectionMatrix() *
      scene_->camera()->cameraMatrix() * glm::vec4(head_position, 1.0f);
  if (clip_position.w <= 0.001f || clip_position.z < -clip_position.w ||
      clip_position.z > clip_position.w) {
    bubble_->set_opacity(0.0f);
    tail_large_->set_opacity(0.0f);
    tail_small_->set_opacity(0.0f);
    return;
  }

  const glm::vec3 ndc = glm::vec3(clip_position) / clip_position.w;
  if (std::abs(ndc.x) > 1.2f || std::abs(ndc.y) > 1.2f) {
    bubble_->set_opacity(0.0f);
    tail_large_->set_opacity(0.0f);
    tail_small_->set_opacity(0.0f);
    return;
  }

  int width = 0;
  int height = 0;
  glfwGetWindowSize(scene_->window(), &width, &height);
  if (width <= 0 || height <= 0) {
    bubble_->set_opacity(0.0f);
    tail_large_->set_opacity(0.0f);
    tail_small_->set_opacity(0.0f);
    return;
  }

  const glm::vec2 center(
      glm::clamp(ndc.x, -0.75f, 0.75f),
      glm::clamp(ndc.y + 0.13f, -0.85f, 0.87f));
  bubble_->set_position(center);
  tail_large_->set_position(center + glm::vec2(0.0f, -0.081f));
  tail_small_->set_position(center + glm::vec2(0.0f, -0.116f));
  bubble_->set_label_position(glm::vec2(
      center.x * static_cast<float>(width) * 0.5f,
      center.y * static_cast<float>(height) * 0.5f));
  bubble_->set_opacity(1.0f);
  tail_large_->set_opacity(1.0f);
  tail_small_->set_opacity(1.0f);
}
