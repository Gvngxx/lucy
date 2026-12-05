#version 430

in vec2 vTexCoord;
uniform sampler2D uScene;
uniform vec2 uScreenSize;
uniform float uTime;
out vec4 fragColor;

float Hash(vec2 point) {
  return fract(sin(dot(point, vec2(12.9898, 78.233))) * 43758.5453);
}

void main() {
  float row = floor(vTexCoord.y * uScreenSize.y);
  float trackingLine = step(
      0.992, Hash(vec2(floor(uTime * 3.0), floor(row / 5.0))));
  float horizontalNoise = (Hash(vec2(floor(uTime * 5.0), row)) - 0.5) *
                          0.012 * trackingLine;
  vec2 uv = clamp(vTexCoord + vec2(horizontalNoise, 0.0), 0.0, 1.0);
  vec2 chromaOffset = vec2(1.0 / uScreenSize.x, 0.0);
  vec3 source = vec3(
      texture(uScene, clamp(uv + chromaOffset, 0.0, 1.0)).r,
      texture(uScene, uv).g,
      texture(uScene, clamp(uv - chromaOffset, 0.0, 1.0)).b);
  float gray = dot(source, vec3(0.299, 0.587, 0.114));
  float vignette = smoothstep(0.92, 0.18, length(vTexCoord - 0.5));
  float scanline = 0.975 + 0.025 * sin((row + 0.5) * 3.14159265);
  float noise = (Hash(floor(gl_FragCoord.xy) + floor(uTime * 30.0)) - 0.5) *
                0.018;
  float band = exp(-pow((fract(uTime * 0.055) - vTexCoord.y) * 32.0, 2.0));
  vec3 oldFilmGray = vec3(gray * vec3(0.82, 0.78, 0.94));
  oldFilmGray = oldFilmGray * (mix(0.82, 1.0, vignette) * scanline +
                               band * 0.025) + noise;
  fragColor = vec4(oldFilmGray, 1.0);
}
