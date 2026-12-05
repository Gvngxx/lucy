#include "engine/mesh/models/key.h"

#include "engine/core/scene.h"
#include "oglwrap/smart_enums.h"

namespace engine {
namespace mesh {
namespace models {

    key::key(GameObject* parent, const glm::vec3& color)
        : GameObject(parent),
        mesh_("src/res/models/key/modern_key.glb",
                aiProcessPreset_TargetRealtime_Quality | aiProcess_FlipUVs |
                    aiProcess_PreTransformVertices),
        program_(scene_->shader_manager()->get("engine/simple_shape.vert"),
                scene_->shader_manager()->get("engine/simple_shape.frag")),
        uProjectionMatrix_(program_, "uProjectionMatrix"),
        uCameraMatrix_(program_, "uCameraMatrix"),
        uModelMatrix_(program_, "uModelMatrix"),
        uColor_(program_, "uColor"),
        color_(color) {
    gl::Use(program_);
    mesh_.setupPositions(program_ | "aPosition");
    mesh_.setupNormals(program_ | "aNormal");
    program_.validate();
    }

    void key::render() {
    if (!scene_->camera()) {
        return;
    }

    gl::Use(program_);
    const Camera& camera = *scene_->camera();
    uProjectionMatrix_ = camera.projectionMatrix();
    uCameraMatrix_ = camera.cameraMatrix();
    uModelMatrix_ = transform()->matrix() * mesh_.worldTransform();
    uColor_ = color_;

    gl::FrontFace(gl::kCcw);
    gl::TemporaryEnable cullface{gl::kCullFace};
    mesh_.render();
    }

}  // namespace models
}  // namespace mesh
}  // namespace engine
