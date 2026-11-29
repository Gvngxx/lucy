#version 430

in vec3 c_vNormal;
in vec2 vTexCoord;
in float c_vFogDistance;

uniform sampler2D uDiffuseTexture;
uniform float uEchoVision = 0.0;

out vec4 fragColor;

void main() {
  vec3 light_dir = normalize(vec3(0.3, 0.8, 0.5));
  float diffuse = max(dot(normalize(c_vNormal), light_dir), 0.0);
  float low_poly_light = floor(diffuse * 4.0 + 0.5) / 4.0;
  vec3 lighting = vec3(0.42) + vec3(0.58) * low_poly_light;
  vec3 diffuse_color = texture(uDiffuseTexture, vTexCoord).rgb;
  float fog = clamp(1.0 - exp(-c_vFogDistance * 0.012), 0.0, 0.88);
  fog *= mix(1.0, 0.28, clamp(uEchoVision, 0.0, 1.0));
  vec3 color = mix(diffuse_color * lighting, vec3(0.25, 0.29, 0.28), fog);
  fragColor = vec4(color, 1.0);
}
