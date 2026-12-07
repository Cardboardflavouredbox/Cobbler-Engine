#pragma once

#include <glm/vec2.hpp>
#include <memory>

#include "model.h"

struct UIthing {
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
  glm::vec2 pos;
  anchorpos anchor = middlemiddle;
  virtual void update() = 0;
  virtual void render() = 0;
  virtual ~UIthing() {}  // delete thingy
};

struct UI3Dthing {
  Modeltransform* modeltrans;
  virtual void update() = 0;
  virtual ~UI3Dthing() { delete modeltrans; }
};

struct UIGlobalClass {
  std::unordered_map<std::string, std::vector<UIthing*>> UImap;
  std::vector<std::string> UIlist = {"default"};

  std::unordered_map<std::string, std::vector<UI3Dthing*>> UImap3D;
};

LIB_API extern std::unique_ptr<UIGlobalClass> UIGlobalStuff;

LIB_API glm::vec2 getrealpos(UIthing::anchorpos anchor, glm::vec2 pos,
                             glm::vec2 size);

// UIthings
struct LIB_API UIbox : public UIthing {
  unsigned char color;
  glm::vec4 rgba;
  glm::vec2 size;
  void update() {}
  void render();
  ~UIbox() {}
};

struct LIB_API UITextInputBox : public UIthing {
  bool ismousefocusedonthis = false;
  unsigned char color;
  glm::vec4 rgba;
  glm::vec2 size;
  void update();
  void render();
  ~UITextInputBox() {}
};

struct LIB_API UIimage : public UIthing {
  unsigned char color;
  glm::vec4 rgba;
  glm::vec2 size;
  std::pair<glm::vec2, glm::vec2> uv;
  std::string texturename;
  void update();
  void render();
};

struct LIB_API UItext : public UIthing {
  unsigned char color;
  glm::vec4 rgba;
  float size = 1;
  bool stringstartfromright = false;
  std::u32string string;
  void update();
  void render();
};

struct LIB_API UIDamageIndicator : public UIthing {
  UIDamageIndicator() { anchor = middlemiddle; }
  glm::vec2 size;
  std::string texturename;
  void update() {}
  void render();
  ~UIDamageIndicator() {}
};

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
