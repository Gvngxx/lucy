#ifndef ENGINE_GRAPHICS_WEATHER_H_
#define ENGINE_GRAPHICS_WEATHER_H_

#include <algorithm>
#include <cmath>

namespace engine {
namespace graphics {

constexpr double kGameDaySeconds = 24.0 * 60.0;

inline float GameHour(double elapsed_seconds) {
  double day_seconds = std::fmod(std::max(0.0, elapsed_seconds),
                                 kGameDaySeconds);
  if (day_seconds < 0.0) {
    day_seconds += kGameDaySeconds;
  }
  return static_cast<float>(std::fmod(6.0 + day_seconds / 60.0, 24.0));
}

inline float SmoothRange(float value, float start, float end) {
  const float t = std::clamp((value - start) / (end - start), 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

inline float SnowCoverAmount(double elapsed_seconds) {
  const float hour = GameHour(elapsed_seconds);
  const float accumulation = SmoothRange(hour, 8.0f, 14.0f);
  const float melt = SmoothRange(hour, 16.0f, 18.0f);
  return 0.78f * accumulation * (1.0f - melt);
}

inline float SnowfallAmount(double elapsed_seconds) {
  const float hour = GameHour(elapsed_seconds);
  return SmoothRange(hour, 7.5f, 8.0f) *
         (1.0f - SmoothRange(hour, 15.0f, 16.0f));
}

inline float NightAmount(double elapsed_seconds) {
  const float hour = GameHour(elapsed_seconds);
  if (hour >= 17.0f) {
    return SmoothRange(hour, 17.0f, 20.0f);
  }
  if (hour < 6.0f) {
    return 1.0f - SmoothRange(hour, 4.0f, 6.0f);
  }
  return 0.0f;
}

inline float NightFogAmount(double elapsed_seconds) {
  return NightAmount(elapsed_seconds);
}

}  // namespace graphics
}  // namespace engine

#endif  // ENGINE_GRAPHICS_WEATHER_H_
