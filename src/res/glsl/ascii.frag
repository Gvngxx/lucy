#version 430

in vec2 vTexCoord;

uniform sampler2D uSceneColor;
uniform sampler2D uSceneDepth;
uniform sampler2D uGlyphAtlas;
uniform vec2 uRenderGridSize;
uniform vec2 uCoarseGridSize;
uniform vec2 uScreenSize;
uniform vec2 uFocusUV;
uniform int uDetailFocusCount;
uniform vec4 uDetailFocuses[16];
uniform float uDetailRadiusPixels;
uniform mat4 uInverseProjection;
uniform int uShowBackground;
uniform int uBoldGlyphs;
uniform int uAsciiEnabled;
uniform int uGlyphCount;
uniform float uFogStrength;
uniform float uTime;
uniform float uNightAmount;
uniform float uNightFog;
uniform vec4 uGlyphUV[23];
uniform vec4 uGlyphBounds[23];

out vec4 fragColor;

vec3 ReconstructViewPosition(vec2 uv, float depth) {
  vec4 clip = vec4(uv * 2.0 - 1.0, depth * 2.0 - 1.0, 1.0);
  vec4 view = uInverseProjection * clip;
  return view.xyz / max(abs(view.w), 0.00001);
}

float ProcessLighting(vec3 normal) {
  vec3 lightDirection = normalize(vec3(-0.45, 0.72, 0.52));
  float diffuse = max(dot(normal, lightDirection), 0.0);
  return 0.32 + diffuse * 0.68;
}

float FogAmount(float distanceToCamera) {
  return clamp(1.0 - exp(-distanceToCamera * uFogStrength), 0.0, 0.82);
}

float Hash(vec2 point) {
  return fract(sin(dot(point, vec2(12.9898, 78.233))) * 43758.5453);
}

vec2 VhsWarp(vec2 uv) {
  float row = floor(uv.y * uScreenSize.y);
  float tapeFrame = floor(uTime * 4.0);
  float tear = step(0.988, Hash(vec2(tapeFrame, floor(row / 3.0))));
  float drift = sin(row * 0.021 + uTime * 4.2) * 0.00055;
  float horizontalTear = (Hash(vec2(tapeFrame + 9.0, row)) - 0.5) *
                         0.022 * tear;
  return clamp(uv + vec2(drift + horizontalTear, 0.0),
               vec2(0.0), vec2(1.0));
}

float OrderedDither() {
  vec2 cell = mod(floor(gl_FragCoord.xy), 2.0);
  return (mod(cell.x + cell.y * 2.0, 4.0) / 4.0 - 0.375) * 0.09;
}

vec3 RetroFinish(vec3 color, vec2 uv) {
  color = floor(clamp(color + OrderedDither(), 0.0, 1.0) * 7.0 + 0.5) / 7.0;
  float scanline = 0.965 + 0.035 * sin(gl_FragCoord.y * 3.14159265);
  float tapeNoise = (Hash(floor(gl_FragCoord.xy) + floor(uTime * 24.0)) -
                     0.5) * 0.025;
  float tracking = exp(-pow((fract(uTime * 0.07) - uv.y) * 42.0, 2.0)) *
                    0.045;
  float vignette = 1.0 - smoothstep(
      0.32, 0.92, length((uv - 0.5) * vec2(1.0, 0.88)));
  color = color * (scanline + tracking) + tapeNoise;
  color *= mix(0.84, 1.0, vignette);
  return max(color, vec3(0.0));
}

vec3 ApplyNight(vec3 color, float distanceToCamera) {
  float fog = uNightFog * smoothstep(22.0, 78.0, distanceToCamera) * 0.72;
  color = mix(color, vec3(0.10, 0.14, 0.23), fog);
  return color * mix(1.0, 0.30, uNightAmount);
}

vec3 SampleColor(vec2 uv, bool fineResolution) {
  if (fineResolution) {
    return texture(uSceneColor, uv).rgb;
  }
  vec2 offset = 0.25 / uRenderGridSize;
  return 0.25 * (
      texture(uSceneColor, uv + vec2(-offset.x, -offset.y)).rgb +
      texture(uSceneColor, uv + vec2( offset.x, -offset.y)).rgb +
      texture(uSceneColor, uv + vec2(-offset.x,  offset.y)).rgb +
      texture(uSceneColor, uv + vec2( offset.x,  offset.y)).rgb);
}

float SampleDepth(vec2 uv, bool fineResolution) {
  if (fineResolution) {
    return texture(uSceneDepth, uv).r;
  }
  vec2 offset = 0.25 / uRenderGridSize;
  return min(min(
      texture(uSceneDepth, uv + vec2(-offset.x, -offset.y)).r,
      texture(uSceneDepth, uv + vec2( offset.x, -offset.y)).r),
      min(texture(uSceneDepth, uv + vec2(-offset.x,  offset.y)).r,
          texture(uSceneDepth, uv + vec2( offset.x,  offset.y)).r));
}

void main() {
  if (uAsciiEnabled == 0) {
    vec2 sceneUV = VhsWarp(vTexCoord);
    vec2 chroma = vec2(0.75 / uScreenSize.x, 0.0);
    vec3 sceneColor = vec3(
        texture(uSceneColor, clamp(sceneUV + chroma, 0.0, 1.0)).r,
        texture(uSceneColor, sceneUV).g,
        texture(uSceneColor, clamp(sceneUV - chroma, 0.0, 1.0)).b);
    float depth = texture(uSceneDepth, sceneUV).r;
    float viewDistance = depth >= 0.99999 ? 0.0 :
        length(ReconstructViewPosition(sceneUV, depth));
    fragColor = vec4(
        RetroFinish(ApplyNight(sceneColor, viewDistance), vTexCoord), 1.0);
    return;
  }

  vec2 warpedUV = VhsWarp(vTexCoord);
  vec2 fineCell = floor(warpedUV * uRenderGridSize);
  vec2 coarseCell = floor(warpedUV * uCoarseGridSize);
  vec2 coarseCellCenter = (coarseCell + 0.5) / uCoarseGridSize;
  float focusDistance = length(
      (coarseCellCenter - uFocusUV) * uScreenSize);
  bool fineResolution = focusDistance <= uDetailRadiusPixels;
  for (int i = 0; i < uDetailFocusCount; ++i) {
    float detailFocusDistance =
        length((coarseCellCenter - uDetailFocuses[i].xy) * uScreenSize);
    fineResolution = fineResolution ||
        detailFocusDistance <= uDetailFocuses[i].z;
  }
  vec2 activeGridSize =
      fineResolution ? uRenderGridSize : uCoarseGridSize;
  vec2 activeCell =
      fineResolution ? fineCell : coarseCell;
  vec2 local = fract(warpedUV * activeGridSize);
  vec2 cellUV = (activeCell + 0.5) / activeGridSize;
  vec2 texel = 1.0 / activeGridSize;

  vec3 sourceColor = SampleColor(cellUV, fineResolution);
  float depth = SampleDepth(cellUV, fineResolution);
  if (depth >= 0.99999) {
    fragColor = vec4(
        RetroFinish(ApplyNight(sourceColor, 0.0), vTexCoord), 1.0);
    return;
  }

  float leftDepth = SampleDepth(
      cellUV - vec2(texel.x, 0.0), fineResolution);
  float rightDepth = SampleDepth(
      cellUV + vec2(texel.x, 0.0), fineResolution);
  float downDepth = SampleDepth(
      cellUV - vec2(0.0, texel.y), fineResolution);
  float upDepth = SampleDepth(
      cellUV + vec2(0.0, texel.y), fineResolution);
  vec3 centerPosition = ReconstructViewPosition(cellUV, depth);
  vec3 leftPosition = leftDepth >= 0.99999 ? centerPosition :
      ReconstructViewPosition(cellUV - vec2(texel.x, 0.0), leftDepth);
  vec3 rightPosition = rightDepth >= 0.99999 ? centerPosition :
      ReconstructViewPosition(cellUV + vec2(texel.x, 0.0), rightDepth);
  vec3 downPosition = downDepth >= 0.99999 ? centerPosition :
      ReconstructViewPosition(cellUV - vec2(0.0, texel.y), downDepth);
  vec3 upPosition = upDepth >= 0.99999 ? centerPosition :
      ReconstructViewPosition(cellUV + vec2(0.0, texel.y), upDepth);
  vec3 horizontal = abs(leftPosition.z - centerPosition.z) <
                    abs(rightPosition.z - centerPosition.z)
      ? centerPosition - leftPosition : rightPosition - centerPosition;
  vec3 vertical = abs(downPosition.z - centerPosition.z) <
                  abs(upPosition.z - centerPosition.z)
      ? centerPosition - downPosition : upPosition - centerPosition;
  vec3 normal = cross(horizontal, vertical);
  if (dot(normal, normal) < 0.000001) {
    normal = vec3(0.0, 1.0, 0.0);
  } else {
    normal = normalize(normal);
  }

  float viewDistance = length(centerPosition);
  float depthEdge = max(
      max(abs(viewDistance - length(leftPosition)),
          abs(viewDistance - length(rightPosition))),
      max(abs(viewDistance - length(downPosition)),
          abs(viewDistance - length(upPosition)))) /
      max(viewDistance, 1.0);
  vec3 leftColor = SampleColor(
      cellUV - vec2(texel.x, 0.0), fineResolution);
  vec3 rightColor = SampleColor(
      cellUV + vec2(texel.x, 0.0), fineResolution);
  vec3 downColor = SampleColor(
      cellUV - vec2(0.0, texel.y), fineResolution);
  vec3 upColor = SampleColor(
      cellUV + vec2(0.0, texel.y), fineResolution);
  float localContrast = max(
      max(length(sourceColor - leftColor), length(sourceColor - rightColor)),
      max(length(sourceColor - downColor), length(sourceColor - upColor)));
  float edgeStrength = clamp(depthEdge * 24.0 + localContrast * 0.8, 0.0, 1.0);
  float luminance = dot(sourceColor, vec3(0.299, 0.587, 0.114));
  float lighting = ProcessLighting(normal);
  float fog = FogAmount(viewDistance);
  sourceColor = mix(sourceColor, vec3(0.20, 0.22, 0.21), fog);
  float glyphDensity = clamp(
      luminance * mix(0.68, 1.0, lighting) +
      (1.0 - abs(normal.y)) * 0.08 + edgeStrength * 0.30, 0.0, 1.0);
  glyphDensity = mix(glyphDensity, luminance, fog * 0.45);
  int glyphIndex = int(round(glyphDensity * float(uGlyphCount - 1)));

  vec4 glyphUV = uGlyphUV[glyphIndex];
  vec4 glyphBounds = uGlyphBounds[glyphIndex];
  vec2 glyphLocal = (local - glyphBounds.xy) /
                    max(glyphBounds.zw - glyphBounds.xy, vec2(0.0001));
  float insideGlyph = step(glyphBounds.x, local.x) *
                      step(glyphBounds.y, local.y) *
                      step(local.x, glyphBounds.z) *
                      step(local.y, glyphBounds.w);
  vec2 atlasUV = vec2(mix(glyphUV.x, glyphUV.z, glyphLocal.x),
                      mix(glyphUV.w, glyphUV.y, glyphLocal.y));
  float glyphAlpha = texture(uGlyphAtlas, atlasUV).r * insideGlyph;
  if (uBoldGlyphs != 0) {
    glyphAlpha = pow(glyphAlpha, 0.68);
  }

  vec3 foreground = sourceColor * (0.90 - edgeStrength * 0.05);
  vec3 background = uShowBackground != 0 ? sourceColor : vec3(0.015);
  foreground = ApplyNight(foreground, viewDistance);
  background = ApplyNight(background, viewDistance);
  fragColor = vec4(
      RetroFinish(mix(background, foreground, glyphAlpha), vTexCoord), 1.0);
}
