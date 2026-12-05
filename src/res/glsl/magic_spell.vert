#version 430

in vec3 aPosition;
in vec4 aColor;

uniform mat4 uViewProjection;

out vec4 vColor;

void main() {
  gl_Position = uViewProjection * vec4(aPosition, 1.0);
  vColor = aColor;
}
