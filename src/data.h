#pragma once
#include <iterator>
#include "math.h"
#include <vector>
// Everything tunable lives in these tables. New entries go at the end of a list, because saves store the numbers.
enum Biome { MEADOW, SHORE, VIOLET, CINDER, HOLLOW, HIGHFELL, FROST, DUNES, BLOSSOM, FEN,
    CORAL, SUGAR, SAVANNA, JUNGLE, BONES, DRAGON, STARFALL, AURORA, HAUNT, BRASSWORKS, AUTUMN, BAMBOO, MIRROR, HEART, BIOMES }; // from CORAL on: the outer ring, islands in the sea around the first ten lands
constexpr int OUTER = CORAL;
// Lands behind a wall of mist. Each has a keeper on the road, who counts as a boss of its own: numbers from BIOMES on.
constexpr int LOCKED[] = {HOLLOW, HIGHFELL, FROST, FEN, CORAL, SUGAR, SAVANNA, JUNGLE, BONES, DRAGON, STARFALL, AURORA, HAUNT, BRASSWORKS, AUTUMN, BAMBOO, MIRROR, HEART};
constexpr int WARDENS = int(std::size(LOCKED)), BOSSES = BIOMES + WARDENS;
enum { SB_CRAB = BOSSES, SB_EEL, SB_QUEEN, ALLBOSSES }; constexpr bool isDeep(int boss) { return boss >= BOSSES; } // the three in the caves under the sea
constexpr int landOf(int boss) { return boss < BIOMES ? boss : boss < BOSSES ? LOCKED[boss - BIOMES] : int(CORAL); }
constexpr int wardenOf(int land) { for (int k = 0; k < WARDENS; k++) if (LOCKED[k] == land) return BIOMES + k; return -1; }
enum Food { PLUM, BUTTONCAP, BRINEROOT, VIOLETBERRY, PEPPER, GLOWCAP, PUFFPEAR, ICEBERRY, SUNDATE, PEACH, BOGBEAN, STEW, // from here on: the outer ring
    SEAGRAPE, GUMBERRY, SUNMELON, MANGO, MARROW, EMBERFIG, STARFRUIT, FROSTAPPLE, MOONGOURD, COPPERNUT, ACORN, SHOOT, GLASSCHERRY, HEARTFRUIT, REEFBERRY, KELPBULB, ABYSSPLUM, FOODS };
constexpr bool isSeaFood(int f) { return f >= REEFBERRY; }
enum Species { DEWLING, ROSLING, CONCHLING, AMETHLING, EMBLING, MOTHLING, NIMBLING, BOINGLING, MUNCHLING, PEBBLING, GRUMPLING, ZOOMLING, MAGLING, ZAPLING, LUMLING, COMETLING, PUFFLING, MIMLING, DIGLING,
    SNOWLING, PENGLING, CACTLING, SCARABLING, PETALING, BUZZLING, CROAKLING, BOGLING, SNOOZLING, COGLING, DRAKELING,
    STARFLING, JELLYLING, GUMLING, CUPLING, MANELING, STRETCHLING, MONKLING, SQUAWKLING, REXLING, BONELING, MAGMALING, PHOENLING, MOONLING, MARTLING, YETILING, AUROLING, BOOLING, PUMPLING, BOLTLING, TICKLING, FOXLING, HEDGELING, PANDALING, KOILING, FLAMLING, PRISMLING, VOIDLING, KINGLING,
    PIRATELING, WIZLING, KNIGHTLING, NINJALING, CHEFLING, ASTROLING, ANGELING, IMPLING, VIKLING, BARDLING, UNILING, CAKELING, DISCOLING, RAINBLING,
    FINLING, TURTLING, SEAHORLING, OTTERLING, CRABLING, LANTERLING, OCTOLING, WHALELING, PEARLING, LEVILING, SPECIES }; // from FINLING on: they live under water and need a water pen
constexpr bool isSea(int sp) { return sp >= FINLING; }
enum SeaZone { REEFS, KELPS, DEEPS, SEA_ZONES }; inline const char* const ZONE_NAME[SEA_ZONES] = {"Sunlit Reefs", "Kelp Forest", "Midnight Deep"}; inline const char* const ZONE_SUB[SEA_ZONES] = {"Home of the Finling, the Turtling and the Seahorling", "Home of the Otterling and the Crabling", "Home of the Lanterling, the Octoling and the Whaleling"};
constexpr int SEA_HOME[] = {REEFS, REEFS, REEFS, KELPS, KELPS, DEEPS, DEEPS, DEEPS, -1, -1}; // where each of them lives
constexpr int ANY_FOOD = 99;
enum Kind : int8_t { K_NONE, K_FOOD, K_RUBY, K_LING, K_MAT, K_PART }; // materials and parts never sit in the bag, only in the satchel and the shed
struct ItemId {
    Kind kind = K_NONE; int8_t sp = 0;
    bool operator==(const ItemId& o) const { return kind == o.kind && (kind == K_NONE || sp == o.sp); }
    explicit operator bool() const { return kind != K_NONE; }
};
enum PlantForm { TREE, BUSH, PATCH };
struct FoodDef { const char* name; Biome biome; PlantForm form; vec3 col, leaf; bool tall = false; };
inline const FoodDef FD[FOODS] = {
    {"Dusk Plum", MEADOW, TREE, {.86f, .36f, .08f}, {.13f, .23f, .07f}},
    {"Buttoncap", MEADOW, PATCH, {.74f, .40f, .30f}, {.12f, .25f, .09f}},
    {"Brineroot", SHORE, PATCH, {.85f, .62f, .22f}, {.12f, .25f, .09f}},
    {"Violet Berry", VIOLET, BUSH, {.46f, .16f, .80f}, {.13f, .22f, .15f}},
    {"Fire Pepper", CINDER, BUSH, {.90f, .13f, .05f}, {.20f, .15f, .06f}},
    {"Glowcap", HOLLOW, PATCH, {.18f, .86f, .62f}, {.06f, .26f, .25f}},
    {"Puffpear", HIGHFELL, TREE, {.82f, .82f, .50f}, {.22f, .30f, .17f}, true},
    {"Iceberry", FROST, BUSH, {.30f, .66f, .98f}, {.30f, .44f, .46f}},
    {"Sun Date", DUNES, TREE, {.95f, .58f, .10f}, {.30f, .31f, .10f}, true},
    {"Petal Peach", BLOSSOM, TREE, {.98f, .46f, .42f}, {.62f, .30f, .38f}},
    {"Bog Bean", FEN, PATCH, {.52f, .74f, .14f}, {.14f, .24f, .05f}},
    {"Hearty Stew", MEADOW, PATCH, {.72f, .30f, .10f}, {}}, // cooked, never grown. Everybody likes it and it fills them for longer
    {"Sea Grape", CORAL, BUSH, {.10f, .74f, .62f}, {.10f, .32f, .24f}},
    {"Gumberry", SUGAR, BUSH, {.98f, .38f, .66f}, {.34f, .46f, .24f}},
    {"Sun Melon", SAVANNA, PATCH, {.96f, .66f, .12f}, {.30f, .34f, .08f}},
    {"Jungle Mango", JUNGLE, TREE, {.98f, .50f, .10f}, {.06f, .28f, .06f}, true},
    {"Marrowroot", BONES, PATCH, {.92f, .86f, .68f}, {.34f, .30f, .16f}},
    {"Ember Fig", DRAGON, TREE, {.70f, .06f, .12f}, {.24f, .07f, .05f}},
    {"Star Fruit", STARFALL, BUSH, {1.f, .90f, .32f}, {.16f, .16f, .34f}},
    {"Frost Apple", AURORA, TREE, {.40f, .92f, .86f}, {.22f, .42f, .46f}},
    {"Moon Gourd", HAUNT, PATCH, {.96f, .48f, .08f}, {.10f, .16f, .08f}},
    {"Copper Nut", BRASSWORKS, TREE, {.86f, .46f, .20f}, {.26f, .28f, .12f}},
    {"Golden Acorn", AUTUMN, TREE, {.90f, .62f, .14f}, {.62f, .24f, .05f}},
    {"Sweet Shoot", BAMBOO, PATCH, {.66f, .84f, .34f}, {.16f, .34f, .10f}},
    {"Glass Cherry", MIRROR, BUSH, {.98f, .40f, .48f}, {.46f, .56f, .56f}},
    {"Heartfruit", HEART, TREE, {1.f, .16f, .34f}, {.14f, .05f, .20f}},
    {"Reef Berry", CORAL, BUSH, {1.f, .42f, .30f}, {.86f, .22f, .46f}}, // these three grow under water
    {"Kelp Bulb", CORAL, BUSH, {.66f, .84f, .16f}, {.18f, .40f, .10f}},
    {"Abyss Plum", CORAL, BUSH, {.34f, .62f, 1.f}, {.22f, .30f, .86f}},
};
struct SpeciesDef {
    const char *name, *ruby; Biome biome; vec3 color, dark, rubyCol;
    int rubyValue, lingValue; float size; bool floats;
    int eatA = -1, eatB = -1; bool wild = true; // wild ones roam, the rest are made by combining
};
inline const SpeciesDef SP[SPECIES] = {
    {"Dewling", "Dew Ruby", MEADOW, {.20f, .56f, .52f}, {.07f, .30f, .32f}, {.16f, .72f, .66f}, 8, 26, 0.50f, false, PLUM},
    {"Rosling", "Rose Ruby", MEADOW, {.72f, .25f, .35f}, {.40f, .09f, .20f}, {.88f, .16f, .34f}, 10, 32, 0.64f, false, BUTTONCAP},
    {"Conchling", "Brine Ruby", SHORE, {.76f, .49f, .28f}, {.44f, .22f, .13f}, {.95f, .58f, .22f}, 18, 58, 0.78f, false, BRINEROOT},
    {"Amethling", "Violet Ruby", VIOLET, {.44f, .24f, .68f}, {.20f, .08f, .40f}, {.62f, .22f, .98f}, 28, 95, 0.66f, false, VIOLETBERRY},
    {"Embling", "Ember Ruby", CINDER, {.78f, .24f, .05f}, {.48f, .08f, .03f}, {1.f, .30f, .05f}, 42, 140, 0.72f, false, PEPPER},
    {"Mothling", "Gloom Ruby", HOLLOW, {.17f, .17f, .42f}, {.05f, .05f, .18f}, {.22f, .40f, 1.f}, 60, 200, 0.90f, true, GLOWCAP},
    {"Nimbling", "Storm Ruby", HIGHFELL, {.62f, .64f, .74f}, {.34f, .35f, .50f}, {.72f, .86f, 1.f}, 34, 115, 1.02f, true, PUFFPEAR},
    // Made by combining two creatures.
    {"Boingling", "Bouncy Ruby", MEADOW, {.43f, .66f, .15f}, {.18f, .32f, .06f}, {.55f, .98f, .16f}, 15, 60, 0.56f, false, PLUM, BUTTONCAP, false},
    {"Munchling", "Honey Ruby", MEADOW, {.88f, .50f, .30f}, {.50f, .22f, .12f}, {1.f, .72f, .10f}, 12, 80, 1.12f, false, ANY_FOOD, -1, false},
    {"Pebbling", "Moss Ruby", MEADOW, {.42f, .46f, .42f}, {.20f, .23f, .20f}, {.20f, .85f, .38f}, 20, 90, 1.05f, false, PLUM, BRINEROOT, false},
    {"Grumpling", "Angry Ruby", MEADOW, {.70f, .09f, .10f}, {.36f, .03f, .05f}, {1.f, .08f, .06f}, 32, 130, 0.84f, false, BUTTONCAP, VIOLETBERRY, false},
    {"Zoomling", "Swift Ruby", MEADOW, {.10f, .52f, .80f}, {.03f, .22f, .42f}, {.10f, .68f, 1.f}, 30, 120, 0.46f, false, PLUM, VIOLETBERRY, false},
    {"Magling", "Iron Ruby", MEADOW, {.40f, .44f, .54f}, {.17f, .19f, .26f}, {.62f, .66f, .82f}, 38, 150, 0.76f, false, BRINEROOT, VIOLETBERRY, false},
    {"Zapling", "Spark Ruby", MEADOW, {.92f, .74f, .10f}, {.50f, .34f, .03f}, {1.f, .92f, .22f}, 58, 230, 0.54f, true, PEPPER, PUFFPEAR, false},
    {"Lumling", "Moon Ruby", MEADOW, {.70f, .74f, .62f}, {.34f, .38f, .36f}, {.95f, 1.f, .72f}, 66, 260, 0.70f, true, GLOWCAP, PLUM, false},
    {"Cometling", "Star Ruby", MEADOW, {.13f, .15f, .42f}, {.04f, .05f, .18f}, {1.f, .50f, .95f}, 95, 900, 1.10f, true, ANY_FOOD, -1, false},
    // Found in the wild lands. They like the local food.
    {"Puffling", "Reef Ruby", SHORE, {.24f, .56f, .74f}, {.08f, .24f, .38f}, {.16f, .90f, .95f}, 22, 72, 0.56f, false, BRINEROOT},
    {"Mimling", "Mirror Ruby", VIOLET, {.66f, .56f, .80f}, {.32f, .24f, .46f}, {.92f, .72f, 1.f}, 32, 110, 0.66f, false, VIOLETBERRY},
    {"Digling", "Coal Ruby", CINDER, {.44f, .27f, .15f}, {.20f, .11f, .06f}, {1.f, .52f, .24f}, 46, 155, 0.80f, false, PEPPER},
    // The far lands.
    {"Snowling", "Snow Ruby", FROST, {.80f, .87f, .95f}, {.42f, .52f, .68f}, {.70f, .92f, 1.f}, 52, 175, 0.74f, false, ICEBERRY},
    {"Pengling", "Glacier Ruby", FROST, {.13f, .20f, .36f}, {.05f, .08f, .16f}, {.18f, .58f, 1.f}, 48, 165, 0.60f, false, ICEBERRY},
    {"Cactling", "Desert Ruby", DUNES, {.28f, .55f, .20f}, {.10f, .26f, .09f}, {.62f, .92f, .22f}, 40, 135, 0.70f, false, SUNDATE},
    {"Scarabling", "Sun Ruby", DUNES, {.12f, .40f, .44f}, {.04f, .16f, .20f}, {1.f, .80f, .18f}, 54, 185, 0.62f, false, SUNDATE},
    {"Petalling", "Blossom Ruby", BLOSSOM, {.95f, .56f, .66f}, {.62f, .24f, .38f}, {1.f, .50f, .72f}, 26, 90, 0.58f, false, PEACH},
    {"Buzzling", "Pollen Ruby", BLOSSOM, {.96f, .72f, .16f}, {.48f, .30f, .04f}, {1.f, .78f, .28f}, 30, 100, 0.56f, true, PEACH},
    {"Croakling", "Marsh Ruby", FEN, {.36f, .62f, .16f}, {.14f, .30f, .06f}, {.42f, .95f, .32f}, 36, 120, 0.76f, false, BOGBEAN},
    {"Bogling", "Mud Ruby", FEN, {.38f, .28f, .16f}, {.18f, .12f, .06f}, {.80f, .56f, .26f}, 38, 125, 0.86f, false, BOGBEAN},
    // Made from the creatures of the far lands.
    {"Snoozling", "Dream Ruby", FROST, {.62f, .60f, .86f}, {.30f, .28f, .52f}, {.74f, .70f, 1.f}, 62, 240, 0.98f, false, ICEBERRY, PEACH, false},
    {"Cogling", "Copper Ruby", DUNES, {.72f, .42f, .20f}, {.34f, .17f, .07f}, {1.f, .56f, .28f}, 64, 260, 0.78f, false, SUNDATE, BOGBEAN, false},
    {"Drakeling", "Dragon Ruby", CINDER, {.66f, .12f, .20f}, {.30f, .03f, .08f}, {1.f, .20f, .36f}, 84, 420, 0.92f, false, PEPPER, SUNDATE, false},
    // The outer ring, two for every island.
    {"Starfling", "Coral Ruby", CORAL, {.98f, .48f, .34f}, {.56f, .16f, .12f}, {1.f, .52f, .40f}, 58, 230, 0.56f, false, SEAGRAPE},
    {"Jellyling", "Tide Ruby", CORAL, {.62f, .56f, .92f}, {.26f, .20f, .52f}, {.56f, .70f, 1.f}, 66, 260, 0.62f, true, SEAGRAPE},
    {"Gumling", "Candy Ruby", SUGAR, {.96f, .36f, .62f}, {.58f, .10f, .30f}, {1.f, .42f, .74f}, 82, 330, 0.60f, false, GUMBERRY},
    {"Cupling", "Frosting Ruby", SUGAR, {.98f, .82f, .62f}, {.56f, .34f, .20f}, {1.f, .80f, .90f}, 88, 350, 0.62f, false, GUMBERRY},
    {"Maneling", "Savanna Ruby", SAVANNA, {.92f, .62f, .22f}, {.50f, .26f, .06f}, {1.f, .70f, .16f}, 70, 280, 0.84f, false, SUNMELON},
    {"Stretchling", "Amber Ruby", SAVANNA, {.94f, .76f, .34f}, {.52f, .32f, .10f}, {1.f, .84f, .40f}, 64, 250, 0.72f, false, SUNMELON},
    {"Monkling", "Jungle Ruby", JUNGLE, {.56f, .34f, .18f}, {.26f, .13f, .06f}, {.36f, .96f, .30f}, 94, 370, 0.62f, false, MANGO},
    {"Squawkling", "Feather Ruby", JUNGLE, {.92f, .16f, .14f}, {.50f, .04f, .06f}, {1.f, .30f, .22f}, 98, 390, 0.56f, true, MANGO},
    {"Rexling", "Fossil Ruby", BONES, {.42f, .60f, .30f}, {.18f, .28f, .12f}, {.70f, .90f, .46f}, 128, 510, 1.12f, false, MARROW},
    {"Boneling", "Ivory Ruby", BONES, {.90f, .87f, .78f}, {.46f, .42f, .34f}, {1.f, .96f, .82f}, 118, 470, 0.66f, false, MARROW},
    {"Magmaling", "Magma Ruby", DRAGON, {.24f, .12f, .11f}, {.10f, .04f, .04f}, {1.f, .38f, .06f}, 180, 720, 0.92f, false, EMBERFIG},
    {"Phoenling", "Phoenix Ruby", DRAGON, {.98f, .44f, .10f}, {.58f, .14f, .03f}, {1.f, .60f, .10f}, 196, 790, 0.70f, true, EMBERFIG},
    {"Moonling", "Lunar Ruby", STARFALL, {.86f, .84f, .74f}, {.44f, .42f, .40f}, {.92f, .94f, 1.f}, 172, 690, 0.74f, true, STARFRUIT},
    {"Martling", "Alien Ruby", STARFALL, {.34f, .86f, .40f}, {.10f, .42f, .18f}, {.40f, 1.f, .50f}, 184, 740, 0.60f, false, STARFRUIT},
    {"Yetiling", "Avalanche Ruby", AURORA, {.82f, .90f, .96f}, {.40f, .52f, .64f}, {.78f, .94f, 1.f}, 122, 490, 1.20f, false, FROSTAPPLE},
    {"Auroling", "Aurora Ruby", AURORA, {.26f, .82f, .66f}, {.08f, .36f, .40f}, {.30f, 1.f, .76f}, 134, 540, 0.66f, true, FROSTAPPLE},
    {"Booling", "Ghost Ruby", HAUNT, {.86f, .88f, .98f}, {.46f, .48f, .66f}, {.84f, .86f, 1.f}, 130, 520, 0.64f, true, MOONGOURD},
    {"Pumpling", "Harvest Ruby", HAUNT, {.94f, .42f, .06f}, {.50f, .16f, .02f}, {1.f, .50f, .06f}, 126, 500, 0.78f, false, MOONGOURD},
    {"Boltling", "Steel Ruby", BRASSWORKS, {.58f, .66f, .72f}, {.24f, .30f, .36f}, {.66f, .84f, 1.f}, 132, 530, 0.70f, false, COPPERNUT},
    {"Tickling", "Clockwork Ruby", BRASSWORKS, {.90f, .70f, .34f}, {.44f, .28f, .10f}, {1.f, .76f, .36f}, 138, 550, 0.66f, false, COPPERNUT},
    {"Foxling", "Russet Ruby", AUTUMN, {.92f, .40f, .10f}, {.48f, .16f, .03f}, {1.f, .48f, .14f}, 62, 250, 0.60f, false, ACORN},
    {"Hedgeling", "Chestnut Ruby", AUTUMN, {.74f, .52f, .32f}, {.34f, .20f, .10f}, {.90f, .56f, .28f}, 56, 220, 0.52f, false, ACORN},
    {"Pandaling", "Bamboo Ruby", BAMBOO, {.92f, .92f, .88f}, {.10f, .10f, .11f}, {.62f, .96f, .48f}, 90, 360, 0.90f, false, SHOOT},
    {"Koiling", "Jade Ruby", BAMBOO, {.96f, .94f, .90f}, {.88f, .26f, .06f}, {.24f, .92f, .60f}, 86, 340, 0.58f, true, SHOOT},
    {"Flamingling", "Blush Ruby", MIRROR, {.98f, .50f, .58f}, {.60f, .18f, .28f}, {1.f, .56f, .66f}, 92, 370, 0.60f, false, GLASSCHERRY},
    {"Prismling", "Prism Ruby", MIRROR, {.72f, .90f, .96f}, {.34f, .50f, .62f}, {.90f, 1.f, 1.f}, 102, 410, 0.64f, false, GLASSCHERRY},
    {"Voidling", "Void Ruby", HEART, {.12f, .05f, .22f}, {.03f, .01f, .08f}, {.56f, .16f, 1.f}, 290, 1200, 0.80f, true, HEARTFRUIT},
    {"Kingling", "Crown Ruby", HEART, {.62f, .10f, .24f}, {.28f, .02f, .10f}, {1.f, .16f, .30f}, 320, 1300, 0.86f, false, HEARTFRUIT},
    // Made from the creatures of the outer ring.
    {"Pirateling", "Doubloon Ruby", CORAL, {.62f, .40f, .30f}, {.26f, .13f, .10f}, {1.f, .82f, .20f}, 124, 520, 0.68f, false, SEAGRAPE, MANGO, false},
    {"Wizling", "Spell Ruby", HAUNT, {.36f, .30f, .74f}, {.12f, .08f, .34f}, {.62f, .46f, 1.f}, 190, 800, 0.62f, true, MOONGOURD, FROSTAPPLE, false},
    {"Knightling", "Valor Ruby", BRASSWORKS, {.66f, .69f, .76f}, {.26f, .28f, .36f}, {.80f, .86f, .96f}, 186, 780, 0.74f, false, COPPERNUT, SUNMELON, false},
    {"Ninjaling", "Shadow Ruby", BAMBOO, {.13f, .14f, .20f}, {.04f, .04f, .07f}, {.92f, .16f, .20f}, 150, 640, 0.56f, false, SHOOT, ACORN, false},
    {"Chefling", "Gravy Ruby", SUGAR, {.96f, .80f, .66f}, {.54f, .34f, .24f}, {1.f, .66f, .36f}, 116, 480, 0.80f, false, ANY_FOOD, -1, false},
    {"Astroling", "Rocket Ruby", STARFALL, {.90f, .92f, .96f}, {.40f, .44f, .54f}, {.50f, .80f, 1.f}, 240, 1000, 0.72f, true, STARFRUIT, COPPERNUT, false},
    {"Angeling", "Halo Ruby", AURORA, {.98f, .94f, .84f}, {.58f, .52f, .42f}, {1.f, .96f, .70f}, 230, 960, 0.64f, true, FROSTAPPLE, STARFRUIT, false},
    {"Impling", "Mischief Ruby", DRAGON, {.78f, .10f, .12f}, {.36f, .02f, .05f}, {1.f, .14f, .16f}, 250, 1040, 0.58f, false, EMBERFIG, MOONGOURD, false},
    {"Vikling", "Fjord Ruby", AURORA, {.86f, .66f, .50f}, {.44f, .28f, .18f}, {.46f, .74f, 1.f}, 184, 770, 0.94f, false, FROSTAPPLE, MARROW, false},
    {"Bardling", "Ballad Ruby", JUNGLE, {.34f, .60f, .30f}, {.12f, .28f, .10f}, {.60f, 1.f, .56f}, 140, 590, 0.62f, false, MANGO, ACORN, false},
    {"Uniling", "Wonder Ruby", MIRROR, {.98f, .92f, .98f}, {.60f, .48f, .66f}, {1.f, .74f, 1.f}, 200, 840, 0.72f, false, GLASSCHERRY, GUMBERRY, false},
    {"Cakeling", "Party Ruby", SUGAR, {.98f, .74f, .80f}, {.58f, .30f, .38f}, {1.f, .60f, .70f}, 146, 610, 0.96f, false, GUMBERRY, SUNMELON, false},
    {"Discoling", "Disco Ruby", STARFALL, {.78f, .82f, .92f}, {.32f, .36f, .50f}, {1.f, .50f, 1.f}, 260, 1100, 0.70f, true, STARFRUIT, GLASSCHERRY, false},
    {"Rainbling", "Rainbow Ruby", HEART, {.96f, .60f, .76f}, {.44f, .24f, .52f}, {1.f, .86f, .96f}, 460, 2600, 1.04f, true, ANY_FOOD, -1, false},
    {"Finling", "Clownfish Ruby", CORAL, {1.f, .42f, .08f}, {.56f, .14f, .02f}, {1.f, .46f, .12f}, 110, 440, 0.52f, true, REEFBERRY},
    {"Turtling", "Shell Ruby", CORAL, {.42f, .68f, .34f}, {.16f, .30f, .12f}, {.36f, .92f, .52f}, 126, 500, 0.84f, true, REEFBERRY, SEAGRAPE},
    {"Seahorling", "Ripple Ruby", CORAL, {.98f, .74f, .20f}, {.58f, .32f, .05f}, {1.f, .80f, .30f}, 134, 540, 0.64f, true, REEFBERRY},
    {"Otterling", "River Ruby", CORAL, {.50f, .32f, .20f}, {.24f, .13f, .07f}, {.60f, .86f, 1.f}, 152, 620, 0.70f, true, KELPBULB},
    {"Crabling", "Claw Ruby", CORAL, {.92f, .20f, .12f}, {.46f, .05f, .03f}, {1.f, .28f, .20f}, 164, 660, 0.72f, true, KELPBULB},
    {"Lanterling", "Lure Ruby", CORAL, {.20f, .22f, .40f}, {.06f, .07f, .16f}, {.40f, 1.f, .92f}, 236, 980, 0.78f, true, ABYSSPLUM},
    {"Octoling", "Ink Ruby", CORAL, {.62f, .26f, .72f}, {.28f, .08f, .36f}, {.86f, .42f, 1.f}, 252, 1040, 0.80f, true, ABYSSPLUM},
    {"Whaleling", "Ocean Ruby", CORAL, {.24f, .44f, .72f}, {.08f, .18f, .36f}, {.24f, .60f, 1.f}, 300, 1300, 1.30f, true, ABYSSPLUM, KELPBULB},
    {"Pearling", "Moonpearl Ruby", CORAL, {.96f, .90f, .96f}, {.56f, .44f, .62f}, {1.f, .92f, 1.f}, 270, 1120, 0.66f, true, REEFBERRY, KELPBULB, false},
    {"Leviling", "Tempest Ruby", CORAL, {.08f, .56f, .62f}, {.02f, .22f, .32f}, {.20f, 1.f, .84f}, 520, 3000, 1.12f, true, ABYSSPLUM, REEFBERRY, false},
};
inline bool eats(int sp, int food) { const SpeciesDef& s = SP[sp]; return food == STEW || s.eatA == ANY_FOOD || food == s.eatA || food == s.eatB; }
inline int favourite(int sp) { return SP[sp].eatA == ANY_FOOD ? PLUM : SP[sp].eatA; }
inline int nativeOf(int biome, int k = 0) { int last = 0; for (int i = 0; i < SPECIES; i++) if (SP[i].wild && SP[i].biome == biome) { last = i; if (k-- == 0) return i; } return last; } // the k-th creature that lives there
// What each creature is like and what training it does. val is the strength of its gift at levels 0 to 3; effect prints it.
struct GiftDef { const char *nick, *about, *lesson, *effect; float val[4]; };
inline const GiftDef GIFT[SPECIES] = {
    {"The cuddler", "Hops after you like a puppy. Being near it makes you feel better.", "Warmer Hugs", "Heals you %.1f health a second when close", {.5f, 1, 1.7f, 2.6f}},
    {"The cheerleader", "Dances and spins, and cheers for everybody in its pen.", "Louder Cheers", "%.0f%% chance of a bonus ruby for its whole pen", {3, 5, 7, 10}},
    {"The shy one", "Hides in its shell when you come close. It works best when nobody is watching.", "Quiet Corner", "%.0f%% chance of a bonus ruby while you are away", {25, 40, 55, 75}},
    {"The blinker", "Never walks if it can teleport. Good luck catching it.", "Longer Blinks", "%.0f%% chance of a bonus ruby", {15, 25, 35, 50}},
    {"The hothead", "Cannot sit still and keeps the whole pen warm.", "Hotter Belly", "Everyone in its pen digests %.0f%% faster", {8, 12, 16, 22}},
    {"The night owl", "Sleeps all day. Wakes at dusk and gets to work.", "Midnight Snack", "%.0f%% chance of a bonus ruby at night", {50, 70, 85, 100}},
    {"The rain cloud", "Floats up high and drizzles on everything.", "Bigger Drops", "All your gardens ripen %.0f%% faster", {8, 12, 17, 25}},
    {"The jumper", "Jumps far, far too high. Rubies sometimes fall out when it lands.", "Stronger Legs", "%.0f%% chance of a free ruby on every landing, and jumps higher", {3, 5, 7, 10}},
    {"The big eater", "Eats anything, all the time, and gets rounder with every bite. Makes rubies much faster than the others.", "Second Stomach", "%.0f%% chance of a bonus ruby from every bite", {0, 20, 40, 60}},
    {"The rock", "Does not move. Ever. Grows rubies all by itself, even when nobody feeds it.", "Deeper Roots", "A free ruby every %.0f seconds", {100, 80, 60, 42}},
    {"The angry one", "Wants to headbutt everyone: its friends, you, and most of all monsters. Take it on trips.", "Harder Head", "Headbutts monsters and bosses for %.0f damage", {14, 24, 38, 60}},
    {"The racer", "Runs laps around the pen all day. The others work harder just from watching.", "Faster Feet", "Its pen makes rubies %.0f%% faster, and it runs faster", {12, 18, 25, 35}},
    {"The magnet", "Pulls every ruby in the pen into one neat pile.", "Stronger Pull", "Pulls rubies from %.0f steps away", {5, 8, 11, 20}},
    {"The zapper", "Crackles with lightning and shoots monsters from far away. Take it on trips.", "Higher Voltage", "Zaps monsters and bosses for %.0f damage", {12, 20, 32, 50}},
    {"The lantern", "Glows in the dark. The gloom of the Hollow cannot touch you while it is close.", "Brighter Light", "Lights up %.0f steps around it", {9, 12, 16, 22}},
    {"The falling star", "The rarest one of all. Flies loops over the pen and eats anything.", "Longer Tail", "Drops %.0f rubies every time", {2, 3, 4, 5}},
    {"The balloon", "Puffs up when you come close. Jump on top of it to bounce up high.", "More Air", "Bounces you up with a power of %.0f", {10, 12, 14, 16.5f}},
    {"The copycat", "Walks when you walk and jumps when you jump. It copies rubies too.", "Better Mirror", "%.0f%% chance to copy the best ruby in its pen", {25, 45, 65, 90}},
    {"The digger", "Vanishes into the ground and pops up somewhere else, often with coins.", "Sharper Claws", "Digs up %.0f coins at a time", {5, 9, 14, 22}},
    {"The snowball", "Rolls around and keeps everybody cool. A cool creature stays full for longer.", "Colder Nose", "Everyone in its pen stays full %.0f%% longer", {15, 25, 40, 60}},
    {"The waiter", "Waddles about and slides on its belly. It shares its dinner with a friend.", "Better Manners", "%.0f%% chance that its meal feeds a friend too", {30, 45, 65, 90}},
    {"The prickly one", "Stands in the sun with its arms up. Loves daylight, hates hugs.", "More Sun", "%.0f%% chance of a bonus ruby by day", {30, 45, 60, 80}},
    {"The trader", "Polishes everything it finds. Buyers pay more when it lives with you.", "Shinier Shell", "You get %.0f%% more for every ruby", {4, 6, 9, 14}},
    {"The dancer", "Twirls until its petals fly. Fruit trees love it.", "Longer Twirls", "%.0f%% chance that a picked fruit grows back at once", {10, 16, 24, 35}},
    {"The busy bee", "Zigzags all over the pen and hums. It takes pollen to your gardens.", "Faster Wings", "Ripens a garden fruit every %.0f seconds", {16, 12, 8, 5}},
    {"The fly catcher", "One leap takes it across the pen. It feeds itself when flies come by.", "Longer Tongue", "Catches its own dinner every %.0f seconds", {300, 220, 150, 90}},
    {"The mud puddle", "Sinks into the ground and comes up with something useful for your workbench.", "Deeper Mud", "Finds a raw material every %.0f seconds", {120, 90, 65, 40}},
    {"The sleeper", "Snores all day and all night. It dreams of rubies and they come true.", "Softer Pillow", "Stays full %.1f times longer than the others", {2, 2.6f, 3.4f, 5}},
    {"The machinist", "Little gears turn inside it. Machines run better when it is watching.", "Finer Gears", "All your machines run %.0f%% faster", {12, 20, 30, 45}},
    {"The little dragon", "Small wings, big fire. It burns monsters before they reach you. Take it on trips.", "Hotter Breath", "Burns monsters and bosses for %.0f damage", {18, 30, 48, 75}},
    {"The little star", "Spins like a top until it gets dizzy. The others clap every time.", "Dizzier Spins", "%.0f%% chance of a bonus ruby for its whole pen", {5, 8, 11, 15}},
    {"The drifter", "Drifts up and down like a tiny umbrella and shines in the dark.", "Longer Tentacles", "%.0f%% chance of a bonus ruby at night", {50, 70, 90, 110}},
    {"The gumdrop", "Sticky, bouncy and very sweet. Everything near it clings together.", "Stickier Sugar", "Pulls rubies from %.0f steps away", {7, 11, 15, 22}},
    {"The treat", "Wears its frosting with pride. Its friends eat slower to enjoy it longer.", "Thicker Frosting", "Everyone in its pen stays full %.0f%% longer", {25, 40, 60, 85}},
    {"The big voice", "Shakes its mane and roars. The whole pen gets to work at once.", "Louder Roar", "Its pen makes rubies %.0f%% faster", {16, 24, 33, 45}},
    {"The tall one", "Stretches up, up, up to see who is coming. Picks fruit nobody else can reach.", "Longer Neck", "Ripens a garden fruit every %.0f seconds", {11, 8, 5.5f, 3.5f}},
    {"The acrobat", "Swings, jumps and flips. Rubies fall out of its pockets.", "Higher Flips", "%.0f%% chance of a free ruby on every landing, and jumps higher", {5, 8, 12, 17}},
    {"The chatterbox", "Flies laps and tells everyone about your rubies. Buyers come running.", "Louder Gossip", "You get %.0f%% more for every ruby", {6, 9, 13, 19}},
    {"The stomper", "Tiny arms, enormous steps. The ground shakes when it walks. Take it on trips.", "Bigger Stomps", "Stomps on monsters and bosses for %.0f damage", {70, 115, 180, 280}},
    {"The rattler", "Falls into a heap of bones and puts itself together again. Digs up what is buried.", "Longer Bones", "Digs up %.0f coins at a time", {40, 70, 110, 170}},
    {"The living rock", "Cracks open now and then and glows. It never needs a meal to make a ruby.", "Deeper Fire", "A free ruby every %.0f seconds", {70, 52, 38, 26}},
    {"The firebird", "Loops over the pen and rains golden sparks. Never truly gone.", "Brighter Feathers", "Drops %.0f rubies every time", {2, 3, 4, 5}},
    {"The little moon", "Circles the pen like it circles the world. Its light keeps the gloom away.", "Fuller Moon", "Lights up %.0f steps around it", {14, 18, 23, 30}},
    {"The visitor", "Studies you, vanishes, and studies you from the other side. It copies what it likes.", "Better Scanner", "%.0f%% chance to copy the best ruby in its pen", {40, 60, 80, 100}},
    {"The snow giant", "Big, slow and gentle, until a monster comes. Take it on trips.", "Heavier Snowballs", "Throws snowballs at monsters and bosses for %.0f damage", {55, 90, 145, 225}},
    {"The sky ribbon", "Paints the air behind it in green and violet. Gardens love the glow.", "Wider Ribbon", "All your gardens ripen %.0f%% faster", {12, 18, 26, 36}},
    {"The prankster", "Disappears. Reappears. Boo! It works best when nobody is watching.", "Scarier Boo", "%.0f%% chance of a bonus ruby while you are away", {45, 65, 85, 110}},
    {"The jack", "Grins day and night and keeps the pen cozy.", "Wider Grin", "Everyone in its pen digests %.0f%% faster", {14, 20, 28, 38}},
    {"The robot", "Beep. Walks in straight lines and turns on the spot. Machines listen to it.", "Newer Parts", "All your machines run %.0f%% faster", {18, 28, 40, 58}},
    {"The clock", "Tick, tock, tick, tock. Never late for anything.", "Better Springs", "A free ruby every %.0f seconds", {64, 48, 36, 24}},
    {"The sly one", "Sneaks up on you and hides when you turn round. Finds things for your workbench.", "Quieter Paws", "Finds a raw material every %.0f seconds", {80, 58, 40, 26}},
    {"The ball of needles", "Rolls up when you come near. Under the needles it is very soft.", "Tighter Ball", "%.0f%% chance of a bonus ruby by day", {40, 60, 80, 100}},
    {"The roly-poly", "Eats, rolls over, eats again. Always shares.", "Rounder Belly", "%.0f%% chance that its meal feeds a friend too", {45, 65, 85, 100}},
    {"The river dancer", "Swims through the air as if it were water. Good luck follows it.", "Longer Fins", "%.0f%% chance that a picked fruit grows back at once", {14, 20, 28, 40}},
    {"The graceful one", "Stands on one leg for hours. You feel calm just looking at it.", "Deeper Calm", "Heals you %.1f health a second when close", {1.5f, 2.6f, 4, 6}},
    {"The living glass", "Breaks sunlight into colours. Never walks if it can shimmer away.", "Cleaner Cuts", "%.0f%% chance of a bonus ruby", {30, 45, 60, 80}},
    {"The piece of night", "It came from the heart of the gloom and likes you anyway.", "Deeper Dark", "%.0f%% chance of a bonus ruby", {50, 70, 90, 120}},
    {"The tiny king", "Everyone in the pen bows. Working for the king is an honour.", "Heavier Crown", "%.0f%% chance of a bonus ruby for its whole pen", {10, 15, 21, 28}},
    {"The captain", "Races round the pen looking for treasure, and finds it.", "Older Maps", "Digs up %.0f coins at a time", {60, 100, 160, 250}},
    {"The spellcaster", "Mumbles, waves its wand, and something ripens.", "Longer Words", "Ripens a garden fruit every %.0f seconds", {7, 5, 3.5f, 2}},
    {"The brave one", "Polished armour, big heart. It charges first and asks later. Take it on trips.", "Sharper Sword", "Charges monsters and bosses for %.0f damage", {120, 200, 320, 500}},
    {"The shadow", "You never see it move. Monsters never see it either. Take it on trips.", "Faster Stars", "Throws stars at monsters and bosses for %.0f damage", {60, 100, 160, 250}},
    {"The cook", "Tastes everything twice. Makes rubies much faster than the others.", "Secret Sauce", "%.0f%% chance of a bonus ruby from every bite", {20, 40, 60, 90}},
    {"The explorer", "Weightless and curious. It sends postcards to buyers far away.", "Bigger Rocket", "You get %.0f%% more for every ruby", {9, 13, 18, 26}},
    {"The guardian", "It watches over you day and night.", "Softer Wings", "Heals you %.1f health a second when close", {4, 6, 9, 14}},
    {"The troublemaker", "Runs about with a very small fork. Take it on trips and it finds a use for it.", "Hotter Fork", "Burns monsters and bosses for %.0f damage", {110, 180, 290, 450}},
    {"The raider", "Sings loudly, eats loudly, naps loudly. Never hungry for long.", "Bigger Feast", "Stays full %.1f times longer than the others", {2.6f, 3.6f, 5, 8}},
    {"The singer", "One song and the whole pen dances.", "Newer Songs", "Its pen makes rubies %.0f%% faster", {24, 34, 46, 60}},
    {"The wonder", "Leaves a rainbow wherever it goes. Lucky things happen near it.", "Shinier Horn", "%.0f%% chance of a bonus ruby for its whole pen", {8, 12, 17, 24}},
    {"The party", "Two layers, one candle. It is always somebody's birthday.", "Third Layer", "Everyone in its pen digests %.0f%% faster", {20, 30, 42, 58}},
    {"The disco ball", "Lights, spins, and nobody in the pen can stand still.", "Louder Bass", "Drops %.0f rubies every time", {3, 4, 5, 6}},
    {"The rainbow", "The rarest one in all the lands. Even the gloom smiles when it flies by.", "Every Colour", "Drops %.0f rubies every time", {3, 4, 6, 8}},
    {"The little stripe", "Darts about all day and cheers on the whole pool.", "Brighter Stripes", "%.0f%% chance of a bonus ruby for its whole pen", {7, 11, 15, 21}},
    {"The old soul", "A hundred years old and never in a hurry. Its calm makes everybody eat less.", "Slower Strokes", "Everyone in its pen stays full %.0f%% longer", {30, 46, 68, 95}},
    {"The dainty one", "Dances up and down in the current. The others try to keep time.", "Longer Curls", "Its pen makes rubies %.0f%% faster", {18, 27, 38, 52}},
    {"The clown", "Rolls, loops and plays with shells. There is usually a coin in one of them.", "Bigger Shells", "Digs up %.0f coins at a time", {70, 120, 190, 290}},
    {"The collector", "Walks sideways over the ground and pinches whatever looks useful.", "Stronger Claws", "Finds a raw material every %.0f seconds", {66, 48, 34, 22}},
    {"The deep light", "Its lamp drives away the darkest dark. Take it diving.", "Brighter Lure", "Lights up %.0f steps around it", {18, 23, 29, 38}},
    {"The genius", "Eight arms, three hearts and a plan for every one of them.", "Quicker Arms", "%.0f%% chance of a bonus ruby", {55, 75, 100, 130}},
    {"The gentle giant", "Hums so low that you feel it in your boots.", "Deeper Song", "Drops %.0f rubies every time", {2, 3, 4, 6}},
    {"The treasure", "It shines from inside. Buyers cannot stop looking.", "Smoother Shine", "You get %.0f%% more for every ruby", {10, 14, 20, 28}},
    {"The storm of the sea", "Sailors tell stories about its mother. It only wants to play.", "Longer Coils", "Drops %.0f rubies every time", {4, 5, 7, 9}},
};
// Most of the outer ring moves in a way of its own, but its gift works like that of an older friend. gives names that friend.
inline const int GIVES[SPECIES - DRAKELING - 1] = {ROSLING, MOTHLING, MAGLING, SNOWLING, ZOOMLING, BUZZLING, BOINGLING, SCARABLING, GRUMPLING, DIGLING, PEBBLING, COMETLING, LUMLING, MIMLING, ZAPLING, NIMBLING, CONCHLING, EMBLING, COGLING, PEBBLING, BOGLING, CACTLING, PENGLING, PETALING, DEWLING, AMETHLING, AMETHLING, ROSLING,
    DIGLING, BUZZLING, GRUMPLING, ZAPLING, MUNCHLING, SCARABLING, DEWLING, DRAKELING, SNOOZLING, ZOOMLING, ROSLING, EMBLING, COMETLING, COMETLING,
    ROSLING, SNOWLING, ZOOMLING, DIGLING, BOGLING, LUMLING, AMETHLING, COMETLING, SCARABLING, COMETLING};
inline int gives(int sp) { return sp <= DRAKELING ? sp : GIVES[sp - DRAKELING - 1]; }
struct Recipe { int a, b, out; };
// Exact pairs come first. After that every wild creature counts as its relative among the first seven, and every pair of those makes something.
inline const Recipe RECIPES[] = {
    {STARFLING, SQUAWKLING, PIRATELING}, {JELLYLING, MONKLING, PIRATELING}, {BOOLING, AUROLING, WIZLING}, {PUMPLING, PRISMLING, WIZLING}, {BOLTLING, MANELING, KNIGHTLING}, {TICKLING, REXLING, KNIGHTLING}, {PANDALING, FOXLING, NINJALING}, {KOILING, BOOLING, NINJALING},
    {CUPLING, HEDGELING, CHEFLING}, {GUMLING, STRETCHLING, CHEFLING}, {MOONLING, BOLTLING, ASTROLING}, {MARTLING, TICKLING, ASTROLING}, {AUROLING, FLAMLING, ANGELING}, {MOONLING, JELLYLING, ANGELING}, {MAGMALING, PUMPLING, IMPLING}, {PHOENLING, BOOLING, IMPLING},
    {YETILING, MANELING, VIKLING}, {YETILING, REXLING, VIKLING}, {SQUAWKLING, FOXLING, BARDLING}, {FLAMLING, STRETCHLING, BARDLING}, {PRISMLING, CUPLING, UNILING}, {PRISMLING, MANELING, UNILING}, {GUMLING, CUPLING, CAKELING}, {PRISMLING, MARTLING, DISCOLING}, {VOIDLING, ANGELING, RAINBLING}, {KINGLING, UNILING, RAINBLING},
    {SNOWLING, PETALING, SNOOZLING}, {SNOWLING, BOGLING, SNOOZLING}, {SCARABLING, BOGLING, COGLING}, {SCARABLING, PENGLING, COGLING}, {CACTLING, EMBLING, DRAKELING}, {CACTLING, CROAKLING, DRAKELING},
    {DEWLING, ROSLING, BOINGLING}, {ROSLING, NIMBLING, BOINGLING}, {ROSLING, CONCHLING, MUNCHLING}, {ROSLING, MOTHLING, MUNCHLING}, {DEWLING, CONCHLING, PEBBLING}, {CONCHLING, EMBLING, PEBBLING},
    {ROSLING, AMETHLING, GRUMPLING}, {ROSLING, EMBLING, GRUMPLING}, {DEWLING, EMBLING, GRUMPLING}, {DEWLING, AMETHLING, ZOOMLING}, {DEWLING, NIMBLING, ZOOMLING}, {CONCHLING, AMETHLING, MAGLING}, {CONCHLING, MOTHLING, MAGLING}, {CONCHLING, NIMBLING, MAGLING},
    {EMBLING, NIMBLING, ZAPLING}, {AMETHLING, EMBLING, ZAPLING}, {EMBLING, MOTHLING, ZAPLING}, {AMETHLING, NIMBLING, ZAPLING}, {DEWLING, MOTHLING, LUMLING}, {AMETHLING, MOTHLING, LUMLING}, {MOTHLING, NIMBLING, LUMLING}};
inline int kin(int sp) { // -1 for the combined ones
    switch (sp) { case PUFFLING: case PENGLING: return CONCHLING; case MIMLING: case SCARABLING: return AMETHLING; case DIGLING: case CACTLING: return EMBLING; case SNOWLING: case BUZZLING: return NIMBLING; case PETALING: return ROSLING; case CROAKLING: return DEWLING; case BOGLING: return MOTHLING;
    case STARFLING: case KOILING: case FLAMLING: return CONCHLING; case JELLYLING: case SQUAWKLING: case MOONLING: case AUROLING: return NIMBLING; case GUMLING: case CUPLING: case PANDALING: return ROSLING; case MANELING: case MAGMALING: case PHOENLING: case KINGLING: return EMBLING;
    case STRETCHLING: case MONKLING: case FOXLING: case HEDGELING: return DEWLING; case BONELING: case BOOLING: case PUMPLING: case VOIDLING: return MOTHLING; case REXLING: case YETILING: case MARTLING: case BOLTLING: case TICKLING: case PRISMLING: return AMETHLING; default: return sp <= NIMBLING ? sp : -1; }
}
inline int mixOf(int a, int b) { // -1 when nothing comes of it
    if (a == b) return -1; if (isSea(a) || isSea(b)) { if (!isSea(a) || !isSea(b) || a >= PEARLING || b >= PEARLING) return -1; return (a == WHALELING && (b == OCTOLING || b == LANTERLING)) || (b == WHALELING && (a == OCTOLING || a == LANTERLING)) ? LEVILING : PEARLING; } for (auto& r : RECIPES) if ((r.a == a && r.b == b) || (r.a == b && r.b == a)) return r.out;
    int ka = kin(a), kb = kin(b);
    if (ka < 0 && kb < 0) return a == COMETLING || b == COMETLING ? -1 : COMETLING; // any two different combined ones
    for (auto& r : RECIPES) if ((r.a == ka && r.b == kb) || (r.a == kb && r.b == ka)) return r.out;
    return -1;
}
inline int mixCost(int out) { return out == COMETLING ? 2500 : out == RAINBLING ? 150000 : out == LEVILING ? 120000 : out > DRAKELING ? 40 * SP[out].rubyValue : 60 + 6 * SP[out].rubyValue; }
// Always well above the most a creature can sell for (about twice its value), so breeding buys company, not profit.
inline int breedCost(int sp) { return 1000 + 25 * SP[sp].lingValue; }
inline int trainCost(int sp, int level) { const float k[3] = {1, 2.4f, 5}; return int((60 + 9 * SP[sp].rubyValue) * k[level] / 10) * 10; }
struct BiomeDef {
    const char *name, *sub; float cx, cz;
    vec3 grassA, grassB, ground, rock;      // blade root, blade tip, soil, cliff
    vec3 skyTint, fogTint; float light, fog; // mood
    float grass;                             // blade density
    vec3 foe; int foesDay, foesNight; /* how many come at once */ bool foeRanged; float foeDmg, foeHp;
    const char* danger;
};
inline const BiomeDef BI[BIOMES] = {
    {"Mossmere Meadow", "Home of the Dewling and the Rosling", 0, -40, {.030f, .070f, .028f}, {.17f, .27f, .07f}, {.09f, .12f, .045f}, {.21f, .20f, .19f},
     {1, 1, 1}, {1, 1, 1}, 1.f, 1.f, 1.f, {.10f, .22f, .12f}, 0, 2, false, 8, 28, "Shades roam after dark"},
    {"Saltglass Shore", "Home of the Conchling", 0, 440, {.10f, .11f, .05f}, {.31f, .32f, .15f}, {.27f, .205f, .135f}, {.22f, .19f, .17f},
     {1, 1, .98f}, {1.02f, 1, .95f}, 1.02f, .8f, .06f, {.12f, .30f, .34f}, 1, 2, false, 10, 32, "Mind the urchins and the riptide"},
    {"Violet Reach", "Home of the Amethling", -460, -30, {.055f, .020f, .100f}, {.30f, .13f, .42f}, {.105f, .055f, .145f}, {.19f, .14f, .25f},
     {.86f, .62f, 1.12f}, {.92f, .62f, 1.15f}, .80f, 1.7f, 1.f, {.38f, .10f, .50f}, 1, 2, false, 12, 40, "Toxic vents and poison pools"},
    {"Cinder Steps", "Home of the Embling", 460, -50, {.085f, .022f, .010f}, {.33f, .095f, .030f}, {.155f, .060f, .032f}, {.25f, .095f, .055f},
     {1.18f, .76f, .62f}, {1.25f, .66f, .42f}, .84f, 1.6f, .75f, {.55f, .12f, .03f}, 1, 2, true, 12, 46, "Lava burns fast"},
    {"The Hollow", "Home of the Mothling", -330, -450, {.008f, .028f, .038f}, {.030f, .135f, .145f}, {.030f, .036f, .055f}, {.085f, .085f, .125f},
     {.26f, .30f, .56f}, {.16f, .22f, .38f}, .17f, 2.2f, 1.f, {.03f, .03f, .06f}, 2, 3, false, 16, 56, "Stay near the light or the gloom will eat you"},
    {"Highfell", "Home of the Nimbling", 330, -450, {.045f, .068f, .038f}, {.24f, .29f, .13f}, {.13f, .14f, .09f}, {.27f, .28f, .31f},
     {.88f, .93f, 1.04f}, {.92f, .97f, 1.08f}, .94f, 1.5f, 1.f, {.20f, .24f, .38f}, 1, 2, true, 13, 50, "Lightning hits where the ground glows"},
    {"Frostmere", "Home of the Snowling and the Pengling", 0, -800, {.17f, .23f, .28f}, {.52f, .64f, .74f}, {.50f, .59f, .70f}, {.25f, .30f, .38f},
     {.82f, .95f, 1.16f}, {.96f, 1.06f, 1.20f}, .98f, 1.6f, .10f, {.38f, .58f, .86f}, 1, 2, true, 15, 60, "Stay by the fires or the cold gets you"},
    {"Sunscar Dunes", "Home of the Cactling and the Scarabling", 600, 380, {.17f, .12f, .05f}, {.46f, .35f, .14f}, {.42f, .262f, .112f}, {.38f, .20f, .105f},
     {1.05f, .93f, .80f}, {1.26f, 1.f, .70f}, 1.10f, 1.1f, .06f, {.62f, .40f, .10f}, 1, 2, false, 14, 54, "Quicksand swallows whoever stands still"},
    {"Petalwind Vale", "Home of the Petalling and the Buzzling", -600, 400, {.050f, .095f, .040f}, {.31f, .39f, .15f}, {.19f, .155f, .095f}, {.36f, .28f, .29f},
     {1.05f, .92f, 1.01f}, {1.20f, .92f, 1.02f}, 1.04f, .9f, 1.f, {.66f, .20f, .36f}, 1, 2, false, 11, 36, "Pretty, but the brambles bite"},
    {"Lanternfen", "Home of the Croakling and the Bogling", -820, -260, {.020f, .044f, .012f}, {.155f, .205f, .045f}, {.060f, .062f, .030f}, {.125f, .135f, .10f},
     {.72f, .90f, .64f}, {.66f, .86f, .56f}, .60f, 2.2f, 1.f, {.20f, .30f, .08f}, 1, 3, false, 13, 46, "Marsh gas bubbles up. Hold your breath"},
    // The outer ring.
    {"Coral Shallows", "Home of the Starfling and the Jellyling", 0, 1200, {.07f, .15f, .09f}, {.26f, .42f, .20f}, {.44f, .34f, .25f}, {.42f, .27f, .24f},
     {.90f, 1.02f, 1.06f}, {.86f, 1.06f, 1.08f}, 1.08f, .7f, .22f, {.10f, .44f, .48f}, 1, 2, false, 17, 95, "Mind the urchins between the lagoons"},
    {"Sugarplum Hills", "Home of the Gumling and the Cupling", 650, 1160, {.14f, .07f, .12f}, {.78f, .42f, .58f}, {.40f, .22f, .24f}, {.58f, .34f, .38f},
     {1.10f, .90f, 1.02f}, {1.22f, .92f, 1.04f}, 1.08f, .8f, .9f, {.80f, .26f, .52f}, 1, 2, false, 19, 140, "Syrup pools hold your feet"},
    {"Amber Savanna", "Home of the Maneling and the Stretchling", 1229, 860, {.17f, .10f, .025f}, {.66f, .46f, .13f}, {.33f, .20f, .085f}, {.40f, .22f, .11f},
     {1.12f, .94f, .74f}, {1.28f, .94f, .62f}, 1.12f, .8f, 1.f, {.60f, .34f, .06f}, 1, 3, false, 18, 105, "Thorn trees, and nowhere to hide"},
    {"Tanglewild", "Home of the Monkling and the Squawkling", 1370, 168, {.012f, .055f, .018f}, {.08f, .30f, .06f}, {.075f, .070f, .030f}, {.13f, .15f, .10f},
     {.80f, 1.02f, .74f}, {.70f, .98f, .66f}, .70f, 1.7f, 1.f, {.10f, .30f, .10f}, 1, 3, true, 20, 150, "Poison flowers and deep mud"},
    {"Giant's Boneyard", "Home of the Rexling and the Boneling", 1240, -477, {.12f, .085f, .045f}, {.40f, .30f, .16f}, {.40f, .255f, .165f}, {.50f, .30f, .20f},
     {1.08f, .94f, .84f}, {1.20f, .96f, .80f}, 1.02f, 1.1f, .16f, {.62f, .54f, .42f}, 2, 3, false, 23, 230, "Hot springs burst without a warning"},
    {"Dragonmaw", "Home of the Magmaling and the Phoenling", 890, -988, {.060f, .016f, .010f}, {.30f, .06f, .02f}, {.075f, .040f, .036f}, {.115f, .060f, .055f},
     {1.10f, .60f, .50f}, {1.22f, .48f, .30f}, .64f, 1.9f, .35f, {.80f, .16f, .02f}, 2, 3, true, 28, 350, "The whole mountain is on fire"},
    {"Starfall Crater", "Home of the Moonling and the Martling", 424, -1387, {.030f, .030f, .085f}, {.14f, .15f, .38f}, {.155f, .150f, .215f}, {.20f, .19f, .29f},
     {.42f, .44f, .90f}, {.36f, .38f, .78f}, .46f, 1.2f, .30f, {.30f, .30f, .80f}, 2, 3, true, 27, 340, "Stars still fall here. Watch the ground"},
    {"Aurora Wastes", "Home of the Yetiling and the Auroling", -424, -1387, {.13f, .22f, .27f}, {.44f, .66f, .74f}, {.40f, .55f, .68f}, {.21f, .30f, .40f},
     {.62f, .92f, 1.10f}, {.66f, .98f, 1.12f}, .70f, 1.7f, .08f, {.24f, .70f, .70f}, 1, 3, true, 24, 220, "A deeper cold. A wool coat is not enough"},
    {"Hollowgourd", "Home of the Booling and the Pumpling", -890, -988, {.030f, .034f, .018f}, {.17f, .16f, .06f}, {.075f, .060f, .045f}, {.13f, .12f, .14f},
     {.52f, .44f, .78f}, {.52f, .38f, .62f}, .34f, 2.2f, 1.f, {.40f, .18f, .56f}, 2, 4, false, 24, 230, "The night here bites. Bring a stronger lantern"},
    {"The Brassworks", "Home of the Boltling and the Tickling", -1440, -560, {.075f, .070f, .035f}, {.30f, .27f, .12f}, {.235f, .165f, .095f}, {.34f, .22f, .12f},
     {1.06f, .92f, .74f}, {1.12f, .90f, .64f}, .92f, 1.5f, .25f, {.52f, .34f, .12f}, 1, 3, true, 23, 230, "Steam, sparks, and pipes that burst"},
    {"Rustleaf Wood", "Home of the Foxling and the Hedgeling", -1489, 183, {.10f, .065f, .022f}, {.46f, .28f, .08f}, {.19f, .115f, .055f}, {.24f, .19f, .16f},
     {1.10f, .93f, .80f}, {1.24f, .92f, .68f}, 1.02f, 1.1f, .9f, {.52f, .22f, .06f}, 1, 2, false, 17, 95, "Brambles hide under the leaves"},
    {"Whisper Bamboo", "Home of the Pandaling and the Koiling", -1229, 860, {.030f, .070f, .030f}, {.20f, .36f, .11f}, {.12f, .115f, .065f}, {.22f, .24f, .21f},
     {.90f, 1.05f, .90f}, {.92f, 1.08f, .92f}, .94f, 1.9f, 1.f, {.14f, .34f, .24f}, 1, 2, true, 19, 140, "Something moves between the stems"},
    {"Mirror Flats", "Home of the Flamingling and the Prismling", -650, 1160, {.16f, .16f, .14f}, {.54f, .52f, .44f}, {.40f, .385f, .39f}, {.40f, .37f, .39f},
     {.98f, .98f, 1.10f}, {1.06f, 1.0f, 1.10f}, 1.14f, .7f, .05f, {.62f, .40f, .62f}, 1, 2, true, 20, 145, "The mirror calls the lightning"},
    {"The Gloamheart", "Home of the Voidling and the Kingling", 1590, -1590, {.030f, .010f, .040f}, {.26f, .04f, .16f}, {.050f, .030f, .060f}, {.095f, .055f, .105f},
     {.56f, .26f, .56f}, {.62f, .20f, .42f}, .30f, 2.f, .8f, {.60f, .04f, .22f}, 3, 4, true, 32, 520, "This is where the gloom comes from"},
};
// What makes each land a different place to be. dark and cold: which lantern and coat it takes. strike: damage of what falls from the sky. from: the land the road comes from (-1: no gift needed at the bell).
// gift: how many rubies of each of its own creatures the bell asks for before it rings. pay: how much the monsters drop.
struct LandRule { int pay; int dark = 0, cold = 0; float strike = 0; vec3 strikeCol; float gravity = 1; int from = -1, gift = 0; float heat = 0; };
inline const LandRule RULE[BIOMES] = {{0}, {1}, {2}, {3, 0, 0, 0, {}, 1, -1, 0, 1}, {4, 1}, {5, 0, 0, 24, {.65f, .80f, 1.f}}, {5, 0, 1}, {4}, {2}, {3},
    {8, 0, 0, 0, {}, 1, SHORE, 60}, {11, 0, 0, 0, {}, 1, CORAL, 90}, {8, 0, 0, 0, {}, 1, DUNES, 60}, {11, 0, 0, 0, {}, 1, SAVANNA, 90}, {16, 0, 0, 0, {}, 1, JUNGLE, 140, .5f}, {24, 0, 0, 0, {}, 1, BONES, 200, 1}, {24, 0, 0, 38, {.70f, .66f, 1.f}, .42f, AURORA, 200},
    {16, 0, 2, 0, {}, 1, FROST, 140}, {16, 2, 0, 0, {}, 1, BRASSWORKS, 140}, {16, 0, 0, 30, {1.f, .76f, .30f}, 1, AUTUMN, 140}, {8, 0, 0, 0, {}, 1, FEN, 60}, {11, 0, 0, 0, {}, 1, AUTUMN, 90}, {11, 0, 0, 26, {1.f, .72f, 1.f}, 1, CORAL, 90}, {40, 2, 0, 40, {1.f, .20f, .40f}, 1, HEART, 300}};
constexpr int HEART_KINDS = 60; // the last gate also wants to see how many kinds of creature you know
// How the ground of each land is drawn. layer and scale pick the soil texture, glow and lit are the two colours of cracks or of fallen petals.
struct LandLook { float layer, scale, blade, bump, crack, petals, snow, sand, bare; vec3 glow, lit; };
inline const LandLook LOOK[BIOMES] = {
    {0, .26f, .52f, .75f, 0, 0, 0, 0, 0, {}, {}}, {2, .16f, .42f, .60f, 0, 0, 0, 1, 1, {}, {}}, {5, .22f, .55f, .75f, 0, 0, 0, 0, 0, {}, {}}, {4, .13f, .48f, .75f, 1, 0, 0, 0, 0, {1.6f, .36f, .05f}, {}},
    {5, .20f, .60f, .75f, 0, 0, 0, 0, 0, {}, {}}, {0, .24f, .66f, .75f, 0, 0, 0, 0, 0, {}, {}}, {8, .11f, .34f, .75f, 0, 0, 1, 0, 0, {}, {}}, {2, .10f, .40f, .75f, 0, 0, 0, 1, 0, {}, {}},
    {9, .30f, .50f, .75f, 0, 1, 0, 0, 0, {.80f, .34f, .44f}, {.92f, .62f, .66f}}, {5, .21f, .78f, .75f, 0, 0, 0, 0, 0, {}, {}},
    {2, .14f, .40f, .60f, 0, 0, 0, .6f, .8f, {}, {}}, {15, .22f, .36f, .75f, 0, 1, 0, 0, .8f, {.98f, .36f, .56f}, {.36f, .72f, .98f}}, {5, .20f, .92f, .75f, 0, 0, 0, 0, 0, {}, {}}, {9, .24f, .84f, .75f, 0, .6f, 0, 0, 0, {.16f, .30f, .06f}, {.30f, .20f, .05f}},
    {4, .10f, .40f, .75f, 0, 0, 0, .3f, .8f, {}, {}}, {4, .12f, .40f, .75f, 1.15f, 0, 0, 0, .5f, {1.8f, .30f, .04f}, {}}, {3, .11f, .34f, .75f, .45f, 0, 0, 0, .6f, {.30f, .34f, 1.5f}, {}}, {8, .10f, .32f, .75f, 0, 0, 1, 0, .9f, {}, {}},
    {9, .24f, .58f, .75f, 0, .7f, 0, 0, 0, {.36f, .16f, .05f}, {.22f, .12f, .10f}}, {14, .12f, .36f, .85f, 0, 0, 0, 0, .9f, {}, {}}, {9, .30f, .50f, .75f, 0, 1, 0, 0, 0, {.80f, .24f, .04f}, {.90f, .56f, .08f}}, {5, .22f, .46f, .75f, 0, .5f, 0, 0, 0, {.40f, .46f, .14f}, {.56f, .50f, .22f}},
    {10, .045f, .30f, .60f, 0, 0, .5f, .8f, 1, {}, {}}, {4, .11f, .50f, .75f, .8f, 0, 0, 0, .3f, {1.5f, .06f, .34f}, {}},
};
// The steep parts: which texture, how large, and a second colour that lies in bands through the rock.
struct LandWall { float layer, scale; vec3 band; float bands = 0, width = 3; };
inline const LandWall CLIFF[BIOMES] = {
    {3, .12f, {}}, {11, .09f, {.62f, .48f, .30f}, .7f, 2.6f}, {13, .10f, {.42f, .16f, .62f}, .75f, 3.4f}, {12, .11f, {.20f, .07f, .05f}, .4f, 4}, {5, .13f, {.05f, .26f, .28f}, .7f, 2.4f}, {11, .07f, {.42f, .40f, .44f}, .6f, 5},
    {13, .08f, {.28f, .54f, .78f}, .75f, 5.6f}, {11, .085f, {.62f, .20f, .08f}, .9f, 3.2f}, {10, .10f, {.92f, .52f, .08f}, .9f, 1.5f}, {5, .13f, {.16f, .13f, .06f}, .6f, 1.4f},
    {11, .12f, {.86f, .50f, .42f}, .6f, 1.6f}, {15, .16f, {.98f, .84f, .74f}, .95f, 1.9f}, {3, .07f, {.62f, .34f, .16f}, .5f, 4}, {11, .10f, {.10f, .24f, .06f}, .85f, 3.7f}, {11, .08f, {.86f, .72f, .52f}, .9f, 2.2f}, {12, .10f, {.34f, .05f, .03f}, .7f, 3.7f},
    {3, .10f, {.20f, .18f, .44f}, .7f, 3}, {13, .10f, {.14f, .62f, .56f}, .8f, 4.4f}, {3, .12f, {.22f, .13f, .30f}, .7f, 1.9f}, {14, .16f, {.52f, .34f, .13f}, .85f, 2.9f}, {11, .10f, {.46f, .22f, .08f}, .7f, 2.4f}, {5, .14f, {.20f, .26f, .08f}, .7f, 2.3f},
    {13, .12f, {.88f, .74f, .84f}, .7f, 4}, {12, .10f, {.44f, .03f, .12f}, .7f, 2.6f},
};
enum Attack { A_SLAM = 1, A_VOLLEY = 2, A_RING = 4, A_CHARGE = 8, A_SUMMON = 16, A_STRIKE = 32, A_SPIRAL = 64, A_RAIN = 128, A_OWN = 256, A_SKY = 512 }; // own: the move only this boss knows. sky: for whoever flies
struct BossDef { const char *name, *perk; float hp; vec3 col, dark; float size, dmg; int attacks, coins; };
inline const BossDef BOSS[ALLBOSSES] = {
    {"Old Bramblemaw", "+15% ruby prices", 900, {.16f, .30f, .12f}, {.05f, .11f, .05f}, 2.7f, 16, A_SLAM | A_SUMMON, 600},
    {"The Brinehulk", "+8 space in every bag slot", 1900, {.12f, .33f, .38f}, {.04f, .13f, .18f}, 3.0f, 18, A_SLAM | A_VOLLEY | A_RING, 1100},
    {"The Geode Queen", "Creatures make rubies 30% faster", 3000, {.42f, .14f, .62f}, {.16f, .04f, .28f}, 3.0f, 21, A_VOLLEY | A_RING | A_STRIKE, 1800},
    {"Cinder Tyrant", "+40% spark damage", 5000, {.62f, .16f, .04f}, {.20f, .03f, .01f}, 3.4f, 25, A_SLAM | A_CHARGE | A_STRIKE, 2800},
    {"The Unlit", "Shades leave you alone at home and drop triple coins", 11000, {.05f, .05f, .10f}, {.01f, .01f, .03f}, 3.8f, 30, A_CHARGE | A_RING | A_SUMMON | A_STRIKE, 6000},
    {"Stormcrown", "Sprint no longer tires you", 7500, {.36f, .42f, .58f}, {.13f, .15f, .26f}, 3.3f, 26, A_VOLLEY | A_STRIKE | A_SLAM, 4000},
    {"Old Rimefang", "Creatures stay full 50% longer", 9000, {.46f, .62f, .82f}, {.16f, .24f, .36f}, 3.5f, 28, A_SLAM | A_RING | A_CHARGE, 5000},
    {"The Dune Gulper", "All machines run 50% faster", 6200, {.72f, .46f, .16f}, {.26f, .14f, .04f}, 3.6f, 25, A_CHARGE | A_SLAM | A_SUMMON, 3400},
    {"The Thorn Duchess", "Gardens ripen 40% faster", 2400, {.80f, .26f, .46f}, {.30f, .06f, .15f}, 2.9f, 19, A_VOLLEY | A_SUMMON | A_RING, 1500},
    {"The Bogmother", "Raw materials come loose in pairs", 4200, {.26f, .36f, .12f}, {.09f, .13f, .04f}, 3.4f, 23, A_SLAM | A_VOLLEY | A_SUMMON, 2400},
    {"The Tide Mother", "+10% ruby prices", 25000, {.14f, .50f, .56f}, {.04f, .18f, .24f}, 3.6f, 30, A_VOLLEY | A_RING | A_SPIRAL, 9000},
    {"King Gumdrop", "Creatures stay full 25% longer", 40500, {.86f, .28f, .54f}, {.40f, .06f, .22f}, 4.0f, 33, A_SLAM | A_CHARGE | A_RING | A_VOLLEY, 14000},
    {"Goldmane", "You run 20% faster", 27500, {.80f, .50f, .12f}, {.36f, .16f, .03f}, 3.7f, 32, A_CHARGE | A_SLAM | A_RING, 9500},
    {"The Canopy King", "Gardens ripen 40% faster", 45000, {.10f, .36f, .12f}, {.03f, .13f, .05f}, 4.1f, 34, A_SUMMON | A_VOLLEY | A_SLAM | A_RAIN, 15000},
    {"Old Jawbone", "+40% spark damage", 68000, {.78f, .70f, .56f}, {.30f, .24f, .18f}, 4.4f, 38, A_CHARGE | A_SLAM | A_RAIN | A_RING, 26000},
    {"Smolderwing", "Creatures make rubies 25% faster", 114500, {.62f, .08f, .04f}, {.18f, .01f, .01f}, 4.6f, 43, A_SPIRAL | A_STRIKE | A_CHARGE | A_RAIN, 48000},
    {"The Fallen Star", "Jetpack fuel comes back twice as fast", 106000, {.34f, .32f, .86f}, {.09f, .08f, .30f}, 4.2f, 41, A_SPIRAL | A_STRIKE | A_RING | A_VOLLEY, 44000},
    {"The Northern Crown", "You slowly heal everywhere", 59000, {.24f, .72f, .66f}, {.07f, .26f, .30f}, 4.1f, 36, A_RING | A_STRIKE | A_SPIRAL | A_SLAM, 23000},
    {"Lord Hollowgourd", "Monsters drop twice the coins", 73500, {.76f, .32f, .04f}, {.22f, .07f, .10f}, 4.2f, 38, A_SUMMON | A_STRIKE | A_RAIN | A_CHARGE, 28000},
    {"The Grand Regulator", "All machines run 50% faster", 63500, {.70f, .48f, .18f}, {.26f, .15f, .05f}, 4.3f, 37, A_SPIRAL | A_SLAM | A_RAIN | A_VOLLEY, 25000},
    {"The Harvest Stag", "+8 space in every bag slot", 23500, {.60f, .28f, .08f}, {.24f, .09f, .02f}, 3.6f, 30, A_CHARGE | A_SUMMON | A_RING, 8500},
    {"The Jade Serpent", "Training and combining cost 25% less", 43500, {.16f, .56f, .36f}, {.04f, .22f, .13f}, 3.9f, 33, A_RING | A_SPIRAL | A_CHARGE, 15000},
    {"The Glass Twin", "1 ruby in 8 drops twice", 48000, {.76f, .72f, .84f}, {.32f, .28f, .42f}, 3.8f, 34, A_STRIKE | A_VOLLEY | A_SPIRAL | A_RING, 16000},
    {"The First Gloam", "All rubies are worth twice as much", 266500, {.30f, .03f, .16f}, {.07f, .00f, .05f}, 5.4f, 48, A_SLAM | A_VOLLEY | A_RING | A_CHARGE | A_SUMMON | A_STRIKE | A_SPIRAL | A_RAIN, 250000},
    // The keepers of the locked lands.
    {"Duskward", "Sparks come back twice as fast", 5800, {.30f, .28f, .46f}, {.1f, .1f, .2f}, 3.0f, 20, A_SLAM | A_RING, 2000},
    {"Galeward", "You jump much higher", 4600, {.46f, .52f, .66f}, {.1f, .1f, .2f}, 3.0f, 19, A_CHARGE | A_VOLLEY, 1700},
    {"Rimeward", "+50 health", 5300, {.60f, .76f, .94f}, {.1f, .1f, .2f}, 3.0f, 20, A_SLAM | A_STRIKE, 1900},
    {"Mossward", "+1 raw material with every hit", 2700, {.36f, .46f, .18f}, {.1f, .1f, .1f}, 2.9f, 17, A_SLAM | A_VOLLEY, 1100},
    {"Reefward", "You swim twice as fast and never tire", 15200, {.96f, .46f, .46f}, {.1f, .1f, .1f}, 3.2f, 25, A_CHARGE | A_RING, 3800},
    {"Sweetward", "Syrup and quicksand no longer hold you", 24800, {.98f, .50f, .70f}, {.1f, .1f, .1f}, 3.3f, 27, A_SLAM | A_RAIN, 5500},
    {"Sunward", "+10% on every sale", 16800, {.94f, .64f, .22f}, {.1f, .1f, .1f}, 3.2f, 26, A_SLAM | A_VOLLEY | A_RING, 4000},
    {"Vineward", "The horn pulls from much further away", 27200, {.24f, .52f, .20f}, {.1f, .1f, .1f}, 3.4f, 28, A_CHARGE | A_SPIRAL, 6000},
    {"Graveward", "Treasure chests hold twice the coins", 41600, {.86f, .78f, .62f}, {.1f, .1f, .1f}, 3.5f, 31, A_SLAM | A_STRIKE | A_RAIN, 10000},
    {"Flameward", "+30% spark damage", 68800, {.90f, .30f, .10f}, {.1f, .1f, .1f}, 3.6f, 35, A_CHARGE | A_RAIN | A_VOLLEY, 18000},
    {"Cometward", "The jetpack flies 50% longer", 64000, {.52f, .52f, .96f}, {.1f, .1f, .1f}, 3.5f, 34, A_STRIKE | A_SPIRAL, 17000},
    {"Lightward", "Everything hurts you 20% less", 36000, {.36f, .86f, .76f}, {.1f, .1f, .1f}, 3.4f, 30, A_RING | A_CHARGE, 9000},
    {"Graspward", "You keep your bag when you fall", 44800, {.80f, .46f, .20f}, {.1f, .1f, .1f}, 3.5f, 31, A_SUMMON | A_SLAM | A_RING, 11000},
    {"Steamward", "All machines run 25% faster", 38400, {.80f, .60f, .28f}, {.1f, .1f, .1f}, 3.4f, 30, A_VOLLEY | A_SLAM | A_RAIN, 9500},
    {"Leafward", "Gardens ripen 30% faster", 14400, {.86f, .46f, .14f}, {.1f, .1f, .1f}, 3.2f, 25, A_CHARGE | A_STRIKE, 3500},
    {"Reedward", "Breeding costs 25% less", 26400, {.46f, .72f, .36f}, {.1f, .1f, .1f}, 3.3f, 28, A_SPIRAL | A_SLAM, 6000},
    {"Glassward", "Creatures stay full 30% longer", 28800, {.86f, .82f, .94f}, {.1f, .1f, .1f}, 3.3f, 28, A_VOLLEY | A_STRIKE | A_RING, 6500},
    {"The Last Keeper", "+50% spark damage", 156800, {.80f, .10f, .30f}, {.1f, .1f, .1f}, 4.2f, 40, A_SLAM | A_CHARGE | A_SPIRAL | A_RAIN, 60000},
    // The ones in the caves under the sea.
    {"Titan Pincer", "+60 health", 9000, {.86f, .22f, .08f}, {.30f, .06f, .03f}, 3.1f, 24, 0, 9000},
    {"Mother Galvana", "Water pens make rubies 60% faster", 15000, {.20f, .82f, .52f}, {.04f, .24f, .16f}, 2.5f, 28, 0, 18000},
    {"The Drowned Queen", "You never run out of air", 32000, {.46f, .24f, .80f}, {.12f, .05f, .26f}, 4.0f, 34, 0, 45000},
};
// The one thing each of them drops. Its power is the perk above.
inline const char* const RELIC[ALLBOSSES] = {"Bramble Crown", "Brine Anchor", "Geode Heart", "Ember Fang", "Unlit Candle", "Storm Circlet", "Rime Tusks", "Gulper's Hourglass", "Petal Fan", "Bog Lantern", "Tide Pearl", "Gumdrop Scepter", "Golden Mane", "Canopy Drum", "Old Jawbone", "Smolder Scale", "Star Shard", "Northern Prism", "Hollow Grin", "Regulator's Watch", "Harvest Antlers", "Jade Coil", "Glass Mask", "Gloam Heart",
    "Dusk Key", "Gale Feather", "Frost Ring", "Mud Idol", "Coral Flute", "Sugar Heart", "Sun Coin", "Vine Whip", "Bone Dice", "Dragon Eye", "Comet Bottle", "Aurora Brooch", "Spirit Jar", "Brass Key", "Golden Acorn", "Reed Pipes", "Silver Mirror", "Crimson Seal", "Titan Claw", "Storm Fang", "Sea Crown"};
// Land beside the yard, sold one field at a time. The price depends on how many you already have, not on which one you pick.
inline const char* const FIELD_NAME[16] = {"Northwest field", "Northeast field", "Southwest field", "Southeast field", "Far northwest field", "Far southwest field", "Far southeast field", "Outer southwest field", "Outer northwest field", "Lakeside field", "Clover field", "Sunrise field", "Roadside field", "Hilltop field", "Sunset field", "Windy field"};
inline const int FIELD_COST[16] = {800, 2000, 4000, 7000, 12000, 18000, 26000, 36000, 48000, 62000, 78000, 96000, 116000, 138000, 162000, 190000}; // each one costs more, whichever comes first
struct PenUpgrade { const char *name, *desc; int cost, needs = -1; }; // needs: another upgrade that has to come first
enum { PU_TWIN, PU_ROOM, PU_FEEDER, PU_COLLECT, PU_MUSIC, PU_SILO, PU_HUGE, /* only for water pens */ PU_PUMP, PU_LAMP, PEN_UPGRADES };
inline const PenUpgrade PEN_UP[PEN_UPGRADES] = {
    {"Twin Rubies", "Double the rubies, every time", 450},
    {"Bigger Pen", "Room for 12 instead of 6", 300},
    {"Auto Feeder", "Holds 60 food, feeds them for you", 380},
    {"Ruby Collector", "Gathers rubies into a chest", 420},
    {"Music Box", "They make rubies 40% faster", 520},
    {"Giant Feeder", "Holds 400 food, enough for days", 900, PU_FEEDER},
    {"Giant Pen", "Room for 20", 1100, PU_ROOM}, {"", "", 0}, {"", "", 0},
};
inline const PenUpgrade TANK_UP[PEN_UPGRADES] = { // the same places in the list, made for the sea
    {"Pearl Oysters", "Double the rubies, every time", 1200},
    {"Deeper Basin", "Room for 12 instead of 6", 900},
    {"Current Feeder", "Holds 60 food and washes it to them", 950},
    {"Bubble Collector", "Bubbles carry the rubies into a chest", 1050},
    {"Coral Garden", "Living coral. They make rubies 40% faster", 1400},
    {"Plankton Silo", "Holds 400 food, enough for days", 2200, PU_FEEDER},
    {"Ocean Basin", "Room for 20", 2800, PU_ROOM},
    {"Tide Pump", "Fresh water. They stay full 50% longer", 1900},
    {"Moon Lamp", "30% chance of a bonus ruby for everyone", 3400},
};
enum { GU_SOIL, GU_WATER, GU_ROOTS, GARDEN_UPGRADES };
inline const PenUpgrade GARDEN_UP[GARDEN_UPGRADES] = {
    {"Rich Soil", "Twice the fruit", 260}, {"Dew Sprinkler", "Fruit ripens 50% faster", 220}, {"Deep Roots", "Trees grow up at once", 180}};
enum { SU_BAG, SU_HEART, SU_WIND, SU_SPARK, SU_HORN, SU_DEAL, SU_LANTERN, SU_MASK, SU_BOOTS, SU_COAT, SU_POCKET, SU_GLOVES, SU_JETPACK, SU_HELMET, SHOP_UPGRADES };
struct ShopUpgrade { const char *name, *desc; int max; int cost[8]; };
inline constexpr ShopUpgrade SHOP[SHOP_UPGRADES] = {
    {"Deeper Bag", "More space in every slot, up to 127", 7, {200, 600, 1500, 3500, 6000, 10000, 16000}},
    {"Stout Heart", "+30 health", 8, {250, 700, 1600, 3600, 12000, 35000, 90000, 220000}},
    {"Long Breath", "+35 stamina", 5, {180, 550, 1400, 6000, 20000}},
    {"Hotter Sparks", "+60% spark damage", 8, {300, 850, 2000, 4200, 16000, 48000, 130000, 320000}},
    {"Wider Horn", "Pulls from further away", 4, {350, 1200, 8000, 26000}},
    {"Market Friend", "+20% on every sale", 5, {500, 1500, 3800, 30000, 90000}},
    {"Warden Lantern", "Holds off the gloom of the Hollow. Level 2: every dark land", 2, {1400, 24000}},
    {"Spore Mask", "Toxic air and poison pools do nothing", 1, {800, 0, 0, 0}},
    {"Cinder Boots", "Lava burns 75% less. Level 2: not at all", 2, {1600, 40000}},
    {"Wool Coat", "For the cold of Frostmere. Level 2: the Aurora Wastes", 2, {1500, 22000}},
    {"Extra Pocket", "One more bag slot, on keys 6 and 7", 2, {1200, 4000}},
    {"Work Gloves", "+1 raw material with every hit", 4, {700, 2600, 9000, 28000}},
    {"Jetpack", "Hold Space in the air to fly. Everybody gets one", 3, {100000, 180000, 300000}},
    {"Diving Helmet", "Hold your breath much longer. Treasure lies under golden bubbles", 3, {1800, 9000, 40000}},
};
// Every level of an upgrade has a finish of its own, from plain (0) over copper, brass, steel, gold, jade, sapphire and amethyst to opal (8). The first level is always copper and the last one always opal.
inline int finishOf(int level, int most) { return level <= 0 ? 0 : most <= 1 ? 4 : 1 + ((level - 1) * 7 + (most - 1) / 2) / (most - 1); }
inline float penFinish(int up) { return up == PU_FEEDER ? 1.f : up == PU_SILO ? 6.f : up == PU_COLLECT ? 4.f : up == PU_MUSIC ? 7.f : up == PU_ROOM ? 3.f : up == PU_HUGE ? 8.f : 0.f; }
// ---- Hand work. Raw materials are knocked loose by hand, parts are made at the workbench in small hand games, machines are nailed together part by part.
enum Material { MT_WOOD, MT_STONE, MT_FIBRE, MT_CLAY, MT_ORE, MT_SAP, MT_SHARD, MT_SAND, MATERIALS };
struct MaterialDef { const char *name, *where; vec3 col; float hits; };
inline const MaterialDef MAT[MATERIALS] = {
    {"Wood", "Fallen logs, in most lands", {.46f, .29f, .15f}, 4}, {"Stone", "Cracked boulders, in most lands", {.46f, .45f, .44f}, 5}, {"Fibre", "Flax in the Meadow and the Vale", {.62f, .66f, .28f}, 3}, {"Clay", "Red mounds at the Shore and the Fen", {.66f, .32f, .20f}, 4},
    {"Iron Ore", "Rusty rocks in Cinder, Highfell, the Dunes", {.72f, .36f, .16f}, 6}, {"Sap", "Dripping stumps in Violet and the Vale", {.98f, .60f, .12f}, 4}, {"Shard", "Crystals in Violet, the Hollow, Frostmere", {.40f, .76f, .98f}, 5}, {"Sand", "Sparkling heaps at the Shore and the Dunes", {.92f, .74f, .42f}, 3}};
inline const std::vector<int> FOUND_IN[BIOMES] = {{MT_WOOD, MT_STONE, MT_FIBRE}, {MT_CLAY, MT_SAND, MT_WOOD}, {MT_SAP, MT_SHARD, MT_STONE}, {MT_ORE, MT_STONE, MT_WOOD}, {MT_SHARD, MT_WOOD, MT_STONE}, {MT_ORE, MT_STONE, MT_FIBRE}, {MT_SHARD, MT_WOOD, MT_ORE}, {MT_SAND, MT_ORE, MT_STONE}, {MT_SAP, MT_FIBRE, MT_WOOD}, {MT_CLAY, MT_WOOD, MT_SAP},
    {MT_SAND, MT_CLAY, MT_SHARD}, {MT_SAP, MT_FIBRE, MT_WOOD}, {MT_FIBRE, MT_CLAY, MT_WOOD}, {MT_WOOD, MT_SAP, MT_FIBRE}, {MT_CLAY, MT_STONE, MT_ORE}, {MT_ORE, MT_SHARD, MT_STONE}, {MT_SHARD, MT_ORE, MT_STONE}, {MT_SHARD, MT_WOOD, MT_STONE}, {MT_WOOD, MT_SAP, MT_STONE}, {MT_ORE, MT_SAND, MT_CLAY}, {MT_WOOD, MT_SAP, MT_FIBRE}, {MT_FIBRE, MT_WOOD, MT_STONE}, {MT_SAND, MT_SHARD, MT_STONE}, {MT_SHARD, MT_ORE, MT_SAP}};
enum Job { J_SAW, J_TWIST, J_STIR, J_HEAT, J_HAMMER }; // the hand games
enum PartKind { PA_PLANK, PA_ROPE, PA_BRICK, PA_GEAR, PA_GLUE, PA_GLASS, PA_CORE, PARTS };
struct Need { int what, n; };
struct PartDef { const char *name, *about; vec3 col; std::vector<Need> need; std::vector<Job> jobs; };
inline const PartDef PART[PARTS] = {
    {"Plank", "Saw it straight", {.62f, .41f, .22f}, {{MT_WOOD, 3}}, {J_SAW}},
    {"Rope", "Twist it tight", {.76f, .66f, .38f}, {{MT_FIBRE, 4}}, {J_TWIST}},
    {"Brick", "Mix it, then bake it", {.72f, .30f, .19f}, {{MT_CLAY, 3}, {MT_STONE, 1}}, {J_STIR, J_HEAT}},
    {"Gear", "Melt it, then hammer it", {.60f, .58f, .60f}, {{MT_ORE, 3}, {MT_WOOD, 1}}, {J_HEAT, J_HAMMER}},
    {"Glue", "Stir until it is sticky", {.98f, .70f, .26f}, {{MT_SAP, 3}}, {J_STIR}},
    {"Glass", "Melt it slowly", {.62f, .88f, .90f}, {{MT_SAND, 4}}, {J_HEAT}},
    {"Power Core", "Melt it, cut it, stir in the glow", {.46f, .84f, 1.f}, {{MT_SHARD, 4}, {MT_SAP, 1}}, {J_HEAT, J_HAMMER, J_STIR}}};
constexpr int BOATS = 3, SEATS = 3; struct BoatDef { const char *name, *about; float speed; std::vector<Need> need; }; // one driver and two more
inline const BoatDef BOAT[BOATS] = {{"Rowing Boat", "Small and simple. It floats", 11, {{PA_PLANK, 6}, {PA_ROPE, 4}, {PA_GLUE, 2}}}, {"Sailing Boat", "A big sail and a lamp at the bow", 17, {{PA_PLANK, 10}, {PA_ROPE, 8}, {PA_GEAR, 4}, {PA_GLASS, 2}}}, {"Storm Runner", "Power cores push it over the waves", 26, {{PA_PLANK, 12}, {PA_GEAR, 10}, {PA_GLASS, 4}, {PA_CORE, 3}}}};
enum MachineKind { MA_RAIN, MA_FEED, MA_PICK, MA_CART, MA_KETTLE, MA_DRILL, MACHINES };
struct MachineDef { const char *name, *about, *effect; std::vector<Need> need; float val[3]; };
inline const MachineDef MACH[MACHINES] = {
    {"Rain Tower", "Waters every garden", "Gardens ripen %.0f%% faster", {{PA_PLANK, 4}, {PA_ROPE, 2}, {PA_BRICK, 2}, {PA_GLASS, 1}}, {60, 110, 180}},
    {"Feed Cannon", "Shoots food from the pantry to whoever is hungry, in every pen", "One meal every %.1f seconds", {{PA_PLANK, 5}, {PA_ROPE, 2}, {PA_GEAR, 2}}, {4, 2.5f, 1.4f}},
    {"Picker Arm", "Picks ripe fruit in your gardens for the pantry", "One fruit every %.1f seconds", {{PA_PLANK, 3}, {PA_ROPE, 2}, {PA_GEAR, 3}, {PA_CORE, 1}}, {5, 3, 1.6f}},
    {"Ruby Cart", "Picks up rubies in every pen and sells them", "One ruby every %.1f seconds", {{PA_PLANK, 4}, {PA_GEAR, 4}, {PA_GLUE, 2}}, {3, 1.8f, 1}},
    {"Stew Kettle", "Cooks 3 foods from the pantry into one stew that anybody eats", "One stew every %.0f seconds", {{PA_BRICK, 5}, {PA_GEAR, 2}, {PA_ROPE, 1}, {PA_GLUE, 1}}, {40, 25, 14}},
    {"Burrow Drill", "Digs up raw materials day and night", "One raw material every %.0f seconds", {{PA_BRICK, 3}, {PA_GEAR, 5}, {PA_GLUE, 1}, {PA_CORE, 2}}, {30, 20, 11}}};
// Parts for the next level: the first build, then again with more power cores, then half as much again.
inline int partsFor(int m, int level, int part) { int n = 0; for (auto& q : MACH[m].need) if (q.what == part) n = level >= 2 ? (q.n * 3 + 1) / 2 : q.n; return part == PA_CORE ? n + level : n; }
inline int partsTotal(int m, int level) { int n = 0; for (int p = 0; p < PARTS; p++) n += partsFor(m, level, p); return n; }
inline int partAt(int m, int level, int k) { for (int p = 0; p < PARTS; p++) { int n = partsFor(m, level, p); if (k < n) return p; k -= n; } return -1; } // the k-th part to nail on
constexpr int SATCHEL = 80, NAILS = 2, STEW_FOODS = 3;
constexpr int YARD_PLOTS = 8, FIELDS = 16, FIELD_PLOTS = 4, PLOTS = YARD_PLOTS + FIELDS * FIELD_PLOTS, SLOTS = 6; // four bag slots to begin with, two more from the workshop
constexpr float PEN_HALF = 7.f, TANK_TOP = 3.5f; // how high the water stands in a water pen
constexpr float DAY_SECONDS = 14 * 60.f;
// A meal keeps a creature busy until HUNGER_EAT, about six minutes. Until then it drops a ruby every RUBY_SECONDS.
constexpr float HUNGER_SECONDS = 15 * 60.f, HUNGER_EAT = .4f, RUBY_SECONDS = 45, STEW_FULL = -1.2f; constexpr int PEN_FLOOR = 60;
