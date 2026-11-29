#version 430

#export vec3 SkyColor(vec3 look_dir);
#export vec3 SunPos();
#export vec3 MoonPos();
#export float SunPower();
#export float MoonPower();
#export float AmbientPower();
#export vec3 SunColor();
#export vec3 MoonColor();
#export vec3 AmbientColor();

uniform vec3 uSunPos;
vec3 sun_pos = normalize(uSunPos);
vec3 moon_pos = -sun_pos;

vec3 SkyColor(vec3 look_dir) {
  float height = clamp(look_dir.y * 0.5 + 0.5, 0.0, 1.0);
  vec3 horizon = vec3(0.39, 0.43, 0.41);
  vec3 zenith = vec3(0.19, 0.25, 0.26);
  vec3 color = mix(horizon, zenith, height);
  float sun = smoothstep(0.9992, 0.9998,
                         dot(normalize(look_dir), sun_pos));
  return color + vec3(0.72, 0.66, 0.52) * sun * max(sun_pos.y, 0.0);
}

vec3 SunPos() { return sun_pos; }
vec3 MoonPos() { return moon_pos; }

float SunPower() { return max(sun_pos.y, 0.0); }
float MoonPower() { return max(moon_pos.y, 0.0); }

vec3 SunColor() { return vec3(1.0, 0.9, 0.75); }
vec3 MoonColor() { return vec3(0.4); }

float AmbientPower() { return 0.35; }
vec3 AmbientColor() { return vec3(0.32, 0.38, 0.48); }
