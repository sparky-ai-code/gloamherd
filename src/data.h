#pragma once
#include "math.h"
#include <vector>
// Everything tunable lives in these tables. New entries go at the end of a list, because saves store the numbers.
enum Biome { MEADOW, SHORE, VIOLET, CINDER, HOLLOW, HIGHFELL, FROST, DUNES, BLOSSOM, FEN, BIOMES };
enum Food { PLUM, BUTTONCAP, BRINEROOT, VIOLETBERRY, PEPPER, GLOWCAP, PUFFPEAR, ICEBERRY, SUNDATE, PEACH, BOGBEAN, STEW, FOODS };
enum Species { DEWLING, ROSLING, CONCHLING, AMETHLING, EMBLING, MOTHLING, NIMBLING, BOINGLING, MUNCHLING, PEBBLING, GRUMPLING, ZOOMLING, MAGLING, ZAPLING, LUMLING, COMETLING, PUFFLING, MIMLING, DIGLING,
    SNOWLING, PENGLING, CACTLING, SCARABLING, PETALING, BUZZLING, CROAKLING, BOGLING, SNOOZLING, COGLING, DRAKELING, SPECIES };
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
};
inline bool eats(int sp, int food) { const SpeciesDef& s = SP[sp]; return food == STEW || s.eatA == ANY_FOOD || food == s.eatA || food == s.eatB; }
inline int favourite(int sp) { return SP[sp].eatA == ANY_FOOD ? PLUM : SP[sp].eatA; }
inline int nativeOf(int biome) { for (int i = 0; i < SPECIES; i++) if (SP[i].wild && SP[i].biome == biome) return i; return 0; }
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
};
struct Recipe { int a, b, out; };
// Exact pairs come first. After that every wild creature counts as its relative among the first seven, and every pair of those makes something.
inline const Recipe RECIPES[] = {
    {SNOWLING, PETALING, SNOOZLING}, {SNOWLING, BOGLING, SNOOZLING}, {SCARABLING, BOGLING, COGLING}, {SCARABLING, PENGLING, COGLING}, {CACTLING, EMBLING, DRAKELING}, {CACTLING, CROAKLING, DRAKELING},
    {DEWLING, ROSLING, BOINGLING}, {ROSLING, NIMBLING, BOINGLING}, {ROSLING, CONCHLING, MUNCHLING}, {ROSLING, MOTHLING, MUNCHLING}, {DEWLING, CONCHLING, PEBBLING}, {CONCHLING, EMBLING, PEBBLING},
    {ROSLING, AMETHLING, GRUMPLING}, {ROSLING, EMBLING, GRUMPLING}, {DEWLING, EMBLING, GRUMPLING}, {DEWLING, AMETHLING, ZOOMLING}, {DEWLING, NIMBLING, ZOOMLING}, {CONCHLING, AMETHLING, MAGLING}, {CONCHLING, MOTHLING, MAGLING}, {CONCHLING, NIMBLING, MAGLING},
    {EMBLING, NIMBLING, ZAPLING}, {AMETHLING, EMBLING, ZAPLING}, {EMBLING, MOTHLING, ZAPLING}, {AMETHLING, NIMBLING, ZAPLING}, {DEWLING, MOTHLING, LUMLING}, {AMETHLING, MOTHLING, LUMLING}, {MOTHLING, NIMBLING, LUMLING}};
inline int kin(int sp) { // -1 for the combined ones
    switch (sp) { case PUFFLING: case PENGLING: return CONCHLING; case MIMLING: case SCARABLING: return AMETHLING; case DIGLING: case CACTLING: return EMBLING; case SNOWLING: case BUZZLING: return NIMBLING; case PETALING: return ROSLING; case CROAKLING: return DEWLING; case BOGLING: return MOTHLING; default: return sp <= NIMBLING ? sp : -1; }
}
inline int mixOf(int a, int b) { // -1 when nothing comes of it
    if (a == b) return -1; for (auto& r : RECIPES) if ((r.a == a && r.b == b) || (r.a == b && r.b == a)) return r.out;
    int ka = kin(a), kb = kin(b);
    if (ka < 0 && kb < 0) return a == COMETLING || b == COMETLING ? -1 : COMETLING; // any two different combined ones
    for (auto& r : RECIPES) if ((r.a == ka && r.b == kb) || (r.a == kb && r.b == ka)) return r.out;
    return -1;
}
inline int mixCost(int out) { return out == COMETLING ? 2500 : 60 + 6 * SP[out].rubyValue; }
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
};
enum Attack { A_SLAM = 1, A_VOLLEY = 2, A_RING = 4, A_CHARGE = 8, A_SUMMON = 16, A_STRIKE = 32 };
struct BossDef { const char *name, *perk; float hp; vec3 col, dark; float size, dmg; int attacks, coins; };
inline const BossDef BOSS[BIOMES] = {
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
};
// Land beside the yard, sold one field at a time. The price depends on how many you already have, not on which one you pick.
inline const char* const FIELD_NAME[4] = {"Northwest field", "Northeast field", "Southwest field", "Southeast field"};
inline const int FIELD_COST[4] = {800, 2000, 4000, 7000};
struct PenUpgrade { const char *name, *desc; int cost, needs = -1; }; // needs: another upgrade that has to come first
enum { PU_TWIN, PU_ROOM, PU_FEEDER, PU_COLLECT, PU_MUSIC, PU_SILO, PU_HUGE, PEN_UPGRADES };
inline const PenUpgrade PEN_UP[PEN_UPGRADES] = {
    {"Twin Rubies", "Double the rubies, every time", 450},
    {"Bigger Pen", "Room for 12 instead of 6", 300},
    {"Auto Feeder", "Holds 60 food, feeds them for you", 380},
    {"Ruby Collector", "Gathers rubies into a chest", 420},
    {"Music Box", "They make rubies 40% faster", 520},
    {"Giant Feeder", "Holds 400 food, enough for days", 900, PU_FEEDER},
    {"Giant Pen", "Room for 20", 1100, PU_ROOM},
};
enum { GU_SOIL, GU_WATER, GU_ROOTS, GARDEN_UPGRADES };
inline const PenUpgrade GARDEN_UP[GARDEN_UPGRADES] = {
    {"Rich Soil", "Twice the fruit", 260}, {"Dew Sprinkler", "Fruit ripens 50% faster", 220}, {"Deep Roots", "Trees grow up at once", 180}};
enum { SU_BAG, SU_HEART, SU_WIND, SU_SPARK, SU_HORN, SU_DEAL, SU_LANTERN, SU_MASK, SU_BOOTS, SU_COAT, SU_POCKET, SU_GLOVES, SHOP_UPGRADES };
struct ShopUpgrade { const char *name, *desc; int max; int cost[7]; };
inline const ShopUpgrade SHOP[SHOP_UPGRADES] = {
    {"Deeper Bag", "More space in every slot, up to 127", 7, {200, 600, 1500, 3500, 6000, 10000, 16000}},
    {"Stout Heart", "+30 health", 4, {250, 700, 1600, 3600}},
    {"Long Breath", "+35 stamina", 3, {180, 550, 1400, 0}},
    {"Hotter Sparks", "+60% spark damage", 4, {300, 850, 2000, 4200}},
    {"Wider Horn", "Pulls from further away", 2, {350, 1200, 0, 0}},
    {"Market Friend", "+20% on every sale", 3, {500, 1500, 3800, 0}},
    {"Warden Lantern", "The gloom of the Hollow cannot hurt you", 1, {1400, 0, 0, 0}},
    {"Spore Mask", "Toxic air and poison pools do nothing", 1, {800, 0, 0, 0}},
    {"Cinder Boots", "Lava burns 75% less", 1, {1600, 0, 0, 0}},
    {"Wool Coat", "The cold of Frostmere cannot hurt you", 1, {1500}},
    {"Extra Pocket", "One more bag slot, on keys 6 and 7", 2, {1200, 4000}},
    {"Work Gloves", "+1 raw material with every hit", 2, {700, 2600}},
};
// ---- Hand work. Raw materials are knocked loose by hand, parts are made at the workbench in small hand games, machines are nailed together part by part.
enum Material { MT_WOOD, MT_STONE, MT_FIBRE, MT_CLAY, MT_ORE, MT_SAP, MT_SHARD, MT_SAND, MATERIALS };
struct MaterialDef { const char *name, *where; vec3 col; float hits; };
inline const MaterialDef MAT[MATERIALS] = {
    {"Wood", "Fallen logs, in most lands", {.46f, .29f, .15f}, 4}, {"Stone", "Cracked boulders, in most lands", {.46f, .45f, .44f}, 5}, {"Fibre", "Flax in the Meadow and the Vale", {.62f, .66f, .28f}, 3}, {"Clay", "Red mounds at the Shore and the Fen", {.66f, .32f, .20f}, 4},
    {"Iron Ore", "Rusty rocks in Cinder, Highfell, the Dunes", {.72f, .36f, .16f}, 6}, {"Sap", "Dripping stumps in Violet and the Vale", {.98f, .60f, .12f}, 4}, {"Shard", "Crystals in Violet, the Hollow, Frostmere", {.40f, .76f, .98f}, 5}, {"Sand", "Sparkling heaps at the Shore and the Dunes", {.92f, .74f, .42f}, 3}};
inline const std::vector<int> FOUND_IN[BIOMES] = {{MT_WOOD, MT_STONE, MT_FIBRE}, {MT_CLAY, MT_SAND, MT_WOOD}, {MT_SAP, MT_SHARD, MT_STONE}, {MT_ORE, MT_STONE, MT_WOOD}, {MT_SHARD, MT_WOOD, MT_STONE}, {MT_ORE, MT_STONE, MT_FIBRE}, {MT_SHARD, MT_WOOD, MT_ORE}, {MT_SAND, MT_ORE, MT_STONE}, {MT_SAP, MT_FIBRE, MT_WOOD}, {MT_CLAY, MT_WOOD, MT_SAP}};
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
constexpr int YARD_PLOTS = 8, FIELDS = 4, FIELD_PLOTS = 4, PLOTS = YARD_PLOTS + FIELDS * FIELD_PLOTS, SLOTS = 6; // four bag slots to begin with, two more from the workshop
constexpr float PEN_HALF = 7.f;
constexpr float DAY_SECONDS = 14 * 60.f;
// A meal keeps a creature busy until HUNGER_EAT, about six minutes. Until then it drops a ruby every RUBY_SECONDS.
constexpr float HUNGER_SECONDS = 15 * 60.f, HUNGER_EAT = .4f, RUBY_SECONDS = 45, STEW_FULL = -1.2f; constexpr int PEN_FLOOR = 60;
