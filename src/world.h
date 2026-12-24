#pragma once
#include "mesh.h"
#include <functional>
constexpr int GRID = 1921, MIX = 4;  // height samples per side; lands that may blend in one spot
constexpr float CELL = 2.f, HALF_WORLD = 1920.f;
constexpr int INNER_GRID = 1153; constexpr float INNER_HALF = 1152.f; // the first ten lands and the sea around them. They are laid out first, exactly as they always were
constexpr int FOG_CELL = 24, FOG_N = int(2 * HALF_WORLD / FOG_CELL);
constexpr int FRUITS = FRUITS_PER_PLANT;
struct Collider { float x, z, r, top; int solid = -1; }; // solid: the thing it belongs to, whose true shape is known
struct Solid { vec3 p; float yaw; vec3 s; int mesh; }; // something you can stand on
enum PoolKind { LAVA, TOXIC, ICE, QUICKSAND, GAS, SYRUP };
struct Pool { float x, z, r, y; PoolKind kind; };
struct Vent { vec3 p; float phase; PoolKind kind; };
struct Spike { vec3 p; float r, dmg; };
struct Plant { int sp = -1; vec3 p; float yaw = 0, size = 1, growth = 1; float ripe[FRUITS] = {}; int count = 4; int plot = -1; };
struct Plot { vec3 c; vec3 plaque; };
constexpr float FIELD_HALF = 21;
struct Field { vec3 c, sign; bool has(float x, float z, float pad = 0) const { return fabsf(x - c.x) < FIELD_HALF + pad && fabsf(z - c.z) < FIELD_HALF + pad; } };
struct PropRange { int mesh; float x, z, r, y; uint32_t first, count; float big = 1; }; // big: how much further it is worth drawing, for the great landmarks
struct Node { vec3 p; int mat; float yaw, size, hp, back = 0, shake = 0; }; // a raw material standing in the world; back counts down until it has grown again
struct Gate { vec3 p; vec3 along; int land; float top; }; // a wall of mist across the road to a land of the outer ring
constexpr float GATE_HALF = 34, GATE_TOP = 22;
enum LedgeKind : uint8_t { L_FIRM, L_BOUNCE, L_ICE, L_RIDE, L_FADE }; // you stand on it, it throws you up, you slide on it, it goes up and down, it comes and goes
struct Ledge { vec3 p; float r = 0, hx = 0, hz = 0, yaw = 0, slope = 0; LedgeKind kind = L_FIRM; float reach = 0, phase = 0; int mesh = -1; float s = 1; vec3 tint; bool solid = false; float deep = 0; }; // p: the middle of its top. Round with r, or a box hx by hz that may slope along z. mesh: drawn every frame because it moves. solid: deep metres of it stop you from the side
bool ledgeThere(const Ledge& l, float t); float ledgeLift(const Ledge& l, float t); // for the ones that come and go, and the ones that move
struct Climb { vec3 c, top; float r = 0; int land = 0; std::vector<int> way; }; // the great climb of a land: its middle, the star on top, and the ledges that lead there in order
struct Grove { vec3 c; float r = 0; vec3 tree, chest[3]; }; // a round piece of a land with the best treasure in it
struct GlowSpot { vec3 p; vec3 col; float r; bool night; bool fire = false; };
constexpr vec2 CAVE_HOLE[3] = {{13.5f, 3.f}, {-12.f, -6.f}, {3.5f, -2.5f}}; // where the holes in the lids are: two for a den, one for a small cave
struct Cave { vec3 c; float R = 0, top = 0, hr = 3; int boss = -1, first = 0, holes = 1; float under() const { return top - 2.5f; } bool open(float x, float z, float pad = 0) const; vec3 hole(int k) const; int springs() const { return boss >= 0 ? 3 : 1; } vec3 spring(int k) const; }; // c: the middle of its floor. top: the sea floor above. springs: air bubbles rise there
struct World {
    std::vector<float> h; std::vector<uint8_t> landI, landW, way, wayWas; bool wayDirty = false; // per spot: the strongest lands and how strong they are, strongest first; road and no grass
    std::vector<PropRange> sea; std::vector<vec3> sunken, clams; float reef(float x, float z) const; int zone(float x, float z) const; std::vector<Cave> caves; const Cave* caveAt(float x, float z, float pad = 0) const; bool inCave(float x, float z) const { return caveAt(x, z, 1); } float bed(vec3 q) const; float roof(vec3 q) const; bool rock(vec3 q) const; /* depths.cpp */ // under water: what stands there, the lost chests, the pearls
    float half = INNER_HALF; int grid = INNER_GRID, nb = int(2 * INNER_HALF / 16), lands = OUTER; // how much of the world is laid out so far
    std::vector<Collider> col; std::vector<Pool> pools; std::vector<Vent> vents; std::vector<Spike> spikes; std::vector<Plant> plants;
    std::vector<Instance> props; std::vector<PropRange> ranges; std::vector<GlowSpot> glows; std::vector<Node> nodes; std::vector<Gate> gates; std::vector<vec3> islets; std::vector<Ledge> ledges; std::vector<vec3> perch; /* the ends of the small climbs */ Climb climb[BIOMES];  int landCells = 1;
    vec3 arena[ALLBOSSES]; /* the bells, then the places where the keepers stand */ Gate way_in[BIOMES]; Grove grove[BIOMES]; Plot plot[PLOTS]; Field field[FIELDS]; vec3 market, shop, house, mill, bench, pad[MACHINES];
    void generate(); void clearGround(const std::vector<vec3>& bare, const std::vector<vec4>& lanes); // no grass in these circles (x, z, radius), and paths from x, y to z, w
    float height(float x, float z) const;
    vec3 normal(float x, float z) const;
    void weights(float x, float z, float w[BIOMES]) const;
    Biome biome(float x, float z) const;
    float path(float x, float z) const;
    template <class F> void near(float x, float z, F f) const {
        int cx = int((x + half) / 16), cz = int((z + half) / 16);
        for (int j = cz - 1; j <= cz + 1; j++) for (int i = cx - 1; i <= cx + 1; i++) if (i >= 0 && j >= 0 && i < nb && j < nb)
            for (int k : buckets[size_t(j * nb + i)]) f(col[k]);
    }
    std::vector<Solid> solids; enum { ON_GROUND, ON_THING, ON_LEDGE }; struct Stand { float y; int on = ON_GROUND; LedgeKind kind = L_FIRM; vec3 to; /* towards the rock that is in the way, if there is one */ }; Stand stand(vec3& p, vec3 old, float t, bool ground) const; float solidTop(const Solid& s, float x, float z) const; // solids.cpp
    template <class F> void nearSolids(float x, float z, F f) const { const int cx = int((x + half) / 16), cz = int((z + half) / 16); if (cx >= 0 && cz >= 0 && cx < nb && cz < nb) for (int k : solidAt[size_t(cz * nb + cx)]) f(solids[size_t(k)], k); }
    template <class F> void nearLedges(float x, float z, F f) const { const int cx = int((x + half) / 16), cz = int((z + half) / 16); if (cx >= 0 && cz >= 0 && cx < nb && cz < nb) for (int k : ledgeAt[size_t(cz * nb + cx)]) f(ledges[size_t(k)], k); }
    bool climbable(int mesh) const; /* rocks, but not trees or the great landmarks */ bool inClimb(float x, float z, float pad = 0) const { for (auto& c : climb) if (c.r > 0 && hypotf(x - c.c.x, z - c.c.z) < c.r + pad) return true; return false; }
    bool inField(float x, float z, float pad = 0) const { for (auto& f : field) if (f.has(x, z, pad)) return true; return false; }
    bool inYard(float x, float z, float pad = 0) const { return fabsf(x) < 62 + pad && fabsf(z) < 40 + pad; }
  private:
    std::vector<std::vector<int>> buckets, ledgeAt, solidAt; void findSolids(); int addLedge(const Ledge& l); void sortLedges(); void findClimbs(int from, int to); void buildClimbs(); // climbs.cpp
    size_t spot(float x, float z) const; void setLand(size_t at, const float w[BIOMES]);
    template <class F> void blend(float cx, float cz, float reach, F fn); void roads(const std::vector<std::vector<vec2>>& lines); void level(int b); void carve(Rng& r, PoolKind kind, Biome b, int want, float rmin, float rmax);
    void digCaves(); void fillCaves(const std::function<void(int, vec3, float, float, vec3, float)>& put, const std::function<void(vec3, vec3, float)>& shine); void deepen(); void placeSea(); /* sea.cpp */ void ring(); void placeRing(); void findKeepers(); void findGroves(); /* locks.cpp */ bool fits(float x, float z, float gap) const;
    void placeProps(); void placeNodes(); void layFields(); void addRange(int mesh, const std::vector<Instance>& list);
    void addCollider(float x, float z, float r, float top);
};
template <class F> void World::blend(float cx, float cz, float reach, F fn) { // fn(x, z, float& height, uint8_t* way)
        int i0 = std::max(0, int((cx - reach + half) / CELL)), i1 = std::min(grid - 1, int((cx + reach + half) / CELL) + 1);
        int j0 = std::max(0, int((cz - reach + half) / CELL)), j1 = std::min(grid - 1, int((cz + reach + half) / CELL) + 1);
        for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++)
            fn(i * CELL - half, j * CELL - half, h[j * grid + i], &way[size_t(j * grid + i) * 2]);
    }
extern World g_world;
