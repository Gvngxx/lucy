#version 430

in vec2 vTexCoord;
in float vFogDistance;
in vec3 vWorldPosition;
uniform sampler2D uGrassMap;
uniform sampler2D uSnowFootprints;
uniform vec3 uPlayerPosition = vec3(0.0);
uniform float uEchoVision = 0.0;
uniform float uSnowAmount = 0.0;

out vec4 fragColor;

float hash(vec2 p) {
  return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float valueNoise(vec2 p) {
  vec2 cell = floor(p);
  vec2 local = fract(p);
  local = local * local * (3.0 - 2.0 * local);
  return mix(mix(hash(cell), hash(cell + vec2(1.0, 0.0)), local.x),
             mix(hash(cell + vec2(0.0, 1.0)),
                 hash(cell + vec2(1.0, 1.0)), local.x), local.y);
}

void main() {
  vec3 grass = texture(uGrassMap, vTexCoord * 32.0).rgb;
  grass = max(grass, vec3(0.18, 0.26, 0.14));
  float ground_tile =
      mod(floor(vTexCoord.x * 16.0) + floor(vTexCoord.y * 16.0), 2.0);
  grass *= mix(0.82, 1.12, ground_tile) * 1.3;
  grass = floor(grass * 8.0 + 0.5) / 8.0;
  vec2 player_delta = vWorldPosition.xz - uPlayerPosition.xz;
  float player_distance = length(player_delta);
  float cloud_noise = valueNoise(vWorldPosition.xz * 0.85) * 0.65 +
                      valueNoise(vWorldPosition.xz * 1.7) * 0.35;
  float cloudy_distance = player_distance + (cloud_noise - 0.5) * 1.15;
  float clearing = 1.0 - smoothstep(3.0, 6.2, cloudy_distance);
  float center_clarity = 1.0 - smoothstep(0.7, 2.1, player_distance);
  float fog = clamp(
      1.0 - exp(-max(vFogDistance - 32.0, 0.0) * 0.012), 0.0, 0.75);
  fog *= mix(1.0, 0.28, clamp(uEchoVision, 0.0, 1.0));
  fog *= 1.0 - max(clearing * 0.52, center_clarity * 0.7);
  vec3 color = mix(grass, vec3(0.31, 0.35, 0.31), fog);

  vec3 softly_lit_grass = grass * 1.14 + vec3(0.025, 0.035, 0.02);
  float cloudy_light = clearing * mix(0.14, 0.27, cloud_noise);
  color = mix(color, softly_lit_grass, cloudy_light);
  color = mix(color, grass * 1.12, center_clarity * 0.16);

  vec2 shadow_offset = vec2(-0.28, -0.42);
  float contact_shadow = 1.0 - smoothstep(
      0.18, 0.95, length(player_delta - shadow_offset));
  color *= 1.0 - contact_shadow * 0.52;
  float snow_pattern = hash(floor(vWorldPosition.xz * 1.7));
  float snow_coverage = uSnowAmount * mix(
      0.52, 0.98, smoothstep(0.12, 0.82, snow_pattern));
  float footprints = texture(uSnowFootprints, vTexCoord).r;
  vec3 snow_color = mix(vec3(0.82, 0.89, 0.96),
                        vec3(0.48, 0.59, 0.68), footprints * 0.82);
  color = mix(color, snow_color, snow_coverage);
  fragColor = vec4(color, 1.0);
}
