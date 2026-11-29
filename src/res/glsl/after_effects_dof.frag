#version 430

#include "sky.frag"
#include "lens_flare.frag"
#include "after_effects.frag"
#include "depth_of_field.frag"

out vec4 fragColor;

void main() {
  FetchNeighbours();
  vec3 color = Glow() + DoF(CurrentPixel());
  color = FilmicToneMap(color);
  if (SunPos().y > 0) {
    color += LensFlare();
  }
  color = HorrorAtmosphere(color);
  fragColor = vec4(clamp(color, vec3(0), vec3(1)), 1);
}
