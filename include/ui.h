#pragma once

#include <glm/vec2.hpp>
#include <memory>

#define SOL_ALL_SAFETIES_ON 1
#include <sol/sol.hpp>

#include "model.h"

enum anchorpos {
  lefttop,
  middletop,
  righttop,
  leftmiddle,
  middlemiddle,
  rightmiddle,
  leftbottom,
  middlebottom,
  rightbottom
};

struct UIthing {
  glm::vec2 pos;
  anchorpos anchor = middlemiddle;
  virtual void update() = 0;
  virtual void render() = 0;
  UIthing* Mask = NULL;
  virtual ~UIthing() {  // delete thingy
    if (Mask != NULL) delete (Mask);
  }
};

struct UI3Dthing {
  Modeltransform* modeltrans;
  virtual void update() = 0;

  UIthing* Mask = NULL;

  virtual ~UI3Dthing() {
    delete modeltrans;
    if (Mask != NULL) delete (Mask);
  }
};

struct UIGlobalClass {
  sol::state lua;
  sol::protected_function luaupdate, lualateupdate, luainput;
  std::unordered_map<std::string, std::vector<UIthing*>> UImap;
  std::vector<std::string> UIlist = {"default"};

  std::unordered_map<std::string, std::vector<UI3Dthing*>> UImap3D;
};

LIB_API extern std::unique_ptr<UIGlobalClass> UIGlobalStuff;

LIB_API glm::vec2 getrealpos(anchorpos anchor, glm::vec2 pos, glm::vec2 size);

// UIthings

struct LIB_API UITextInputBox : public UIthing {
  bool ismousefocusedonthis = false;
  std::array<float, 4> rgba;
  glm::vec2 size;
  void update();
  void render();
  ~UITextInputBox() {}
};

struct LIB_API UIimage : public UIthing {
  std::array<float, 4> rgba;
  glm::vec2 size;
  std::array<glm::vec2, 2> uv;
  std::string texturename;
  void update() {}
  void render();
  ~UIimage() {}
};

struct LIB_API UItext : public UIthing {
  std::array<float, 4> rgba;
  float size = 1;
  bool stringstartfromright = false;
  std::u32string string;
  void update() {}
  void render();
  ~UItext() {}
};

struct LIB_API UIDamageIndicator : public UIthing {
  UIDamageIndicator() { anchor = middlemiddle; }
  glm::vec2 size;
  std::string texturename;
  void update() {}
  void render();
  ~UIDamageIndicator() {}
};

extern "C" {
LIB_API UITextInputBox* AddUITextInputBox(std::string UIname);
LIB_API UIimage* AddUIimage(std::string UIname);
LIB_API UItext* AddUItext(std::string UIname);
LIB_API UIDamageIndicator* AddUIDamageIndicator(std::string UIname);
}

// struct LIB_API firstpersonUIthing : public UI3Dthing {
//   int currentstate = 0;
//   firstpersonUIthing() {
//     Modeltransform* Arm = new Modeltransform();
//     Arm->position = glm::vec3(0, 0, -3.375f);

//     Arm->name = "PlayerMain";

//     Modeltransform::action actionthing;

//     actionthing.pose.posecode.push_back(getposeindex("1stpersonPistol"));

//     Arm->actions.push_back(actionthing);
//     modeltrans = Arm;
//   }

//   void update();
// };
