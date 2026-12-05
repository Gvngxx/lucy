#ifndef LOD_GAME_WORLD_NEIGHBORHOOD_H_
#define LOD_GAME_WORLD_NEIGHBORHOOD_H_

#include <vector>

#include "engine/core/game_object.h"
#include "engine/graphics/grass_renderer.h"
#include "engine/terrain/height_map_interface.h"

namespace engine {
namespace mesh {
class StaticModelBatch;
}
}

class Neighborhood : public engine::GameObject {
 public:
  Neighborhood(GameObject* parent,
               const engine::HeightMapInterface& height_map,
               const glm::vec2& center);
  void setGrassFocus(engine::Transform* focus) { grass_->setFocus(focus); }
  gl::Texture2D& footprintTexture() { return grass_->footprintTexture(); }
  bool findDoor(const glm::vec3& point, float radius,
                glm::vec3* door_position) const;

 private:
  engine::mesh::StaticModelBatch* models_;
  engine::graphics::GrassRenderer* grass_;
  std::vector<glm::vec3> door_positions_;
};

#endif  // LOD_GAME_WORLD_NEIGHBORHOOD_H_
