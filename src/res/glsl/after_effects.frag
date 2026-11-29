

#version 430

#include "sky.frag"
#include "lens_flare.frag"

#export void FetchNeighbours();
#export vec3 Glow();
#export vec3 FilmicToneMap(vec3 color);
#export vec3 CurrentPixel();

uniform sampler2D uTex;
uniform sampler2D uDepthTex;
uniform float uZNear, uZFar;
uniform vec2 uScreenSize;

ivec2 tex_coord = ivec2(gl_FragCoord.xy);

/* 0 1 2
   3 4 5
   6 7 8 */

vec3 neighbours[9];

vec3 Fetch(ivec2 coord) {
  return texture(uTex, coord/uScreenSize).rgb;
}

void FetchNeighbours() {
  neighbours[0] = Fetch(tex_coord + ivec2(-1, -1));
  neighbours[1] = Fetch(tex_coord + ivec2(-1,  0));
  neighbours[2] = Fetch(tex_coord + ivec2(-1, +1));
  neighbours[3] = Fetch(tex_coord + ivec2( 0, -1));
  neighbours[4] = Fetch(tex_coord);
  neighbours[5] = Fetch(tex_coord + ivec2( 0, +1));
  neighbours[6] = Fetch(tex_coord + ivec2(+1, -1));
  neighbours[7] = Fetch(tex_coord + ivec2(+1,  0));
  neighbours[8] = Fetch(tex_coord + ivec2(+1, +1));
}

// Faster than pow(v, 2)
vec3 sqr(vec3 v) { return v*v; }

// This should be two nested for cycles if performance wasn't an issue...
vec3 Glow() {
  vec3 sum = sqr(neighbours[0])
           + sqr(neighbours[1]) * 2
           + sqr(neighbours[2])
           + sqr(neighbours[3]) * 2
           + sqr(neighbours[4]) * 4
           + sqr(neighbours[5]) * 2
           + sqr(neighbours[6])
           + sqr(neighbours[7]) * 2
           + sqr(neighbours[8]);

  return sum / 8;
}

vec3 FilmicToneMap(vec3 color) {
  vec3 x = max(color - 0.004, 0);
  return (x*(6.2*x+0.5)) / (x*(6.2*x+1.7)+0.06);
}

vec3 CurrentPixel() {
  return neighbours[4];
}

vec3 HorrorAtmosphere(vec3 color) {
  vec2 uv = gl_FragCoord.xy / uScreenSize;
  float z_buffer = texture(uDepthTex, uv).x;
  float z_ndc = 2.0 * z_buffer - 1.0;
  float view_distance = 2.0 * uZNear * uZFar /
      (uZFar + uZNear - z_ndc * (uZFar - uZNear));

  float fog = 1.0 - exp(-view_distance * 0.012);
  fog = clamp(fog, 0.0, 0.88);
  float luminance = dot(color, vec3(0.299, 0.587, 0.114));
  vec3 muted_color = mix(color, vec3(luminance) * vec3(0.88, 0.93, 0.91),
                         0.62);
  vec3 fog_color = vec3(0.25, 0.29, 0.28);
  color = mix(muted_color, fog_color, fog);

  float vignette_distance = length((uv - 0.5) * vec2(1.0, 0.85));
  float vignette = 1.0 - smoothstep(0.28, 0.76, vignette_distance);
  color *= mix(0.68, 1.0, vignette);

  float grain = fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) *
                      43758.5453) - 0.5;
  return max(color + grain * 0.008, vec3(0.0));
}
