#include "./skybox.h"

#include <algorithm>
#include <cmath>

#include "oglwrap/smart_enums.h"

const float day_duration = 24.0f * 60.0f;

Skybox::Skybox(engine::GameObject* parent, bool render_sky)
    : engine::GameObject(parent)
    , time_(0.0f)
    , render_sky_(render_sky)
    , cube_({gl::CubeShape::kPosition})
    , prog_(scene_->shader_manager()->get("skybox.vert"),
            scene_->shader_manager()->get("skybox.frag"))
    , uProjectionMatrix_(prog_, "uProjectionMatrix")
    , uCameraMatrix_(prog_, "uCameraMatrix") {
  engine::ShaderFile *sky_fs = scene_->shader_manager()->get("sky.frag");
  sky_fs->set_update_func([this](const gl::Program& prog) {
    gl::Uniform<glm::vec3>(prog, "uSunPos") = getSunPos();
  });

  gl::Use(prog_);
  prog_.validate();
  (prog_ | "aPosition").bindLocation(cube_.kPosition);
}

glm::vec3 Skybox::getSunPos() const {
  return glm::vec3(0.f, 1.f, 0.f) *
          static_cast<float>(sin(time_ * 2 * M_PI / day_duration)) +
         glm::vec3(0.f, 0.f, -1.f) *
          static_cast<float>(cos(time_ * 2 * M_PI / day_duration));
}

glm::vec3 Skybox::getLightSourcePos() const {
  glm::vec3 sun_pos = getSunPos();
  return sun_pos.y > 0 ? sun_pos : -sun_pos;
}

void Skybox::update() {
  time_ = static_cast<float>(std::fmod(
      std::max(0.0, scene_->game_time().current),
      static_cast<double>(day_duration)));
}

void Skybox::render() {
  if (!render_sky_) {
    return;
  }
  auto cam = scene_->camera();

  gl::Use(prog_);
  prog_.update();
  uCameraMatrix_ = glm::mat3(cam->cameraMatrix());
  uProjectionMatrix_ = cam->projectionMatrix();

  gl::TemporaryDisable depth_test{gl::kDepthTest};

  gl::DepthMask(false);
  cube_.render();
  gl::DepthMask(true);
}
