#include "ui.h"

#include <SDL3/SDL_log.h>
#include <ft2build.h>

#include <glm/gtc/quaternion.hpp>
#include <glm/vec2.hpp>
#include <glm/vec4.hpp>
#include <string>

#include FT_FREETYPE_H

#include "camera.h"
#include "commandline.h"
#include "damageindicator.h"
#include "extern.h"
#include "font.h"
#include "inputs.h"
#include "render.h"
#include "screen.h"
#include "settings.h"

#ifdef _WIN32
#ifdef DLLEXPORT
#define LIB_API __declspec(dllexport)
#else
#define LIB_API __declspec(dllimport)
#endif
#else
#define LIB_API
#endif

void UITextInputBox::render() {
  float scaleamount = GetUIscaling();
  glm::vec2 realsize = size * scaleamount;
  glm::vec2 realpos = getrealpos(anchor, pos * scaleamount, realsize);
  switch (Settings->graphicsmode) {
    case OpenGL3:
    case OpenGL4: {
      GLuint shadertemp = RendererGlobal->GLstuff->shaders["UI"];
      glUseProgram(shadertemp);
      glBindVertexArray(RendererGlobal->GLstuff->emptyVAO);

      // glActiveTexture(GL_TEXTURE0);
      // glBindTexture(GL_TEXTURE_2D,
      //               RendererGlobal->GLstuff->GLModels[modelname].texture);

      glUniform2i(glGetUniformLocation(shadertemp, "screensize"),
                  Settings->resolutionx, Settings->resolutiony);
      glUniform2f(glGetUniformLocation(shadertemp, "rotationoffset"), 0, 0);
      glUniform1f(glGetUniformLocation(shadertemp, "rotateangle"), 0);
      glUniform2f(glGetUniformLocation(shadertemp, "position"), realpos.x,
                  realpos.y);
      glUniform2f(glGetUniformLocation(shadertemp, "size"), realsize.x,
                  realsize.y);
      // glUniform2f(glGetUniformLocation(shadertemp, "uvpos"), realpos.x,
      //             realpos.y);
      // glUniform2f(glGetUniformLocation(shadertemp, "uvsize"), realpos.x,
      //             realpos.y);
      glUniform1i(glGetUniformLocation(shadertemp, "textureexists"), 0);
      // glUniform1i(glGetUniformLocation(shadertemp, "TextureInput"), 0);
      glUniform4f(glGetUniformLocation(shadertemp, "baseColor"), rgba[0],
                  rgba[1], rgba[2], rgba[3]);
      glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
      break;
    }
    case OpenGL1: {
      glBegin(GL_QUADS);

      glColor4f(rgba[0], rgba[1], rgba[2], rgba[3]);
      glVertex2f((realpos.x - Settings->resolutionx / 2) * 2 /
                     (float)Settings->resolutionx,
                 (-realpos.y + Settings->resolutiony / 2) * 2 /
                     (float)Settings->resolutiony);
      glVertex2f((realpos.x + realsize.x - Settings->resolutionx / 2) * 2 /
                     (float)Settings->resolutionx,
                 (-realpos.y + Settings->resolutiony / 2) * 2 /
                     (float)Settings->resolutiony);
      glVertex2f((realpos.x + realsize.x - Settings->resolutionx / 2) * 2 /
                     (float)Settings->resolutionx,
                 (-realpos.y - realsize.y + Settings->resolutiony / 2) * 2 /
                     (float)Settings->resolutiony);
      glVertex2f((realpos.x - Settings->resolutionx / 2) * 2 /
                     (float)Settings->resolutionx,
                 (-realpos.y - realsize.y + Settings->resolutiony / 2) * 2 /
                     (float)Settings->resolutiony);

      glEnd();
      break;
    }
  }
}

void UITextInputBox::update() {
  float scaleamount = GetUIscaling();
  glm::vec2 realsize = size * scaleamount;
  glm::vec2 realpos = getrealpos(anchor, pos * scaleamount, realsize);
  if (LocalInputs->leftclick > 1) {
    float w = RendererGlobal->windowx, h = RendererGlobal->windowy,
          rtw = Settings->resolutionx, rth = Settings->resolutiony;
    float sizetemp = w / rtw;
    if (sizetemp > h / rth) sizetemp = h / rth;

    realpos *= sizetemp;

    if (realpos.x < LocalInputs->MousePos.x &&
        realpos.x + realsize.x * sizetemp > LocalInputs->MousePos.x &&
        realpos.y < LocalInputs->MousePos.y &&
        realpos.y + realsize.y * sizetemp > LocalInputs->MousePos.y) {
      textinputing = true;
    } else {
      textinputing = false;
    }
  }
}

void UIimage::render() {
  float scaleamount = GetUIscaling();
  glm::vec2 realsize = size * scaleamount;
  glm::vec2 realpos = getrealpos(anchor, pos * scaleamount, realsize);
  switch (Settings->graphicsmode) {
    case OpenGL3:
    case OpenGL4: {
      GLuint shadertemp = RendererGlobal->GLstuff->shaders["UI"];
      glUseProgram(shadertemp);
      glBindVertexArray(RendererGlobal->GLstuff->emptyVAO);

      glActiveTexture(GL_TEXTURE0);
      if (texturename == "") {
        glUniform1i(glGetUniformLocation(shadertemp, "textureexists"), 0);
      } else {
        glUniform1i(glGetUniformLocation(shadertemp, "textureexists"), 1);
        glBindTexture(GL_TEXTURE_2D,
                      RendererGlobal->GLstuff->textures[texturename]);
      }

      glUniform1i(glGetUniformLocation(shadertemp, "TextureInput"), 0);

      glUniform2i(glGetUniformLocation(shadertemp, "screensize"),
                  Settings->resolutionx, Settings->resolutiony);

      glUniform2f(glGetUniformLocation(shadertemp, "rotationoffset"), 0, 0);
      glUniform1f(glGetUniformLocation(shadertemp, "rotateangle"), 0);
      glUniform2f(glGetUniformLocation(shadertemp, "position"), realpos.x,
                  realpos.y);
      glUniform2f(glGetUniformLocation(shadertemp, "size"), realsize.x,
                  realsize.y);
      glUniform2f(glGetUniformLocation(shadertemp, "uvpos"), uv[0].x, uv[0].y);
      glUniform2f(glGetUniformLocation(shadertemp, "uvsize"), uv[1].x, uv[1].y);
      glUniform4f(glGetUniformLocation(shadertemp, "baseColor"), rgba[0],
                  rgba[1], rgba[2], rgba[3]);
      glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
      break;
    }
    case OpenGL1: {
      if (texturename == "")
        glDisable(GL_TEXTURE_2D);
      else {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D,
                      RendererGlobal->GLstuff->textures[texturename]);
      }
      glBegin(GL_QUADS);
      glColor4f(rgba[0], rgba[1], rgba[2], rgba[3]);
      glTexCoord2f(uv[0].x, uv[0].y);
      glVertex2f((realpos.x - Settings->resolutionx / 2) * 2 /
                     (float)Settings->resolutionx,
                 (-realpos.y + Settings->resolutiony / 2) * 2 /
                     (float)Settings->resolutiony);
      glTexCoord2f(uv[1].x, uv[0].y);
      glVertex2f((realpos.x + realsize.x - Settings->resolutionx / 2) * 2 /
                     (float)Settings->resolutionx,
                 (-realpos.y + Settings->resolutiony / 2) * 2 /
                     (float)Settings->resolutiony);
      glTexCoord2f(uv[1].x, uv[1].y);
      glVertex2f((realpos.x + realsize.x - Settings->resolutionx / 2) * 2 /
                     (float)Settings->resolutionx,
                 (-realpos.y - realsize.y + Settings->resolutiony / 2) * 2 /
                     (float)Settings->resolutiony);
      glTexCoord2f(uv[0].x, uv[1].y);
      glVertex2f((realpos.x - Settings->resolutionx / 2) * 2 /
                     (float)Settings->resolutionx,
                 (-realpos.y - realsize.y + Settings->resolutiony / 2) * 2 /
                     (float)Settings->resolutiony);

      glEnd();
      break;
    }
    case Software: {
      SDL_Surface* surface = RendererGlobal->SRstuff->textures[texturename];
      uv[0].x *= surface->w;
      uv[0].y *= surface->h;
      uv[1].x *= surface->w;
      uv[1].y *= surface->h;
      for (int i = 0; i < realsize.y; i++) {
        for (int j = 0; j < realsize.x; j++) {
          uint8_t color = static_cast<uint8_t*>(surface->pixels)[int(
              uv[0].x + j + surface->pitch * (uv[0].y + i))];
          if (color > 0) {
            RendererGlobal->SRstuff
                ->pixelsdepth[((int)realpos.x + j) +
                              ((int)realpos.y + i) *
                                  RendererGlobal->SRstuff->pitch] = 0;
            RendererGlobal->SRstuff
                ->pixels[((int)realpos.x + j) +
                         ((int)realpos.y + i) *
                             RendererGlobal->SRstuff->pitch] = color;
          }
        }
      }
      break;
    }
  }
}

void UItext::render() {
  float scaleamount = GetUIscaling();
  float realsize = size * scaleamount;
  glm::vec2 realpos =
      getrealpos(anchor, pos * scaleamount, glm::vec2(realsize));
  int x = realpos.x, y = realpos.y;
  switch (Settings->graphicsmode) {
    case OpenGL3:
    case OpenGL4: {
      if (stringstartfromright) {
        for (int i = string.length() - 1; i >= 0; i--) {
          if (string[i] == '\n') {
            x = realpos.x;
            y -= 12 * realsize;
          } else {
            FT_UInt temp = FT_Get_Char_Index(Freetypething->FTface, string[i]);
            if (!Freetypething->Glyphmap.contains(temp)) {
              FT_Load_Glyph(Freetypething->FTface, temp, FT_LOAD_MONOCHROME);
              FT_Render_Glyph(Freetypething->FTface->glyph,
                              FT_RENDER_MODE_MONO);
              Freetypething->Glyphmap[temp] =
                  CreateGlyph(Freetypething->FTface->glyph);
            }
            CustomGlyphthing glyph = Freetypething->Glyphmap[temp];
            x += glyph.offsetx * realsize;
            int x2 = glyph.width * realsize, y2 = glyph.height * realsize;

            x -= glyph.advancex * realsize;
            y -= glyph.advancey * realsize;

            GLuint shadertemp = RendererGlobal->GLstuff->shaders["UI"];
            glUseProgram(shadertemp);
            glBindVertexArray(RendererGlobal->GLstuff->emptyVAO);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D,
                          Freetypething->Glyphmap[temp].GLTexture);
            glUniform1i(glGetUniformLocation(shadertemp, "TextureInput"), 0);

            glUniform2i(glGetUniformLocation(shadertemp, "screensize"),
                        Settings->resolutionx, Settings->resolutiony);

            glUniform2f(glGetUniformLocation(shadertemp, "rotationoffset"), 0,
                        0);
            glUniform1f(glGetUniformLocation(shadertemp, "rotateangle"), 0);
            glUniform2f(glGetUniformLocation(shadertemp, "position"), x,
                        y + (12 - glyph.offsety) * realsize);
            glUniform2f(glGetUniformLocation(shadertemp, "size"), x2, y2);
            glUniform2f(glGetUniformLocation(shadertemp, "uvpos"), 0, 0);
            glUniform2f(glGetUniformLocation(shadertemp, "uvsize"), 1, 1);
            glUniform1i(glGetUniformLocation(shadertemp, "textureexists"), 1);
            glUniform4f(glGetUniformLocation(shadertemp, "baseColor"), rgba[0],
                        rgba[1], rgba[2], rgba[3]);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
          }
        }
      } else {
        for (int i = 0; i < string.length(); i++) {
          if (string[i] == '\n') {
            x = realpos.x;
            y += 12 * realsize;
          } else {
            FT_UInt temp = FT_Get_Char_Index(Freetypething->FTface, string[i]);
            if (!Freetypething->Glyphmap.contains(temp)) {
              FT_Load_Glyph(Freetypething->FTface, temp, FT_LOAD_MONOCHROME);
              FT_Render_Glyph(Freetypething->FTface->glyph,
                              FT_RENDER_MODE_MONO);
              Freetypething->Glyphmap[temp] =
                  CreateGlyph(Freetypething->FTface->glyph);
            }
            CustomGlyphthing glyph = Freetypething->Glyphmap[temp];
            x += glyph.offsetx * realsize;
            int x2 = glyph.width * realsize, y2 = glyph.height * realsize;

            GLuint shadertemp = RendererGlobal->GLstuff->shaders["UI"];
            glUseProgram(shadertemp);
            glBindVertexArray(RendererGlobal->GLstuff->emptyVAO);
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D,
                          Freetypething->Glyphmap[temp].GLTexture);
            glUniform1i(glGetUniformLocation(shadertemp, "TextureInput"), 0);

            glUniform2f(glGetUniformLocation(shadertemp, "rotationoffset"), 0,
                        0);
            glUniform1f(glGetUniformLocation(shadertemp, "rotateangle"), 0);
            glUniform2f(glGetUniformLocation(shadertemp, "position"), x,
                        y + (12 - glyph.offsety) * realsize);
            glUniform2f(glGetUniformLocation(shadertemp, "size"), x2, y2);
            glUniform2f(glGetUniformLocation(shadertemp, "uvpos"), 0, 0);
            glUniform2f(glGetUniformLocation(shadertemp, "uvsize"), 1, 1);
            glUniform1i(glGetUniformLocation(shadertemp, "textureexists"), 1);
            glUniform4f(glGetUniformLocation(shadertemp, "baseColor"), rgba[0],
                        rgba[1], rgba[2], rgba[3]);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

            x += glyph.advancex * realsize;
            y += glyph.advancey * realsize;
          }
        }
      }
      break;
    }
    case OpenGL1: {
      glColor4f(rgba[0], rgba[1], rgba[2], rgba[3]);
      if (stringstartfromright) {
        for (int i = string.length() - 1; i >= 0; i--) {
          if (string[i] == '\n') {
            x = realpos.x;
            y -= 12 * realsize;
          } else {
            FT_UInt temp = FT_Get_Char_Index(Freetypething->FTface, string[i]);
            if (!Freetypething->Glyphmap.contains(temp)) {
              FT_Load_Glyph(Freetypething->FTface, temp, FT_LOAD_MONOCHROME);
              FT_Render_Glyph(Freetypething->FTface->glyph,
                              FT_RENDER_MODE_MONO);
              Freetypething->Glyphmap[temp] =
                  CreateGlyph(Freetypething->FTface->glyph);
            }
            CustomGlyphthing glyph = Freetypething->Glyphmap[temp];
            x += glyph.offsetx * realsize;
            int x2 = glyph.width * realsize, y2 = glyph.height * realsize;

            x -= glyph.advancex * realsize;
            y -= glyph.advancey * realsize;

            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D,
                          Freetypething->Glyphmap[temp].GLTexture);
            glBegin(GL_QUADS);

            glTexCoord2f(0, 0);
            glVertex2f((x - Settings->resolutionx / 2) * 2 /
                           (float)Settings->resolutionx,
                       (-y + Settings->resolutiony / 2 +
                        (-12 + glyph.offsety) * realsize) *
                           2 / (float)Settings->resolutiony);
            glTexCoord2f(1, 0);
            glVertex2f((x + x2 - Settings->resolutionx / 2) * 2 /
                           (float)Settings->resolutionx,
                       (-y + Settings->resolutiony / 2 +
                        (-12 + glyph.offsety) * realsize) *
                           2 / (float)Settings->resolutiony);
            glTexCoord2f(1, 1);
            glVertex2f((x + x2 - Settings->resolutionx / 2) * 2 /
                           (float)Settings->resolutionx,
                       (-y - y2 + Settings->resolutiony / 2 +
                        (-12 + glyph.offsety) * realsize) *
                           2 / (float)Settings->resolutiony);
            glTexCoord2f(0, 1);
            glVertex2f((x - Settings->resolutionx / 2) * 2 /
                           (float)Settings->resolutionx,
                       (-y - y2 + Settings->resolutiony / 2 +
                        (-12 + glyph.offsety) * realsize) *
                           2 / (float)Settings->resolutiony);

            glEnd();
          }
        }
      } else {
        for (int i = 0; i < string.length(); i++) {
          if (string[i] == '\n') {
            x = realpos.x;
            y += 12 * realsize;
          } else {
            FT_UInt temp = FT_Get_Char_Index(Freetypething->FTface, string[i]);
            if (!Freetypething->Glyphmap.contains(temp)) {
              FT_Load_Glyph(Freetypething->FTface, temp, FT_LOAD_MONOCHROME);
              FT_Render_Glyph(Freetypething->FTface->glyph,
                              FT_RENDER_MODE_MONO);
              Freetypething->Glyphmap[temp] =
                  CreateGlyph(Freetypething->FTface->glyph);
            }
            CustomGlyphthing glyph = Freetypething->Glyphmap[temp];
            x += glyph.offsetx * realsize;
            int x2 = glyph.width * realsize, y2 = glyph.height * realsize;

            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D,
                          Freetypething->Glyphmap[temp].GLTexture);
            glBegin(GL_QUADS);

            glTexCoord2f(0, 0);
            glVertex2f((x - Settings->resolutionx / 2) * 2 /
                           (float)Settings->resolutionx,
                       (-y + Settings->resolutiony / 2 +
                        (-12 + glyph.offsety) * realsize) *
                           2 / (float)Settings->resolutiony);
            glTexCoord2f(1, 0);
            glVertex2f((x + x2 - Settings->resolutionx / 2) * 2 /
                           (float)Settings->resolutionx,
                       (-y + Settings->resolutiony / 2 +
                        (-12 + glyph.offsety) * realsize) *
                           2 / (float)Settings->resolutiony);
            glTexCoord2f(1, 1);
            glVertex2f((x + x2 - Settings->resolutionx / 2) * 2 /
                           (float)Settings->resolutionx,
                       (-y - y2 + Settings->resolutiony / 2 +
                        (-12 + glyph.offsety) * realsize) *
                           2 / (float)Settings->resolutiony);
            glTexCoord2f(0, 1);
            glVertex2f((x - Settings->resolutionx / 2) * 2 /
                           (float)Settings->resolutionx,
                       (-y - y2 + Settings->resolutiony / 2 +
                        (-12 + glyph.offsety) * realsize) *
                           2 / (float)Settings->resolutiony);

            glEnd();

            x += glyph.advancex * realsize;
            y += glyph.advancey * realsize;
          }
        }
      }
      break;
    }
  }
}

void UIDamageIndicator::render() {
  glm::vec2 realpos = getrealpos(anchor, pos, glm::vec2(0, 0));

  float scaleamount = GetUIscaling();
  glm::vec2 realsize = size * scaleamount;

  switch (Settings->graphicsmode) {
    case OpenGL3:
    case OpenGL4: {
      for (auto& i : LocalDamageLocations) {
        glm::vec3 temppos;
        for (int j = 0; j < 3; j++) temppos[j] = i.position[j];
        glm::vec2 dirresult = ToScreenSpace(temppos).p;
        dirresult.x -= Settings->resolutionx / 2;
        dirresult.y -= Settings->resolutiony / 2;
        dirresult = glm::normalize(dirresult);

        GLuint shadertemp = RendererGlobal->GLstuff->shaders["UI"];
        glUseProgram(shadertemp);
        glBindVertexArray(RendererGlobal->GLstuff->emptyVAO);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,
                      RendererGlobal->GLstuff->textures[texturename]);
        glUniform1i(glGetUniformLocation(shadertemp, "TextureInput"), 0);

        glUniform2i(glGetUniformLocation(shadertemp, "screensize"),
                    Settings->resolutionx, Settings->resolutiony);
        glUniform2f(glGetUniformLocation(shadertemp, "position"), realpos.x,
                    realpos.y);
        glUniform2f(glGetUniformLocation(shadertemp, "size"), realsize.x,
                    realsize.y);
        glUniform2f(glGetUniformLocation(shadertemp, "uvpos"), 0, 0);
        glUniform2f(glGetUniformLocation(shadertemp, "uvsize"), 1, 1);
        glUniform2f(glGetUniformLocation(shadertemp, "rotationoffset"), -32, 0);
        glUniform1f(glGetUniformLocation(shadertemp, "rotateangle"),
                    -atan2f(dirresult.y, -dirresult.x));
        glUniform1i(glGetUniformLocation(shadertemp, "textureexists"), 0);
        glUniform4f(glGetUniformLocation(shadertemp, "baseColor"), 1, 0, 0,
                    i.lifetime / i.lifestart);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
      }
      break;
    }
  }
}

// void firstpersonUIthing::update() {
//   float temp = playerluastuff->lua["state"];
//   int state = int(temp);

//   auto result = playerluastuff->LocalClassStatetoPose();
//   uint32_t animationthing = getposeindex(result);

//   float anim = playerluastuff->lua["anim"];

//   modeltrans->actions[0].frame =
//       anim + ModelGroupMap["PlayerMain"].anim[animationthing][0];
//   if (currentstate != state) {
//     modeltrans->actions[0].pose.posecode.front() = animationthing;
//     currentstate = state;
//   }
// }

glm::vec2 getrealpos(anchorpos anchor, glm::vec2 pos, glm::vec2 size) {
  glm::vec2 realpos;
  switch (anchor % 3) {
    case 0:
      realpos.x = pos.x;
      break;
    case 1:
      realpos.x = Settings->resolutionx / 2 - size.x / 2 + pos.x;
      break;
    case 2:
      realpos.x = Settings->resolutionx + pos.x;
      break;
  }
  switch (anchor / 3) {
    case 0:
      realpos.y = pos.y;
      break;
    case 1:
      realpos.y = Settings->resolutiony / 2 - size.y / 2 + pos.y;
      break;
    case 2:
      realpos.y = Settings->resolutiony + pos.y;
      break;
  }
  return realpos;
}

UITextInputBox* AddUITextInputBox(std::string UIname) {
  UITextInputBox* result = new UITextInputBox();
  if (UIname == "") return result;

  UIGlobalStuff->UImap[UIname];

  UIGlobalStuff->UImap[UIname].push_back(result);
  return result;
}
UIimage* AddUIimage(std::string UIname) {
  UIimage* result = new UIimage();
  if (UIname == "") return result;

  UIGlobalStuff->UImap[UIname];

  UIGlobalStuff->UImap[UIname].push_back(result);
  return result;
}
UItext* AddUItext(std::string UIname) {
  UItext* result = new UItext();
  if (UIname == "") return result;

  UIGlobalStuff->UImap[UIname];

  UIGlobalStuff->UImap[UIname].push_back(result);
  return result;
}
UIDamageIndicator* AddUIDamageIndicator(std::string UIname) {
  UIDamageIndicator* result = new UIDamageIndicator();
  if (UIname == "") return result;

  UIGlobalStuff->UImap[UIname];

  UIGlobalStuff->UImap[UIname].push_back(result);
  return result;
}