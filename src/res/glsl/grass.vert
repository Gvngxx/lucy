#version 430

in vec3 aBase;
in vec2 aAxis;
in vec2 aShape;
in float aHeight;
in float aSeed;

uniform mat4 uViewProjection;
uniform float uTime;

out float vBladeHeight;
out float vSeed;
out float vSnowAmount;

uniform float uSnowAmount;

void main() {
  vBladeHeight = aShape.y;
  vSeed = aSeed;
  vSnowAmount = uSnowAmount;

  float phase = uTime * (0.8 + aSeed * 0.45) +
                dot(aBase.xz, vec2(0.13, 0.19));
  float gust = 0.72 + 0.28 * sin(uTime * 0.23 + aSeed * 5.0);
  vec2 wind = vec2(sin(phase) + 0.28 * sin(phase * 1.7),
                   cos(phase * 0.8) + 0.22 * sin(phase * 1.35)) *
              (0.15 + aSeed * 0.08) * gust;
  vec3 position = aBase;
  position.xz += aAxis * aShape.x * (0.045 + aSeed * 0.035);
  position.xz += wind * aShape.y * aShape.y * aHeight;
  position.y += aShape.y * aHeight;
  gl_Position = uViewProjection * vec4(position, 1.0);
}
