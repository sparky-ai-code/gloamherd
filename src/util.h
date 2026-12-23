#pragma once
#include "game.h"
#include "house.h"
// Small helpers shared by the rule files.
inline vec4 c4(vec3 c, float a = 1) { return {c.x, c.y, c.z, a}; }
inline vec3 bright(vec3 c) { float m = std::max({c.x, c.y, c.z, .01f}); return c * (1.f / m); }
inline const vec3 GOLD{1.f, .74f, .26f}, SPARK{1.f, .66f, .22f};
inline void collideThings(vec3& p, float r, float feet) { g_world.near(p.x, p.z, [&](const Collider& c) { if (feet > c.top - .3f) return; float dx = p.x - c.x, dz = p.z - c.z, d = hypotf(dx, dz), m = c.r + r; if (d < m && d > 1e-4f) { p.x = c.x + dx / d * m; p.z = c.z + dz / d * m; } }); }
inline void collide(vec3& p, float r, float feet) { collideThings(p, r, feet); g_homes.block(p, r); } // for everything but players: they walk through doors
