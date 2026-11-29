

#version 430

in vec2 vTexCoord;

uniform sampler2D uTex;

out vec4 fragColor;

void main() {
  fragColor = vec4(texture(uTex, vTexCoord).rgb, 1.0);
}
