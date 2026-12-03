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

glm::vec3 getPerpendicularAxis(const glm::vec3& a, const glm::vec3& b) {
  glm::vec3 axis = glm::cross(a, b);
  float len2 = glm::dot(axis, axis);

  return axis / glm::sqrt(len2);
}

bool boneheadcheck(bool isHead, uint32_t bonecode, Ragdoll* ragdoll,
                   ModelGroupClass* modelgroup) {
  const auto& bone = modelgroup->Bonemap[bonecode];
  BoneResult* boneresult = &ragdoll->Modelthing->BoneResultmapVector[bonecode];
  Ragdoll::RagdollBone* ragbone = &ragdoll->Bones[bonecode];
  float radius = ragbone->bonelength * 1.f / 5.f;
  if (radius < 0.05f) radius = 0.05f;

  glm::vec3* realpos;
  if (isHead) {
    realpos = &boneresult->head;
  } else {
    realpos = &boneresult->tail;
  }

  glm::vec3 checkpos = *realpos;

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

  for (auto& [index, loopragbone] : ragdoll->Bones) {
    if (index != bonecode) {
      BoneResult* tempboneresult =
          &ragdoll->Modelthing->BoneResultmapVector[index];

      float tempradius = loopragbone.bonelength / 5.f;

      if (tempradius < 0.1f) continue;
      glm::vec3 bonenormal =
                    glm::normalize(tempboneresult->head - tempboneresult->tail),
                bonemiddle =
                    (tempboneresult->head + tempboneresult->tail) / 2.f;

      for (int i = 0; i < 2; i++) {
        glm::vec3 bonecheckpos =
            bonemiddle +
            bonenormal * ((i ? 1 : -1) * loopragbone.bonelength / 4.f) +
            ragdoll->position;
        float tempdist = glm::distance(bonecheckpos, checkpos) - tempradius;
        if (tempdist < radius) {
          return true;
        }
      }
    }
  }

  return dist >= 0.f;
}

bool poscheck(glm::vec3 pos, Ragdoll* ragdoll, float radius) {
  pos += ragdoll->position;

  if (radius < 0.025f) radius = 0.025f;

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

  for (auto& [index, loopragbone] : ragdoll->Bones) {
    BoneResult* tempboneresult =
        &ragdoll->Modelthing->BoneResultmapVector[index];

    float tempradius = loopragbone.bonelength / 5.f;

    if (tempradius < 0.1f) continue;
    glm::vec3 bonenormal =
                  glm::normalize(tempboneresult->head - tempboneresult->tail),
              bonemiddle = (tempboneresult->head + tempboneresult->tail) / 2.f;

    for (int i = 0; i < 2; i++) {
      glm::vec3 bonecheckpos =
          bonemiddle +
          bonenormal * ((i ? 1 : -1) * loopragbone.bonelength / 4.f) +
          ragdoll->position;
      float tempdist = glm::distance(bonecheckpos, checkpos) - tempradius;
      if (tempdist < radius) {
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

  if (ragbone->bonelife > 3.5f) {
    boneresult->check = true;
    return;
  }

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

  float radius = ragbone->bonelength * 1.f / 5.f;
  if (radius < 0.05f) radius = 0.05f;

  if (boneresult->check) return;

  ragbone->headvel.z -= ragdoll->gravity * updatedeltaTime / 2.f;
  ragbone->tailvel.z -= ragdoll->gravity * updatedeltaTime / 2.f;

  glm::vec3 originalhead = boneresult->head, originaltail = boneresult->tail;

  glm::vec3 originalnormal =
      glm::normalize(boneresult->head - boneresult->tail);

  int dist =
      int(glm::length(ragbone->headvel) * 4.f * updatedeltaTime / radius + 1);

  for (int i = 1; i <= dist; i++) {
    boneresult->head += ragbone->headvel * (updatedeltaTime / dist);

    bool collided = boneheadcheck(true, bonecode, ragdoll, modelgroup);

    if (collided) {
      break;
    }
  }

  dist =
      int(glm::length(ragbone->tailvel) * 4.f * updatedeltaTime / radius + 1);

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

    dist = int(glm::distance(boneresult->head, parentresult->tail) * 4.f *
                   updatedeltaTime / radius +
               1);

    glm::vec3 headorigin = boneresult->head;
    glm::vec3 head = parentresult->tail;

    bool check = false;
    for (int i = 1; i <= dist; i++) {
      glm::vec3 temp = glm::mix(headorigin, head, (i - 1) / (float)dist);

      if (poscheck(temp, ragdoll, radius)) {
        check = true;
        boneresult->head = glm::mix(headorigin, head, i / (float)dist);
        break;
      }
    }
    if (!check) {
      boneresult->head = head;
    }
    ragbone->headvel += (head - headorigin) * 4.f * updatedeltaTime;
    ragdoll->Bones[parent].tailvel -=
        (head - headorigin) * 4.f * updatedeltaTime;
  }

  float len = glm::distance(boneresult->head, boneresult->tail);

  if (len != ragbone->bonelength) {
    dist = int(glm::abs(len - ragbone->bonelength) * updatedeltaTime * 4.f /
                   radius +
               1);

    glm::vec3 tailorigin = boneresult->tail;
    glm::vec3 tail =
        boneresult->head - glm::normalize(boneresult->head - boneresult->tail) *
                               ragbone->bonelength;

    bool check = false;
    for (int i = 1; i <= dist; i++) {
      glm::vec3 temp = glm::mix(tailorigin, tail, (i - 1) / (float)dist);

      if (poscheck(temp, ragdoll, radius)) {
        check = true;
        boneresult->tail = glm::mix(tailorigin, tail, i / (float)dist);
        break;
      }
    }
    if (!check) {
      boneresult->tail = tail;
    }
    ragbone->tailvel += (tail - tailorigin) * 8.f * updatedeltaTime;
    ragbone->headvel -= (tail - tailorigin) * 8.f * updatedeltaTime;
  }

  if (parent != uint32_t(-1)) {
    BoneResult* parentresult =
        &ragdoll->Modelthing->BoneResultmapVector[parent];

    glm::vec3 parentDir =
        ragbone->parenttochildrot *
        glm::normalize(parentresult->tail - parentresult->head);

    glm::vec3 childDir = glm::normalize(boneresult->tail - boneresult->head);

    if (glm::length(parentresult->tail - parentresult->head) > 0.0001f &&
        glm::length(boneresult->tail - boneresult->head) > 0.0001f) {
      float cosAngle = glm::clamp(glm::dot(parentDir, childDir), -1.0f, 1.0f);
      float degrees = glm::degrees(glm::acos(cosAngle));

      ragbone->tailvel += (parentDir * ragbone->bonelength + boneresult->head -
                           boneresult->tail) *
                          4.f * updatedeltaTime;
      if (degrees > 60.f || ragbone->isanewbone) {
        if (ragbone->isanewbone)
          degrees *= -1;
        else
          degrees = 60.f - degrees;

        parentDir = glm::angleAxis(glm::radians(degrees),
                                   getPerpendicularAxis(parentDir, childDir)) *
                    childDir;

        bool check = false;

        glm::vec3 checkpos = boneresult->tail;

        float lerpmax = 64;

        for (int i = 1; i <= lerpmax; i++) {
          glm::vec3 newnromal = glm::slerp(childDir, parentDir, i / lerpmax);

          checkpos = boneresult->head + newnromal * ragbone->bonelength;

          if (poscheck(checkpos, ragdoll, ragbone->bonelength * 1.f / 5.f)) {
            check = true;
            glm::vec3 newernromal =
                glm::slerp(childDir, parentDir, (i - 1) / lerpmax);

            checkpos = boneresult->head + newernromal * ragbone->bonelength;
            break;
          }
        }

        if (!check) {
          checkpos = boneresult->head + parentDir * ragbone->bonelength;
        }

        boneresult->tail = checkpos;
      }
    }
  }

  float lerpamount = std::pow(0.1f, updatedeltaTime);

  ragbone->headvel.x *= lerpamount;
  ragbone->tailvel.x *= lerpamount;
  ragbone->headvel.y *= lerpamount;
  ragbone->tailvel.y *= lerpamount;

  if (ragbone->headvel.z < -64.f) ragbone->headvel.z = -64.f;
  if (ragbone->tailvel.z < -64.f) ragbone->headvel.z = -64.f;

  glm::vec3 newnormal = glm::normalize(boneresult->head - boneresult->tail);

  boneresult->rot = glm::rotation(originalnormal, newnormal) * boneresult->rot;

  boneresult->check = true;
  if (glm::distance(originalhead, boneresult->head) < 0.001f &&
      glm::distance(originaltail, boneresult->tail) < 0.001f)
    ragbone->bonelife += updatedeltaTime;
  else {
    ragbone->bonelife = 0;
  }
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

  ragdoll->lifetime -= updatedeltaTime;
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
  ragdoll->lifetime = 15.f;
  ragdoll->cameraoffset = SourceEntity->cameraoffset;
  ragdoll->gravity = SourceEntity->gravity;
  ragdoll->position = SourceEntity->position;
  ragdoll->radius =
      SourceEntity->hitboxradius + SourceEntity->hitboxlength / 5.f;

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

        ragdoll->Bones[newboneindex].isanewbone = true;

        ragdoll->Modelthing->BoneResultmapVector[newboneindex];
        ragdoll->Modelthing->BoneResultmapVector[newboneindex].head =
            ragdoll->Modelthing->BoneResultmapVector[tempbone.parent].tail;
        ragdoll->Modelthing->BoneResultmapVector[newboneindex].tail =
            ragdoll->Modelthing->BoneResultmapVector[tempbone.child].head;
      }
    }
  }

  for (auto& [index, bone] : ragdoll->Modelthing->BoneResultmapVector) {
    ragdoll->Bones[index];
  }

  for (const auto& namething : ragdoll->Modelthing->names) {
    if (ModelGroupMap.contains(namething) && namething != "") {
      ModelGroupClass* modelgroup = &ModelGroupMap[namething];
      for (auto& [code, bone] : ragdoll->Bones) {
        if (modelgroup->Bonemap.contains(code)) {
          uint32_t parent = modelgroup->Bonemap[code].parent;
          if (parent != uint32_t(-1)) {
            ragdoll->Bones[code].parenttochildrot =
                glm::rotation(glm::normalize(modelgroup->Bonemap[parent].tail -
                                             modelgroup->Bonemap[parent].head),
                              glm::normalize(modelgroup->Bonemap[code].tail -
                                             modelgroup->Bonemap[code].head));
          } else {
            bone.parenttochildrot = glm::quat(1, 0, 0, 0);
          }
        } else {
          bone.parenttochildrot = glm::quat(1, 0, 0, 0);
        }
      }
    }
  }

  float maxlen = 0.f;
  for (auto& [index, bone] : ragdoll->Modelthing->BoneResultmapVector) {
    ragdoll->Bones[index].bonelength = glm::distance(bone.head, bone.tail);

    if (maxlen < ragdoll->Bones[index].bonelength) {
      maxlen = ragdoll->Bones[index].bonelength;
    }

    glm::quat tempquat = glm::angleAxis(
        glm::radians(ragdoll->Modelthing->lookdir.x), glm::vec3(0, 0, 1));

    bone.head = tempquat * bone.head;

    bone.tail = tempquat * bone.tail;

    bone.rot = tempquat * bone.rot;
  }

  ragdoll->Modelthing->lookdir.x = 0;

  glm::vec3 velvec = SourceEntity->velocityvec3;
  velvec.x += SourceEntity->movevec2.x;
  velvec.y += SourceEntity->movevec2.y;

  for (auto& [index, bone] : ragdoll->Modelthing->BoneResultmapVector) {
    ragdoll->Bones[index].headvel = velvec * 1.5f;
    ragdoll->Bones[index].tailvel = velvec * 1.5f;
  }

  ragdoll->weight = SourceEntity->weight;
  ragdoll->SourceEntity = SourceEntity;

  uint32_t index = RagdollMapEmptyIndex();
  Ragdolls[index] = ragdoll;
}