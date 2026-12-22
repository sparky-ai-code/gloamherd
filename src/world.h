#pragma once
#include "mesh.h"
constexpr int GRID = 1153;           // height samples per side
constexpr float CELL = 2.f, HALF_WORLD = 1152.f;
constexpr int BUCKETS = int(2 * HALF_WORLD / 16), PROP_CELLS = int(2 * HALF_WORLD / 96), FOG_CELL = 24, FOG_N = int(2 * HALF_WORLD / FOG_CELL);
constexpr int FRUITS = FRUITS_PER_PLANT;
struct Collider { float x, z, r, top; };
enum PoolKind { LAVA, TOXIC, ICE, QUICKSAND, GAS };
struct Pool { float x, z, r, y; PoolKind kind; };
struct Vent { vec3 p; float phase; PoolKind kind; };
struct Spike { vec3 p; float r, dmg; };
struct Plant { int sp = -1; vec3 p; float yaw = 0, size = 1, growth = 1; float ripe[FRUITS] = {}; int count = 4; int plot = -1; };
struct Plot { vec3 c; vec3 plaque; };
constexpr float FIELD_HALF = 21;
struct Field { vec3 c, sign; bool has(float x, float z, float pad = 0) const { return fabsf(x - c.x) < FIELD_HALF + pad && fabsf(z - c.z) < FIELD_HALF + pad; } };
struct PropRange { int mesh; float x, z, r, y; uint32_t first, count; };
struct Node { vec3 p; int mat; float yaw, size, hp, back = 0, shake = 0; }; // a raw material standing in the world; back counts down until it has grown again
struct GlowSpot { vec3 p; vec3 col; float r; bool night; bool fire = false; };
struct World {
    std::vector<float> h; std::vector<uint8_t> bioA, bioB, bioC; // weights 0-3; weights 4-5, path, no grass; weights 6-9
    std::vector<Collider> col; std::vector<Pool> pools; std::vector<Vent> vents; std::vector<Spike> spikes; std::vector<Plant> plants;
    std::vector<Instance> props; std::vector<PropRange> ranges; std::vector<GlowSpot> glows; std::vector<Node> nodes; int landCells = 1;
    vec3 arena[BIOMES]; Plot plot[PLOTS]; Field field[FIELDS]; vec3 market, shop, house, mill, bench, pad[MACHINES];
    void generate();
    float height(float x, float z) const;
    vec3 normal(float x, float z) const;
    void weights(float x, float z, float w[BIOMES]) const;
    Biome biome(float x, float z) const;
    float path(float x, float z) const;
    template <class F> void near(float x, float z, F f) const {
        int cx = int((x + HALF_WORLD) / 16), cz = int((z + HALF_WORLD) / 16);
        for (int j = cz - 1; j <= cz + 1; j++) for (int i = cx - 1; i <= cx + 1; i++) if (i >= 0 && j >= 0 && i < BUCKETS && j < BUCKETS)
            for (int k : buckets[j * BUCKETS + i]) f(col[k]);
    }
    bool inField(float x, float z, float pad = 0) const { for (auto& f : field) if (f.has(x, z, pad)) return true; return false; }
    bool inYard(float x, float z, float pad = 0) const { return fabsf(x) < 62 + pad && fabsf(z) < 40 + pad; }
  private:
    std::vector<std::vector<int>> buckets;
    void placeProps(); void placeNodes(); void layFields(); void addRange(int mesh, const std::vector<Instance>& list);
    void addCollider(float x, float z, float r, float top);
};
extern World g_world;
