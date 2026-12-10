#include <glm/vec2.hpp>
#include <memory>

#ifdef _WIN32
#ifdef DLLEXPORT
#define LIB_API __declspec(dllexport)
#else
#define LIB_API __declspec(dllimport)
#endif
#else
#define LIB_API
#endif

enum Renderertype { Software, OpenGL1, OpenGL3, OpenGL4, Vulkan };

struct SettingsClass {
  uint16_t resolutionx = 1280, resolutiony = 720;
  float UIscaling = 0;  // 0 == auto
  int fov = 90;
  int fps = 60;
  bool vsync = false;
  Renderertype graphicsmode = OpenGL3;
  glm::vec2 mousesensitivity = glm::vec2({1, 1});

  bool autoreload = false;
  bool crunchyanimations = false;
};

LIB_API extern SettingsClass* Settings;

extern "C" {
LIB_API float GetUIscaling();
}