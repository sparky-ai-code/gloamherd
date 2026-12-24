#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "keys.h"
#include <algorithm>
#include <sstream>
static const int USUAL[BINDS] = {'W', 'S', 'A', 'D', VK_SPACE, VK_SHIFT, VK_CONTROL, 'E', VK_RBUTTON, VK_LBUTTON, 'M', 'B', '1', '2', '3', '4', '5', '6', '7'};
int g_key[BINDS] = {'W', 'S', 'A', 'D', VK_SPACE, VK_SHIFT, VK_CONTROL, 'E', VK_RBUTTON, VK_LBUTTON, 'M', 'B', '1', '2', '3', '4', '5', '6', '7'}, g_bindWait = -1;
void defaultKeys() { std::copy(USUAL, USUAL + BINDS, g_key); }
bool canBind(int vk) { return vk > 0 && vk < 255 && vk != VK_ESCAPE && vk != VK_F11 && vk != VK_F10 && vk != VK_MENU && vk != VK_LWIN && vk != VK_RWIN && vk != VK_CANCEL; } // those belong to the menu and to Windows
void bindKey(int a, int vk) { if (a < 0 || a >= BINDS || !canBind(vk)) return; for (int& k : g_key) if (k == vk) k = g_key[a]; g_key[a] = vk; }
std::string keyName(int vk) {
    static const struct { int vk; const char* n; } N[] = {{VK_LBUTTON, "Left mouse"}, {VK_RBUTTON, "Right mouse"}, {VK_MBUTTON, "Middle mouse"}, {VK_XBUTTON1, "Mouse 4"}, {VK_XBUTTON2, "Mouse 5"}, {VK_SPACE, "Space"}, {VK_SHIFT, "Shift"}, {VK_CONTROL, "Ctrl"}, {VK_TAB, "Tab"}, {VK_RETURN, "Enter"}, {VK_BACK, "Backspace"}, {VK_CAPITAL, "Caps Lock"}, {VK_UP, "Up"}, {VK_DOWN, "Down"}, {VK_LEFT, "Left"}, {VK_RIGHT, "Right"}, {VK_INSERT, "Insert"}, {VK_DELETE, "Delete"}, {VK_HOME, "Home"}, {VK_END, "End"}, {VK_PRIOR, "Page Up"}, {VK_NEXT, "Page Down"}, {VK_PAUSE, "Pause"}, {VK_MULTIPLY, "Num *"}, {VK_ADD, "Num +"}, {VK_SUBTRACT, "Num -"}, {VK_DECIMAL, "Num ."}, {VK_DIVIDE, "Num /"}};
    for (auto& n : N) if (n.vk == vk) return n.n; if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) return "Num " + std::to_string(vk - VK_NUMPAD0); if (vk >= VK_F1 && vk <= VK_F24) return "F" + std::to_string(vk - VK_F1 + 1);
    const UINT c = MapVirtualKeyA(UINT(vk), MAPVK_VK_TO_CHAR) & 0x7fffffff; return c > 32 && c < 127 ? std::string(1, char(c)) : "Key " + std::to_string(vk); }
std::string keyOf(int a) { return keyName(g_key[a]); }
const char* bindLabel(int a) { static const char* const L[BINDS] = {"Walk forward", "Walk back", "Walk left", "Walk right", "Jump, fly, swim up", "Sprint", "Dive down", "Use, open, chop", "Horn: draw in", "Horn: blow out", "Map", "Creature book", "Bag slot 1", "Bag slot 2", "Bag slot 3", "Bag slot 4", "Sparks", "Extra pocket 1", "Extra pocket 2"}; return L[a]; }
std::string keyed(const std::string& s) {
    if (std::equal(USUAL, USUAL + BINDS, g_key)) return s;
    static const struct { const char *was, *stay; int a; } T[] = {{"Press E", "Press ", KB_USE}, {"press E", "press ", KB_USE}, {"Press B", "Press ", KB_BOOK}, {"Press M", "Press ", KB_MAP}, {"Hold Space", "Hold ", KB_JUMP}, {"hold Space", "hold ", KB_JUMP}, {"Hold Ctrl", "Hold ", KB_DIVE}, {"hold Ctrl", "hold ", KB_DIVE}, {"Hold the right mouse button", "Hold ", KB_SUCK}, {"with the left mouse button", "with ", KB_SHOOT}};
    std::string o = s; for (auto& t : T) if (g_key[t.a] != USUAL[t.a]) for (size_t i = 0; (i = o.find(t.was, i)) != std::string::npos;) { const size_t n = std::char_traits<char>::length(t.was); if (i + n < o.size() && isalnum(static_cast<unsigned char>(o[i + n]))) { i += n; continue; } const std::string by = t.stay + keyOf(t.a); o.replace(i, n, by); i += by.size(); }
    return o; }
std::string saveKeys() { std::string s = "keys " + std::to_string(int(BINDS)); for (int k : g_key) s += ' ' + std::to_string(k); return s; }
void loadKeys(const std::string& line) { std::istringstream f(line); std::string w; int n = 0; if (!(f >> w >> n) || w != "keys" || n != BINDS) return; int k[BINDS]; for (int i = 0; i < BINDS; i++) { if (!(f >> k[i]) || !canBind(k[i])) return; for (int j = 0; j < i; j++) if (k[j] == k[i]) return; } std::copy(k, k + BINDS, g_key); } // a broken line keeps the usual keys
