

#version 430

in vec2 aPosition;
uniform mat4 uProjectionMatrix, uCameraMatrix, uModelMatrix;
out vec2 vTexCoord;
out float vFogDistance;
out vec3 vWorldPosition;

void main() {
  vec3 local_pos = vec3(aPosition.x, 0.0, aPosition.y);
  vec3 world_pos = (uModelMatrix * vec4(local_pos, 1.0)).xyz;
  vWorldPosition = world_pos;
  vec4 camera_pos = uCameraMatrix * vec4(world_pos, 1.0);
  vTexCoord = aPosition * 0.5 + 0.5;
  vFogDistance = length(camera_pos.xyz);
  gl_Position = uProjectionMatrix * camera_pos;
}
