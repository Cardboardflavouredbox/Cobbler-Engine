#pragma once

#include <filesystem>
#include <glm/glm.hpp>
#include <set>
#include <string>
#include <unordered_map>

#include "SDL_scancode.h"
#include "entity.h"
#include "map.h"
#include "model.h"
#include "particles.h"
#include "player.h"
#include "ui.h"

#ifdef _WIN32
#ifdef DLLEXPORT
#define LIB_API __declspec(dllexport)
#else
#define LIB_API __declspec(dllimport)
#endif
#else
#define LIB_API
#endif

struct GlobalClass {
 public:
  std::filesystem::path GameFolder = "CobblerGame";

  struct LoadedData {
    std::string GameName = "";
    std::string startlevel, fontname;
    std::vector<std::string> stagenames;
  };
  LoadedData* LoadedStuff;

  bool pause = false;

  struct Model {
    std::string texture, roughmap = "";
    struct Vertex {
      glm::vec3 pos;
      struct boneweight {
        uint32_t bone;
        float weight = 0.f;
      };
      std::array<boneweight, 4> boneweights;
    };
    std::vector<Vertex> points;
    struct Face {
      std::vector<uint32_t> point;
      std::vector<glm::vec2> uv;
      glm::vec3 normal;
    };
    std::vector<Face> faces;
  };
  std::unordered_map<std::string, Model> Modelmap;

  std::vector<Modeltransform> Models;

  glm::mat4 perspectivematrix;

  bool LoggedIn = false;
  bool IsOnline = false;
  std::string playerclass = "default";

  bool IsDebug = false;

  char* pref_path;
};