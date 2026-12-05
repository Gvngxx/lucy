#ifndef LOD_GAME_RENDERING_SCREEN_FADE_H_
#define LOD_GAME_RENDERING_SCREEN_FADE_H_

#include <functional>

#include "engine/core/game_object.h"

namespace engine {
namespace gui {
class Box;
}
}

class ScreenFade : public engine::GameObject {
 public:
  explicit ScreenFade(engine::GameObject* parent);

  void fadeIn(float duration);
  void fadeOut(float duration, std::function<void()> completed);
  virtual void update() override;
  virtual void render2DAll() override;

 private:
  engine::gui::Box* overlay_;
  std::function<void()> completed_;
  float alpha_;
  float start_alpha_;
  float target_alpha_;
  float duration_;
  float elapsed_;
  bool active_;

  void begin(float target, float duration,
             std::function<void()> completed);
};

#endif  // LOD_GAME_RENDERING_SCREEN_FADE_H_
