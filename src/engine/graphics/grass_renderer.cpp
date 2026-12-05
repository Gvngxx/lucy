#include "engine/config/oglwrap_config.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <random>

#include "engine/core/scene.h"
#include "engine/graphics/grass_renderer.h"
#include "engine/graphics/weather.h"
#include "oglwrap/smart_enums.h"

namespace engine {
namespace graphics {
namespace {

const float kGrassSpacing = 0.72f;
const float kFootprintRadius = 0.62f;

}  // namespace

GrassRenderer::GrassRenderer(GameObject* parent,
                             const HeightMapInterface& height_map)
    : GameObject(parent)
    , height_map_(height_map)
    , program_(scene_->shader_manager()->get("grass.vert"),
               scene_->shader_manager()->get("grass.frag"))
    , u_view_projection_(program_, "uViewProjection")
    , u_time_(program_, "uTime")
    , u_snow_amount_(program_, "uSnowAmount")
    , focus_(nullptr)
    , previous_player_position_(0.0f)
    , has_previous_player_position_(false)
    , geometry_ready_(false)
    , footprint_dirty_(false) {
  const size_t texel_count =
      static_cast<size_t>(height_map_.w()) * height_map_.h();
  footprint_data_.assign(texel_count * 4, 0);

  gl::Use(program_);
  program_.validate();

  gl::Bind(footprint_texture_);
  footprint_texture_.upload(gl::kRgba8, height_map_.w(), height_map_.h(),
                            gl::kRgba, gl::kUnsignedByte,
                            footprint_data_.data());
  footprint_texture_.minFilter(gl::kLinear);
  footprint_texture_.magFilter(gl::kLinear);
  footprint_texture_.wrapS(gl::kClampToEdge);
  footprint_texture_.wrapT(gl::kClampToEdge);
  gl::Unbind(footprint_texture_);
}

void GrassRenderer::addExclusionArea(const glm::vec2& center,
                                     const glm::vec2& half_extents) {
  exclusion_areas_.push_back({center, half_extents});
}

bool GrassRenderer::isExcluded(float x, float z) const {
  for (const ExclusionArea& area : exclusion_areas_) {
    if (std::abs(x - area.center.x) <= area.half_extents.x &&
        std::abs(z - area.center.y) <= area.half_extents.y) {
      return true;
    }
  }
  return false;
}

void GrassRenderer::addBlade(const glm::vec3& base, float height,
                             float angle, float seed) {
  for (int plane = 0; plane < 2; ++plane) {
    const float plane_angle =
        angle + static_cast<float>(plane) * 1.57079632679f;
    const glm::vec2 axis(std::cos(plane_angle), std::sin(plane_angle));
    vertices_.push_back({base, axis, glm::vec2(-1.0f, 0.0f), height, seed});
    vertices_.push_back({base, axis, glm::vec2(1.0f, 0.0f), height, seed});
    vertices_.push_back({base, axis, glm::vec2(0.0f, 1.0f), height, seed});
  }
}

void GrassRenderer::buildGeometry() {
  std::mt19937 random(0x4c554359u);
  std::uniform_real_distribution<float> jitter(-0.3f, 0.3f);
  std::uniform_real_distribution<float> unit(0.0f, 1.0f);
  const glm::vec2 extent = height_map_.extent();

  for (float z = kGrassSpacing * 0.5f; z < extent.y;
       z += kGrassSpacing) {
    for (float x = kGrassSpacing * 0.5f; x < extent.x;
         x += kGrassSpacing) {
      const float blade_x =
          glm::clamp(x + jitter(random), 0.0f, extent.x - 1.01f);
      const float blade_z =
          glm::clamp(z + jitter(random), 0.0f, extent.y - 1.01f);
      if (isExcluded(blade_x, blade_z) || unit(random) < 0.18f) {
        continue;
      }

      const float height = 0.35f + unit(random) * 0.5f;
      const float angle = unit(random) * 6.28318530718f;
      const float seed = unit(random);
      const float ground =
          static_cast<float>(height_map_.heightAt(blade_x, blade_z));
      addBlade(glm::vec3(blade_x, ground + 0.015f, blade_z), height, angle,
               seed);
    }
  }

  gl::Use(program_);
  gl::Bind(vao_);
  gl::Bind(vertex_buffer_);
  vertex_buffer_.data(vertices_);
  (program_ | "aBase").pointer(
      3, gl::kFloat, false, sizeof(Vertex),
      reinterpret_cast<const void*>(offsetof(Vertex, base))).enable();
  (program_ | "aAxis").pointer(
      2, gl::kFloat, false, sizeof(Vertex),
      reinterpret_cast<const void*>(offsetof(Vertex, axis))).enable();
  (program_ | "aShape").pointer(
      2, gl::kFloat, false, sizeof(Vertex),
      reinterpret_cast<const void*>(offsetof(Vertex, shape))).enable();
  (program_ | "aHeight").pointer(
      1, gl::kFloat, false, sizeof(Vertex),
      reinterpret_cast<const void*>(offsetof(Vertex, height))).enable();
  (program_ | "aSeed").pointer(
      1, gl::kFloat, false, sizeof(Vertex),
      reinterpret_cast<const void*>(offsetof(Vertex, seed))).enable();
  gl::Unbind(vao_);
  geometry_ready_ = true;
}

void GrassRenderer::stampFootprint(float x, float z) {
  const int center_x = static_cast<int>(std::round(x));
  const int center_z = static_cast<int>(std::round(z));
  const int radius = static_cast<int>(std::ceil(kFootprintRadius));
  const int width = height_map_.w();
  const int height = height_map_.h();

  for (int dz = -radius; dz <= radius; ++dz) {
    for (int dx = -radius; dx <= radius; ++dx) {
      const float distance_squared =
          static_cast<float>(dx * dx + dz * dz);
      if (distance_squared > kFootprintRadius * kFootprintRadius) {
        continue;
      }
      const int sample_x = center_x + dx;
      const int sample_z = center_z + dz;
      if (sample_x < 0 || sample_x >= width ||
          sample_z < 0 || sample_z >= height) {
        continue;
      }
      const size_t index =
          (static_cast<size_t>(sample_z) * width + sample_x) * 4;
      const int amount = static_cast<int>(
          34.0f * (1.0f - std::sqrt(distance_squared) / kFootprintRadius));
      footprint_data_[index] = static_cast<GLubyte>(
          std::min(255, static_cast<int>(footprint_data_[index]) + amount));
      footprint_dirty_ = true;
    }
  }
}

void GrassRenderer::update() {
  if (SnowCoverAmount(scene_->game_time().current) <= 0.0f) {
    bool cleared = false;
    for (size_t i = 0; i < footprint_data_.size(); i += 4) {
      if (footprint_data_[i] != 0) {
        footprint_data_[i] = 0;
        cleared = true;
      }
    }
    footprint_dirty_ = footprint_dirty_ || cleared;
  }

  if (!focus_) {
    return;
  }
  const glm::vec3 position = focus_->pos();
  if (!has_previous_player_position_) {
    previous_player_position_ = position;
    has_previous_player_position_ = true;
    return;
  }

  const glm::vec2 movement(position.x - previous_player_position_.x,
                           position.z - previous_player_position_.z);
  const float distance = glm::length(movement);
  if (distance < 0.16f) {
    return;
  }
  if (SnowCoverAmount(scene_->game_time().current) <= 0.0f) {
    previous_player_position_ = position;
    return;
  }
  const int steps = glm::clamp(
      static_cast<int>(std::ceil(distance / 0.35f)), 1, 128);
  for (int step = 1; step <= steps; ++step) {
    const float t = static_cast<float>(step) / steps;
    stampFootprint(glm::mix(previous_player_position_.x, position.x, t),
                   glm::mix(previous_player_position_.z, position.z, t));
  }
  previous_player_position_ = position;
}

void GrassRenderer::render() {
  if (!scene_->camera()) {
    return;
  }
  if (!geometry_ready_) {
    buildGeometry();
  }
  if (vertices_.empty()) {
    return;
  }

  if (footprint_dirty_) {
    gl::Bind(footprint_texture_);
    footprint_texture_.subUpload(0, 0, height_map_.w(), height_map_.h(),
                                 gl::kRgba, gl::kUnsignedByte,
                                 footprint_data_.data());
    gl::Unbind(footprint_texture_);
    footprint_dirty_ = false;
  }

  const Camera& camera = *scene_->camera();
  gl::Use(program_);
  program_.update();
  u_view_projection_ = camera.projectionMatrix() * camera.cameraMatrix();
  u_time_ = static_cast<float>(scene_->game_time().current);
  u_snow_amount_ = SnowCoverAmount(scene_->game_time().current);
  gl::TemporarySet capabilities{{{gl::kCullFace, false}}};
  gl::Bind(vao_);
  gl::DrawArrays(gl::kTriangles, 0, vertices_.size());
  gl::Unbind(vao_);
}

}  // namespace graphics
}  // namespace engine
