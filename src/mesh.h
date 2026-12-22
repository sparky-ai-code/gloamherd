#pragma once
#include "gl.h"
#include "data.h"
enum Mat : uint8_t { M_MATTE, M_BARK, M_LEAF, M_ROCK, M_GLOW, M_CRYSTAL, M_SKIN, M_BRASS, M_WOOD, M_FRUIT, M_FACE, M_GLASS, M_STRIPE, M_GOO };
struct Vertex { vec3 p, n; uint8_t col[4]; vec2 uv; uint8_t mat, wind, ao, ex; };
struct Instance { vec3 pos; float yaw; vec3 scale; float seed; vec3 tint; float extra; };
struct Mesh {
    std::vector<Vertex> v; std::vector<uint32_t> i;
    // GPU placement inside the shared buffers.
    uint32_t firstIndex = 0, indexCount = 0, solidCount = 0; /* leaves come last, after solidCount */ int baseVertex = 0; float radius = 1, top = 0, wide = 0;
};
constexpr int LEG_STEPS = 10, LEG_POSES = LEG_STEPS + 2; // standing, one full stride, in the air
enum MeshId {
    ME_TREE_A, ME_TREE_B, ME_TREE_FAR, ME_VIOLET_TREE, ME_PALM, ME_BURNT, ME_SHROOM_A, ME_SHROOM_B, ME_ROCK_A, ME_ROCK_B, ME_TOWER, ME_CRYSTAL,
    ME_BUSH, ME_FERN, ME_FLOWER, ME_DANDELION, ME_CORAL, ME_REED, ME_BRAMBLE, ME_URCHIN, ME_SPIRE, ME_GLOWPLANT, ME_VENT,
    ME_LAMP, ME_FENCE, ME_HOUSE, ME_MARKET, ME_WORKSHOP, ME_MILL, ME_MILL_BLADES, ME_PENPOST, ME_PLAQUE, ME_ALTAR, ME_STONE, ME_FEEDER, ME_CHEST, ME_MUSIC, ME_BED,
    ME_SPARK, ME_SHADE, ME_BOSS, ME_BOSS_CROWN, ME_STATUE, ME_HORN, ME_JAR, ME_JARFILL,
    ME_LING0, ME_FOOD0 = ME_LING0 + SPECIES, ME_RUBY = ME_FOOD0 + FOODS, ME_PLANT_BUSH, ME_PLANT_TREE, ME_PLANT_PEAR, ME_COIN, ME_GOO, ME_GOO_DROP, ME_EGG,
    ME_PINE, ME_SNOWMAN, ME_ICESPIRE, ME_BRAZIER, ME_CACTUS, ME_BARREL, ME_RIBS, ME_ARCH, ME_BLOSSOM, ME_BIGFLOWER, ME_MANGROVE, ME_LILY,
    ME_LOG, ME_FLAX, ME_CLAY, ME_ORE, ME_SAP, ME_SANDPILE, ME_BENCH, ME_PAD, ME_FIST,
    ME_MAT0, ME_PART0 = ME_MAT0 + MATERIALS, ME_MACH0 = ME_PART0 + PARTS, ME_MTOP0 = ME_MACH0 + MACHINES * 4, ME_RANCHER = ME_MTOP0 + MACHINES, ME_COAT, ME_LEGS0, MESHES = ME_LEGS0 + LEG_POSES
};
constexpr int FRUITS_PER_PLANT = 6;
extern Mesh g_mesh[MESHES];
void buildMeshes();
vec3 fruitOffset(int sp, int i); // where the i-th fruit hangs on a full-grown plant
