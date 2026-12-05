#version 430

in vec4 aOffset;

uniform mat4 uViewProjection;
uniform vec3 uFocusPosition;
uniform float uTime;

out float vAlpha;
out float vSeed;
uniform float uOpacity;

void main() {
  float fall = mod(aOffset.y - uTime * 5.0 + 30.0, 30.0) - 2.0;
  float sway = uTime * 0.55 + aOffset.w * 6.2831853;
  vec3 position = uFocusPosition + vec3(
      aOffset.x + sin(sway) * 0.65,
      fall,
      aOffset.z + cos(sway * 0.83) * 0.45);
  vec4 clip = uViewProjection * vec4(position, 1.0);
  gl_Position = clip;
  gl_PointSize = clamp(2.0 + aOffset.w * 2.5, 2.0, 4.5);
  vAlpha = (0.55 + 0.35 * fract(aOffset.w * 13.0)) * uOpacity;
  vSeed = aOffset.w;
}
