#pragma once
#include "world.h"
// The shape of the ground in every land, and the one great climb each of them has.
extern const vec2 BELL_AT[BIOMES];      // where each bell stands. The roads end here
extern const vec3 PEAK;                 // the volcano of Dragonmaw
float landShape(int b, float x, float z);
enum CourseWay { W_SPIRAL, W_TRAIL, W_TOWER, W_PYRAMID }; // round a landmark, a winding way through the air, back and forth up a wall of it, big steps on four sides
struct Course {
    const char* name; int pad; float r0, r1; vec3 a, b;  // what you jump on, how wide, its colours
    LedgeKind kind; int n; float gap, rise; CourseWay way; // how many, the space between them, how much higher each one is
    int mid; float midS, midR; vec3 midCol;                // what stands in the middle, its size, how thick it is
    int odd; int oddPad; LedgeKind oddKind; vec3 oddCol;   // every odd-th step is a special one
    vec3 glow;
};
extern const Course COURSE[BIOMES];
struct Giant { int mesh; float tall, thick; vec3 tint; vec3 glow; }; // a huge thing only this land has: how high in metres, how thick its foot is compared to its height
extern const Giant GIANT[BIOMES][2];
