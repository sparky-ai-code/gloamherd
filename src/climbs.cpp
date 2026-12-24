// The great climb of every land: ledges to jump on, a landmark in the middle, a star and a chest on top. And small climbs scattered around it.
#include "lands.h"
#include <map>
static const vec3 WHITE{1, 1, 1};
//   name, step, narrowest and widest, two colours, what it does, how many, gap, rise, the way it goes, landmark, its size, its thickness, colour, every so many steps a special one, which, what it does, colour, light
const Course COURSE[BIOMES] = {
    {"The Old Oak", ME_PD_OAK, 1.2f, 1.7f, {.80f, .72f, .58f}, {.62f, .74f, .50f}, L_FIRM, 17, 1.3f, .85f, W_SPIRAL, ME_OAK, 1, 2.5f, {.12f, .28f, .09f}, 0, 0, L_FIRM, {}, {.9f, .7f, .3f}},
    {"The Lost Ship", ME_PD_PLANK, 1.2f, 1.6f, WHITE, {.8f, .86f, .9f}, L_FIRM, 16, 1.5f, .90f, W_TOWER, ME_WRECK, 1.5f, 0, WHITE, 0, 0, L_FIRM, {}, {.9f, .7f, .4f}},
    {"The Great Geode", ME_PD_GEODE, 1.1f, 1.7f, {.70f, .40f, 1.f}, {1.f, .46f, .86f}, L_FIRM, 18, 1.7f, .92f, W_SPIRAL, ME_GEODE, 5.2f, 5.4f, {.62f, .30f, 1.f}, 0, 0, L_FIRM, {}, {.7f, .3f, 1.3f}},
    {"The Organ Pipes", ME_PD_BASALT, 1.2f, 1.6f, {.62f, .50f, .48f}, {.80f, .56f, .48f}, L_FIRM, 18, 1.6f, .95f, W_SPIRAL, ME_ORGAN, 1.5f, 4.6f, {.60f, .46f, .42f}, 0, 0, L_FIRM, {}, {1.4f, .45f, .10f}},
    {"The Mushroom Stair", ME_PD_SHROOM, 1.3f, 1.9f, {.16f, .85f, .60f}, {.30f, .46f, 1.f}, L_FIRM, 16, 1.6f, .92f, W_SPIRAL, ME_SHROOM_A, 3.1f, 2.4f, {.18f, .80f, .62f}, 4, ME_PD_SHROOM, L_BOUNCE, {1.f, .36f, .62f}, {.2f, .9f, .7f}},
    {"The Isles in the Wind", ME_PD_ISLE, 1.6f, 2.5f, WHITE, {.86f, .95f, .8f}, L_FIRM, 17, 2.2f, 1.0f, W_TRAIL, 0, 0, 0, {}, 4, ME_PD_CLOUD, L_BOUNCE, WHITE, {.6f, .8f, 1.2f}},
    {"The Frozen Fall", ME_PD_FLOE, 1.3f, 2.0f, WHITE, {.78f, .92f, 1.f}, L_ICE, 17, 1.7f, .90f, W_SPIRAL, ME_ICESPIRE, 9.5f, 4.0f, {.45f, .78f, 1.f}, 0, 0, L_FIRM, {}, {.3f, .7f, 1.2f}},
    {"The Sunken Pyramid", ME_PD_SAND, 1, 1, {.96f, .72f, .40f}, {.90f, .62f, .34f}, L_FIRM, 11, 0, 1.12f, W_PYRAMID, ME_BLOCK, 0, 0, {.98f, .72f, .38f}, 0, 0, L_FIRM, {}, {1.3f, .8f, .3f}},
    {"The Honey Hive", ME_PD_COMB, 1.3f, 1.9f, {1.f, .72f, .20f}, {1.f, .84f, .36f}, L_FIRM, 18, 1.6f, .95f, W_SPIRAL, ME_HIVE, 1, 4.4f, WHITE, 5, ME_PD_FLOWER, L_BOUNCE, {1.f, .56f, .72f}, {1.3f, .8f, .2f}},
    {"The Lily Ladder", ME_PD_LILY, 1.4f, 2.2f, {.36f, .62f, .22f}, {.52f, .74f, .26f}, L_FIRM, 17, 1.6f, .92f, W_SPIRAL, ME_WILLOW, 3.0f, 2.2f, {.34f, .44f, .12f}, 4, ME_PD_LILY, L_RIDE, {.98f, .74f, .30f}, {1.f, .7f, .25f}},
    {"The Shell Spire", ME_PD_SHELL, 1.3f, 1.9f, {1.f, .76f, .70f}, {.98f, .90f, .80f}, L_FIRM, 18, 1.8f, .95f, W_SPIRAL, ME_FANCORAL, 11, 2.0f, {1.f, .40f, .48f}, 5, ME_PD_JELLY, L_BOUNCE, {.40f, .86f, 1.f}, {.3f, .9f, 1.f}},
    {"The Giant Cake", ME_PD_COOKIE, 1.2f, 1.8f, {1.f, .86f, .62f}, {1.f, .72f, .56f}, L_FIRM, 19, 1.8f, .95f, W_SPIRAL, ME_CAKE, 1, 7.2f, WHITE, 4, ME_PD_JELLY, L_BOUNCE, {1.f, .36f, .56f}, {1.2f, .5f, .8f}},
    {"The Baobab", ME_PD_CANOPY, 1.4f, 2.1f, {.52f, .56f, .16f}, {.66f, .58f, .18f}, L_FIRM, 18, 2.0f, .98f, W_SPIRAL, ME_BAOBAB, 1, 3.6f, {.42f, .46f, .13f}, 0, 0, L_FIRM, {}, {1.2f, .7f, .2f}},
    {"The Jungle Temple", ME_PD_TEMPLE, 1.1f, 1.5f, {.66f, .72f, .54f}, {.56f, .66f, .46f}, L_FIRM, 8, 0, 2.25f, W_PYRAMID, ME_BLOCK, 0, 0, {.60f, .66f, .50f}, 0, 0, L_FIRM, {}, {.6f, 1.f, .3f}},
    {"The Giant's Spine", ME_PD_BONE, 1.1f, 1.7f, {1.f, .95f, .84f}, {.96f, .88f, .74f}, L_FIRM, 20, 2.0f, 1.0f, W_TRAIL, ME_SPINE, 1.9f, 0, {1.f, .95f, .84f}, 0, 0, L_FIRM, {}, {1.1f, .9f, .6f}},
    {"The Dragon's Crown", ME_PD_LAVA, 1.2f, 1.7f, WHITE, {1.f, .8f, .7f}, L_FIRM, 20, 2.1f, 1.0f, W_TRAIL, 0, 0, 0, {}, 4, ME_PD_LAVA, L_RIDE, {1.4f, .7f, .5f}, {1.6f, .4f, .1f}},
    {"The Stair of Stars", ME_PD_METEOR, 1.2f, 2.0f, {.62f, .60f, .92f}, {.50f, .52f, .80f}, L_FIRM, 20, 4.2f, 2.0f, W_TRAIL, 0, 0, 0, {}, 5, ME_PD_CLOUD, L_BOUNCE, {.62f, .70f, 1.5f}, {.6f, .6f, 1.7f}},
    {"The Bridge of Light", ME_PD_AURORA, 1.2f, 1.8f, {.30f, 1.f, .72f}, {.56f, .52f, 1.f}, L_ICE, 20, 1.9f, .95f, W_TRAIL, ME_ICESPIRE, 10, 4.2f, {.30f, .95f, .80f}, 4, ME_PD_AURORA, L_FADE, {1.f, .46f, .90f}, {.2f, 1.2f, .8f}},
    {"The Crooked Tower", ME_PD_TOMB, 1.1f, 1.6f, {.70f, .66f, .84f}, {.60f, .58f, .72f}, L_FIRM, 20, 1.9f, .98f, W_SPIRAL, ME_CROOK, 1, 3.2f, WHITE, 4, ME_PD_TOMB, L_FADE, {.62f, 1.f, .70f}, {.7f, .4f, 1.3f}},
    {"The Clock Tower", ME_PD_GEAR, 1.3f, 1.9f, {1.f, .82f, .52f}, {.92f, .70f, .50f}, L_FIRM, 20, 1.9f, .98f, W_SPIRAL, ME_CLOCK, 1, 3.7f, WHITE, 3, ME_PD_GEAR, L_RIDE, {.70f, .86f, 1.f}, {1.4f, .8f, .3f}},
    {"The Tree Village", ME_PD_LEAF, 1.3f, 2.0f, {.94f, .42f, .10f}, {.96f, .68f, .16f}, L_FIRM, 18, 1.8f, .92f, W_SPIRAL, ME_OAK, 1.15f, 2.9f, {.86f, .34f, .05f}, 4, ME_PD_PLANK, L_FIRM, WHITE, {1.3f, .7f, .2f}},
    {"The Jade Pagoda", ME_PD_BAMBOO, 1.2f, 1.8f, {.80f, .92f, .56f}, {.92f, .90f, .62f}, L_FIRM, 20, 1.9f, .95f, W_SPIRAL, ME_PAGODA, 1, 5.6f, WHITE, 0, 0, L_FIRM, {}, {1.3f, .6f, .3f}},
    {"The Broken Mirror", ME_PD_GLASS, 1.2f, 1.8f, {.92f, .90f, 1.f}, {1.f, .86f, .98f}, L_ICE, 20, 2.0f, .98f, W_TRAIL, ME_CRYSTAL, 11, 4.6f, {.94f, .88f, 1.f}, 4, ME_PD_GLASS, L_FADE, {.62f, .96f, 1.f}, {.9f, .7f, 1.2f}},
    {"The Thorn Crown", ME_PD_THORN, 1.1f, 1.6f, WHITE, {1.f, .7f, .8f}, L_FIRM, 24, 2.2f, 1.02f, W_SPIRAL, ME_THORNSPIRE, 1, 3.4f, WHITE, 3, ME_PD_THORN, L_RIDE, {1.7f, .6f, .9f}, {1.6f, .1f, .5f}},
};
constexpr float BIG = 1.5f; // how much larger the great landmarks are than their models
constexpr float LAUNCH = 3.5f; // how much higher the next step after a bouncy one is
static float thick(const Course& C) { return C.midR * (C.way == W_SPIRAL ? BIG : 1); }
static int stepsOf(const Course& C) { return C.way == W_PYRAMID ? C.n + (C.rise > 2 ? 3 : 5) : C.way == W_SPIRAL ? C.n * 8 / 5 : C.n * 13 / 10; }
static float turnR(const Course& C) { return C.way == W_PYRAMID ? C.kind == L_FIRM && C.rise > 2 ? 21.5f : 24.5f : C.way == W_TRAIL ? std::max(thick(C) + C.r1 + 5, 17.5f) : C.way == W_TOWER ? 13 : thick(C) + C.r1 + .5f; }
int World::addLedge(const Ledge& l) { ledges.push_back(l); return int(ledges.size()) - 1; }
void World::sortLedges() { ledgeAt.assign(size_t(nb * nb), {}); for (size_t k = 0; k < ledges.size(); k++) { const Ledge& l = ledges[k]; const float R = (l.r > 0 ? l.r : hypotf(l.hx, l.hz)) + 1; for (int j = std::max(0, int((l.p.z - R + half) / 16)); j <= std::min(nb - 1, int((l.p.z + R + half) / 16)); j++) for (int i = std::max(0, int((l.p.x - R + half) / 16)); i <= std::min(nb - 1, int((l.p.x + R + half) / 16)); i++) ledgeAt[size_t(j * nb + i)].push_back(int(k)); } }
bool ledgeThere(const Ledge& l, float t) { return l.kind != L_FADE || sinf(t * 1.05f + l.phase) > -.45f; }
float ledgeLift(const Ledge& l, float t) { return l.kind == L_RIDE ? l.reach * (.5f + .5f * sinf(t * .85f + l.phase)) : 0; }
void World::findClimbs(int from, int to) {
    for (int b = from; b < to; b++) { const Course& C = COURSE[b]; Climb& c = climb[b]; c = Climb(); c.land = b; const float R = turnR(C) + 3; Rng r(uint32_t(6100 + b));
        if (b == DRAGON) { c.c = {PEAK.x, height(PEAK.x + 30, PEAK.z), PEAK.z}; c.r = 34; continue; }
        for (int t = 0; t < 9000 && c.r == 0; t++) { const float spread = b == MEADOW ? 230.f : 190.f, x = BI[b].cx + r.f(-spread, spread), z = BI[b].cz + r.f(-spread, spread); float w[BIOMES]; weights(x, z, w); if (w[b] < .97f || inYard(x, z, 110) || inField(x, z, 50) || hypotf(x, z) < 170) continue;
            bool ok = true; for (int a = 0; a < (from ? int(BOSSES) : int(OUTER)); a++) ok = ok && dist2d(arena[a], {x, 0, z}) > R + (a < BIOMES ? 40 : 28); if (!ok) continue;
            float lo = 1e9f, hi = -1e9f, sum = 0; int n = 0; bool road = false; for (float q : {.4f, .75f, 1.f}) for (float a = 0; a < TAU; a += TAU / 16) { const float px = x + cosf(a) * R * q, pz = z + sinf(a) * R * q, h_ = height(px, pz); ok = ok && path(px, pz) < .02f && biome(px, pz) == b; lo = std::min(lo, h_); hi = std::max(hi, h_); sum += h_; n++; } if (!ok) continue;
            for (float q : {R + 14, R + 28, R + 44}) for (float a = 0; a < TAU; a += TAU / 24) road = road || path(x + cosf(a) * q, z + sinf(a) * q) > .3f; if (!road && t < 5000) continue; // where you can see it from the road
            const bool wet = b == FEN || b == CORAL || b == MIRROR || b == SHORE; if ((lo < (wet ? -4.f : 1.5f) || hi - lo > (t < 3000 ? 9 : 16)) && t < 8000) continue; for (auto& p : pools) ok = ok && hypotf(p.x - x, p.z - z) > p.r + R + 4; for (auto& g : gates) ok = ok && dist2d(g.p, {x, 0, z}) > R + 40; if (!ok) continue;
            c.c = {x, std::max(sum / n, 2.f), z}; c.r = R; }
        if (c.r == 0) continue; blend(c.c.x, c.c.z, c.r + 16, [&](float x, float z, float& y, uint8_t*) { const float d = hypotf(x - c.c.x, z - c.c.z); y = mix(c.c.y + .5f * (vnoise(x * .15f, z * .15f, 0, 12) - .5f), y, smooth(c.r - 2, c.r + 15, d)); }); }
}
void World::buildClimbs() {
    std::map<std::pair<int, int>, std::vector<Instance>> cells; const int per = int(2 * half / 96); auto put = [&](int mesh, vec3 p, float yaw, vec3 s, vec3 tint) { cells[{mesh, int((p.z + half) / 96) * per + int((p.x + half) / 96)}].push_back({p, yaw, s, hashf(int(p.x * 7), int(p.z * 7)), tint, 0}); };
    // One step of a climb. The moving ones are drawn by the game itself.
    auto step = [&](int mesh, vec3 p, float s, float yaw, vec3 tint, LedgeKind kind, float reach, float phase) { Ledge l; l.p = p; l.r = s; l.kind = kind; l.reach = reach; l.phase = phase; l.yaw = yaw; if (kind == L_RIDE || kind == L_FADE) l.mesh = mesh, l.s = s, l.tint = tint; else put(mesh, p, yaw, {s, s, s}, tint); return addLedge(l); };
    auto block = [&](vec3 top, vec3 h, float yaw, vec3 tint) { Ledge l; l.p = top; l.hx = h.x; l.hz = h.z; l.yaw = yaw; l.solid = true; l.deep = h.y * 2; put(ME_BLOCK, top - vec3{0, h.y, 0}, yaw, h, tint); return addLedge(l); };
    auto shine = [&](vec3 p, vec3 c, float R) { glows.push_back({p, c, R, false}); };
    for (int b = 0; b < BIOMES; b++) { const Course& C = COURSE[b]; Climb& c = climb[b]; if (c.r <= 0) continue; Rng r(uint32_t(6500 + b)); const float R0 = turnR(C); const int n = stepsOf(C); auto tint = [&] { return mix(C.a, C.b, r.f()); };
        if (b == DRAGON) for (auto& p : pools) if (hypotf(p.x - c.c.x, p.z - c.c.z) < 3) c.c.y = p.y + 1.6f; // out of the lava
        if (C.way == W_PYRAMID) { // big steps on four sides. In the jungle they are too high, and a small one leads up from every terrace, always round the next corner
            const bool temple = C.rise > 2; const float h0 = temple ? 19.5f : 22.5f, in_ = (h0 - 3.2f) / (n - 1), yaw = b == DUNES ? .5f : .2f; const vec3 X{cosf(yaw), 0, -sinf(yaw)}, Z{sinf(yaw), 0, cosf(yaw)}; float y = c.c.y - .3f;
            for (int k = 0; k < n; k++) { const float h_ = h0 - in_ * k, up = C.rise; y += up; const int id = block({c.c.x, y, c.c.z}, {h_, up * .5f + (k ? 0 : 1.2f), h_}, yaw, mix(C.midCol, C.b, .5f * (k % 2))); if (!temple) c.way.push_back(id);
                if (temple) { const int side = k % 4; const vec3 out = side == 0 ? Z : side == 1 ? X : side == 2 ? -Z : -X, along{out.z, 0, -out.x}; const vec3 p = vec3{c.c.x, y - up * .5f, c.c.z} + out * (h_ + .75f) + along * (h_ * .45f); c.way.push_back(step(C.pad, p, 1.15f, yaw, tint(), L_FIRM, 0, 0)); c.way.push_back(id); } }
            for (int e = 0; e < 4; e++) { const vec3 p = c.c + X * (e % 2 ? h0 + 1.5f : -h0 - 1.5f) + Z * (e / 2 ? h0 + 1.5f : -h0 - 1.5f); put(temple ? ME_TORO : ME_PILLAR, {p.x, height(p.x, p.z) - .3f, p.z}, yaw, {3, 3, 3}, temple ? vec3{.8f, .9f, .7f} : vec3{.98f, .74f, .42f}); addCollider(p.x, p.z, 1.3f, p.y + 6); shine(p + vec3{0, 4, 0}, C.glow, 13); }
            c.top = {c.c.x, y, c.c.z};
        } else {
            float a = r.f(0, TAU), s0 = 0, y = b == DRAGON ? c.c.y - .6f : c.c.y; float lift = C.rise; bool first = true; float phase = 0;
            for (int k = 0; k <= n; k++) { const bool last = k == n, odd = !last && C.odd && k % C.odd == C.odd - 1; const float s = last ? 3.0f : r.f(C.r0, C.r1), gap = first ? 0 : C.gap * r.f(.85f, 1.1f); float x, z;
                if (C.way == W_TOWER) { const int row = k / 5, at = k % 5; const float u = (row % 2 ? 4 - at : at) - 2.f; x = c.c.x + u * (2 * C.r1 + C.gap); z = c.c.z + (row % 2 ? -3.2f : 3.2f) + (k % 5 == 0 && k ? 0 : r.f(-.5f, .5f)); if (last) z = c.c.z; if (k % 5 == 0 && k) x = c.c.x + (row % 2 ? 2.f : -2.f) * (2 * C.r1 + C.gap), z = c.c.z + (row % 2 ? -2.0f : 2.0f); }
                else { const float R = C.way == W_TRAIL ? R0 - 3.6f * sinf(k * .55f) * .5f : R0 + s - C.r1 + r.f(0, .4f); if (!first) a += (s0 + s + gap) / R; x = c.c.x + sinf(a) * (last ? R + 1 : R); z = c.c.z + cosf(a) * (last ? R + 1 : R); }
                y += lift; if (first && C.way != W_TOWER) y = std::max(y, height(x, z) + .8f); phase += 1.7f; const LedgeKind kind = odd ? C.oddKind : C.kind; const float reach = kind == L_RIDE ? 2.6f : 0;
                c.way.push_back(step(odd ? C.oddPad : C.pad, {x, y, z}, odd && kind == L_BOUNCE ? std::max(s, 1.5f) : s, C.pad == ME_PD_ISLE ? r.f(0, TAU) : atan2f(x - c.c.x, z - c.c.z), odd ? C.oddCol : tint(), last ? L_FIRM : kind, reach, phase));
                if (k % 4 == 1 || last) shine({x, y + 1.2f, z}, C.glow * .8f, last ? 16 : 8); lift = kind == L_BOUNCE ? LAUNCH : C.rise + reach; s0 = s; first = false; if (last) c.top = {x, y, z}; }
            if (C.mid) { const float z = C.midS * (C.way == W_SPIRAL ? BIG : 1), up = clampf((c.top.y - c.c.y) / (C.n * C.rise), z / C.midS, 3) * C.midS; put(C.mid, c.c + vec3{0, -.4f, 0}, b * 1.3f, {z, up, z}, C.midCol); if (C.midR > 0) addCollider(c.c.x, c.c.z, thick(C), c.c.y + 60); } // as tall as the way up around it
        } }
    // Three small ones in every land: a handful of steps up to a chest.
    for (int b = 0; b < BIOMES; b++) { const Course& C = COURSE[b]; Rng r(uint32_t(6900 + b)); int made = 0; for (int t = 0; t < 4000 && made < 3; t++) { const float x0 = BI[b].cx + r.f(-205, 205), z0 = BI[b].cz + r.f(-205, 205); if (biome(x0, z0) != b || hypotf(x0, z0) < 190 || inYard(x0, z0, 90) || inField(x0, z0, 30) || inClimb(x0, z0, 24) || fabsf(x0) > half - 40 || fabsf(z0) > half - 40) continue; bool ok = height(x0, z0) > .8f && normal(x0, z0).y > .8f; for (int w = 0; w < BOSSES; w++) ok = ok && dist2d(arena[w], {x0, 0, z0}) > 46; for (auto& g : grove) ok = ok && !(g.r > 0 && dist2d(g.c, {x0, 0, z0}) < g.r + 22); for (auto& o : perch) ok = ok && dist2d(o, {x0, 0, z0}) > 60; if (!ok) continue;
            float a = r.f(0, TAU), turn = r.f() < .5f ? 1.f : -1.f, y = height(x0, z0); struct S { vec3 p; float s; }; std::vector<S> way; vec3 p{x0, y, z0}; float s0 = 0; const int n = 6 + r.i(3); const bool pyr = C.way == W_PYRAMID; for (int k = 0; k < n && ok; k++) { const float s = k == n - 1 ? 1.9f : r.f(std::max(C.r0, 1.1f), std::max(C.r1, 1.4f)); if (k) { a += turn * r.f(.25f, .6f); const float g = s0 + s + 1.3f; p.x += sinf(a) * g; p.z += cosf(a) * g; } p.y += .95f; const float ground = height(p.x, p.z); if (ground > p.y - .4f || path(p.x, p.z) > .02f || biome(p.x, p.z) != b) ok = false; near(p.x, p.z, [&](const Collider& c) { if (hypotf(c.x - p.x, c.z - p.z) < c.r + s + .5f && c.top > p.y - 1) ok = false; }); if (k == 0 && p.y - ground > 1.3f) ok = false; way.push_back({p, s}); s0 = s; } if (!ok) continue;
            for (auto& q : way) step(pyr ? (b == DUNES ? int(ME_PD_SAND) : C.pad) : C.pad, q.p, q.s, r.f(0, TAU), mix(C.a, C.b, r.f()), C.kind, 0, 0); perch.push_back(way.back().p); shine(way.back().p + vec3{0, 1.2f, 0}, C.glow * .7f, 9); made++; } }
    sortLedges();
    for (auto& [key, l] : cells) { addRange(key.first, l); float z = 0; for (auto& q : l) z = std::max(z, q.scale.x); if (key.first >= ME_BLOCK) ranges.back().big = 2.2f; }
}
