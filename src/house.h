#pragma once
#include "mesh.h"
#include <vector>
// The round houses of the ranch: a hall, a bedroom for everybody who lives there, and an attic under the roof. They grow with the upgrades and with the number of friends.
constexpr int HOMES = 4, BEDS_PER_HOME = 2, BEDS = HOMES * BEDS_PER_HOME, WIDTHS = 4, TALLEST = 2; // houses, beds, steps of "Wider" and "Taller"
constexpr float FLOOR_H = 3.4f, WALL = .35f, STAIR_W = 1.35f, EAVE = .85f, ATTIC_WALL = 1.5f, ROOF_SLOPE = .95f, DOOR_HALF = .92f, STEP_UP = .55f, STAIR_OPEN = .30f; // STAIR_OPEN: how far up the stair the hole in the next floor begins
constexpr float HOME_R[WIDTHS] = {4.7f, 5.6f, 6.6f, 7.8f}; // inside, from the middle to the wall
constexpr int WIDE_COST[WIDTHS - 1] = {12000, 45000, 150000}, TALL_COST[TALLEST] = {20000, 80000};
constexpr int STORE_MOST = 60, STORE_STACK = 250;
inline float stairFrom(int wide) { return 2.6f / (HOME_R[wide] - .65f); } // angles go round from the door, 0 is the door itself
inline float stairSpan(int wide) { return 8.8f / (HOME_R[wide] - .65f); }
enum RoomKind { R_HALL, R_BED, R_TROPHY, R_GALLERY, R_ATTIC };
enum ThingUse { U_NONE, U_STORE, U_PLANS, U_BED };
struct Thing { int mesh; vec3 p; float yaw; float s; int floor; float r, half, h; ThingUse use = U_NONE; int tone = 0, slot = -1; }; // r and half: how thick and how long it is for walking into; tone 1: in the colour of whoever sleeps there; slot: which trophy or creature stands on it
struct Home {
    vec3 c; int wide = 0, beds = 1, tall = 0; std::vector<Thing> things;
    float R() const { return HOME_R[wide]; } int floors() const { return 2 + beds + tall; } float base() const { return c.y + .25f; } float level(int k) const { return base() + k * FLOOR_H; }
    RoomKind room(int k) const { return k == 0 ? R_HALL : k <= beds ? R_BED : k == floors() - 1 ? R_ATTIC : k == beds + 1 ? R_TROPHY : R_GALLERY; }
    float wallTop() const { return level(floors() - 1) + ATTIC_WALL; } float roof(float d) const { return wallTop() + (R() + WALL - d) * ROOF_SLOPE; } // the outside of the roof, d from the middle
    vec3 door() const { return {c.x, base(), c.z + R() + WALL}; }
    int floorAt(float y) const { return std::clamp(int((y - base() + .7f) / FLOOR_H), 0, floors() - 1); }
};
struct Footing { float ground = -1e9f, ceil = 1e9f; int in = -1; bool any = false; }; // in: the house you are inside of
struct Homes {
    std::vector<Home> all;
    void lay(int beds, int wide, int tall); // how many sleep here, and the upgrades
    int inside(vec3 p) const;               // the house this point is in, or -1
    Footing walk(vec3 old, vec3& p, float r) const; // keeps somebody who goes from old to p out of walls, railings and furniture, and finds the floor
    void block(vec3& p, float r) const;     // for everything that is not a player a house is solid
};
extern Homes g_homes;
void houseModels();
