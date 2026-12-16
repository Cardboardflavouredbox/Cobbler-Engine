#include "commandline.h"

#include <SDL3/SDL_log.h>

#include <unordered_map>

#include "extern.h"
#include "mainmenu.h"
#include "netconnect.h"
#include "network.h"
#include "networkextern.h"
#include "ragdoll.h"
#include "render.h"
#include "settings.h"

// enums for arguements.
enum cmdenums {
  // Main Menu stuff
  LoadStage,  // Loads Stage
  // Settings
  SetRendererAsVulkan,  // Sets Renderer to Vulkan.
  SetRendererAsOpenGL,  // Sets Renderer to OpenGL.
  SetFPS,               // Sets Frame rate.
  SetFOV,               // Sets field of view.
  SetVsync,             // Sets Vsync
  SetUIScale,           // Sets UIScale
  SetCrunchyAnim,       // Sets crunchyanimations
  SetResolution,        // Sets resolution, x first, y second.
  // Not Settings lmao
  SetIsDebug,           // Sets Debug.
  ConnectClient,        // Set the IP of the server as a client.
  HostServer,           // Set if you are the server or not.
  DisconnectClient,     // Disconnects Client.
  SpawnEntityCommand,   // Spawns Entity
  SpawnRagdollCommand,  // Spawns Ragdoll
  CMDQuit               // Quits game
};

bool is_number(const std::string& s) {
  for (int i = 0; i < s.size(); i++) {
    if (!std::isdigit(s[i])) return false;
  }
  return true;
}

bool is_float(const std::string& s) {
  try {
    std::stof(s);
    return true;
  } catch (...) {
    return false;
  }
}

const std::unordered_map<std::string, cmdenums> stringtoenums = {
    {"LoadStage", LoadStage},
    {"Loadstage", LoadStage},
    {"loadmap", LoadStage},
    {"Loadmap", LoadStage},
    {"LoadMap", LoadStage},
    {"OpenGL", SetRendererAsOpenGL},
    {"openGL", SetRendererAsOpenGL},
    {"GL", SetRendererAsOpenGL},
    {"gl", SetRendererAsOpenGL},
    {"vk", SetRendererAsVulkan},
    {"Vk", SetRendererAsVulkan},
    {"VK", SetRendererAsVulkan},
    {"vulkan", SetRendererAsVulkan},
    {"Vulkan", SetRendererAsVulkan},
    {"fps", SetFPS},
    {"fov", SetFOV},
    {"vsync", SetVsync},
    {"Crunchyanim", SetCrunchyAnim},
    {"CrunchyAnim", SetCrunchyAnim},
    {"crunchyanim", SetCrunchyAnim},
    {"Resolution", SetResolution},
    {"resolution", SetResolution},
    {"Res", SetResolution},
    {"res", SetResolution},
    {"IP", ConnectClient},
    {"ip", ConnectClient},
    {"ServerIP", ConnectClient},
    {"Server", HostServer},
    {"server", HostServer},
    {"Disconnect", DisconnectClient},
    {"disconnect", DisconnectClient},
    {"d", SetIsDebug},
    {"debug", SetIsDebug},
    {"Ragdoll", SpawnRagdollCommand},
    {"RagDoll", SpawnRagdollCommand},
    {"ragdoll", SpawnRagdollCommand},
    {"Spawn", SpawnEntityCommand},
    {"spawn", SpawnEntityCommand},
    {"UIscale", SetUIScale},
    {"UIScale", SetUIScale},
    {"uiscale", SetUIScale},
    {"quit", CMDQuit},
    {"Quit", CMDQuit}};

void cmdprocess(std::string input) {
  cmdlines << input << "\n";
  std::stringstream cmdstream(input);
  std::string arg;
  bool RenderReset = false;
  while (cmdstream >> arg) {
    SDL_Log("arg: %s", arg.c_str());
    if (stringtoenums.contains(arg)) {
      cmdenums cmd = stringtoenums.at(arg);
      switch (cmd) {
        case LoadStage: {
          // move to next arguement
          std::string arg2;
          // checks if next arguement exists and is a number.
          if (!(cmdstream >> arg2)) {
            cmdlines << "Wrong Arguements!(LoadStage)\n";
            return;
          }

          if (!ReadMapData(arg2) || !SetGame()) {
            cmdlines << "Wrong Arguements!(LoadStage)\n";
            IsRunning = false;
          }

          SDL_SetWindowRelativeMouseMode(RendererGlobal->window,
                                         !Global->pause && IsMainGame);
          break;
        }
        case CMDQuit: {
          IsRunning = false;
          break;
        }
        case SetIsDebug: {
          Global->IsDebug = true;
          break;
        }
        case SetRendererAsVulkan: {
          RenderReset = true;
          Settings->graphicsmode = Vulkan;
          break;
        }
        case SetRendererAsOpenGL: {
          RenderReset = true;
          // move to next arguement
          std::string arg2;
          // checks if next arguement exists and is a number.
          if (!(cmdstream >> arg2) || !(is_number(arg2))) {
            cmdlines << "Wrong Arguements!(OpenGL version)\n";
            return;
          }
          switch (std::stoi(arg2)) {
            case 1:
              Settings->graphicsmode = OpenGL1;
              break;
            case 3:
              Settings->graphicsmode = OpenGL3;
              break;
            case 4:
              Settings->graphicsmode = OpenGL4;
              break;
            default: {
              cmdlines << "Unsupported OpenGL version!\n";
            }
          }
          break;
        }
        case SetVsync: {
          // move to next arguement
          std::string arg2;
          // checks if next arguement exists and is a number.
          if (!(cmdstream >> arg2) || !(is_number(arg2))) {
            cmdlines << ("Wrong Arguements!(Vsync)\n");
            return;
          }
          Settings->vsync = std::stoi(arg2);
          break;
        }
        case SetCrunchyAnim: {
          // move to next arguement
          std::string arg2;
          // checks if next arguement exists and is a number.
          if (!(cmdstream >> arg2) || !(is_number(arg2))) {
            cmdlines << ("Wrong Arguements!(Crunchyanim)\n");
            return;
          }
          Settings->crunchyanimations = std::stoi(arg2);
          break;
        }
        case SetResolution: {
          // move to next arguement
          std::string arg2;
          // checks if next arguement exists and is a number.
          if (!(cmdstream >> arg2) || !(is_number(arg2))) {
            cmdlines << ("Wrong Arguements!(Resolution)\n");
            return;
          }
          Settings->resolutionx = std::stoi(arg2);
          arg2.clear();
          if (!(cmdstream >> arg2) || !(is_number(arg2))) {
            cmdlines << ("Wrong Arguements!(Resolution)\n");
            return;
          }
          Settings->resolutiony = std::stoi(arg2);

          if (Settings->graphicsmode == OpenGL1) {
            GLsetviewportdata();
          } else if (Settings->graphicsmode == OpenGL3 ||
                     Settings->graphicsmode == OpenGL4) {
            GLsetviewportdata();

            glDeleteFramebuffers(1, &RendererGlobal->GLstuff->FBO);
            glDeleteTextures(1, &RendererGlobal->GLstuff->FBTexture);
            glDeleteRenderbuffers(1, &RendererGlobal->GLstuff->RBO);

            CreateFBOstuff();
          }
          break;
        }
        case SetFPS: {
          // move to next arguement
          std::string arg2;
          // checks if next arguement exists and is a number.
          if (!(cmdstream >> arg2) || !(is_number(arg2))) {
            cmdlines << ("Wrong Arguements!(FPS)\n");
            return;
          }
          Settings->fps = std::stoi(arg2);
          break;
        }
        case SetFOV: {
          // move to next arguement
          std::string arg2;
          // checks if next arguement exists and is a number.
          if (!(cmdstream >> arg2) || !(is_number(arg2))) {
            cmdlines << ("Wrong Arguements!(FOV)\n");
            return;
          }
          Settings->fov = std::stoi(arg2);
          break;
        }
        case SetUIScale: {
          // move to next arguement
          std::string arg2;
          // checks if next arguement exists and is a number.
          if (!(cmdstream >> arg2) || !(is_float(arg2))) {
            cmdlines << ("Wrong Arguements!(UIscale)\n");
            return;
          }
          Settings->UIscaling = std::stof(arg2);
          break;
        }
        case ConnectClient: {
          // IPv4 ServerIP string.
          std::string ServerIP;
          // Server Port uint32_t.
          uint32_t ServerPort = 0;

          if (Global->IsOnline) {
            cmdlines << ("Cannot connect to server when already online!\n");
            return;
          }

          // If you are a server return false
          if (IsServer) {
            cmdlines
                << ("Wrong Arguements!(Cannot be Server and have IP input at "
                    "the "
                    "same time)\n");
            return;
          }
          std::string arg2;
          if (!(cmdstream >> arg2)) {
            cmdlines << ("Arguement doesn't exist!(IP)\n");
            return;
          }
          int j = 0;
          while (arg2[j] != '\0') {
            ServerIP += arg2[j];
            j++;
          }
          arg2.clear();
          if (!(cmdstream >> arg2)) {
            cmdlines << ("Arguement doesn't exist!(PORT)\n");
            return;
          }
          j = 0;
          while (arg2[j] != '\0') {
            int temp = arg2[j] - '0';
            if (temp < 0 || temp > 9) {
              cmdlines << ("Wrong Arguements!(PORT)\n");
              return;
            }
            ServerPort *= 10;
            ServerPort += temp;
            j++;
          }
          ClientConnect(ServerIP, ServerPort);
          break;
        }
        case HostServer: {
          if (Global->IsOnline) {
            cmdlines << ("Cannot connect to server when already online!\n");
            return;
          }

          // Server Port uint32_t.
          uint32_t ServerPort = 0;
          // Add Server(0) user.
          GlobalNetworkStuff->UserIDs.insert(0);
          // If ServerIP is set then you can't be server.
          if (Global->IsOnline && !IsServer) {
            cmdlines
                << ("Wrong Arguements!(Cannot be Server and have IP input at "
                    "the "
                    "same time)\n");
            return;
          }
          std::string arg2;
          if (!(cmdstream >> arg2)) {
            cmdlines << ("Wrong Arguements!(ServerPort)\n");
            return;
          }
          int j = 0;
          while (arg2[j] != '\0') {
            int temp = arg2[j] - '0';
            if (temp < 0 || temp > 9) {
              cmdlines << ("Wrong Arguements!(ServerPort)\n");
              return;
            }
            ServerPort *= 10;
            ServerPort += temp;
            j++;
          }
          ServerSetup(ServerPort);
          Global->IsOnline = true;
          IsServer = true;
          break;
        }
        case DisconnectClient: {
          NetDisconnect();
          break;
        }
        case SpawnRagdollCommand: {
          RagdollSpawn(LocalPlayer);
          break;
        }
        case SpawnEntityCommand: {
          if (Global->IsOnline && !IsServer) {
            cmdlines << ("Cannot spawn Entities when you're not the server!\n");
            return;
          }
          std::string arg2;
          if (!(cmdstream >> arg2)) {
            cmdlines << ("Wrong Arguements!(Spawn)\n");
            return;
          }
          EntitySpawnInfo tempinfo;

          tempinfo.name = arg2;
          for (int i = 0; i < 3; i++)
            tempinfo.position[i] = LocalPlayer->position[i];

          tempinfo.Respawn = false;

          uint32_t index = EntitySpawn(tempinfo, false);

          if (index == uint32_t(-1)) {
            cmdlines << "No such Entity Exists!\n";
          } else {
            cmdlines << ("Spawned " + arg2 + " with the index of " +
                         std::to_string(index) + "\n");
          }

          break;
        }
      }
    } else {
      cmdlines << "arguement " << "\"" << arg << "\"" << " doesn't exist!\n";
    }
    if (!IsRunning) break;
  }

  if (RenderReset && RendererGlobal) {
    cmdlines << "Save the Settings and restart the game to Apply Settings!\n";
  }
}

void pushcmd() {
  cmdprocess(cmdcurrentinput);
  cmdcurrentinput.clear();
}