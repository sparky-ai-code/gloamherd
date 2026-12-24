#include "ui.h"
#include "keys.h"
#include "shaders.h"
#include <cstring>
#include <thread>
float UW = 1920; Mouse g_mouse; std::string g_typed; static const char* s_field = nullptr; static bool s_seen = false; // the field that is being typed in, and whether it was on screen this frame
namespace {
struct V { float p[4], c[4], x[4]; };
struct Glyph { float u0, v0, u1, v1, w, h, ox, oy, adv; };
std::vector<V> vs; Program pUi; GLuint vao, vbo, texFont, texMap; Glyph gl_[2][95]; int vw, vh;
constexpr int MAP_PX = 768, ATLAS = 1024, EM = 48, UP = 3, PAD = 6;
void quad(float x, float y, float w, float h, float u0, float v0, float u1, float v1, vec4 c, vec4 k) {
    auto a = [&](float px, float py, float u, float v) { vs.push_back({{px, py, u, v}, {c.x, c.y, c.z, c.w}, {k.x, k.y, k.z, k.w}}); };
    a(x, y, u0, v0); a(x + w, y, u1, v0); a(x + w, y + h, u1, v1); a(x, y, u0, v0); a(x + w, y + h, u1, v1); a(x, y + h, u0, v1);
}
void buildFont() { // rasterise with GDI at 3x, then turn coverage into a distance field
    struct Raw { std::vector<uint8_t> b; int w, h, ox, oy; float adv; }; std::vector<Raw> raw(190); HDC dc = CreateCompatibleDC(nullptr);
    for (int f = 0; f < 2; f++) {
        HFONT hf = CreateFontA(-EM * UP, 0, 0, 0, f ? FW_BLACK : FW_SEMIBOLD, 0, 0, 0, ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, f ? "Segoe UI Black" : "Segoe UI Semibold"); SelectObject(dc, hf);
        for (int i = 0; i < 95; i++) { GLYPHMETRICS m; MAT2 id{{0, 1}, {0, 0}, {0, 0}, {0, 1}}; DWORD n = GetGlyphOutlineA(dc, UINT(32 + i), GGO_GRAY8_BITMAP, &m, 0, nullptr, &id); Raw& r = raw[size_t(f * 95 + i)]; r.adv = float(m.gmCellIncX) / UP; r.w = r.h = 0; if (n == 0 || n == GDI_ERROR) continue; std::vector<uint8_t> t(n); GetGlyphOutlineA(dc, UINT(32 + i), GGO_GRAY8_BITMAP, &m, n, t.data(), &id); int st = (int(m.gmBlackBoxX) + 3) & ~3; r.w = int(m.gmBlackBoxX); r.h = int(m.gmBlackBoxY); r.ox = m.gmptGlyphOrigin.x; r.oy = m.gmptGlyphOrigin.y; r.b.resize(size_t(r.w * r.h)); for (int y = 0; y < r.h; y++) for (int x = 0; x < r.w; x++) r.b[size_t(y * r.w + x)] = t[size_t(y * st + x)] > 32; }
        DeleteObject(hf);
    }
    DeleteDC(dc); std::vector<uint8_t> at(ATLAS * ATLAS, 0); int cx = 1, cy = 1, row = 0; struct Pos { int x, y, w, h; }; std::vector<Pos> pos(190);
    for (size_t i = 0; i < 190; i++) { Raw& r = raw[i]; int w = r.w / UP + PAD * 2 + 2, h = r.h / UP + PAD * 2 + 2; if (!r.w) w = h = 1; if (cx + w >= ATLAS) cx = 1, cy += row + 1, row = 0; pos[i] = {cx, cy, w, h}; row = std::max(row, h); cx += w + 1; float A = ATLAS; gl_[i / 95][i % 95] = {cx > 0 ? pos[i].x / A : 0, pos[i].y / A, (pos[i].x + w) / A, (pos[i].y + h) / A, float(w), float(h), float(r.ox) / UP - PAD, float(-r.oy) / UP - PAD, r.adv}; if (!r.w) gl_[i / 95][i % 95].w = 0; }
    std::vector<std::thread> th; for (size_t t = 0; t < 12; t++) th.emplace_back([&, t] { for (size_t i = t; i < 190; i += 12) { Raw& r = raw[i]; if (!r.w) continue; Pos p = pos[i]; const int S = PAD * UP; auto in = [&](int x, int y) { return x >= 0 && y >= 0 && x < r.w && y < r.h && r.b[size_t(y * r.w + x)]; };
        for (int y = 0; y < p.h; y++) for (int x = 0; x < p.w; x++) { int sx = (x - PAD) * UP + UP / 2, sy = (y - PAD) * UP + UP / 2; bool me = in(sx, sy); int best = S * S; for (int j = -S; j <= S; j++) { if (j * j >= best) continue; for (int k = -S; k <= S; k++) { int d = j * j + k * k; if (d < best && in(sx + k, sy + j) != me) best = d; } } float d = sqrtf(float(best)) / S; at[size_t((p.y + y) * ATLAS + p.x + x)] = uint8_t(sat(.5f + (me ? d : -d) * .5f) * 255); } } });
    for (auto& t : th) t.join(); texFont = makeTex(ATLAS, ATLAS, GL_R8, GL_RED, GL_UNSIGNED_BYTE, at.data(), GL_LINEAR, GL_CLAMP_TO_EDGE);
}
} // namespace
void uiInit() {
    pUi.build("ui", VS_UI, FS_UI); buildFont(); texMap = makeTex(MAP_PX, MAP_PX, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, nullptr, GL_LINEAR, GL_CLAMP_TO_EDGE); bindTex(9, GL_TEXTURE_2D, texFont); bindTex(11, GL_TEXTURE_2D, texMap);
    glGenVertexArrays(1, &vao); glBindVertexArray(vao); glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo); for (GLuint k = 0; k < 3; k++) { glEnableVertexAttribArray(k); glVertexAttribPointer(k, 4, GL_FLOAT, GL_FALSE, sizeof(V), (void*)(size_t(k) * 16)); }
}
void uiBegin(int w, int h) { vw = w; vh = h; UW = 1080.f * w / h; vs.clear(); if (!s_seen) s_field = nullptr; s_seen = false; }
void uiFlush() {
    if (vs.empty()) return; glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE); glViewport(0, 0, vw, vh); pUi.use(); pUi.set("uView", vec2{UW, 1080}); glBindVertexArray(vao); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(vs.size() * sizeof(V)), vs.data(), GL_STREAM_DRAW); glDrawArrays(GL_TRIANGLES, 0, GLsizei(vs.size())); glDisable(GL_BLEND); vs.clear();
}
void box(float x, float y, float w, float h, vec4 c, float r) { quad(x, y, w, h, 0, 0, 1, 1, c, {0, std::min(r, std::min(w, h) * .5f - .5f), w, h}); }
void frame(float x, float y, float w, float h, vec4 c, float r) { quad(x, y, w, h, 0, 0, 1, 1, c, {4, r, w, h}); }
void icon(int k, float x, float y, float s, vec4 t) { const float c = 1.f / ICON_COLS, u = (k % ICON_COLS) * c, v = (k / ICON_COLS) * c; quad(x, y, s, s, u, v + c, u + c, v, t, {2, 0, 0, 0}); }
void mapQuad(float x, float y, float w, float h, float u0, float v0, float u1, float v1) { quad(x, y, w, h, u0, v0, u1, v1, {1, 1, 1, 1}, {3, 0, 1, 1}); }
void tri(vec2 a, vec2 b, vec2 c, vec4 k) { for (vec2 q : {a, b, c}) vs.push_back({{q.x, q.y, .5f, .5f}, {k.x, k.y, k.z, k.w}, {0, 0, 100, 100}}); }
static bool raw_ = false; // inside wrapText the hints are already swapped
float textW(const std::string& s_, float size, Face f) { const std::string s = raw_ ? s_ : keyed(s_); float w = 0; for (char c : s) if (c >= 32 && c < 127) w += gl_[f][c - 32].adv; return w * size / EM; }
void text(const std::string& s_, float x, float y, float size, vec4 c, Align a, Face f, bool outline) { const std::string s = raw_ ? s_ : keyed(s_);
    if (a != LEFT) x -= textW(s, size, f) * (a == CENTER ? .5f : 1.f); float k = size / EM, base = y + size * .80f;
    for (int pass = outline ? 0 : 1; pass < 2; pass++) { float q = x; for (char ch : s) { if (ch < 32 || ch > 126) continue; const Glyph& g = gl_[f][ch - 32]; if (g.w > 0) quad(q + g.ox * k, base + g.oy * k + (pass ? 0 : size * .045f), g.w * k, g.h * k, g.u0, g.v0, g.u1, g.v1, pass ? c : vec4{.015f, .02f, .035f, .78f * c.w}, {1, pass ? 0.f : .30f, 0, 0}); q += g.adv * k; } }
}
float wrapText(const std::string& s_, float x, float y, float w, float size, vec4 c, Align a) { const std::string s = keyed(s_); raw_ = true; std::string line, word; auto put = [&] { text(line, x, y, size, c, a); y += size * 1.28f; line.clear(); }; for (size_t i = 0; i <= s.size(); i++) { if (i == s.size() || s[i] == ' ') { std::string t = line.empty() ? word : line + " " + word; if (textW(t, size) > w && !line.empty()) put(), line = word; else line = t; word.clear(); } else word += s[i]; } if (!line.empty()) put(); raw_ = false; return y; }
bool hover(float x, float y, float w, float h) { return g_mouse.x >= x && g_mouse.y >= y && g_mouse.x < x + w && g_mouse.y < y + h; }
bool button(const std::string& l, float x, float y, float w, float h, bool en, bool primary, float size) {
    bool ho = en && hover(x, y, w, h); static float lx = -1, ly = -1; if (ho && (lx != x || ly != y)) lx = x, ly = y, sfx(S_CLICK, .25f, 1.5f);
    vec4 b = primary ? vec4{.70f, .44f, .13f, 1} : vec4{.15f, .185f, .22f, 1}; if (ho) b = primary ? vec4{.88f, .58f, .20f, 1} : vec4{.22f, .29f, .33f, 1}; if (!en) b = {.10f, .115f, .135f, 1};
    box(x, y, w, h, b, 9); text(l, x + w / 2, y + (h - size) / 2 - size * .06f, size, en ? vec4{.97f, .95f, .89f, 1} : vec4{.45f, .47f, .50f, 1}, CENTER, BODY, false); bool cl = ho && g_mouse.pressed; if (cl) sfx(S_CLICK, .6f), g_mouse.pressed = false; return cl;
}
bool typing() { return s_field != nullptr; }
void stopTyping() { s_field = nullptr; g_typed.clear(); }
bool field(const char* id, float x, float y, float w, std::string& s, size_t most, const char* empty) {
    const bool ho = hover(x, y, w, 54); if (g_mouse.pressed) { if (ho) s_field = id, g_mouse.pressed = false, g_typed.clear(); else if (s_field == id) s_field = nullptr; } const bool on = s_field == id; bool enter = false;
    if (on) { s_seen = true; for (char c : g_typed) if (c == 8) { if (!s.empty()) s.pop_back(); } else if (c == 13) enter = true; else if (c >= 32 && c < 127 && s.size() < most) s += c; g_typed.clear(); }
    box(x, y, w, 54, {.035f, .042f, .055f, 1}, 10); frame(x, y, w, 54, on ? vec4{.95f, .74f, .34f, 1} : ho ? vec4{.40f, .46f, .50f, 1} : vec4{.20f, .24f, .28f, 1}, 10); text(s.empty() && !on ? empty : s, x + 18, y + 13, 25, s.empty() && !on ? vec4{.45f, .48f, .52f, 1} : vec4{.96f, .95f, .91f, 1}, LEFT, BODY, false);
    if (on && (GetTickCount64() / 500) % 2 == 0) box(x + 20 + textW(s, 25), y + 13, 2.5f, 28, {.95f, .74f, .34f, 1}, 1); return enter;
}
bool slider(const char* l, float x, float y, float w, float& v, float lo, float hi, const std::string& sh) {
    text(l, x, y, 24, {.86f, .87f, .86f, 1}, LEFT, BODY, false); text(sh, x + w, y, 24, {.95f, .76f, .38f, 1}, RIGHT, BODY, false); float yy = y + 40, t = (v - lo) / (hi - lo); box(x, yy, w, 8, {.12f, .14f, .17f, 1}, 4); box(x, yy, std::max(8.f, w * t), 8, {.70f, .44f, .13f, 1}, 4); box(x + w * t - 11, yy - 7, 22, 22, {.95f, .88f, .74f, 1}, 11);
    if (g_mouse.down && hover(x - 14, yy - 16, w + 28, 40)) { v = lo + (hi - lo) * sat((g_mouse.x - x) / w); return true; } return false;
}
// The land itself never changes, so its picture is painted once; after that only the fog over it moves.
static const std::vector<vec3>& mapPaint() {
    static std::vector<vec3> px; if (!px.empty()) return px; px.resize(size_t(MAP_PX) * MAP_PX); std::vector<std::thread> th; const int nt = int(std::max(2u, std::thread::hardware_concurrency()));
    for (int t = 0; t < nt; t++) th.emplace_back([t, nt] { for (int y = t; y < MAP_PX; y += nt) for (int x = 0; x < MAP_PX; x++) {
        const float U = 2 * HALF_WORLD / MAP_PX, wx = (x + .5f) * U - HALF_WORLD, wz = (y + .5f) * U - HALF_WORLD, h = g_world.height(wx, wz); const int b = g_world.biome(wx, wz); vec3 c = mix(BI[b].ground, BI[b].grassB, std::min(1.f, BI[b].grass * .8f)) * 1.2f; if (b == HOLLOW) c = {.05f, .16f, .20f}; c = vec3{std::max(c.x, .045f), std::max(c.y, .045f), std::max(c.z, .05f)};
        c *= .65f + .6f * sat(dot(g_world.normal(wx, wz), norm(vec3{-.5f, .7f, -.5f}))); if (g_world.path(wx, wz) > .5f) c = {.46f, .36f, .25f}; if (h < 0) c = mix(vec3{.09f, .24f, .28f}, vec3{.035f, .10f, .15f}, sat(-h / 7)); px[size_t(y) * MAP_PX + size_t(x)] = c; } });
    for (auto& t : th) t.join();
    for (auto& p : g_world.pools) { const float U = 2 * HALF_WORLD / MAP_PX; const vec3 c = p.kind == LAVA ? vec3{.95f, .32f, .05f} : p.kind == TOXIC ? vec3{.60f, .15f, .85f} : p.kind == ICE ? vec3{.30f, .62f, .85f} : p.kind == SYRUP ? vec3{.95f, .30f, .52f} : vec3{.24f, .15f, .06f};
        for (int y = int((p.z - p.r + HALF_WORLD) / U); y <= int((p.z + p.r + HALF_WORLD) / U); y++) for (int x = int((p.x - p.r + HALF_WORLD) / U); x <= int((p.x + p.r + HALF_WORLD) / U); x++) if (x >= 0 && y >= 0 && x < MAP_PX && y < MAP_PX && hypotf(p.x - ((x + .5f) * U - HALF_WORLD), p.z - ((y + .5f) * U - HALF_WORLD)) < p.r) px[size_t(y) * MAP_PX + size_t(x)] = c; }
    return px;
}
void updateMapTexture(Game& g) {
    if (!g.mapDirty) return; g.mapDirty = false; const auto& paint = mapPaint(); static std::vector<uint8_t> px(MAP_PX * MAP_PX * 4);
    for (int y = 0; y < MAP_PX; y++) for (int x = 0; x < MAP_PX; x++) {
        const float U = 2 * HALF_WORLD / MAP_PX, wx = (x + .5f) * U - HALF_WORLD, wz = (y + .5f) * U - HALF_WORLD; vec3 c = paint[size_t(y) * MAP_PX + size_t(x)];
        auto F = [&](int i, int j) { i = std::clamp(i, 0, FOG_N - 1); j = std::clamp(j, 0, FOG_N - 1); return float(g.fog[size_t(j * FOG_N + i)]); }; float fx = (wx + HALF_WORLD) / FOG_CELL - .5f, fz = (wz + HALF_WORLD) / FOG_CELL - .5f; int i = int(floorf(fx)), j = int(floorf(fz)); fx -= i; fz -= j; float k = smooth(.25f, .75f, mix(mix(F(i, j), F(i + 1, j), fx), mix(F(i, j + 1), F(i + 1, j + 1), fx), fz)); vec3 un = vec3{.055f, .065f, .085f} * (.85f + .3f * vnoise(x * .15f, y * .15f)); c = mix(un, c, k); uint8_t* o = &px[size_t(y * MAP_PX + x) * 4]; o[0] = uint8_t(sqrtf(sat(c.x)) * 255); o[1] = uint8_t(sqrtf(sat(c.y)) * 255); o[2] = uint8_t(sqrtf(sat(c.z)) * 255); o[3] = 255; }
    bindTex(11, GL_TEXTURE_2D, texMap); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, MAP_PX, MAP_PX, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
}
