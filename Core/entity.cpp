#include "entity.h"

#include <SDL3/SDL_log.h>

#include <cmath>

#include "camera.h"
#include "deltaTime.h"
#include "extern.h"
#include "lights.h"
#include "luathing.h"
#include "model.h"
#include "networkextern.h"
#include "physics.h"
#include "pi.h"
#include "render.h"

// Entities map. Contains all the npc Entities.
std::map<uint32_t, Entity*> Entities;
// Queue that contains all the Entities to delete this frame.
std::queue<uint32_t> EntitydeleteQueue;
// Entities Pool.
std::unordered_map<std::string, std::queue<Entity*>> EntityPool;

void RadiusDamageEntity(glm::vec3 position, Entity* tempentity,
                        uint64_t TargetEntityIndex, bool TargetIsPlayer,
                        int teamindex, uint64_t EntityIndex, float radius = 7.f,
                        float damage = 40.f, float pushback = 28.5f,
                        Entity* SourceEntity = NULL) {
  raycheckresult temp = capsuleraycheck(
      position, position,
      glm::vec3(0, 0, tempentity->hitboxradius) + tempentity->position,
      glm::vec3(0, 0, tempentity->hitboxlength - tempentity->hitboxradius) +
          tempentity->position);
  glm::vec3 normal = glm::normalize(temp.B - temp.A);

  if (temp.dist < radius + tempentity->hitboxradius &&
      ((SourceEntity != NULL && SourceEntity == tempentity) ||
       tempentity->teamindex != teamindex)) {
    normal.x *= 2;
    normal.y *= 2;

    float amount = (tempentity->hitboxradius + radius - temp.dist) /
                   (tempentity->hitboxradius + radius);

    if (amount > 0.75f) amount = 0.75f;
    amount += 0.25f;

    if (tempentity->velocityvec3.z < 0) tempentity->velocityvec3.z = 0;
    tempentity->velocityvec3 += normal * amount * pushback / tempentity->weight;
    EntityDamageInfo infothing;

    infothing.damage = damage * amount;

    if (SourceEntity != NULL && SourceEntity == tempentity) {
      infothing.damage *= 3.f / 5.f;
    }

    infothing.FromPlayer = false;
    infothing.SourceEntityIndex = EntityIndex;
    infothing.TargetEntityIndex = TargetEntityIndex;
    infothing.TargetIsPlayer = TargetIsPlayer;
    for (int i = 0; i < 3; i++) infothing.pushdir[i] = 0;
    DamageEntity(infothing, false);
  }
}

void RadiusDamage(Entity* entity, glm::vec3 position, int teamindex,
                  float radius = 7.f, float damage = 40.f,
                  float pushback = 28.5f) {
  uint32_t lightindex = LightMapEmptyIndex();
  Lights[lightindex] = new TempLight(lightindex, 1.f);
  Lights[lightindex]->position = position;
  Lights[lightindex]->color[0] = 1;
  Lights[lightindex]->color[1] = 0.9f;
  Lights[lightindex]->color[2] = 0;
  ParticleSpawn(ParticleSpawnInfo{0, {position[0], position[1], position[2]}},
                true);
  for (auto& i : Entities) {
    RadiusDamageEntity(position, i.second, i.first, false, teamindex,
                       entity->EntityIndex, radius, damage, pushback,
                       entity->SourceEntity);
  }
  for (auto& i : GlobalNetworkStuff->PlayerNetStuff) {
    RadiusDamageEntity(position, i.second.PlayerEntity, i.first, true,
                       teamindex, entity->EntityIndex, radius, damage, pushback,
                       entity->SourceEntity);
  }
}

glm::vec3 setvec3dir(glm::vec2 dir) {
  float ps = std::sin(dir.x * PI / 180.f);
  float pc = std::cos(dir.x * PI / 180.f);
  float what = std::cos(dir.y * PI / 180.f);
  return glm::normalize(
      glm::vec3{-ps * what, pc * what, std::sin(dir.y * PI / 180.f)});
}

glm::quat setquatfromdir(glm::vec3 dir) {
  return glm::quatLookAt(dir, glm::vec3(0, 0, 1)) *
         glm::quatLookAt(glm::vec3(0, 1, 0), glm::vec3(0, 0, -1));
}

void HitScanAttack(Entity* entity, uint32_t bonecode, float damage,
                   float xrot = 0.f, float yrot = 0.f) {
  ModelGroupClass::Bone* bone = NULL;
  for (const auto& namething : entity->Modelthing->names) {
    if (ModelGroupMap.contains(namething)) {
      ModelGroupClass* modelgroup = &ModelGroupMap[namething];
      if (modelgroup->Bonemap.contains(bonecode)) {
        bone = &modelgroup->Bonemap[bonecode];
        break;
      }
    }
  }

  glm::vec3 pos;
  if (bone != NULL) {
    pos = bone->tail;

    BoneResult* boneresult = &entity->Modelthing->BoneResultmapVector[bonecode];

    pos *= bone->restpose.scale;
    pos = bone->restpose.rot * pos;
    pos += bone->restpose.pos;

    pos -= bone->head;

    pos = boneresult->rot * pos;
    pos *= boneresult->scale;

    pos += boneresult->head;

    pos = glm::angleAxis(glm::radians(entity->Modelthing->lookdir.x),
                         glm::vec3(0, 0, 1)) *
          pos;

    pos *= entity->Modelthing->size;
    pos = entity->Modelthing->rot * pos;

    pos += entity->Modelthing->position;
  } else {
    pos = entity->position;
  }
  glm::vec3 targetdir;
  if (entity == LocalPlayer) {
    glm::vec3 ray[2];
    ray[0] = Camera->pos;
    ray[1] = (Camera->lookat - Camera->pos) * 128.f + Camera->pos;
    movecollisionresult tempresult;
    raycastcheck(ray, entity->teamindex, tempresult);

    if (tempresult.dist <= 0) {
      tempresult.dist = 128.f;
    }

    targetdir = Camera->lookat - Camera->pos;
    targetdir *= tempresult.dist;
    targetdir += Camera->pos - pos;
  } else {
    targetdir = setvec3dir(entity->dir);
  }

  glm::vec3 right = glm::normalize(glm::cross(targetdir, glm::vec3(0, 0, 1))),
            up = glm::normalize(glm::cross(right, targetdir));

  targetdir = glm::angleAxis(glm::radians(xrot), up) * targetdir;

  targetdir = glm::angleAxis(glm::radians(yrot), right) * targetdir;

  glm::vec3 ray[2];
  ray[0] = pos;
  ray[1] = targetdir;
  ray[1] *= 128.f;
  ray[1] += pos;

  // uint32_t lightindex = LightMapEmptyIndex();
  // Lights[lightindex] = new TempLight(lightindex, 0.125f);
  // Lights[lightindex]->position = targetdir * 0.25f + LocalPlayer->position;
  // Lights[lightindex]->position.z += LocalPlayer->cameraoffset;
  // Lights[lightindex]->startspecularStrength = 0.125f;
  // Lights[lightindex]->startdiffusionStrength = 0.05f;
  // Lights[lightindex]->color[0] = 1;
  // Lights[lightindex]->color[1] = 0.9f;
  // Lights[lightindex]->color[2] = 0.5f;

  movecollisionresult resultthing;

  raycastcheck(ray, entity->teamindex, resultthing);

  if (resultthing.CollidedwithEntityAtAll) {
    EntityDamageInfo infothing;
    infothing.damage = damage;
    infothing.FromPlayer = false;
    infothing.SourceEntityIndex = entity->EntityIndex;

    for (int i = 0; i < 3; i++) infothing.pushdir[i] = targetdir[i];
    if (resultthing.CollidedWithPlayer) {
      infothing.TargetEntityIndex = resultthing.collidedID;
      infothing.TargetIsPlayer = true;
    } else {
      infothing.TargetEntityIndex = resultthing.collidedID;
      infothing.TargetIsPlayer = false;
    }
    DamageEntity(infothing, true);
  }

  if (resultthing.dist <= 0) {
    resultthing.dist = 128.f;
  }

  glm::vec3 dir;

  dir = glm::normalize(targetdir);
  dir *= resultthing.dist;
  dir += pos;

  ParticleSpawn(ParticleSpawnInfo{1,
                                  {pos[0], pos[1], pos[2]},
                                  {dir[0], dir[1], dir[2]},
                                  true,
                                  false,
                                  0},
                true);
}

void Modeltransform::SetActions(const std::vector<int>& input) {
  for (int i = 0; i < input.size(); i++) {
    Modeltransform::action actionthing;
    for (int j = 0; j < input[i]; j++) actionthing.pose.posecode.push_back(0);
    actions.push_back(actionthing);
  }
}

void Entity::setup(uint32_t Index, std::string path) {
  EntityIndex = Index;

  lua.open_libraries(sol::lib::base, sol::lib::math, sol::lib::package);

  std::string package_path = lua["package"]["path"];
  lua["package"]["path"] =
      "./" + Global->GameFolder.string() + "/weapons/?.lua";
  package_path = lua["package"]["path"];

  LuaSet(&lua);

  Modelthing = new Modeltransform();

  lua["entity"] = this;
  lua["Modelthing"] = Modelthing;

  lua["Modelthingpos"] = &Modelthing->position;
  lua["Modelthingdir"] = &Modelthing->lookdir;
  lua["Modelthingsize"] = &Modelthing->size;
  lua["Modelthingrot"] = &Modelthing->rot;

  lua["entitypos"] = &position;
  lua["entitydir"] = &dir;

  lua["setvec3dir"] = setvec3dir;
  lua["setquatfromdir"] = setquatfromdir;
  lua["RadiusDamage"] = RadiusDamage;

  lua["getposeindex"] = getposeindex;
  lua["getboneindex"] = getboneindex;

  lua["LookdirToVec3"] = LookdirToVec3;

  lua["HitScanAttack"] = HitScanAttack;
  lua["MeleeAttack"] = MeleeAttack;

  std::string scriptpath =
      Global->GameFolder.string() + "/entities/" + path + ".lua";

  std::filesystem::path entry = std::filesystem::path(scriptpath);
  if (std::filesystem::exists(entry)) {
    lua.script_file(scriptpath);
  } else {
    SDL_Log("No Entity named %s!", path.c_str());
  }

  sol::table actionsthing = lua["SetActions"];

  std::vector<int> tempvec = actionsthing.as<std::vector<int>>();

  Modelthing->SetActions(tempvec);

  sol::table modelnamesthing = lua["SetModelnames"];

  std::vector<std::string> tempvec2 =
      modelnamesthing.as<std::vector<std::string>>();

  Modelthing->names = tempvec2;

  lua["luasetup"]();

  WeaponCount = (unsigned char)(lua["WeaponCount"]);

  luaupdate = lua["luaupdate"];
  lualateupdate = lua["lualateupdate"];
  luainput = lua["luainput"];
}