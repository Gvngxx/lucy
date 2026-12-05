#version 430

in float vBladeHeight;
in float vSeed;
in float vSnowAmount;

out vec4 fragColor;

void main() {
  vec3 green = mix(vec3(0.16, 0.29, 0.12), vec3(0.34, 0.48, 0.19),
                   fract(vSeed * 17.0));
  vec3 color = green;
  float blade_bands = mod(floor(vBladeHeight * 4.0), 2.0);
  color *= mix(0.88, 1.0, blade_bands);
  float snow = vSnowAmount * (0.2 + 0.8 * vBladeHeight);
  color = mix(color, vec3(0.84, 0.9, 0.96), snow);
  color = floor(color * 8.0 + 0.5) / 8.0;
  fragColor = vec4(color, 1.0);
}
