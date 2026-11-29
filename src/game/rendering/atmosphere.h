#ifndef LOD_GAME_RENDERING_ATMOSPHERE_H_
#define LOD_GAME_RENDERING_ATMOSPHERE_H_

namespace game {

inline bool& EchoVisionEnabled() {
  static bool enabled = false;
  return enabled;
}

}  // namespace game

#endif  // LOD_GAME_RENDERING_ATMOSPHERE_H_
