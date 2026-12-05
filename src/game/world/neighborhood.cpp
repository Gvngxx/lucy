#include "game/world/neighborhood.h"

#include <array>
#include <limits>
#include <string>

#include <btBulletDynamicsCommon.h>

#include "engine/mesh/static_model_batch.h"
#include "engine/physics/bullet_static_body.h"

namespace {

std::string ModelPath(const char* model_name) {
  static const std::string base =
      "src/res/terrain/neightborhood/Models/";
  return base + model_name + ".glb";
}

}  // namespace

Neighborhood::Neighborhood(GameObject* parent,
                           const engine::HeightMapInterface& height_map,
                           const glm::vec2& center)
    : engine::GameObject(parent)
    , models_(addComponent<engine::mesh::StaticModelBatch>(
          "src/res/terrain"))
    , grass_(addComponent<engine::graphics::GrassRenderer>(height_map))
    , door_positions_() {
  const auto place = [this, &height_map, &center](
                         const char* asset, float offset_x, float offset_z,
                         float yaw, const glm::vec3& scale) {
    const float x = center.x + offset_x;
    const float z = center.y + offset_z;
    const float y = static_cast<float>(height_map.heightAt(x, z));
    return models_->addInstance(ModelPath(asset), glm::vec3(x, y, z), yaw,
                                scale);
  };

  struct HousePlacement {
    const char* model;
    float x;
    float z;
    float yaw;
  };
  const std::array<HousePlacement, 8> houses{{
      {"building-type-a", -34.0f, -24.0f, 0.0f},
      {"building-type-d", -11.0f, -24.0f, 0.0f},
      {"building-type-k", 11.0f, -24.0f, 0.0f},
      {"building-type-j", 34.0f, -24.0f, 0.0f},
      {"building-type-b", -34.0f, 24.0f, 180.0f},
      {"building-type-e", -11.0f, 24.0f, 180.0f},
      {"building-type-h", 11.0f, 24.0f, 180.0f},
      {"building-type-m", 34.0f, 24.0f, 180.0f},
  }};

  const glm::vec2 requested_door(75.2026f, 47.3748f);
  size_t enterable_house = 0;
  float nearest_door_distance = std::numeric_limits<float>::max();
  for (size_t i = 0; i < houses.size(); ++i) {
    const HousePlacement& house = houses[i];
    const bool rotate_left_side = house.x < 0.0f;
    const float front_sign = house.z < 0.0f ? 1.0f : -1.0f;
    const glm::vec2 candidate_door(
        center.x + house.x + (rotate_left_side ? front_sign * 8.0f : 0.0f),
        center.y + house.z + (rotate_left_side ? 0.0f : front_sign * 8.0f));
    const glm::vec2 offset = candidate_door - requested_door;
    const float distance_squared = glm::dot(offset, offset);
    if (distance_squared < nearest_door_distance) {
      nearest_door_distance = distance_squared;
      enterable_house = i;
    }
  }

  for (size_t i = 0; i < houses.size(); ++i) {
    const HousePlacement& house = houses[i];
    const bool rotate_left_side = house.x < 0.0f;
    const float house_yaw = house.yaw + (rotate_left_side ? 90.0f : 0.0f);
    const engine::BoundingBox bounds =
        place(house.model, house.x, house.z, house_yaw, glm::vec3(15.0f));
    const glm::vec3 half_extents = bounds.extent() * 0.46f;
    addComponent<engine::BulletStaticBody>(
        engine::make_unique<btBoxShape>(
            btVector3(half_extents.x, half_extents.y, half_extents.z)),
        bounds.center());

    if (i == enterable_house) {
      const float y = static_cast<float>(
          height_map.heightAt(requested_door.x, requested_door.y));
      door_positions_.push_back(
          glm::vec3(requested_door.x, y, requested_door.y));
    }
    const float front_sign = house.z < 0.0f ? 1.0f : -1.0f;
    const glm::vec2 house_center(center.x + house.x, center.y + house.z);
    grass_->addExclusionArea(house_center, glm::vec2(10.0f, 8.0f));

    const float walk_x =
        house.x + (rotate_left_side ? front_sign * 12.0f : 0.0f);
    const float walk_z =
        house.z + (rotate_left_side ? 0.0f : front_sign * 12.0f);
    place("path-stones-long", walk_x, walk_z,
          rotate_left_side ? 90.0f : 0.0f,
          glm::vec3(10.0f, 1.0f, 33.0f));
    const glm::vec2 path_center(center.x + walk_x, center.y + walk_z);
    grass_->addExclusionArea(
        path_center, rotate_left_side ? glm::vec2(6.6f, 0.8f)
                                      : glm::vec2(0.8f, 6.6f));
  }

  const glm::vec3 road_scale(40.0f, 1.0f, 20.0f);
  const glm::vec3 sidewalk_scale(17.0f, 1.0f, 20.0f);
  grass_->addExclusionArea(center, glm::vec2(60.0f, 4.1f));
  grass_->addExclusionArea(glm::vec2(center.x, center.y - 5.2f),
                           glm::vec2(60.0f, 0.8f));
  grass_->addExclusionArea(glm::vec2(center.x, center.y + 5.2f),
                           glm::vec2(60.0f, 0.8f));
  for (int segment = -6; segment <= 6; ++segment) {
    const float offset = static_cast<float>(segment) * 8.0f;
    place("path-long", offset, 0.0f, 90.0f, road_scale);
    place("path-stones-long", offset, -5.2f, 90.0f, sidewalk_scale);
    place("path-stones-long", offset, 5.2f, 90.0f, sidewalk_scale);
  }

  const std::array<glm::vec2, 6> tree_positions{{
      {-22.5f, -14.5f}, {0.0f, -14.5f}, {22.5f, -14.5f},
      {-22.5f, 14.5f}, {0.0f, 14.5f}, {22.5f, 14.5f},
  }};
  for (size_t i = 0; i < tree_positions.size(); ++i) {
    const glm::vec2& offset = tree_positions[i];
    place(i % 2 == 0 ? "tree-large" : "tree-small", offset.x, offset.y,
          static_cast<float>((i * 37) % 360), glm::vec3(10.0f));
  }
}

bool Neighborhood::findDoor(const glm::vec3& point, float radius,
                            glm::vec3* door_position) const {
  if (!door_position || radius < 0.0f) {
    return false;
  }
  const float radius_squared = radius * radius;
  float closest_distance_squared = radius_squared;
  bool found = false;
  for (const glm::vec3& door : door_positions_) {
    const glm::vec2 offset(point.x - door.x, point.z - door.z);
    const float distance_squared = glm::dot(offset, offset);
    if (distance_squared <= closest_distance_squared) {
      closest_distance_squared = distance_squared;
      *door_position = door;
      found = true;
    }
  }
  return found;
}
