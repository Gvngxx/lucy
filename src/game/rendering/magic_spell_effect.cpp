#include "game/rendering/magic_spell_effect.h"

#include <cmath>
#include <cstddef>

#include "engine/core/scene.h"
#include "oglwrap/context.h"
#include "oglwrap/smart_enums.h"

namespace {

const int kRingSegments = 48;
const int kInnerRingSegments = 24;
const int kRuneCount = 12;
const int kParticleCount = 32;
const float kPi = 3.14159265359f;
const glm::vec4 kShadowViolet(0.055f, 0.012f, 0.085f, 1.0f);
const glm::vec4 kViolet(0.48f, 0.09f, 0.88f, 1.0f);
const glm::vec4 kMagenta(0.82f, 0.22f, 1.0f, 1.0f);
const glm::vec4 kCoreColor(0.88f, 0.76f, 1.0f, 1.0f);
const glm::vec4 kFlameShadow(0.12f, 0.015f, 0.30f, 1.0f);
const glm::vec4 kFlameViolet(0.56f, 0.035f, 0.98f, 1.0f);
const glm::vec4 kFlameCore(0.91f, 0.16f, 1.0f, 1.0f);

float Clamp01(float value) {
  return glm::clamp(value, 0.0f, 1.0f);
}

}  // namespace

MagicSpellEffect::MagicSpellEffect(engine::GameObject* parent)
    : engine::GameObject(parent)
    , program_(scene_->shader_manager()->get("magic_spell.vert"),
               scene_->shader_manager()->get("magic_spell.frag"))
    , uViewProjection_(program_, "uViewProjection")
    , hand_position_(0.0f)
    , cast_started_at_(0.0f)
    , release_started_at_(0.0f)
    , active_(false)
    , releasing_(false) {
  program_.validate();
  vertices_.reserve(2048);

  gl::Use(program_);
  gl::Bind(vao_);
  gl::Bind(vertices_buffer_);
  (program_ | "aPosition").pointer(
      3, gl::kFloat, false, sizeof(Vertex),
      reinterpret_cast<const void*>(offsetof(Vertex, position))).enable();
  (program_ | "aColor").pointer(
      4, gl::kFloat, false, sizeof(Vertex),
      reinterpret_cast<const void*>(offsetof(Vertex, color))).enable();
  gl::Unbind(vao_);
}

void MagicSpellEffect::cast() {
  cast_started_at_ = scene_->game_time().current;
  active_ = true;
  releasing_ = false;
}

void MagicSpellEffect::release() {
  if (!active_ || releasing_) {
    return;
  }
  release_started_at_ = scene_->game_time().current;
  releasing_ = true;
}

void MagicSpellEffect::addSegment(const glm::vec3& center,
                                  const glm::vec3& right,
                                  const glm::vec3& up,
                                  const glm::vec2& start,
                                  const glm::vec2& end,
                                  float width,
                                  const glm::vec4& color) {
  const glm::vec2 direction = end - start;
  const float length = glm::length(direction);
  if (length <= 1e-5f) {
    return;
  }
  const glm::vec2 side = glm::vec2(-direction.y, direction.x) *
                         (width * 0.5f / length);
  const glm::vec2 corners[] = {
      start - side, start + side, end - side, end + side};
  const auto world = [&](const glm::vec2& point) {
    return center + right * point.x + up * point.y;
  };
  const Vertex a{world(corners[0]), color};
  const Vertex b{world(corners[1]), color};
  const Vertex c{world(corners[2]), color};
  const Vertex d{world(corners[3]), color};
  vertices_.insert(vertices_.end(), {a, b, c, c, b, d});
}

void MagicSpellEffect::addTriangle(const glm::vec3& center,
                                   const glm::vec3& right,
                                   const glm::vec3& up,
                                   const glm::vec2& a,
                                   const glm::vec2& b,
                                   const glm::vec2& c,
                                   const glm::vec4& color) {
  const auto world = [&](const glm::vec2& point) {
    return center + right * point.x + up * point.y;
  };
  vertices_.insert(vertices_.end(),
                   {Vertex{world(a), color}, Vertex{world(b), color},
                    Vertex{world(c), color}});
}

void MagicSpellEffect::addDiamond(const glm::vec3& center,
                                  const glm::vec3& right,
                                  const glm::vec3& up,
                                  const glm::vec2& position,
                                  float size,
                                  const glm::vec4& color) {
  const glm::vec2 points[] = {
      position + glm::vec2(0.0f, size),
      position + glm::vec2(size * 0.65f, 0.0f),
      position - glm::vec2(0.0f, size),
      position - glm::vec2(size * 0.65f, 0.0f)};
  const auto world = [&](const glm::vec2& point) {
    return center + right * point.x + up * point.y;
  };
  const Vertex top{world(points[0]), color};
  const Vertex side{world(points[1]), color};
  const Vertex bottom{world(points[2]), color};
  const Vertex other_side{world(points[3]), color};
  vertices_.insert(vertices_.end(),
                   {top, side, bottom, top, bottom, other_side});
}

void MagicSpellEffect::render() {
  if (!active_) {
    return;
  }

  const float time = scene_->game_time().current;
  const float age = time - cast_started_at_;
  if (releasing_ && time - release_started_at_ >= 0.28f) {
    active_ = false;
    return;
  }

  const float fade_in = Clamp01(age / 0.16f);
  const float fade_out =
      releasing_ ? Clamp01(1.0f - (time - release_started_at_) / 0.28f) : 1.0f;
  const float alpha = fade_in * fade_out;
  const float pulse = 0.92f + 0.045f * std::sin(age * 7.0f);
  const engine::Transform* caster = parent()->transform();
  const glm::vec3 right = caster->right();
  const glm::vec3 up(0.0f, 1.0f, 0.0f);
  const glm::vec3 forward = caster->forward();
  const glm::vec3 center = hand_position_ + forward * 2.8f;

  vertices_.clear();
  const glm::vec4 shadow_color(kShadowViolet.r, kShadowViolet.g,
                               kShadowViolet.b, alpha * 0.9f);
  const glm::vec4 violet_color(kViolet.r, kViolet.g, kViolet.b, alpha);
  const glm::vec4 magenta_color(kMagenta.r, kMagenta.g, kMagenta.b, alpha);
  const glm::vec4 core_color(kCoreColor.r, kCoreColor.g, kCoreColor.b,
                             alpha * (0.82f + 0.18f * std::sin(age * 17.0f)));

  for (int i = 0; i < 6; ++i) {
    const float phase = age * (8.0f + i * 0.35f) + i * 1.7f;
    const float x = (i - 2.5f) * 0.20f;
    const float height = 0.48f + 0.38f *
        (0.5f + 0.5f * std::sin(phase * 0.73f));
    const float sway = std::sin(phase) * 0.16f;
    const float width = 0.14f + 0.035f * std::sin(phase * 1.3f);
    const glm::vec2 base_left(x - width, -0.12f);
    const glm::vec2 base_right(x + width, -0.12f);
    const glm::vec2 shoulder_left(x - width * 0.58f, height * 0.48f);
    const glm::vec2 shoulder_right(x + width * 0.58f, height * 0.48f);
    const glm::vec2 tip(x + sway, height);
    const glm::vec2 core_left(x - width * 0.38f, -0.08f);
    const glm::vec2 core_right(x + width * 0.38f, -0.08f);
    const glm::vec2 core_shoulder_left(x - width * 0.24f, height * 0.40f);
    const glm::vec2 core_shoulder_right(x + width * 0.24f, height * 0.40f);
    const glm::vec2 core_tip(x + sway * 0.72f, height * 0.76f);
    const float flame_alpha = alpha * (0.48f + 0.22f *
        (0.5f + 0.5f * std::sin(phase)));
    const glm::vec4 shadow(kFlameShadow.r, kFlameShadow.g, kFlameShadow.b,
                           flame_alpha);
    const glm::vec4 violet(kFlameViolet.r, kFlameViolet.g, kFlameViolet.b,
                           flame_alpha * 0.88f);
    const glm::vec4 hot(kFlameCore.r, kFlameCore.g, kFlameCore.b,
                        flame_alpha * 0.82f);

    addTriangle(center, right, up, base_left, shoulder_left, tip, shadow);
    addTriangle(center, right, up, tip, shoulder_right, base_right, shadow);
    addTriangle(center, right, up, base_left, tip, base_right, shadow);
    addTriangle(center, right, up, core_left, core_shoulder_left, core_tip,
                violet);
    addTriangle(center, right, up, core_tip, core_shoulder_right, core_right,
                violet);
    addTriangle(center, right, up, core_left, core_tip, core_right, hot);
  }

  for (int i = 0; i < kRingSegments; ++i) {
    const float a0 = 2.0f * kPi * i / kRingSegments;
    const float a1 = 2.0f * kPi * (i + 1) / kRingSegments;
    const glm::vec2 p0(pulse * std::cos(a0), pulse * std::sin(a0));
    const glm::vec2 p1(pulse * std::cos(a1), pulse * std::sin(a1));
    addSegment(center, right, up, p0, p1, 0.052f, shadow_color);
    addSegment(center, right, up, p0, p1, 0.018f, violet_color);
  }

  const float inner_radius = pulse * 0.72f;
  const float inner_rotation = -age * 0.42f;
  for (int i = 0; i < kInnerRingSegments; ++i) {
    const float a0 = inner_rotation +
                     2.0f * kPi * i / kInnerRingSegments;
    const float a1 = a0 + 2.0f * kPi * 0.68f / kInnerRingSegments;
    const glm::vec2 p0(inner_radius * std::cos(a0),
                       inner_radius * std::sin(a0));
    const glm::vec2 p1(inner_radius * std::cos(a1),
                       inner_radius * std::sin(a1));
    addSegment(center, right, up, p0, p1, 0.025f,
               i % 3 == 0 ? magenta_color : violet_color);
  }

  const float star_angle = age * 0.32f - kPi * 0.5f;
  glm::vec2 star[10];
  for (int i = 0; i < 10; ++i) {
    const float angle = star_angle + kPi * i / 5.0f;
    const float radius = pulse * (i % 2 == 0 ? 0.67f : 0.29f);
    star[i] = glm::vec2(std::cos(angle), std::sin(angle)) * radius;
  }
  for (int i = 0; i < 10; ++i) {
    addSegment(center, right, up, star[i], star[(i + 1) % 10],
               i % 2 == 0 ? 0.04f : 0.026f,
               i % 2 == 0 ? magenta_color : violet_color);
  }

  for (int i = 0; i < 5; ++i) {
    addSegment(center, right, up, star[i * 2], star[((i + 2) % 5) * 2],
               0.014f, violet_color);
  }

  const float tick_radius = pulse + 0.12f;
  for (int i = 0; i < kRuneCount; ++i) {
    const float angle = 2.0f * kPi * i / kRuneCount + age * 0.08f;
    const glm::vec2 direction(std::cos(angle), std::sin(angle));
    const glm::vec2 tangent(-direction.y, direction.x);
    const float inner = tick_radius;
    const float outer = tick_radius + 0.16f;
    addSegment(center, right, up,
               direction * inner - tangent * 0.045f,
               direction * outer, 0.022f,
               i % 2 == 0 ? violet_color : magenta_color);
    addSegment(center, right, up,
               direction * (inner + 0.075f) - tangent * 0.05f,
               direction * (inner + 0.075f) + tangent * 0.05f,
               0.018f, magenta_color);
    addSegment(center, right, up,
               direction * (inner + 0.105f),
               direction * (inner + 0.16f) + tangent * 0.055f,
               0.018f, violet_color);
  }

  for (int i = 0; i < 4; ++i) {
    const float angle = age * 0.55f + kPi * i * 0.5f;
    const glm::vec2 direction(std::cos(angle), std::sin(angle));
    addSegment(center, right, up, direction * 0.82f, direction * 1.03f,
               0.024f, core_color);
  }

  for (int i = 0; i < kParticleCount; ++i) {
    const float phase = std::fmod(i * 0.618034f + age * 0.92f, 1.0f);
    const float angle = i * 2.399963f + age * (i % 2 == 0 ? 0.42f : -0.31f);
    const float radius = 0.18f + phase * 0.72f;
    const glm::vec2 position(radius * std::cos(angle),
                             radius * std::sin(angle) + phase * 0.2f);
    const float particle_alpha =
        alpha * (0.38f + (1.0f - phase) * 0.62f);
    const glm::vec4 base_color = i % 5 == 0 ? kShadowViolet :
                                 i % 3 == 0 ? kMagenta : kViolet;
    const glm::vec4 color(base_color.r, base_color.g, base_color.b,
                          particle_alpha);
    addDiamond(center, right, up, position,
               0.026f + 0.038f * (1.0f - phase), color);
  }

  addDiamond(center, right, up, glm::vec2(0.0f), 0.13f, core_color);

  const engine::Camera& camera = *scene_->camera();
  gl::Use(program_);
  program_.update();
  uViewProjection_ = camera.projectionMatrix() * camera.cameraMatrix();
  gl::Bind(vao_);
  gl::Bind(vertices_buffer_);
  vertices_buffer_.data(vertices_, gl::kDynamicDraw);

  const bool depth_write = gl::DepthMask();
  gl::DepthMask(false);
  {
    gl::TemporarySet capabilities{{{gl::kBlend, true},
                                   {gl::kCullFace, false}}};
    gl::BlendFunc(gl::kSrcAlpha, gl::kOneMinusSrcAlpha);
    gl::DrawArrays(gl::kTriangles, 0, vertices_.size());
  }
  gl::DepthMask(depth_write);
  gl::Unbind(vao_);
}
