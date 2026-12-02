#include "ragdoll.h"

#include <SDL3/SDL_log.h>

#include "deltaTime.h"
#include "mapdata.h"
#include "model.h"
#include "physics.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/quaternion.hpp>
#include <glm/gtx/rotate_vector.hpp>

std::map<uint32_t, Ragdoll*> Ragdolls;

std::queue<uint32_t> RagdolldeleteQueue;

bool boneheadcheck(bool isHead, uint32_t bonecode, Ragdoll* ragdoll,
                   ModelGroupClass* modelgroup) {
  const auto& bone = modelgroup->Bonemap[bonecode];
  BoneResult* boneresult = &ragdoll->Modelthing->BoneResultmapVector[bonecode];
  Ragdoll::RagdollBone* ragbone = &ragdoll->Bones[bonecode];
  float radius = ragbone->bonelength * 2.f / 3.f;
  if (radius < 0.05f) radius = 0.05f;

  glm::vec3* realpos;
  if (isHead) {
    realpos = &boneresult->head;
  } else {
    realpos = &boneresult->tail;
  }

  glm::vec3 checkpos = *realpos;

  checkpos = glm::angleAxis(glm::radians(ragdoll->Modelthing->lookdir.x),
                            glm::vec3(0, 0, 1)) *
             checkpos;

  checkpos *= ragdoll->Modelthing->size;
  checkpos = ragdoll->Modelthing->rot * checkpos;

  checkpos += ragdoll->position;

  uint32_t parentcode = bone.parent;

  std::vector<std::array<uint32_t, 3>> Faces;
  bool solid = BSPthing(checkpos, radius, 0, Faces);

  float dist = -1.f;
  glm::vec3 result = glm::vec3(0);
  glm::vec3 resultnormal = glm::vec3(0);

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
      resultnormal = normal;
      result = normal * (radius - tempdist);
    }
  }

  if (isHead) {
    ragbone->headvel -= result * updatedeltaTime;
  } else {
    ragbone->tailvel -= result * updatedeltaTime;
  }

  if (resultnormal.z < -0.35f) {
    if (isHead) {
      ragbone->headvel.z = -0.01f;
    } else {
      ragbone->tailvel.z = -0.01f;
    }
  }

  *realpos -= result;
  return dist >= 0.f;
}

bool poscheck(glm::vec3 pos, Ragdoll* ragdoll, float radius) {
  pos = glm::angleAxis(glm::radians(ragdoll->Modelthing->lookdir.x),
                       glm::vec3(0, 0, 1)) *
        pos;

  pos *= ragdoll->Modelthing->size;
  pos = ragdoll->Modelthing->rot * pos;

  pos += ragdoll->position;

  if (radius < 0.05f) radius = 0.05f;

  glm::vec3 checkpos = pos;

  std::vector<std::array<uint32_t, 3>> Faces;
  bool solid = BSPthing(checkpos, radius, 0, Faces);

  float dist = -1.f;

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
    if (tempdist < radius) {
      return true;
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
  if (ragbone->bonelength < 0.05f) {
    if (parent != uint32_t(-1)) {
      applyboneragdoll(parent, modelgroup, ragdoll);
      BoneResult* parentresult =
          &ragdoll->Modelthing->BoneResultmapVector[parent];

      boneresult->head = parentresult->tail;
      boneresult->tail =
          ragbone->bonelength *
              glm::normalize(parentresult->tail - parentresult->head) +
          boneresult->head;
    }

    boneresult->check = true;
    return;
  }

  float radius = ragbone->bonelength * 2.f / 3.f;
  if (radius < 0.05f) radius = 0.05f;

  if (boneresult->check) return;

  ragbone->headvel.z -= ragdoll->gravity * updatedeltaTime / 2.f;
  ragbone->tailvel.z -= ragdoll->gravity * updatedeltaTime / 2.f;

  glm::vec3 originalhead = boneresult->head, originaltail = boneresult->tail;

  glm::vec3 originalnormal =
      glm::normalize(boneresult->head - boneresult->tail);

  int dist = int(glm::length(ragbone->headvel) * updatedeltaTime / radius + 1);

  for (int i = 1; i <= dist; i++) {
    boneresult->head += ragbone->headvel * (updatedeltaTime / dist);

    bool collided = boneheadcheck(true, bonecode, ragdoll, modelgroup);

    if (collided) {
      break;
    }
  }

  dist = int(glm::length(ragbone->tailvel) * updatedeltaTime / radius + 1);

  for (int i = 1; i <= dist; i++) {
    boneresult->tail += ragbone->tailvel * (updatedeltaTime / dist);

    bool collided = boneheadcheck(false, bonecode, ragdoll, modelgroup);

    if (collided) {
      break;
    }
  }

  if (parent != uint32_t(-1)) {
    applyboneragdoll(parent, modelgroup, ragdoll);
    BoneResult* parentresult =
        &ragdoll->Modelthing->BoneResultmapVector[parent];

    boneresult->head = parentresult->tail;
  }

  float len = glm::distance(boneresult->head, boneresult->tail);

  if (len != ragbone->bonelength) {
    glm::vec3 normal = glm::normalize(boneresult->head - boneresult->tail);

    boneresult->tail = boneresult->head - normal * ragbone->bonelength;
  }

  if (parent != uint32_t(-1)) {
    glm::vec3 normal = glm::normalize(boneresult->head - boneresult->tail);
    BoneResult* parentresult =
        &ragdoll->Modelthing->BoneResultmapVector[parent];

    glm::quat tempquat = boneresult->rot, resultquat = glm::quat(1, 0, 0, 0);
    tempquat = glm::inverse(parentresult->rot) * tempquat;

    glm::vec3 axis = glm::axis(tempquat);
    float degrees = glm::degrees(glm::angle(tempquat));

    if (degrees > 45.f) {
      degrees = 45.f - degrees;

      bool check = false;

      glm::vec3 checkpos = boneresult->tail;

      for (int i = degrees; i <= 0; i += 1) {
        resultquat = glm::angleAxis(glm::radians((float)i), axis);

        checkpos =
            boneresult->head - (resultquat * normal) * ragbone->bonelength;

        if (!poscheck(checkpos, ragdoll, ragbone->bonelength * 2.f / 3.f)) {
          check = true;
          break;
        }
      }
      if (check) boneresult->tail = checkpos;
    }
  }

  float lerpamount = std::pow(0.001f, updatedeltaTime);

  ragbone->headvel.x *= lerpamount;
  ragbone->tailvel.x *= lerpamount;
  ragbone->headvel.y *= lerpamount;
  ragbone->tailvel.y *= lerpamount;

  if (ragbone->headvel.z < -64.f) ragbone->headvel.z = -64.f;
  if (ragbone->tailvel.z < -64.f) ragbone->headvel.z = -64.f;

  glm::vec3 newnormal = glm::normalize(boneresult->head - boneresult->tail);

  boneresult->rot = glm::rotation(originalnormal, newnormal) * boneresult->rot;

  boneresult->check = true;
}

void UpdateRagdoll(Ragdoll* ragdoll) {
  SDL_Log("START");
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

  ragdoll->lifetime -= updatedeltaTime;
  SDL_Log("END");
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

struct newbone {
  uint32_t child, parent;
};

void RagdollSpawn(Entity* SourceEntity) {
  Ragdoll* ragdoll = new Ragdoll();
  ragdoll->lifetime = 10.f;
  ragdoll->cameraoffset = SourceEntity->cameraoffset;
  ragdoll->gravity = SourceEntity->gravity;
  ragdoll->position = SourceEntity->position;
  ragdoll->radius =
      SourceEntity->hitboxradius + SourceEntity->hitboxlength / 2.f;

  ragdoll->Modelthing = new Modeltransform(*SourceEntity->Modelthing);

  std::queue<newbone> boneque;

  for (auto& namething : ragdoll->Modelthing->names) {
    if (ModelGroupMap.contains(namething) && namething != "") {
      if (!ModelGroupMap.contains(namething + "butragdoll")) {
        ModelGroupMap[namething + "butragdoll"] = ModelGroupMap[namething];
      }
      namething += "butragdoll";
    }
  }

  std::queue<uint32_t> parentless;

  for (const auto& namething : ragdoll->Modelthing->names) {
    if (ModelGroupMap.contains(namething) && namething != "") {
      ModelGroupClass* modelgroup = &ModelGroupMap[namething];
      for (auto& [code, bone] : modelgroup->Bonemap) {
        if (bone.parent != uint32_t(-1)) {
          if (glm::distance(modelgroup->Bonemap[bone.parent].tail, bone.head) >
              0.001f)
            boneque.push(newbone{code, bone.parent});
        } else {
          parentless.push(code);
        }
      }
    }
  }

  uint32_t base = parentless.front();
  parentless.pop();

  while (!parentless.empty()) {
    uint32_t temp = parentless.front();
    parentless.pop();
    boneque.push(newbone{temp, base});
  }

  while (!boneque.empty()) {
    newbone tempbone = boneque.front();
    boneque.pop();
    for (const auto& namething : ragdoll->Modelthing->names) {
      if (ModelGroupMap.contains(namething) && namething != "") {
        ModelGroupClass* modelgroup = &ModelGroupMap[namething];
        uint32_t newboneindex =
            getboneindex(std::to_string(tempbone.child) + "/" +
                         std::to_string(tempbone.parent));

        modelgroup->Bonemap[newboneindex];
        modelgroup->Bonemap[newboneindex].parent = tempbone.parent;
        modelgroup->Bonemap[newboneindex].head =
            modelgroup->Bonemap[tempbone.parent].tail;
        modelgroup->Bonemap[newboneindex].tail =
            modelgroup->Bonemap[tempbone.child].head;
        modelgroup->Bonemap[tempbone.child].parent = newboneindex;

        ragdoll->Modelthing->BoneResultmapVector[newboneindex];
        ragdoll->Modelthing->BoneResultmapVector[newboneindex].head =
            ragdoll->Modelthing->BoneResultmapVector[tempbone.parent].tail;
        ragdoll->Modelthing->BoneResultmapVector[newboneindex].tail =
            ragdoll->Modelthing->BoneResultmapVector[tempbone.child].head;
      }
    }
  }

  float maxlen = 0.f;
  for (auto& [index, bone] : ragdoll->Modelthing->BoneResultmapVector) {
    ragdoll->Bones[index].bonelength = glm::distance(bone.head, bone.tail);

    if (maxlen < ragdoll->Bones[index].bonelength) {
      maxlen = ragdoll->Bones[index].bonelength;
    }
  }

  glm::vec3 velvec = SourceEntity->velocityvec3;
  velvec.x += SourceEntity->movevec2.x;
  velvec.y += SourceEntity->movevec2.y;

  for (auto& [index, bone] : ragdoll->Modelthing->BoneResultmapVector) {
    ragdoll->Bones[index].headvel = velvec;
    ragdoll->Bones[index].tailvel = velvec;
  }

  ragdoll->weight = SourceEntity->weight;
  ragdoll->SourceEntity = SourceEntity;

  uint32_t index = RagdollMapEmptyIndex();
  Ragdolls[index] = ragdoll;
}