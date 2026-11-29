

#version 430

in vec2 vTexCoord;

uniform sampler2D uDiffuseTexture;

void main() {
  if (texture(uDiffuseTexture, vTexCoord).a < 1.0)
    discard;
}
