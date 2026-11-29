

#version 430

#export vec3 CDLODTerrain_worldPos();
#export vec2 CDLODTerrain_texCoord(vec3 pos);

in vec2 CDLODTerrain_aPosition; // I hate the lack of namespaces

#define VERTEX_ATTRIB_DIVISOR true

#ifdef VERTEX_ATTRIB_DIVISOR
  // Vertex attrib divisor works like a uniform
  in vec4 CDLODTerrain_uRenderData;
#else
  uniform vec4 CDLODTerrain_uRenderData;
#endif

vec2 CDLODTerrain_uOffset = CDLODTerrain_uRenderData.xy;
float CDLODTerrain_uScale = CDLODTerrain_uRenderData.z;
int CDLODTerrain_uLevel = int(CDLODTerrain_uRenderData.w);

uniform sampler2D CDLODTerrain_uHeightMap;
uniform vec2 CDLODTerrain_uTexSize;

float CDLODTerrain_fetchHeight(vec2 tex_coord) {
  return texture(CDLODTerrain_uHeightMap,
                 tex_coord / CDLODTerrain_uTexSize).r * 255.0;
}

vec3 CDLODTerrain_worldPos() {
  vec2 pos = CDLODTerrain_uOffset + CDLODTerrain_uScale * CDLODTerrain_aPosition;
  return vec3(pos.x, CDLODTerrain_fetchHeight(pos), pos.y);
}

vec2 CDLODTerrain_texCoord(vec3 pos) {
  return pos.xz / CDLODTerrain_uTexSize;
}
