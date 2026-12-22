#pragma once
#include "world.h"
struct Particle { vec3 p; float size; vec4 col; float type, rot, pad0 = 0, pad1 = 0; };
enum PType { PT_GLOW, PT_HEART, PT_SMOKE, PT_SPARK, PT_RING, PT_PETAL, PT_STREAK };
struct WallDraw { vec3 a, b; float h; vec4 col; };
struct DiscDraw { vec3 p; float r; int mode; vec4 col; float k; };
struct LightSrc { vec3 p; float r; vec3 c; };
struct ViewModel { bool show = false; mat4 m; vec3 fill{0, 0, 0}; bool hasFill = false, hand = false; };
struct Settings { float scale = .8f, sens = 1, volume = .7f, bright = 1; int grass = 2; bool effects = true, shadows = true, fullscreen = true, vsync = true, invert = false; };
extern Settings g_set;
struct Scene {
    vec3 cam; float yaw = 0, pitch = 0, fov = 1.22f, roll = 0;
    float hour = 9, time = 0; vec3 feet;
    float hurt = 0, black = 0, gloom = 0, cold = 0; bool underwater = false;
    std::vector<Instance> inst[MESHES];
    std::vector<Particle> glow, soft; std::vector<WallDraw> walls; std::vector<DiscDraw> discs; std::vector<LightSrc> lights;
    ViewModel vm; float mill = 0;
    void clear() { for (auto& i : inst) i.clear(); glow.clear(); soft.clear(); walls.clear(); discs.clear(); lights.clear(); }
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
constexpr int ICON_COLS = 12;
enum IconCell { IC_FOOD0 = 0, IC_RUBY0 = FOODS, IC_LING0 = IC_RUBY0 + SPECIES, IC_COIN = IC_LING0 + SPECIES, IC_SPARK, IC_MAT0, IC_PART0 = IC_MAT0 + MATERIALS, IC_MACH0 = IC_PART0 + PARTS, ICONS = IC_MACH0 + MACHINES };
static_assert(ICONS <= ICON_COLS * ICON_COLS);
int iconOf(ItemId i);
