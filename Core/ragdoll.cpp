#include "ragdoll.h"

#include <SDL3/SDL_log.h>

#include "deltaTime.h"
#include "mapdata.h"
#include "physics.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>

std::map<uint32_t, Ragdoll*> Ragdolls;

std::queue<uint32_t> RagdolldeleteQueue;

bool boneheadcheck(bool isHead, uint32_t bonecode, Ragdoll* ragdoll,
                   ModelGroupClass* modelgroup) {
  const auto& bone = modelgroup->Bonemap[bonecode];
  BoneResult* boneresult = &ragdoll->Modelthing->BoneResultmapVector[bonecode];
  Ragdoll::RagdollBone* ragbone = &ragdoll->Bones[bonecode];
  float radius = ragbone->bonelength / 2.f;

  glm::vec3* realpos;
  if (isHead) {
    realpos = &boneresult->head;
  } else {
    realpos = &boneresult->tail;
  }

  glm::vec3 checkpos = *realpos + ragdoll->position;

  uint32_t parentcode = bone.parent;

  std::vector<std::array<uint32_t, 3>> Faces;
  bool solid = BSPthing(checkpos, 0.1f, 0, Faces);

  float dist = -1.f;
  glm::vec3 result = glm::vec3(0);

  if (solid) {
    Faces.clear();
    recursiveBSPadd(0, Faces);
  }

  for (auto& face : Faces) {
    glm::vec3 tempresult;
    tempresult = closestPointTriangle(checkpos, GlobalMapBSP->Points[face[0]],
                                      GlobalMapBSP->Points[face[1]],
                                      GlobalMapBSP->Points[face[2]]);
    float tempdist = glm::distance(tempresult, checkpos);
    if (tempdist < radius && (dist < 0.f || dist > tempdist)) {
      dist = tempdist;
      glm::vec3 normal = glm::normalize(tempresult - checkpos);
      result = normal * (radius - tempdist);
    }
  }

  if (isHead) {
    ragbone->headvel -= result;
  } else {
    ragbone->tailvel -= result;
  }

  *realpos -= result;
  return dist > 0.f;
}

void applyboneragdoll(const uint32_t& bonecode, ModelGroupClass* modelgroup,
                      Ragdoll* ragdoll) {
  const auto& bone = modelgroup->Bonemap[bonecode];
  BoneResult* boneresult = &ragdoll->Modelthing->BoneResultmapVector[bonecode];
  Ragdoll::RagdollBone* ragbone = &ragdoll->Bones[bonecode];

  uint32_t parent = bone.parent;
  if (boneresult->check) return;

  ragbone->headvel.z -= ragdoll->gravity * renderdeltaTime / 2.f;
  ragbone->tailvel.z -= ragdoll->gravity * renderdeltaTime / 2.f;

  glm::vec3 originalnormal =
      glm::normalize(boneresult->head - boneresult->tail);

  float len = glm::distance(boneresult->head, boneresult->tail);

  if (len < ragbone->bonelength) {
    glm::vec3 temppos = boneresult->head / 2.f + boneresult->tail / 2.f;

    boneresult->head = originalnormal * ragbone->bonelength / 2.f + temppos;
    boneresult->tail = originalnormal * ragbone->bonelength / -2.f + temppos;
  }

  if (parent != uint32_t(-1)) {
    applyboneragdoll(parent, modelgroup, ragdoll);
    BoneResult* parentresult =
        &ragdoll->Modelthing->BoneResultmapVector[parent];

    glm::vec3 tail = parentresult->tail;

    float originlen =
              glm::distance(bone.head, modelgroup->Bonemap[parent].tail),
          currentlen = glm::distance(boneresult->head, tail);

    {
      if (originlen < currentlen) {
        glm::vec3 tempoffset =
            glm::normalize(boneresult->head - tail) * originlen;
        ragbone->tailvel -= tempoffset / 2.f;
        ragbone->headvel -= tempoffset / 2.f;
        boneresult->tail += tempoffset + tail - boneresult->head;
        boneresult->head = tempoffset + tail;
      }
    }
  } else {
    glm::vec3 bonehead = glm::length(bone.head) * -originalnormal;

    ragbone->tailvel += (bonehead - boneresult->head) / 4.f;
    ragbone->headvel += (bonehead - boneresult->head) / 4.f;
  }

  glm::vec3 bonenormal = glm::normalize(bone.tail - bone.head);

  if (parent != uint32_t(-1)) {
    BoneResult* parentresult =
        &ragdoll->Modelthing->BoneResultmapVector[parent];
    bonenormal = parentresult->rot * bonenormal;
  }

  float dot =
      glm::dot(bonenormal, glm::normalize(boneresult->tail - boneresult->head));
  if (0.f >= dot) {
    glm::vec3 temptail = len * bonenormal + boneresult->head;
    ragbone->tailvel += (temptail - boneresult->tail) * 2.f * (1.f - dot);
  }

  boneresult->check = true;

  float dist = glm::length(ragbone->headvel) * 4.f + 2;

  for (int i = 1; i <= dist; i++) {
    boneresult->head += ragbone->headvel * (renderdeltaTime / dist);

    bool collided = boneheadcheck(true, bonecode, ragdoll, modelgroup);

    if (collided) {
      ragbone->headvel.z *= -0.1f;

      float lerpamount = std::pow(0.001f, renderdeltaTime);

      ragbone->headvel.x *= lerpamount;
      ragbone->headvel.y *= lerpamount;

      break;
    }
  }

  dist = glm::length(ragbone->tailvel) * 4.f + 2;

  for (int i = 1; i <= dist; i++) {
    boneresult->tail += ragbone->tailvel * (renderdeltaTime / dist);

    bool collided = boneheadcheck(false, bonecode, ragdoll, modelgroup);

    if (collided) {
      ragbone->tailvel.z *= -0.1f;

      float lerpamount = std::pow(0.001f, renderdeltaTime);

      ragbone->tailvel.x *= lerpamount;
      ragbone->tailvel.y *= lerpamount;

      break;
    }
  }

  float lerpamount = std::pow(0.00001f, renderdeltaTime);

  ragbone->headvel.x *= lerpamount;
  ragbone->tailvel.x *= lerpamount;
  ragbone->headvel.y *= lerpamount;
  ragbone->tailvel.y *= lerpamount;

  glm::vec3 newnormal = glm::normalize(boneresult->head - boneresult->tail);

  boneresult->rot = glm::rotation(originalnormal, newnormal) * boneresult->rot;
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
  int cnt = 0;
  glm::vec3 accpos = glm::vec3(0);

  for (const auto& namething : ragdoll->Modelthing->names) {
    if (ModelGroupMap.contains(namething)) {
      ModelGroupClass* modelgroup = &ModelGroupMap[namething];
      for (auto& [code, bone] : modelgroup->Bonemap) {
        if (bone.parent == uint32_t(-1)) {
          accpos += ragdoll->Modelthing->BoneResultmapVector[code].head;
          cnt++;
        }
      }
    }
  }

  accpos /= cnt;

  for (auto& [code, bone] : ragdoll->Modelthing->BoneResultmapVector) {
    bone.head -= accpos;
    bone.tail -= accpos;
  }
  ragdoll->Modelthing->position += accpos;
  ragdoll->position += accpos;

  ragdoll->lifetime -= renderdeltaTime;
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
  ragdoll->lifetime = 10.f;
  ragdoll->cameraoffset = SourceEntity->cameraoffset;
  ragdoll->gravity = SourceEntity->gravity;
  ragdoll->position = SourceEntity->position;
  ragdoll->radius =
      SourceEntity->hitboxradius + SourceEntity->hitboxlength / 2.f;

  float maxlen = 0.f;
  for (auto& [index, bone] : SourceEntity->Modelthing->BoneResultmapVector) {
    ragdoll->Bones[index].bonelength = glm::distance(bone.head, bone.tail);

    if (maxlen < ragdoll->Bones[index].bonelength) {
      maxlen = ragdoll->Bones[index].bonelength;
    }
  }

  for (auto& [index, bone] : SourceEntity->Modelthing->BoneResultmapVector) {
    ragdoll->Bones[index].headvel =
        SourceEntity->velocityvec3 *
        (2.f - ragdoll->Bones[index].bonelength / maxlen) * 1.5f;
    ragdoll->Bones[index].tailvel =
        SourceEntity->velocityvec3 *
        (2.f - ragdoll->Bones[index].bonelength / maxlen) * 1.5f;
  }

  ragdoll->weight = SourceEntity->weight;
  ragdoll->SourceEntity = SourceEntity;
  ragdoll->Modelthing = new Modeltransform(*SourceEntity->Modelthing);
  uint32_t index = RagdollMapEmptyIndex();
  Ragdolls[index] = ragdoll;
}