#version 430

#include "fog.frag"
#include "visibility_range_limit.frag"
#include "hemisphere_lighting.frag"

in vec3 c_vPos;
in vec3 w_vPos;
in vec3 w_vNormal;
in vec2 vTexCoord;

uniform sampler2D uDiffuseTexture;
uniform float uSnowAmount = 0.0;

out vec4 fragColor;

void main() {
  vec4 color = texture(uDiffuseTexture, vTexCoord);
  vec3 lighting = 0.6 * HemisphereLighting(normalize(w_vNormal)) +
                  0.4 * HemisphereLighting(-normalize(w_vNormal));
  vec3 normal = normalize(w_vNormal);
  vec3 lit_color = color.rgb * lighting;
  float snow_noise = fract(sin(dot(floor(w_vPos.xz * 2.0),
                                  vec2(127.1, 311.7))) * 43758.5453);
  float upward_facing = smoothstep(0.16, 0.72, normal.y);
  float snow_coverage = uSnowAmount * upward_facing *
                        mix(0.62, 1.0, snow_noise);
  lit_color = mix(lit_color, vec3(0.86, 0.92, 0.98), snow_coverage);
  float alpha = min(color.a, VisibilityRangeAlpha(c_vPos));
  if (alpha < 0.1) {
    discard;
  }
  fragColor = vec4(ApplyFog(lit_color, c_vPos), alpha);
}
