#pragma once

#ifdef _WIN32
#ifdef DLLEXPORT
#define LIB_API __declspec(dllexport)
#else
#define LIB_API __declspec(dllimport)
#endif
#else
#define LIB_API
#endif

#define SOL_ALL_SAFETIES_ON 1
#include <glm/gtc/quaternion.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <sol/sol.hpp>

LIB_API void LuaVec3Set(sol::state* luathing);
LIB_API void LuaVec2Set(sol::state* luathing);
LIB_API void LuaSet(sol::state* luathing);
LIB_API void UILuaSet(sol::state* luathing);