#pragma once

#include "entity.h"
#include "model.h"

#ifdef _WIN32
#ifdef DLLEXPORT
#define LIB_API __declspec(dllexport)
#else
#define LIB_API __declspec(dllimport)
#endif
#else
#define LIB_API
#endif

struct Ragdoll {
  Entity* SourceEntity;

  float lifetime = 10.f;
  float radius;
  float cameraoffset;
  float weight = 1.f;
  glm::vec3 position, velocityvec3 = glm::vec3({0, 0, 0});
  float gravity = 9.81f * 6.f;

  Modeltransform* Modelthing;

  struct RagdollBone {
    glm::vec3 normal;
  };

  std::unordered_map<uint32_t, RagdollBone> Bone;

  ~Ragdoll() {
    if (Modelthing != NULL) delete (Modelthing);
  }
};

LIB_API extern std::map<uint32_t, Ragdoll*> Ragdolls;
LIB_API extern std::queue<uint32_t> RagdolldeleteQueue;

extern "C" {
LIB_API void RagdollSpawn(Entity* SourceEntity);
}