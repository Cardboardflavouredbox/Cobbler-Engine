#pragma once

#include <array>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <map>
#include <queue>
#include <string>
#include <vector>

#include "model.h"
#define SOL_ALL_SAFETIES_ON 1
#include <sol/sol.hpp>

#ifdef _WIN32
#ifdef DLLEXPORT
#define LIB_API __declspec(dllexport)
#else
#define LIB_API __declspec(dllimport)
#endif
#else
#define LIB_API
#endif

extern "C" {
LIB_API int GetBillBoardIndex(float angle, int lastIndex);
}

struct EntitySpawnInfo {
  bool IndexSet = false;
  uint32_t EntityIndex;
  std::string name;
  int State;
  std::array<float, 3> position{}, velocityvec3{};
  std::array<float, 2> direction{};
  int teamindex;
  float hp = -255;
  bool Respawn = false;

  bool SourceExists;
  bool SourcePlayer;
  uint64_t SourceEntityIndex;
};

struct EntityDamageInfo {
  bool TargetIsPlayer = false, FromPlayer = false;
  uint64_t TargetEntityIndex, SourceEntityIndex;
  float damage = 0, push = -1;
  std::array<float, 3> pushdir;
};

struct S2CPlayerInfo {  // Server to Client player info
  uint64_t ID;
  float hp = 0;
};

struct Entity {
  sol::state lua;
  sol::protected_function luaupdate, lualateupdate, luainput, luaDeath,
      luacollided;

  uint32_t EntityIndex;
  std::string name;

  Entity* SourceEntity;

  int State;
  // float Stateanimend = 0, Stateanim = 0;

  unsigned char WeaponCount = 0;

  bool respawn = false, respawned = false;
  bool invincible = false, collisionpushaway = true;
  float deltatimelocal = 0;
  float hp, maxhp;
  float cameraoffset, cameraheadoffset;
  float movespeed = 12.5f, jumpheight = 16.f;
  float weight = 1.f;
  glm::vec2 dir, movevec2 = glm::vec3(0);
  glm::vec3 position, velocityvec3 = glm::vec3({0, 0, 0});
  int teamindex;
  float gravity = 9.81f * 6.f;
  float hitboxlength;
  float hitboxradius;
  bool IsGrounded, Collided = false;

  std::vector<unsigned char> anydata;

  Modeltransform* Modelthing;
  LIB_API void setup(uint32_t Index, std::string path);

  ~Entity() {
    if (Modelthing != NULL) delete (Modelthing);
  }
};
LIB_API extern Entity* LocalPlayer;

struct LocalEntityNetData {
  float frame = 0.f;
  bool isdead = false;
};

LIB_API extern LocalEntityNetData* LocalPlayerNetData;

LIB_API extern std::map<uint32_t, Entity*> Entities;
LIB_API extern std::queue<uint32_t> EntitydeleteQueue;
LIB_API extern std::unordered_map<std::string, std::queue<Entity*>> EntityPool;

extern "C" {
LIB_API void MeleeAttack(Entity* entity, float damage, float range,
                         float degrees);
LIB_API uint32_t EntityMapEmptyIndex();
LIB_API uint32_t EntitySpawn(EntitySpawnInfo Entityinfo, bool OnlineSend);
LIB_API void DamageEntity(EntityDamageInfo damageinfo, bool FromLocalPlayer);
}
