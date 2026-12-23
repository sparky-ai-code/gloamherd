#pragma once
#include "game.h"
// Immediate-mode drawing in a virtual space that is always 1080 units tall.
enum Align { LEFT, CENTER, RIGHT };
enum Face { BODY, HEAD };
struct Mouse { float x = 0, y = 0; bool down = false, pressed = false; };
extern float UW; extern Mouse g_mouse;
void uiInit();
void uiBegin(int w, int h);
void uiFlush();
void box(float x, float y, float w, float h, vec4 c, float r = 10);
void frame(float x, float y, float w, float h, vec4 c, float r = 10);
void icon(int cell, float x, float y, float s, vec4 tint = {1, 1, 1, 1});
void mapQuad(float x, float y, float w, float h, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1);
float textW(const std::string& s, float size, Face f = BODY);
void text(const std::string& s, float x, float y, float size, vec4 c, Align a = LEFT, Face f = BODY, bool outline = true);
float wrapText(const std::string& s, float x, float y, float w, float size, vec4 c, Align a = LEFT);
void tri(vec2 a, vec2 b, vec2 c, vec4 col);
bool button(const std::string& label, float x, float y, float w, float h, bool enabled = true, bool primary = false, float size = 24);
bool hover(float x, float y, float w, float h);
bool slider(const char* label, float x, float y, float w, float& v, float lo, float hi, const std::string& shown);
extern std::string g_typed; // letters since the last frame, 8 for backspace
bool typing(); // a text field has the keyboard
void stopTyping();
bool field(const char* id, float x, float y, float w, std::string& s, size_t most, const char* empty); // true when Enter was pressed in it
void updateMapTexture(Game& g);
// Returns true when the player asked to quit the program.
bool drawHud(Game& g, int w, int h);
void saveSettings(); void loadSettings();
