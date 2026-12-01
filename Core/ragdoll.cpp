#include "ragdoll.h"

#include <SDL3/SDL_log.h>

#include "deltaTime.h"
#include "mapdata.h"
#include "physics.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>

std::map<uint32_t, Ragdoll*> Ragdolls;

std::queue<uint32_t> RagdolldeleteQueue;

bool boneheadcheck(glm::vec3 checkpos, uint32_t bonecode, Ragdoll* ragdoll,
                   ModelGroupClass* modelgroup) {
  const auto& bone = modelgroup->Bonemap[bonecode];
  BoneResult* boneresult = &ragdoll->Modelthing->BoneResultmapVector[bonecode];
  float radius = glm::distance(boneresult->head, boneresult->tail) / 2.f;

  uint32_t parentcode = bone.parent;

  std::vector<std::array<uint32_t, 3>> Faces;
  bool solid = BSPthing(checkpos, 0.1f, 0, Faces);

  float dist = 0.f;

  if (solid) {
    Faces.clear();
    recursiveBSPadd(0, Faces);
  }

  for (auto& face : Faces) {
    glm::vec3 result;
    result = closestPointTriangle(checkpos, GlobalMapBSP->Points[face[0]],
                                  GlobalMapBSP->Points[face[1]],
                                  GlobalMapBSP->Points[face[2]]);
    if (glm::distance(result, checkpos) < radius) {
      return true;
    }
  }

  for (auto& [index, bone] : ragdoll->Modelthing->BoneResultmapVector) {
    if (bonecode != index && parentcode != index &&
        modelgroup->Bonemap[index].parent != bonecode) {
      raycheckresult checkthing = capsuleraycheck(
          boneresult->head, boneresult->tail, bone.head, bone.tail);
      if (checkthing.dist > 0.01f && checkthing.dist < radius) {
        ragdoll->Bones[index].tailvel += ragdoll->Bones[bonecode].tailvel;
        ragdoll->Bones[index].headvel += ragdoll->Bones[bonecode].headvel;

        return true;
      }
    }
  }
  return false;
}

void applyboneragdoll(const uint32_t& bonecode, ModelGroupClass* modelgroup,
                      Ragdoll* ragdoll) {
  const auto& bone = modelgroup->Bonemap[bonecode];
  BoneResult* boneresult = &ragdoll->Modelthing->BoneResultmapVector[bonecode];
  Ragdoll::RagdollBone* ragbone = &ragdoll->Bones[bonecode];

  uint32_t parent = bone.parent;
  if (boneresult->check) return;

  ragbone->headvel.z -= ragdoll->gravity * renderdeltaTime / 4.f;
  ragbone->tailvel.z -= ragdoll->gravity * renderdeltaTime / 4.f;

  glm::vec3 originalhead = boneresult->head;
  boneresult->head += ragbone->headvel * renderdeltaTime;
  boneresult->tail += ragbone->tailvel * renderdeltaTime;
  bool collided = boneheadcheck(boneresult->head + ragdoll->position, bonecode,
                                ragdoll, modelgroup);
  if (collided) {
    boneresult->head -= ragbone->headvel * renderdeltaTime;
    ragbone->headvel *= -0.25f;
  }

  collided = boneheadcheck(boneresult->tail + ragdoll->position, bonecode,
                           ragdoll, modelgroup);
  if (collided) {
    boneresult->tail -= ragbone->tailvel * renderdeltaTime;
    ragbone->tailvel *= -0.25f;
  }

  if (parent != uint32_t(-1)) {
    applyboneragdoll(parent, modelgroup, ragdoll);
    glm::vec3 parenttail =
        ragdoll->Modelthing->BoneResultmapVector[parent].tail;

    ragbone->headvel += glm::normalize(parenttail - boneresult->head) / 32.f;
  }

  float len = glm::distance(boneresult->head, boneresult->tail);

  if (len < ragbone->bonelength) {
    glm::vec3 normal = glm::normalize(boneresult->tail - boneresult->head);
    ragbone->headvel += normal / 64.f;
    ragbone->tailvel -= normal / 64.f;
  }

  boneresult->check = true;

  return;
}

void UpdateRagdoll(Ragdoll* ragdoll) {
  for (auto& [code, bone] : ragdoll->Modelthing->BoneResultmapVector) {
    bone.check = false;
  }

  for (const auto& namething : ragdoll->Modelthing->names) {
    if (ModelGroupMap.contains(namething)) {
      ModelGroupClass* modelgroup = &ModelGroupMap[namething];
      for (auto& [code, bone] : modelgroup->Bonemap) {
        applyboneragdoll(code, modelgroup, ragdoll);
      }
    }
  }
}

uint32_t RagdollMapEmptyIndex() {
  if (!Ragdolls.contains(0)) {
    return 0;
  }
  uint32_t i = 1;
  while (i != 0) {
    if (!Ragdolls.contains(i)) return i;
    i++;
  }
  return 0;
}

void RagdollSpawn(Entity* SourceEntity) {
  Ragdoll* ragdoll = new Ragdoll();
  ragdoll->cameraoffset = SourceEntity->cameraoffset;
  ragdoll->gravity = SourceEntity->gravity;
  ragdoll->position = SourceEntity->position;
  ragdoll->radius =
      SourceEntity->hitboxradius + SourceEntity->hitboxlength / 2.f;

  for (auto& [index, bone] : SourceEntity->Modelthing->BoneResultmapVector) {
    ragdoll->Bones[index].bonelength = glm::distance(bone.head, bone.tail);

    ragdoll->Bones[index].headvel = SourceEntity->velocityvec3;
    ragdoll->Bones[index].tailvel = SourceEntity->velocityvec3;
  }

  ragdoll->weight = SourceEntity->weight;
  ragdoll->SourceEntity = SourceEntity;
  ragdoll->Modelthing = new Modeltransform(*SourceEntity->Modelthing);
  uint32_t index = RagdollMapEmptyIndex();
  Ragdolls[index] = ragdoll;
}