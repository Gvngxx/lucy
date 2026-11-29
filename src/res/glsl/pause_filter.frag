#version 430

in vec2 vTexCoord;
uniform sampler2D uScene;
out vec4 fragColor;

void main() {
  vec3 source = texture(uScene, vTexCoord).rgb;
  float gray = dot(source, vec3(0.299, 0.587, 0.114));
  float vignette = smoothstep(0.95, 0.18, length(vTexCoord - 0.5));
  float scanline = 0.985 + 0.015 * sin(vTexCoord.y * 900.0);
  vec3 oldFilmGray = vec3(gray * vec3(0.84, 0.86, 0.82));
  oldFilmGray *= mix(0.72, 1.0, vignette) * scanline;
  fragColor = vec4(oldFilmGray, 1.0);
}
