#version 430

in float vAlpha;
in float vSeed;

out vec4 fragColor;

void main() {
  vec2 point = abs(gl_PointCoord - vec2(0.5));
  float diamond = point.x + point.y;
  float arm = mod(floor(vSeed * 12.0), 2.0) == 0.0 ? 0.48 : 0.39;
  if (diamond > arm) {
    discard;
  }
  fragColor = vec4(0.82, 0.91, 1.0, vAlpha);
}
