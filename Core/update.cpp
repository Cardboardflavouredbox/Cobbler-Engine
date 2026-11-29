#include "update.h"

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_timer.h>

#include <cmath>
#include <glm/glm.hpp>
#include <queue>

#include "bitserytemplates.h"
#include "camera.h"
#include "components.h"
#include "damageindicator.h"
#include "deltaTime.h"
#include "entity.h"
#include "extern.h"
#include "global.h"
#include "inputs.h"
#include "lights.h"
#include "mapdata.h"
#include "netconnect.h"
#include "network.h"
#include "networkextern.h"
#include "physics.h"
#include "pi.h"
#include "player.h"
#include "render.h"
#include "settings.h"

playerinputs Loadinputdata(const playerdatapacket& input) {
  playerinputs temp;
  for (int i = 0; i < 2; i++) {
    temp.movevec2[i] = input.movevec2[i];
    temp.lookdir[i] = input.lookdir[i];
  }
  temp.jump = input.jump;
  temp.attack = input.attack;
  temp.altattack = input.altattack;
  temp.dash = input.dash;
  temp.currentweapon = input.currentweapon;
  return temp;
}

glm::vec3 LookdirToVec3(const glm::vec2& lookdir) {
  glm::vec3 result;
  result.x = std::cos(glm::radians(lookdir.x + 90.f)) *
             std::cos(glm::radians(lookdir.y));
  result.y = std::sin(glm::radians(lookdir.x + 90.f)) *
             std::cos(glm::radians(lookdir.y));
  result.z = std::sin(glm::radians(lookdir.y));
  return result;
}

void processinputs() {
  P1PlayerInputs->lookdir.x += -0.5f * Settings->mousesensitivity.x *
                               LocalInputs->MouseDelta.x *
                               RendererGlobal->windowscale;
  P1PlayerInputs->lookdir.y += -0.5f * Settings->mousesensitivity.y *
                               LocalInputs->MouseDelta.y *
                               RendererGlobal->windowscale;

  if (P1PlayerInputs->lookdir.x < 0) P1PlayerInputs->lookdir.x += 360;
  if (P1PlayerInputs->lookdir.x >= 360) P1PlayerInputs->lookdir.x -= 360;
  if (P1PlayerInputs->lookdir.y >= 89) P1PlayerInputs->lookdir.y = 89;
  if (P1PlayerInputs->lookdir.y <= -89) P1PlayerInputs->lookdir.y = -89;

  LocalInputs->MouseDelta.x = 0;
  LocalInputs->MouseDelta.y = 0;
  float ps = std::sin(P1PlayerInputs->lookdir.x * PI / 180.0);
  float pc = std::cos(P1PlayerInputs->lookdir.x * PI / 180.0);

  glm::vec2 tempmove = glm::vec3(0);
  if (LocalInputs->Keys[SDL_SCANCODE_A] > 0 &&
      LocalInputs->Keys[SDL_SCANCODE_D] == 0) {
    tempmove.x -= std::sin((P1PlayerInputs->lookdir.x + 90) * PI / 180.0);
    tempmove.y += std::cos((P1PlayerInputs->lookdir.x + 90) * PI / 180.0);
  }
  if (LocalInputs->Keys[SDL_SCANCODE_D] > 0 &&
      LocalInputs->Keys[SDL_SCANCODE_A] == 0) {
    tempmove.x -= std::sin((P1PlayerInputs->lookdir.x - 90) * PI / 180.0);
    tempmove.y += std::cos((P1PlayerInputs->lookdir.x - 90) * PI / 180.0);
  }
  if (LocalInputs->Keys[SDL_SCANCODE_W] > 0) {
    tempmove.x -= ps;
    tempmove.y += pc;
  }
  if (LocalInputs->Keys[SDL_SCANCODE_S] > 0) {
    tempmove.x += ps;
    tempmove.y -= pc;
  }

  if (tempmove != glm::vec2(0)) tempmove = glm::normalize(tempmove);
  P1PlayerInputs->movevec2 = tempmove;
  P1PlayerInputs->jump = LocalInputs->Keys[SDL_SCANCODE_SPACE];
  P1PlayerInputs->attack = LocalInputs->leftclick;
  P1PlayerInputs->altattack = LocalInputs->rightclick;
  P1PlayerInputs->dash = LocalInputs->Keys[SDL_SCANCODE_LSHIFT];

  for (int i = 0; i < 10; i++) {
    if (LocalInputs->Keys[SDL_SCANCODE_1 + i] > 1) {
      P1PlayerInputs->currentweapon = i;
    }
  }
}

void CameraUpdate() {
  if (LocalPlayer != NULL) {
    Camera->lua["Rightclick"] = LocalInputs->rightclick;

    glm::vec3 luaoffset = Camera->luaupdate();

    glm::vec3 temppos = LocalPlayer->position;
    temppos.z += LocalPlayer->cameraoffset;

    Camera->lookat = LookdirToVec3(LocalPlayer->dir);

    Camera->right.x = std::cos(glm::radians(LocalPlayer->dir.x + 90.f)) *
                      std::cos(glm::radians(LocalPlayer->dir.y + 90.f));
    Camera->right.z = std::sin(glm::radians(LocalPlayer->dir.y + 90.f));
    Camera->right.y = std::sin(glm::radians(LocalPlayer->dir.x + 90.f)) *
                      std::cos(glm::radians(LocalPlayer->dir.y + 90.f));

    Camera->right =
        Camera->lookat * glm::angleAxis(glm::radians(90.f), Camera->right);
    Camera->up =
        Camera->right * glm::angleAxis(glm::radians(90.f), Camera->lookat);

    // Camera->zoom =
    //     std::lerp(Camera->zoom, zoom, 1 - std::pow(0.001f, updatedeltaTime));

    glm::vec3 offset =
        Camera->lookat * luaoffset.y + Camera->right * luaoffset.x +
        Camera->up * (luaoffset.z + LocalPlayer->cameraheadoffset);

    const float radius = 0.125f;

    Camera->pos = temppos + offset;

    for (int i = 1; i <= 64; i++) {
      glm::vec3 checkpos = temppos + offset * (i / 64.f);
      std::vector<std::array<uint32_t, 3>> Faces;
      bool solid = BSPthing(checkpos, radius, 0, Faces);

      bool collided = false;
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
          collided = true;
          break;
        }
      }
      if (collided) {
        Camera->pos = temppos + offset * ((i - 1) / 64.f);
        break;
      }
    }

    Camera->lookat += Camera->pos;
  }
}

void RemoveUser(uint64_t ID) {
  GlobalNetworkStuff->UserIDs.erase(ID);

  if (GlobalNetworkStuff->PlayerNetStuff[ID].PlayerEntity != NULL) {
    delete (GlobalNetworkStuff->PlayerNetStuff[ID].PlayerEntity);
    GlobalNetworkStuff->PlayerNetStuff[ID].PlayerEntity = NULL;
  }

  GlobalNetworkStuff->PlayerNetStuff.erase(ID);
}

// recieve net data
void RecieveNetData() {
  for (auto& i : GlobalNetworkStuff->PlayerNetStuff) {
    if (i.first != UserID) i.second.Timecounter += updatedeltaTime;
    i.second.PlayerInput.jump = 0;
    i.second.PlayerInput.altattack = 0;
    i.second.PlayerInput.attack = 0;
    i.second.PlayerInput.dash = 0;
  }
  std::queue<uint64_t> deleteplayerqueue;

  std::vector<CobblerNetData>* tempvector = CobblerRecvNet();
  if (tempvector != NULL) {
    while (!tempvector->empty()) {
      CobblerNetData* tempdata = &tempvector->back();
      // SDL_Log("%s", tempdata->name.c_str());
      if (GlobalNetworkStuff->PlayerNetStuff.contains(tempdata->ID))
        GlobalNetworkStuff->PlayerNetStuff[tempdata->ID].Timecounter = 0;
      if (tempdata->name == "Player") {
        playerdatapacket temp;
        auto state = bitsery::quickDeserialization<
            bitsery::InputBufferAdapter<std::vector<uint8_t>>>(
            {tempdata->buffer.begin(), tempdata->size}, temp);
        if (state.first == bitsery::ReaderError::NoError && state.second) {
          if (GlobalNetworkStuff->PlayerNetStuff.contains(temp.ID) &&
              GlobalNetworkStuff->PlayerNetStuff[temp.ID].PlayerEntity !=
                  NULL) {
            GlobalNetworkClass::PlayerNetClass* tempplayerthing =
                &GlobalNetworkStuff->PlayerNetStuff[temp.ID];

            unsigned char jump = tempplayerthing->PlayerInput.jump,
                          attack = tempplayerthing->PlayerInput.attack,
                          altattack = tempplayerthing->PlayerInput.altattack,
                          dash = tempplayerthing->PlayerInput.dash;

            tempplayerthing->PlayerInput = Loadinputdata(temp);

            if (jump > tempplayerthing->PlayerInput.jump)
              tempplayerthing->PlayerInput.jump = 2;
            if (attack > tempplayerthing->PlayerInput.attack)
              tempplayerthing->PlayerInput.attack = 2;
            if (altattack > tempplayerthing->PlayerInput.altattack)
              tempplayerthing->PlayerInput.altattack = 2;
            if (dash > tempplayerthing->PlayerInput.dash)
              tempplayerthing->PlayerInput.dash = 2;

            if (!IsServer) {
              for (int i = 0; i < 3; i++) {
                tempplayerthing->PlayerEntity->velocityvec3[i] =
                    temp.velocityvec3[i];
                tempplayerthing->PlayerEntity->position[i] = temp.position[i];
              }
              tempplayerthing->PlayerEntity->IsGrounded = temp.IsGrounded;
            }
            tempplayerthing->PlayerEntity->teamindex = temp.teamindex;
            tempplayerthing->PlayerEntity->State = temp.State;
            tempplayerthing->PlayerEntity->Modelthing->actions[1].frame =
                temp.StateFrame;
            // EntityMove(tempplayerthing->PlayerEntity);
            // tempplayerthing->PlayerEntity->deltatimelocal = 0;
          } else if (temp.ID == UserID) {
            glm::vec3 tempvec3;
            for (int i = 0; i < 3; i++) {
              tempvec3[i] = temp.position[i];
            }

            GlobalNetworkStuff->RecvEntity->position = tempvec3;

            for (int i = 0; i < 3; i++) {
              tempvec3[i] = temp.velocityvec3[i];
            }
            GlobalNetworkStuff->RecvEntity->velocityvec3 = tempvec3;

            GlobalNetworkStuff->RecvEntity->IsGrounded = temp.IsGrounded;

            GlobalNetworkStuff->RecvEntity->teamindex = temp.ID;
            LocalPlayer->teamindex = temp.ID;

            LocalPlayerNetData->isdead =
                LocalPlayerNetData->isdead || temp.respawned;

            // inputtoentity(Loadinputdata(temp),
            // GlobalNetworkStuff->RecvEntity);
            // GlobalNetworkStuff->RecvEntity->update();
            // EntityMove(GlobalNetworkStuff->RecvEntity);
            // GlobalNetworkStuff->RecvEntity->deltatimelocal = 0;
          }
        }

      } else if (IsServer && tempdata->name == "PlayerAdd") {
        if (!CobblerCheckHasIP(tempdata->IP, tempdata->PORT)) {
          uint64_t i = 1;
          while (GlobalNetworkStuff->UserIDs.find(i) !=
                 GlobalNetworkStuff->UserIDs.end()) {
            i++;
          }

          GlobalNetworkStuff->UserIDs.insert(i);
          CobblerAddIP(tempdata->IP, tempdata->PORT, i);

          GlobalNetworkStuff->PlayerNetStuff[i].PlayerEntity = new Entity();

          GlobalNetworkStuff->PlayerNetStuff[i].PlayerEntity->setup(i,
                                                                    "Arthur");

          GlobalNetworkStuff->PlayerNetStuff[i].PlayerEntity->position =
              GetRespawnPoint(GlobalNetworkStuff->PlayerNetStuff[i]
                                  .PlayerEntity->teamindex);
        }
      } else if (tempdata->name == "PlayerList") {
        std::set<uint64_t> tempset;
        auto state = bitsery::quickDeserialization<
            bitsery::InputBufferAdapter<std::vector<uint8_t>>>(
            {tempdata->buffer.begin(), tempdata->size}, tempset);
        if (state.first == bitsery::ReaderError::NoError && state.second) {
          for (auto& key : tempset) {
            if (key != UserID) {
              if (GlobalNetworkStuff->UserIDs.find(key) ==
                  GlobalNetworkStuff->UserIDs.end()) {
                GlobalNetworkStuff->UserIDs.insert(key);
                GlobalNetworkStuff->PlayerNetStuff[key].PlayerEntity =
                    new Entity();
                GlobalNetworkStuff->PlayerNetStuff[key].PlayerEntity->setup(
                    key, "Arthur");
              } else {
                GlobalNetworkStuff->PlayerNetStuff[key].Timecounter = 0;
              }
            }
          }
        }
      } else if (tempdata->name == "LocalEntity") {
        EntitySpawnInfo tempinfo;
        auto state = bitsery::quickDeserialization<
            bitsery::InputBufferAdapter<std::vector<uint8_t>>>(
            {tempdata->buffer.begin(), tempdata->size}, tempinfo);
        if (state.first == bitsery::ReaderError::NoError && state.second &&
            tempinfo.name.size() > 0) {
          uint32_t entityindex = 0;
          if (IsServer) {
            entityindex = EntitySpawn(tempinfo, false);
          } else {
            if (Entities.contains(
                    tempinfo.EntityIndex)) {  // this causes client crash
              entityindex = tempinfo.EntityIndex;
              Entity* tempentity = Entities[tempinfo.EntityIndex];
              if (tempentity->name != tempinfo.name) {
                delete (tempentity);

                tempentity = new Entity();
                tempentity->setup(tempinfo.EntityIndex, tempinfo.name);
              }
              if (tempinfo.hp != -255) tempentity->hp = tempinfo.hp;
              tempentity->name = tempinfo.name;

              tempentity->EntityIndex = tempinfo.EntityIndex;
              for (int i = 0; i < 3; i++) {
                tempentity->position[i] = tempinfo.position[i];
                tempentity->velocityvec3[i] = tempinfo.velocityvec3[i];
              }
              tempentity->State = tempinfo.State;
              tempentity->teamindex = tempinfo.teamindex;
              for (int i = 0; i < 2; i++) {
                tempentity->dir[i] = tempinfo.direction[i];
              }
            } else {
              tempinfo.IndexSet = true;
              entityindex = EntitySpawn(tempinfo, false);
            }
          }
          Entities[entityindex]->deltatimelocal =
              GlobalNetworkStuff->PlayerNetStuff[tempdata->ID].deltatimelocal;
        }
      } else if (tempdata->name == "DamageEntity") {
        EntityDamageInfo tempinfo;
        auto state = bitsery::quickDeserialization<
            bitsery::InputBufferAdapter<std::vector<uint8_t>>>(
            {tempdata->buffer.begin(), tempdata->size}, tempinfo);
        if (state.first == bitsery::ReaderError::NoError && state.second) {
          if (!tempinfo.TargetIsPlayer && tempinfo.TargetEntityIndex == 0) {
            tempinfo.TargetIsPlayer = true;
            tempinfo.TargetEntityIndex = tempdata->ID;
          } else if (tempinfo.TargetIsPlayer &&
                     tempinfo.TargetEntityIndex == UserID) {
            tempinfo.TargetIsPlayer = false;
            tempinfo.TargetEntityIndex = 0;
          }
          DamageEntity(tempinfo, false);
        }
      } else if (tempdata->name == "S2CPlayerData") {
        // SDL_Log("WHAT");
        S2CPlayerInfo tempinfo;

        auto state = bitsery::quickDeserialization<
            bitsery::InputBufferAdapter<std::vector<uint8_t>>>(
            {tempdata->buffer.begin(), tempdata->size}, tempinfo);
        if (state.first == bitsery::ReaderError::NoError && state.second) {
          if (GlobalNetworkStuff->UserIDs.contains(tempinfo.ID))
            GlobalNetworkStuff->PlayerNetStuff[tempinfo.ID].PlayerEntity->hp =
                tempinfo.hp;
          else if (UserID == tempinfo.ID)
            LocalPlayer->hp = tempinfo.hp;
        }

      } else if (tempdata->name == "ParticleSpawn") {
        ParticleSpawnInfo tempinfo;
        auto state = bitsery::quickDeserialization<
            bitsery::InputBufferAdapter<std::vector<uint8_t>>>(
            {tempdata->buffer.begin(), tempdata->size}, tempinfo);
        if (state.first == bitsery::ReaderError::NoError && state.second) {
          if (IsServer) {
            CobblerQueueData("ParticleSpawn", tempdata->buffer, tempdata->size);
          }
          ParticleSpawn(tempinfo, false);
        }
      } else if (tempdata->name == "SendTick") {
        CobblerQueueData("ReturnTick", tempdata->buffer, tempdata->size);
      } else if (tempdata->name == "ReturnTick") {
        if (GlobalNetworkStuff->PlayerNetStuff.contains(tempdata->ID)) {
          uint64_t temp;
          auto state = bitsery::quickDeserialization<
              bitsery::InputBufferAdapter<std::vector<uint8_t>>>(
              {tempdata->buffer.begin(), tempdata->size}, temp);
          if (state.first == bitsery::ReaderError::NoError && state.second) {
            temp = SDL_GetPerformanceCounter() - temp;
            temp /= 2;
            double result = temp / (double)SDL_GetPerformanceFrequency();
            if (result > 0.03125f) result = 0.03125f;

            // GlobalNetworkStuff->PlayerNetStuff[tempdata->ID]
            //     .PlayerEntity->deltatimelocal = result;
            GlobalNetworkStuff->PlayerNetStuff[tempdata->ID].deltatimelocal =
                result;
            // if (tempdata->ID == 0) {
            //   LocalPlayer->deltatimelocal =
            //       GlobalNetworkStuff->PlayerNetStuff[0].deltatimelocal;
            // }
            // SDL_Log("%f",
            // Entities[GlobalNetworkStuff->PlayerEntity[tempdata->ID]]
            //                   ->deltatimelocal);
          }
        }
      } else if (tempdata->name == "DamageLocation") {
        DamageLocation temp;
        auto state = bitsery::quickDeserialization<
            bitsery::InputBufferAdapter<std::vector<uint8_t>>>(
            {tempdata->buffer.begin(), tempdata->size}, temp);
        if (state.first == bitsery::ReaderError::NoError && state.second)
          LocalDamageLocations.push_back(temp);

      } else if (tempdata->name == "PlayerQuit") {
        if (tempdata->ID == 0) {
          SDL_Log("server shutdown");
          NetDisconnect();
          SDL_Log("server shutdown done");
          break;
        } else if (GlobalNetworkStuff->UserIDs.contains(tempdata->ID)) {
          SDL_Log("player%llu client disconnect", tempdata->ID);
          RemoveUser(tempdata->ID);
        }
      }
      tempvector->pop_back();
    }
    delete tempvector;
  }

  for (auto i : GlobalNetworkStuff->PlayerNetStuff) {
    if (i.second.Timecounter > 5) {  // timeout player
      if (deleteplayerqueue.empty() || deleteplayerqueue.back() != i.first) {
        SDL_Log("player%llu timed out", i.first);
        deleteplayerqueue.push(i.first);
      }
    }
  }

  while (!deleteplayerqueue.empty()) {
    RemoveUser(deleteplayerqueue.front());
    deleteplayerqueue.pop();
  }
}

// send net data
void SendNetData() {
  if (IsServer) {
    std::vector<uint8_t> buffer{};

    auto writtenSize = bitsery::quickSerialization<
        bitsery::OutputBufferAdapter<std::vector<uint8_t>>>(
        {buffer}, GlobalNetworkStuff->UserIDs);

    CobblerQueueData("PlayerList", buffer, writtenSize);

    buffer.clear();

    for (const auto& [ID, player] : GlobalNetworkStuff->PlayerNetStuff) {
      if (ID != UserID) {
        std::vector<uint8_t> buffer{};
        playerdatapacket temp;
        Entity* entity = player.PlayerEntity;
        temp.State = entity->State;
        temp.StateFrame = entity->Modelthing->actions[1].frame;
        temp.respawned = entity->respawned;
        temp.teamindex = ID;
        // temp.teamindex = entity->teamindex;
        temp.ID = ID;
        temp.Set(&player.PlayerInput);
        temp.IsGrounded = entity->IsGrounded;
        for (int i = 0; i < 3; i++) {
          temp.position[i] = entity->position[i];
          temp.velocityvec3[i] = entity->velocityvec3[i];
        }
        auto writtenSize = bitsery::quickSerialization<
            bitsery::OutputBufferAdapter<std::vector<uint8_t>>>({buffer}, temp);

        CobblerQueueData("Player", buffer, writtenSize);
      }
    }

    for (const auto& [ID, player] : GlobalNetworkStuff->PlayerNetStuff) {
      if (ID != UserID) {
        S2CPlayerInfo tempinfo;
        tempinfo.ID = ID;
        tempinfo.hp = player.PlayerEntity->hp;

        std::vector<uint8_t> buffer{};
        auto writtenSize = bitsery::quickSerialization<
            bitsery::OutputBufferAdapter<std::vector<uint8_t>>>({buffer},
                                                                tempinfo);

        CobblerQueueData("S2CPlayerData", buffer, writtenSize);
      }
    }

    for (const auto& [ID, entity] : Entities) {
      if (ID > 0) {
        std::vector<uint8_t> buffer{};
        EntitySpawnInfo temp;
        for (int i = 0; i < 2; i++) temp.direction[i] = entity->dir[i];
        temp.EntityIndex = entity->EntityIndex;
        temp.hp = entity->hp;
        temp.name = entity->name;
        temp.State = entity->State;
        temp.teamindex = entity->teamindex;
        for (int i = 0; i < 3; i++) {
          temp.position[i] = entity->position[i];
          temp.velocityvec3[i] = entity->velocityvec3[i];
        }
        auto writtenSize = bitsery::quickSerialization<
            bitsery::OutputBufferAdapter<std::vector<uint8_t>>>({buffer}, temp);

        CobblerQueueData("LocalEntity", buffer, writtenSize);
      }
    }
  }
  std::vector<uint8_t> buffer{};
  if (LocalPlayer != NULL) {
    playerdatapacket temp;
    temp.teamindex = LocalPlayer->teamindex;
    temp.State = LocalPlayer->State;
    temp.StateFrame = LocalPlayerNetData->frame;
    temp.respawned = LocalPlayer->respawned;
    temp.ID = UserID;
    temp.Set(P1PlayerInputs);
    temp.IsGrounded = LocalPlayer->IsGrounded;
    for (int i = 0; i < 3; i++) {
      temp.position[i] = LocalPlayer->position[i];
      temp.velocityvec3[i] = LocalPlayer->velocityvec3[i];
    }
    auto writtenSize = bitsery::quickSerialization<
        bitsery::OutputBufferAdapter<std::vector<uint8_t>>>({buffer}, temp);

    if (IsServer)
      CobblerQueueData("Player", buffer, writtenSize);
    else
      CobblerQueueConfirmedData(0, "Player", buffer, writtenSize);
    // SDL_Log("%u Send", writtenSize);

    buffer.clear();
  }
  auto writtenSize = bitsery::quickSerialization<
      bitsery::OutputBufferAdapter<std::vector<uint8_t>>>(
      {buffer}, SDL_GetPerformanceCounter());
  CobblerQueueData("SendTick", buffer, writtenSize);

  GlobalNetworkStuff->Onlinesendwait -= updatedeltaTime;
  while (GlobalNetworkStuff->Onlinesendwait <= 0) {
    CobblerSendNet();
    GlobalNetworkStuff->Onlinesendwait += 0.05f;
  }
}

void HitScanAttack(float damage, float xrot, float yrot) {
  glm::vec3 targetdir = Camera->lookat - Camera->pos;

  glm::vec3 right = glm::normalize(glm::cross(targetdir, glm::vec3(0, 0, 1))),
            up = glm::normalize(glm::cross(right, targetdir));

  targetdir = glm::angleAxis(glm::radians(xrot), up) * targetdir;

  targetdir = glm::angleAxis(glm::radians(yrot), right) * targetdir;

  glm::vec3 ray[2];
  ray[0] = LocalPlayer->position;
  ray[0].z += LocalPlayer->cameraoffset;
  ray[1] = targetdir;
  ray[1] *= 128.f;
  ray[1] += Camera->pos;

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

  raycastcheck(ray, LocalPlayer->teamindex, resultthing);

  if (resultthing.CollidedwithEntityAtAll) {
    EntityDamageInfo infothing;
    infothing.damage = damage;
    infothing.FromPlayer = false;
    infothing.SourceEntityIndex = 0;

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

  dir = targetdir;
  dir *= resultthing.dist;
  dir += Camera->pos;

  ParticleSpawn(ParticleSpawnInfo{1,
                                  {1 / 32.f, -1 / 112.f, 0},
                                  {dir[0], dir[1], dir[2]},
                                  true,
                                  false,
                                  0},
                true);
}

// add checks for walls later!
void MeleeAttack(Entity* entity, float damage, float range, float degrees) {
  if (Entities.contains(entity->EntityIndex) &&
      Entities[entity->EntityIndex] == entity) {
    glm::vec3 dir = LookdirToVec3(entity->dir);

    EntityDamageInfo infothing;
    infothing.damage = damage;
    infothing.push = 16.f;
    infothing.FromPlayer = false;
    infothing.SourceEntityIndex = entity->EntityIndex;

    std::queue<Entity*> tempque;
    for (auto& i : Entities) tempque.push(i.second);
    for (auto& i : GlobalNetworkStuff->PlayerNetStuff)
      tempque.push(i.second.PlayerEntity);

    while (!tempque.empty()) {
      Entity* tempentity = tempque.front();
      tempque.pop();

      if (tempentity->teamindex != entity->teamindex &&
          glm::distance(tempentity->position, entity->position) <= range) {
        glm::vec3 entitydir =
            glm::normalize(tempentity->position - entity->position);

        float dot = glm::dot(dir, entitydir);
        dot = glm::clamp(dot, -1.0f, 1.0f);

        if (glm::degrees(glm::acos(dot)) < degrees / 2) {
          for (int i = 0; i < 3; i++) infothing.pushdir[i] = entitydir[i];
          infothing.TargetEntityIndex = tempentity->EntityIndex;

          if (Entities.contains(tempentity->EntityIndex) &&
              tempentity == Entities[tempentity->EntityIndex])
            infothing.TargetIsPlayer = false;
          else
            infothing.TargetIsPlayer = true;
          DamageEntity(infothing, true);
        }
      }
    }
  }
}

void Entitypushaway(Entity* entity) {
  for (auto& i : Entities) {
    Entity* tempentity = i.second;
    if (tempentity != entity) {
      raycheckresult temp = capsuleraycheck(
          glm::vec3(0, 0, entity->hitboxradius) + entity->position,
          glm::vec3(0, 0, entity->hitboxlength - entity->hitboxradius) +
              entity->position,
          glm::vec3(0, 0, tempentity->hitboxradius) + tempentity->position,
          glm::vec3(0, 0, tempentity->hitboxlength - tempentity->hitboxradius) +
              tempentity->position);
      glm::vec3 normal = glm::normalize(temp.A - temp.B);
      if (temp.dist < entity->hitboxradius + tempentity->hitboxradius) {
        entity->velocityvec3 += normal * 0.75f;
        tempentity->velocityvec3 -= normal * 0.75f;
      }
    }
  }
  for (auto& i : GlobalNetworkStuff->PlayerNetStuff) {
    Entity* tempentity = i.second.PlayerEntity;
    if (tempentity != entity) {
      raycheckresult temp = capsuleraycheck(
          glm::vec3(0, 0, entity->hitboxradius) + entity->position,
          glm::vec3(0, 0, entity->hitboxlength - entity->hitboxradius) +
              entity->position,
          glm::vec3(0, 0, tempentity->hitboxradius) + tempentity->position,
          glm::vec3(0, 0, tempentity->hitboxlength - tempentity->hitboxradius) +
              tempentity->position);
      glm::vec3 normal = glm::normalize(temp.A - temp.B);
      if (temp.dist < entity->hitboxradius + tempentity->hitboxradius) {
        entity->velocityvec3 += normal * 0.75f;
        tempentity->velocityvec3 -= normal * 0.75f;
      }
    }
  }
}

void LocalClassUpdate() {
  if (LocalPlayer->hp <= 0 ||
      (LocalPlayerNetData != NULL &&
       LocalPlayerNetData->isdead)) {  // class death reset code (make this
                                       // online compatible!)
    if (LocalPlayerNetData != NULL) LocalPlayerNetData->isdead = false;
  }
}

void fixedupdate() {
  if (Global->IsOnline) {
    RecieveNetData();
  }

  if (LocalInputs->Keys[SDL_SCANCODE_ESCAPE] == 2) {
    Global->pause = !Global->pause;
    SDL_SetWindowRelativeMouseMode(RendererGlobal->window, !Global->pause);
  }

  if (!Global->pause || Global->IsOnline) {
    if (!Global->pause) processinputs();
    if (LocalPlayer != NULL) inputtoentity(*P1PlayerInputs, LocalPlayer);

    if (Global->IsOnline && !IsServer) {
      if (GlobalNetworkStuff->RecvEntity != NULL)
        inputtoentity(*P1PlayerInputs, GlobalNetworkStuff->RecvEntity);
    }

    for (const auto& [ID, player] : GlobalNetworkStuff->PlayerNetStuff) {
      if (player.PlayerEntity != NULL)
        inputtoentity(player.PlayerInput, player.PlayerEntity);
    }
    if (LocalPlayer != NULL) LocalClassUpdate();
    componentsupdate();
    for (auto& [key, value] : UIGlobalStuff->UImap3D) {
      for (auto& i : value) {
        i->update();
      }
    }

    for (auto& i : LocalDamageLocations) {
      i.lifetime -= updatedeltaTime;
    }

    for (auto& i : Entities) Entitypushaway(i.second);
    for (auto& i : GlobalNetworkStuff->PlayerNetStuff)
      Entitypushaway(i.second.PlayerEntity);
  }

  while (!LocalDamageLocations.empty() &&
         LocalDamageLocations.front().lifetime <= 0) {
    LocalDamageLocations.pop_front();
  }

  while (!EntitydeleteQueue.empty()) {
    uint32_t index = EntitydeleteQueue.front();
    EntitydeleteQueue.pop();
    Entity* entitything = Entities[index];
    EntityPool[entitything->name];
    EntityPool[entitything->name].push(entitything);
    Entities.erase(index);
  }

  if (Global->IsOnline && !IsServer) {
    if (GlobalNetworkStuff->RecvEntity != NULL) {
      if (glm::distance(LocalPlayer->position,
                        GlobalNetworkStuff->RecvEntity->position) > 1.5f)
        LocalPlayer->position = GlobalNetworkStuff->RecvEntity->position;
      else
        LocalPlayer->position =
            glm::mix(LocalPlayer->position,
                     GlobalNetworkStuff->RecvEntity->position, 0.0625f);

      if (LocalPlayer->jumpheight >= LocalPlayer->velocityvec3.z &&
          LocalPlayer->velocityvec3.z > 1.25f &&
          GlobalNetworkStuff->RecvEntity->velocityvec3.z < 0.125f) {
        GlobalNetworkStuff->RecvEntity->velocityvec3.z =
            LocalPlayer->velocityvec3.z;
      }
      LocalPlayer->velocityvec3.z =
          GlobalNetworkStuff->RecvEntity->velocityvec3.z;

      glm::vec2 localvec2 = {LocalPlayer->velocityvec3.x,
                             LocalPlayer->velocityvec3.y},
                recvvec2 = {GlobalNetworkStuff->RecvEntity->velocityvec3.x,
                            GlobalNetworkStuff->RecvEntity->velocityvec3.y};
      if (glm::length(localvec2) > 7.5f && glm::length(recvvec2) < 1.5f) {
        recvvec2 = localvec2;
      }

      LocalPlayer->velocityvec3.x = recvvec2.x;
      LocalPlayer->velocityvec3.y = recvvec2.y;
    }
  }

  if (Global->IsOnline) SendNetData();
}

void update() {
  componentsupdatelate();

  while (!ParticledeleteQueue.empty()) {
    uint32_t index = ParticledeleteQueue.front();
    ParticledeleteQueue.pop();
    if (Particles.contains(index)) {
      Particle* particlething = Particles[index];
      ParticlePool[particlething->ParticleCode];
      ParticlePool[particlething->ParticleCode].push(particlething);
      Particles.erase(index);
    }
  }

  while (!LightdeleteQueue.empty()) {
    uint32_t index = LightdeleteQueue.front();
    LightdeleteQueue.pop();
    delete (Lights[index]);
    Lights.erase(index);
  }

  CameraUpdate();

  // SDL_Log("%f %f %f", Entities[1]->position[0],
  //         Entities[1]->position[1],
  //         Entities[1]->position[2]);

  // if (curlpostfield->hasdata && Global->LoggedIn) CobblerSendCurlData();
}