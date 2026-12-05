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
    float bonelength;
    bool isanewbone = false, haschildren = false, tailcollided = false;
    glm::vec3 headvel = glm::vec3(0), tailvel = glm::vec3(0), originalnormal;

    glm::vec3 restDir = glm::vec3(0, 0, 1);
    glm::quat restRot = glm::quat(1, 0, 0, 0);
  };

  std::unordered_map<uint32_t, RagdollBone> Bones;

  ModelGroupClass* modelgroup;
  std::vector<uint32_t> BoneDFSlist;

  ~Ragdoll() {
    if (Modelthing != NULL) delete (Modelthing);
  }
};

LIB_API extern std::map<uint32_t, Ragdoll*> Ragdolls;
LIB_API extern std::queue<uint32_t> RagdolldeleteQueue;

extern "C" {
LIB_API void RagdollSpawn(Entity* SourceEntity);
LIB_API void UpdateRagdoll(Ragdoll* ragdoll);
}