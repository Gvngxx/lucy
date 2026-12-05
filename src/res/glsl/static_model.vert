#version 430

in vec4 aPosition;
in vec2 aTexCoord;
in vec3 aNormal;

uniform mat4 uModelMatrix, uModelCameraMatrix, uProjectionMatrix;
uniform mat3 uNormalMatrix;

out vec3 c_vPos;
out vec3 w_vPos;
out vec3 w_vNormal;
out vec2 vTexCoord;

void main() {
  w_vNormal = aNormal * uNormalMatrix;
  w_vPos = (uModelMatrix * aPosition).xyz;
  vTexCoord = aTexCoord;

  vec4 camera_position = uModelCameraMatrix * aPosition;
  c_vPos = camera_position.xyz;
  gl_Position = uProjectionMatrix * camera_position;
}
