#pragma once
#include "world.h"
struct Particle { vec3 p; float size; vec4 col; float type, rot, pad0 = 0, pad1 = 0; };
enum PType { PT_GLOW, PT_HEART, PT_SMOKE, PT_SPARK, PT_RING, PT_PETAL, PT_STREAK };
struct WallDraw { vec3 a, b; float h; vec4 col; float lay = 0; }; // lay: it lies flat and is this wide
struct DiscDraw { vec3 p; float r; int mode; vec4 col; float k; };
struct LightSrc { vec3 p; float r; vec3 c; };
struct HeldPart { int mesh; float finish; vec3 tint{1, 1, 1}; };
struct ViewModel { std::vector<HeldPart> parts; bool show = false; mat4 m; vec3 fill{0, 0, 0}; bool hasFill = false, hand = false; };
struct Settings { float scale = .8f, sens = 1, volume = .7f, bright = 1; int grass = 2; bool effects = true, shadows = true, fullscreen = true, vsync = true, invert = false; };
extern Settings g_set;
inline float jointSeed(float pitch, float roll) { return -(1 + floorf(clampf((pitch / PI + .5f) * 4095 + .5f, 0, 4095)) + clampf(roll / TAU + .5f, 0, .999f)); } // two more turns for a part with a joint
struct Scene {
    vec3 cam; float yaw = 0, pitch = 0, fov = 1.22f, roll = 0;
    float hour = 9, time = 0; vec3 feet;
    float hurt = 0, black = 0, gloom = 0, cold = 0, dark = 0; /* dark: how deep in a cave the camera is */ bool underwater = false, indoors = false;
    std::vector<Instance> inst[MESHES];
    std::vector<Particle> glow, soft; std::vector<WallDraw> walls; std::vector<DiscDraw> discs; std::vector<LightSrc> lights;
    ViewModel vm; float mill = 0; std::vector<std::pair<int, Instance>> own; // your own legs: seen, but without a shadow
    void clear() { for (auto& i : inst) i.clear(); glow.clear(); soft.clear(); walls.clear(); discs.clear(); lights.clear(); vm.parts.clear(); own.clear(); }
    void add(int mesh, vec3 p, float yaw, vec3 s, vec3 tint = {1, 1, 1}, float extra = 0, float seed = 0) { inst[mesh].push_back({p, yaw, s, seed, tint, extra}); }
};
struct Stats { int draws = 0, tris = 0; int by[MESHES] = {}; };
extern Stats g_stats;
// Times each pass on both processors while a profile runs. Costs one branch per pass otherwise.
struct Profiler { struct Lap { const char* name; double cpu = 0, gpu = 0; }; std::vector<Lap> laps; std::vector<GLuint> q; std::vector<double> at; size_t n = 0; bool on = false; void begin(); void mark(const char* name); void end(); };
extern Profiler g_prof;
extern mat4 g_viewProj;
void renderInit();
void renderScene(Scene& s, int w, int h, GLuint target);
void renderResize();
void renderReference(); // a fixed amount of work, to measure how fast the graphics chip happens to run right now
bool worldToScreen(vec3 p, int w, int h, vec2& out);
constexpr int ICON_COLS = 20, ICON_PX = 160;
constexpr int shopCells() { int n = 0; for (auto& u : SHOP) n += u.max; return n; }
enum IconCell { IC_FOOD0 = 0, IC_RUBY0 = FOODS, IC_LING0 = IC_RUBY0 + SPECIES, IC_COIN = IC_LING0 + SPECIES, IC_SPARK, IC_MAT0, IC_PART0 = IC_MAT0 + MATERIALS, IC_MACH0 = IC_PART0 + PARTS, /* one for every level of every upgrade */ IC_SHOP0 = IC_MACH0 + MACHINES * 3, IC_PEN0 = IC_SHOP0 + shopCells(), IC_GARDEN0 = IC_PEN0 + PEN_UPGRADES, IC_WIDE0 = IC_GARDEN0 + GARDEN_UPGRADES, IC_TALL0 = IC_WIDE0 + 3, IC_RELIC0 = IC_TALL0 + 2, IC_BOAT0 = IC_RELIC0 + ALLBOSSES, IC_TANK0 = IC_BOAT0 + BOATS, ICONS = IC_TANK0 + PEN_UPGRADES };
inline int shopIcon(int u, int level) { int c = IC_SHOP0 + level - 1; for (int k = 0; k < u; k++) c += SHOP[k].max; return c; }
struct Look { int mesh; float finish; vec3 tint, at; float yaw; vec3 scale; };
struct Picture { std::vector<Look> look; vec3 mid; float size = 1, yaw = 0, pitch = 0; };
Picture pictureOf(int cell); // gear.cpp
static_assert(ICONS <= ICON_COLS * ICON_COLS);
int iconOf(ItemId i);
