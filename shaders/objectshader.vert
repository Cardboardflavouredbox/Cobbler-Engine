#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTexCoord;
layout(location = 2) in uint boneindex1;
layout(location = 3) in float boneweight1;
layout(location = 4) in uint boneindex2;
layout(location = 5) in float boneweight2;
layout(location = 6) in uint boneindex3;
layout(location = 7) in float boneweight3;
layout(location = 8) in uint boneindex4;
layout(location = 9) in float boneweight4;
layout(location = 10) in vec3 aNormal;

uniform int IsUI;
uniform mat4 model;
uniform mat4 UIreversemodel;

uniform uint bonelist[64];
uniform mat4 restmat[64];
uniform vec3 bonehead[64];
uniform vec3 resultbonepos[64];
uniform vec4 resultbonequat[64];
uniform vec3 resultbonescale[64];
uniform mat4 transformmat;

uniform int actionsize;
uniform float lookdirx;

out vec4 vertexColor;
out vec2 TexCoord;
out vec3 Normal;
out vec3 FragPos;

int getboneindexreal(uint boneindex) {
  for (int i = 0; i < 64; i++) {
    if (i > actionsize - 1)
      return -1;
    if (bonelist[i] == boneindex)
      return i;
  }
  return -1;
}

vec3 qtransform(vec4 q, vec3 v) {

  float tx = 2.0 * (q.y * v.z - q.z * v.y);
  float ty = 2.0 * (q.z * v.x - q.x * v.z);
  float tz = 2.0 * (q.x * v.y - q.y * v.x);

  // v + w t + cross(q.xyz, t)
  float vx = v.x + q.w * tx + q.y * tz - q.z * ty;
  float vy = v.y + q.w * ty + q.z * tx - q.x * tz;
  float vz = v.z + q.w * tz + q.x * ty - q.y * tx;

  return vec3(vx, vy, vz);
}

vec4 angleAxis(float angle, vec3 v) {
  float a = angle;
  float s = sin(a * 0.5);

  return vec4(v * s, cos(a * 0.5));
}

struct BoneResult {
  vec4 pos;
  vec3 normal;
};

BoneResult getboneresult(int boneindex) {
  uint indexthing;

  if (boneindex == 0) {
    indexthing = boneindex1;
  } else if (boneindex == 1) {
    indexthing = boneindex2;
  } else if (boneindex == 2) {
    indexthing = boneindex3;
  } else {
    indexthing = boneindex4;
  }

  int index = getboneindexreal(indexthing);

  int boneindexresult = index;
  vec4 result = vec4(aPos, 1.0);
  vec4 resultcheck = result;

  vec3 NormalResult = aNormal;
  result -= vec4(bonehead[boneindexresult], 0.0);

  result = restmat[boneindexresult] * result;

  // result = resultbonescale[index + i * actionsize] * result;

  result = vec4(qtransform(resultbonequat[boneindexresult], result.xyz), 1.0);

  vec3 scaletemp = resultbonescale[boneindexresult];

  result.x *= scaletemp.x;
  result.y *= scaletemp.y;
  result.z *= scaletemp.z;

  vec3 postemp = resultbonepos[boneindexresult];
  result.x += postemp.x;
  result.y += postemp.y;
  result.z += postemp.z;

  NormalResult = mat3(restmat[boneindexresult]) * NormalResult;
  NormalResult = qtransform(resultbonequat[boneindexresult], NormalResult.xyz);

  BoneResult boneresult;
  boneresult.pos = result;
  boneresult.normal = NormalResult;

  return boneresult;
}

void main() {
  vec4 result = vec4(aPos, 1.0);

  vec3 NormalResult = aNormal;

  if (actionsize > 0) {
    result = vec4(0);
    NormalResult = vec3(0);

    for (int i = 0; i < 4; i++) {
      BoneResult tempresult = getboneresult(i);

      float weight;
      if (i == 0) {
        weight = boneweight1;
      } else if (i == 1) {
        weight = boneweight2;
      } else if (i == 2) {
        weight = boneweight3;
      } else {
        weight = boneweight4;
      }

      NormalResult += tempresult.normal * weight;
      result += tempresult.pos * weight;
    }
  }

  vec4 angleaxisresult =
      angleAxis(lookdirx * 3.141592741 / 180.0, vec3(0, 0, 1));

  result = vec4(qtransform(angleaxisresult, result.xyz), 1.0);

  NormalResult = qtransform(angleaxisresult, NormalResult);

  NormalResult = mat3(transformmat) * NormalResult;
  result = transformmat * result;

  TexCoord = aTexCoord;
  Normal = normalize(NormalResult);

  if (IsUI > 0) {
    FragPos = (UIreversemodel * result).xyz;
  } else {
    FragPos = result.xyz;
  }
  gl_Position = model * result;
  vertexColor = vec4(1.0);
}