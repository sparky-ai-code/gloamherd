#include "world.h"
#include <map>
#include <thread>
// The outer ring: fourteen islands in the sea around the first ten lands, the causeways that lead there, and small islets between them.
// It is laid out after the inner world is finished, so everything you already know stays exactly where it was.
static float ridged(float x, float z, int seed) { return 1 - fabsf(fbm(x, z, 4, 0, seed) * 2 - 1); }
static float steps(float c, float step, float lo) { float k = floorf(c / step), f = c / step - k; return (k + smooth(lo, 1.f, f)) * step; }
static const vec3 PEAK{905, 0, -1098}; // the volcano of Dragonmaw
// Where each bell stands. The roads end here.
static const vec2 BELL[BIOMES - OUTER] = {{10, 1230}, {690, 1180}, {1270, 890}, {1400, 130}, {1250, -520}, {815, -925}, {450, -1400}, {-440, -1400}, {-880, -1010}, {-1450, -590}, {-1510, 200}, {-1240, 890}, {-690, 1180}, {1622, -1622}};
struct Crater { float x, z, r; };
static const Crater CRATER[] = {{330, -1330, 42}, {520, -1300, 30}, {560, -1440, 50}, {370, -1500, 36}, {300, -1430, 24}, {470, -1530, 26}, {430, -1270, 22}};

static float ringHeight(int b, float x, float z) {
    float n = fbm(x * .011f, z * .011f, 4, 0, 1), big = fbm(x * .0045f, z * .0045f, 3, 0, 5), dx = x - BI[b].cx, dz = z - BI[b].cz, d = hypotf(dx, dz);
    switch (b) {
    case CORAL: return -2.4f + 10.5f * n * (.55f + big);
    case SUGAR: { float dome = sat(sinf(x * .062f + n * 1.5f) * sinf(z * .062f + 1.3f)); return 3.2f + 10 * big * n * 1.5f + 7.5f * powf(dome, .7f) * (.5f + big); }
    case SAVANNA: return 4 + 6 * n + 15 * smooth(.60f, .72f, fbm(x * .013f, z * .013f, 3, 0, 141));
    case JUNGLE: { float y = 5 + 26 * big * n * 1.4f, river = smooth(.052f, .012f, fabsf(fbm(x * .0062f, z * .0062f, 3, 0, 143) - .5f)); return mix(y, -1.3f, river); }
    case BONES: return steps(7 + 27 * fbm(x * .0085f, z * .0085f, 3, 0, 145), 5.2f, .55f) + n * 1.6f;
    case DRAGON: { float p = hypotf(x - PEAK.x, z - PEAK.z) + (n - .5f) * 26, y = 6 + 9 * n + 62 * powf(sat(1 - p / 150), 1.5f); return p < 27 ? y - 17 * smooth(27, 12, p) : y; }
    case STARFALL: { float y = 7 + 11 * n * (.4f + big); for (auto& c : CRATER) { float q = hypotf(x - c.x, z - c.z) / c.r; if (q < 1.5f) y += q < 1 ? mix(-c.r * .20f, c.r * .10f, q * q * q) : c.r * .10f * smooth(1.5f, 1, q); } return y; }
    case AURORA: return 7 + 15 * big + 30 * powf(ridged(x * .0085f, z * .0085f, 147), 3.f) * big + 2.4f * n;
    case HAUNT: return 3.4f + 17 * n * big * 1.3f;
    case BRASSWORKS: return steps(6 + 20 * fbm(x * .0075f, z * .0075f, 3, 0, 149), 3.4f, .80f) + n * .5f;
    case AUTUMN: return 3.4f + 18 * n * big * 1.5f;
    case BAMBOO: return steps(4 + 23 * big * n * 1.6f, 2.5f, .55f) + n * .8f;
    case MIRROR: return mix(-.30f, 2.4f + 2.4f * n, smooth(.46f, .57f, n)); // sheets of clear water one hand deep
    default: return 6 + 9 * n + 34 * powf(ridged(x * .0095f, z * .0095f, 151), 3.5f) * big + 12 * smooth(190, 60, d);
    }
}
void World::ring() {
    // Keep the inner world aside, then lay it into the middle of the larger one.
    const std::vector<float> h0 = h; const std::vector<uint8_t> i0 = landI, w0 = landW, y0 = way; const int off = (GRID - INNER_GRID) / 2;
    grid = GRID; half = HALF_WORLD; nb = int(2 * half / 16); const size_t all = size_t(GRID) * GRID;
    h.assign(all, -13); landI.assign(all * MIX, 0); landW.assign(all * MIX, 0); way.assign(all * 2, 0);
    { std::vector<std::thread> th; const int nt = int(std::max(2u, std::thread::hardware_concurrency()));
        for (int t = 0; t < nt; t++) th.emplace_back([&, t] { for (int j = t; j < GRID; j += nt) for (int i = 0; i < GRID; i++) {
            const size_t at = size_t(j) * GRID + size_t(i); const int oi = i - off, oj = j - off; const float x = i * CELL - half, z = j * CELL - half; float w[BIOMES] = {};
            if (oi >= 0 && oj >= 0 && oi < INNER_GRID && oj < INNER_GRID) { size_t o = size_t(oj) * INNER_GRID + size_t(oi); h[at] = h0[o]; std::copy_n(&i0[o * MIX], MIX, &landI[at * MIX]); std::copy_n(&w0[o * MIX], MIX, &landW[at * MIX]); std::copy_n(&y0[o * 2], 2, &way[at * 2]); }
            else { landI[at * MIX] = SHORE; landW[at * MIX] = 255; h[at] = -13; }
            // Distance to the coast of each island, below zero on land.
            float s[BIOMES], best = 1e9f; const float wob = (fbm(x * .009f, z * .009f, 3, 0, 153) - .5f) * 130 + (fbm(x * .024f, z * .024f, 2, 0, 155) - .5f) * 40;
            for (int b = OUTER; b < BIOMES; b++) { s[b] = hypotf(x - BI[b].cx, z - BI[b].cz) + wob - (b == HEART ? 262.f : 246.f); best = std::min(best, s[b]); }
            if (best > 115) continue;
            float sum = 0, y = 0; for (int b = OUTER; b < BIOMES; b++) { w[b] = s[b] - best < 90 ? expf(-(s[b] - best) / 15.f) : 0; sum += w[b]; }
            for (int b = OUTER; b < BIOMES; b++) if (w[b] > 0) w[b] /= sum, y += w[b] > .01f ? w[b] * ringHeight(b, x, z) : 0;
            h[at] = mix(h[at], y, smooth(48, -34, best)); if (best < 80) setLand(at, w);
        } }); for (auto& t : th) t.join(); }
    // Small islets, far from everything else. Each hides a chest.
    { Rng r(1201); for (int t = 0; t < 9000 && islets.size() < 26; t++) { float x = r.f(-1780, 1780), z = r.f(-1780, 1780), R = r.f(15, 32); bool ok = true;
        for (float a = 0; a < TAU && ok; a += .4f) for (float q : {.5f, 1.f}) ok = ok && height(x + cosf(a) * q * (R + 55), z + sinf(a) * q * (R + 55)) < -11.5f; for (auto& o : islets) ok = ok && hypotf(o.x - x, o.z - z) > 260; if (!ok) continue;
        blend(x, z, R + 34, [&](float px, float pz, float& y, uint8_t*) { float d = hypotf(px - x, pz - z) + (vnoise(px * .09f, pz * .09f, 0, 7) - .5f) * 14; float k = smooth(R + 24, R * .35f, d); y = mix(y, 3.2f + 2.2f * vnoise(px * .06f, pz * .06f, 0, 8), k); if (k > .02f) { float w[BIOMES] = {}; w[SHORE] = 1; setLand(spot(px, pz), w); } });
        islets.push_back({x, height(x, z), z}); } }
    lands = BIOMES; for (int b = OUTER; b < BIOMES; b++) { vec2 a = BELL[b - OUTER]; arena[b] = {a.x, std::max(2.6f, height(a.x, a.y)), a.y}; }
    const std::vector<std::vector<vec2>> line = {
        {{-60, 415}, {-46, 520}, {-8, 640}, {22, 760}, {-12, 880}, {8, 1000}, {-6, 1110}, {10, 1230}},
        {{10, 1230}, {120, 1196}, {240, 1214}, {360, 1172}, {470, 1196}, {590, 1158}, {690, 1180}},
        {{650, 410}, {760, 470}, {880, 560}, {1000, 650}, {1100, 764}, {1190, 820}, {1270, 890}},
        {{1270, 890}, {1296, 760}, {1318, 610}, {1356, 470}, {1346, 330}, {1384, 220}, {1400, 130}},
        {{1400, 130}, {1382, 10}, {1336, -110}, {1312, -240}, {1268, -370}, {1250, -520}},
        {{1250, -520}, {1200, -640}, {1120, -740}, {1020, -830}, {920, -876}, {815, -925}},
        {{-440, -1400}, {-300, -1424}, {-150, -1446}, {0, -1412}, {150, -1442}, {300, -1396}, {450, -1400}},
        {{20, -860}, {-20, -960}, {-110, -1060}, {-210, -1160}, {-310, -1270}, {-440, -1400}},
        {{-1450, -590}, {-1370, -690}, {-1260, -770}, {-1150, -850}, {-1010, -930}, {-880, -1010}},
        {{-1510, 200}, {-1506, 60}, {-1470, -90}, {-1492, -230}, {-1452, -400}, {-1450, -590}},
        {{-870, -290}, {-980, -240}, {-1090, -130}, {-1200, -10}, {-1330, 90}, {-1420, 160}, {-1510, 200}},
        {{-1510, 200}, {-1480, 330}, {-1424, 470}, {-1362, 600}, {-1290, 740}, {-1240, 890}},
        {{10, 1230}, {-120, 1190}, {-240, 1220}, {-360, 1176}, {-480, 1204}, {-590, 1160}, {-690, 1180}},
        {{815, -925}, {940, -1000}, {1080, -1130}, {1200, -1270}, {1340, -1370}, {1480, -1500}, {1622, -1622}}};
    const std::vector<float> sea = h; roads(line); for (int b = OUTER; b < BIOMES; b++) level(b);
    // A gate of mist on every causeway, where it leaves the shore of the land it starts from.
    for (int b = OUTER; b < BIOMES; b++) { auto& l = line[size_t(b - OUTER)]; float wet = 0; bool made = false;
        for (size_t k = 0; k + 1 < l.size() && !made; k++) { vec2 d = l[k + 1] - l[k]; float L = len(d); for (float t = 0; t < L && !made; t += 4) { vec2 q = l[k] + d * (t / L); int gi = int((q.x + half) / CELL), gj = int((q.y + half) / CELL); wet = sea[size_t(gj) * GRID + size_t(gi)] < -9 ? wet + 4 : 0; if (wet < 24) continue;
            // The real road bends, so look for its middle nearby.
            vec2 n{-d.y / L, d.x / L}; float bp = -1, bo = 0; for (float o = -26; o <= 26; o += 2) { float y = path(q.x + n.x * o, q.y + n.y * o); if (y > bp) bp = y, bo = o; } if (bp < .5f) continue; q = q + n * bo; gates.push_back({{q.x, height(q.x, q.y), q.y}, {d.x / L, 0, d.y / L}, b, GATE_TOP}); made = true; } } }
    findKeepers();
    // Whatever the new roads run over makes way. The rest is sorted into the larger world.
    const float H0 = INNER_HALF; auto before = [&](float x, float z) { float gx = clampf((x + H0) / CELL, 0, INNER_GRID - 1.001f), gz = clampf((z + H0) / CELL, 0, INNER_GRID - 1.001f); int i = int(gx), j = int(gz); const float* p = &h0[size_t(j) * INNER_GRID + size_t(i)]; return mix(mix(p[0], p[1], gx - i), mix(p[INNER_GRID], p[INNER_GRID + 1], gx - i), gz - j); };
    auto gone = [&](float x, float z) { if (fabsf(x) < 150 && fabsf(z) < 150) return false; for (int w = BIOMES; w < BOSSES; w++) if (dist2d(arena[w], {x, 0, z}) < 21) return true; bool road = false; for (float a : {-1.2f, 0.f, 1.2f}) road = road || (path(x + a, z + a) > .15f && [&] { int i = int((x + a + H0) / CELL + .5f), j = int((z + a + H0) / CELL + .5f); return i >= 0 && j >= 0 && i < INNER_GRID && j < INNER_GRID && y0[(size_t(j) * INNER_GRID + size_t(i)) * 2] < 20; }()); return road || fabsf(height(x, z) - before(x, z)) > .35f; };
    { std::vector<Instance> was; std::swap(was, props); std::vector<PropRange> rs; std::swap(rs, ranges); for (auto& g : rs) { std::vector<Instance> keep; for (uint32_t i = g.first; i < g.first + g.count; i++) if (!gone(was[i].pos.x, was[i].pos.z)) keep.push_back(was[i]); if (!keep.empty()) addRange(g.mesh, keep); } }
    std::erase_if(plants, [&](auto& q) { return gone(q.p.x, q.p.z); }); std::erase_if(spikes, [&](auto& q) { return gone(q.p.x, q.p.z); }); std::erase_if(nodes, [&](auto& q) { return gone(q.p.x, q.p.z); }); std::erase_if(vents, [&](auto& q) { return gone(q.p.x, q.p.z); }); std::erase_if(glows, [&](auto& q) { return gone(q.p.x, q.p.z); });
    { std::vector<Collider> cs; std::swap(cs, col); buckets.assign(size_t(nb * nb), {}); for (auto& c : cs) if (!gone(c.x, c.z)) addCollider(c.x, c.z, c.r, c.top); }
    Rng r(1303); carve(r, SYRUP, SUGAR, 9, 6, 11); carve(r, TOXIC, JUNGLE, 6, 5, 8); carve(r, QUICKSAND, JUNGLE, 6, 4, 7); carve(r, QUICKSAND, BONES, 7, 5, 9); carve(r, LAVA, BONES, 4, 4, 7); carve(r, LAVA, DRAGON, 14, 6, 13); carve(r, ICE, AURORA, 9, 11, 22); carve(r, TOXIC, HAUNT, 8, 5, 10); carve(r, LAVA, HEART, 9, 6, 12); carve(r, TOXIC, HEART, 4, 6, 10);
    { float y = height(PEAK.x, PEAK.z); pools.push_back({PEAK.x, PEAK.z, 17, y + 3.5f, LAVA}); for (float a = 0; a < TAU; a += TAU / 5) glows.push_back({{PEAK.x + cosf(a) * 9, y + 6, PEAK.z + sinf(a) * 9}, {2.2f, .55f, .10f}, 34, false}); }
    placeRing();
}
// What grows and stands on each island: one row per kind of thing, with its chance for every four by four metres.
enum { GROVE = 1, FLAT = 2, ROCKY = 4, THORN = 8, WET = 16, VENT_L = 32, VENT_T = 64, VENT_G = 128, SMALL = 256 }; // grows in groups; needs level ground; takes the colour of the cliffs; hurts; stands in shallow water; vents of fire, poison and steam; nothing to bump into
struct Flora { int mesh; float chance, s0, s1; vec3 a, b; float solid = 0; int how = 0; vec3 glow; float glowR = 0; };
static const std::vector<Flora> FLORA[BIOMES - OUTER] = {
    /* Coral */ {{ME_PALM, .012f, .9f, 1.4f, {.16f, .36f, .12f}, {.22f, .42f, .16f}, .4f, FLAT}, {ME_FANCORAL, .022f, .7f, 1.9f, {.98f, .36f, .42f}, {.98f, .62f, .26f}, 0, SMALL}, {ME_CORAL, .024f, .7f, 1.8f, {.70f, .26f, .62f}, {.92f, .42f, .30f}, 0, SMALL}, {ME_SHELL, .005f, .6f, 1.7f, {.96f, .80f, .74f}, {.92f, .66f, .62f}, .5f}, {ME_BUSH, .010f, .5f, .9f, {.26f, .42f, .20f}, {.34f, .46f, .24f}, 0, SMALL}, {ME_ROCK_B, .004f, .6f, 2.2f, {}, {}, .85f, ROCKY},
        {ME_FANCORAL, .060f, .8f, 2.4f, {.98f, .30f, .48f}, {.36f, .52f, .96f}, 0, WET | SMALL}, {ME_CORAL, .060f, .8f, 2.2f, {.96f, .46f, .24f}, {.62f, .30f, .86f}, 0, WET | SMALL}, {ME_URCHIN, .014f, 1, 1.2f, {1, 1, 1}, {1, 1, 1}, 0, WET | THORN}, {ME_GLOWPLANT, .010f, .8f, 1.4f, {.20f, .92f, .86f}, {.36f, .66f, 1.f}, 0, WET | SMALL, {.12f, .62f, .72f}, 8}},
    /* Sugar */ {{ME_LOLLIPOP, .013f, .8f, 1.7f, {1.f, .34f, .56f}, {.46f, .74f, 1.f}, .3f, GROVE | FLAT}, {ME_CANE, .0085f, .8f, 1.8f, {1, 1, 1}, {1, 1, 1}, .3f, FLAT}, {ME_GUMDROP, .017f, .5f, 1.9f, {.98f, .40f, .52f}, {.52f, .86f, .52f}, .7f}, {ME_BLOSSOM, .007f, .8f, 1.3f, {.98f, .62f, .80f}, {.76f, .84f, 1.f}, .55f, FLAT}, {ME_BUSH, .012f, .6f, 1.2f, {.96f, .56f, .74f}, {.72f, .86f, .96f}, 0, SMALL}, {ME_FLOWER, .15f, .8f, 1.4f, {1.f, .92f, .96f}, {1.f, .58f, .76f}, 0, SMALL}},
    /* Savanna */ {{ME_ACACIA, .0085f, .85f, 1.6f, {.34f, .38f, .10f}, {.46f, .42f, .12f}, .45f, FLAT}, {ME_TERMITE, .0035f, .7f, 1.8f, {.60f, .32f, .16f}, {.54f, .30f, .17f}, .8f}, {ME_BUSH, .012f, .6f, 1.2f, {.44f, .40f, .14f}, {.56f, .46f, .16f}, 0, SMALL}, {ME_FERN, .030f, .6f, 1.2f, {.62f, .48f, .16f}, {.72f, .56f, .20f}, 0, SMALL}, {ME_ROCK_A, .0055f, .6f, 2.8f, {}, {}, .85f, ROCKY}, {ME_BRAMBLE, .0040f, .9f, 1.4f, {1, 1, 1}, {1, 1, 1}, 0, FLAT | THORN}, {ME_RIBS, .0004f, 1, 1.6f, {1, 1, 1}, {1, 1, 1}, 0, FLAT}},
    /* Jungle */ {{ME_JUNGLE, .015f, .8f, 1.4f, {.06f, .24f, .07f}, {.12f, .32f, .08f}, .9f, GROVE | FLAT}, {ME_PALM, .010f, .8f, 1.3f, {.08f, .34f, .10f}, {.14f, .38f, .10f}, .4f, FLAT}, {ME_BIGFERN, .034f, .7f, 1.7f, {.08f, .34f, .10f}, {.16f, .42f, .12f}, 0, SMALL}, {ME_FERN, .060f, .9f, 2.f, {.07f, .28f, .08f}, {.14f, .36f, .09f}, 0, SMALL}, {ME_BIGFLOWER, .004f, .7f, 1.5f, {.98f, .30f, .20f}, {.98f, .30f, .74f}, 0, FLAT}, {ME_FLOWER, .06f, .9f, 1.6f, {.98f, .34f, .22f}, {.98f, .74f, .18f}, 0, SMALL}, {ME_ROCK_A, .005f, .7f, 2.4f, {}, {}, .85f, ROCKY}, {ME_VENT, .0032f, 1.1f, 1.2f, {.30f, .20f, .34f}, {.30f, .20f, .34f}, 0, FLAT | VENT_T},
        {ME_LILY, .10f, .9f, 2.4f, {.10f, .34f, .08f}, {.18f, .42f, .10f}, 0, WET | SMALL}, {ME_REED, .08f, .9f, 1.5f, {1, 1, 1}, {1, 1, 1}, 0, WET | SMALL}},
    /* Bones */ {{ME_RIBS, .0030f, 1.4f, 4.2f, {1, .96f, .88f}, {1, .92f, .80f}, 0, FLAT}, {ME_SKULL, .0022f, .8f, 2.4f, {1, 1, 1}, {1, .95f, .86f}, 1.1f, FLAT}, {ME_CACTUS, .0030f, .7f, 1.3f, {.34f, .38f, .18f}, {.42f, .40f, .20f}, .55f, FLAT | THORN}, {ME_ROCK_A, .011f, .5f, 2.8f, {}, {}, .85f, ROCKY}, {ME_SPIRE, .0045f, .7f, 2.f, {}, {}, .8f, ROCKY}, {ME_FERN, .012f, .5f, .9f, {.52f, .42f, .22f}, {.60f, .48f, .24f}, 0, SMALL}, {ME_VENT, .0045f, 1.2f, 1.5f, {.84f, .60f, .42f}, {.84f, .60f, .42f}, 0, FLAT | VENT_L}},
    /* Dragon */ {{ME_SPIRE, .013f, .7f, 2.6f, {}, {}, .8f, ROCKY}, {ME_BURNT, .010f, .8f, 1.5f, {.7f, .5f, .5f}, {1, 1, 1}, .45f, FLAT}, {ME_CRYSTAL, .0055f, .7f, 2.2f, {1.f, .34f, .05f}, {1.f, .16f, .05f}, .6f, 0, {1.3f, .30f, .06f}, 10}, {ME_DRAGONEGG, .0018f, .8f, 1.5f, {.72f, .14f, .16f}, {.28f, .22f, .46f}, .7f, FLAT, {.7f, .16f, .10f}, 6}, {ME_ROCK_A, .012f, .5f, 2.4f, {}, {}, .85f, ROCKY}, {ME_VENT, .0060f, 1.2f, 1.5f, {.24f, .12f, .10f}, {.24f, .12f, .10f}, 0, FLAT | VENT_L}},
    /* Starfall */ {{ME_METEOR, .0060f, .6f, 2.4f, {.44f, .42f, .66f}, {.36f, .36f, .52f}, .8f, 0, {.42f, .46f, 1.5f}, 10}, {ME_CRYSTAL, .010f, .7f, 2.8f, {.46f, .50f, 1.f}, {.86f, .52f, 1.f}, .6f, 0, {.34f, .36f, 1.1f}, 11}, {ME_GLOWPLANT, .020f, .7f, 1.6f, {.42f, .56f, 1.f}, {.92f, .60f, 1.f}, 0, SMALL}, {ME_ROCK_B, .009f, .5f, 2.2f, {}, {}, .85f, ROCKY}, {ME_FERN, .016f, .6f, 1.2f, {.22f, .20f, .52f}, {.34f, .22f, .56f}, 0, SMALL}},
    /* Aurora */ {{ME_PINE, .011f, .7f, 1.4f, {.08f, .24f, .24f}, {.12f, .28f, .32f}, .45f, GROVE | FLAT}, {ME_ICESPIRE, .0042f, .9f, 3.2f, {.34f, .92f, .80f}, {.50f, .70f, 1.f}, .7f, 0, {.14f, .70f, .54f}, 13}, {ME_CRYSTAL, .0085f, .8f, 2.4f, {.36f, 1.f, .80f}, {.62f, .72f, 1.f}, .6f, 0, {.16f, .62f, .52f}, 9}, {ME_ROCK_A, .010f, .5f, 2.6f, {}, {}, .85f, ROCKY}, {ME_SNOWMAN, .0008f, .9f, 1.4f, {1, 1, 1}, {1, 1, 1}, .6f, FLAT}},
    /* Haunt */ {{ME_BURNT, .017f, .9f, 1.7f, {.95f, .85f, .95f}, {1.2f, 1.1f, 1.3f}, .45f, GROVE | FLAT}, {ME_PUMPKIN, .013f, .5f, 2.2f, {1.f, .44f, .06f}, {.92f, .58f, .16f}, .7f, 0, {1.4f, .62f, .10f}, 11}, {ME_TOMB, .0075f, .8f, 1.3f, {.44f, .44f, .50f}, {.34f, .36f, .42f}, .5f, FLAT}, {ME_FERN, .030f, .7f, 1.5f, {.18f, .16f, .10f}, {.26f, .18f, .28f}, 0, SMALL}, {ME_GLOWPLANT, .008f, .7f, 1.3f, {.62f, .30f, 1.f}, {1.f, .56f, .20f}, 0, SMALL, {.34f, .14f, .62f}, 8}, {ME_BRAMBLE, .0045f, .9f, 1.4f, {1, 1, 1}, {1, 1, 1}, 0, FLAT | THORN}, {ME_ROCK_A, .005f, .5f, 1.8f, {}, {}, .85f, ROCKY}},
    /* Brass */ {{ME_PIPES, .0095f, .8f, 1.7f, {1, 1, 1}, {.86f, .92f, .80f}, .9f, FLAT}, {ME_COGSTONE, .0060f, .7f, 2.6f, {1, 1, 1}, {.92f, .74f, .56f}, .7f}, {ME_LAMP, .0016f, 1, 1.2f, {1, 1, 1}, {1, 1, 1}, .2f, FLAT, {1.55f, .84f, .32f}, 13}, {ME_TREE_B, .0045f, .7f, 1.1f, {.36f, .34f, .12f}, {.46f, .34f, .12f}, .5f, FLAT}, {ME_BUSH, .010f, .5f, 1.f, {.34f, .32f, .12f}, {.44f, .34f, .14f}, 0, SMALL}, {ME_ROCK_B, .008f, .5f, 2.f, {}, {}, .85f, ROCKY}, {ME_VENT, .0060f, 1.2f, 1.4f, {.80f, .56f, .28f}, {.80f, .56f, .28f}, 0, FLAT | VENT_G}},
    /* Autumn */ {{ME_TREE_A, .022f, .9f, 1.6f, {.78f, .26f, .04f}, {.90f, .56f, .08f}, .5f, GROVE | FLAT}, {ME_TREE_B, .014f, .9f, 1.5f, {.70f, .14f, .05f}, {.86f, .42f, .06f}, .5f, GROVE | FLAT}, {ME_BUSH, .016f, .6f, 1.4f, {.66f, .24f, .06f}, {.72f, .46f, .10f}, 0, SMALL}, {ME_PUMPKIN, .0025f, .4f, .8f, {.96f, .48f, .08f}, {.92f, .62f, .20f}, .7f}, {ME_FERN, .034f, .7f, 1.3f, {.58f, .30f, .08f}, {.42f, .32f, .10f}, 0, SMALL}, {ME_ROCK_A, .005f, .5f, 1.8f, {}, {}, .85f, ROCKY}, {ME_BRAMBLE, .0045f, .9f, 1.4f, {1, 1, 1}, {1, 1, 1}, 0, FLAT | THORN}},
    /* Bamboo */ {{ME_BAMBOO, .034f, .8f, 1.5f, {.40f, .62f, .20f}, {.24f, .50f, .18f}, .55f, GROVE | FLAT}, {ME_TORO, .0032f, .9f, 1.4f, {1, 1, 1}, {.9f, .95f, .9f}, .5f, FLAT, {1.4f, .80f, .30f}, 12}, {ME_BLOSSOM, .0055f, .8f, 1.3f, {.92f, .46f, .50f}, {.86f, .24f, .22f}, .55f, FLAT}, {ME_FERN, .036f, .7f, 1.4f, {.16f, .34f, .12f}, {.24f, .42f, .14f}, 0, SMALL}, {ME_ROCK_B, .008f, .6f, 2.4f, {}, {}, .85f, ROCKY}, {ME_FLOWER, .05f, .7f, 1.2f, {.96f, .94f, .86f}, {.92f, .42f, .40f}, 0, SMALL},
        {ME_LILY, .12f, .8f, 2.f, {.14f, .36f, .10f}, {.22f, .44f, .12f}, 0, WET | SMALL}, {ME_REED, .06f, .8f, 1.3f, {1, 1, 1}, {1, 1, 1}, 0, WET | SMALL}},
    /* Mirror */ {{ME_CRYSTAL, .013f, .7f, 2.8f, {.96f, .86f, .96f}, {.80f, .94f, 1.f}, .6f, 0, {.44f, .36f, .52f}, 9}, {ME_ROCK_B, .010f, .5f, 2.f, {}, {}, .85f, ROCKY}, {ME_FERN, .010f, .5f, 1.f, {.60f, .54f, .46f}, {.72f, .56f, .56f}, 0, SMALL}, {ME_BURNT, .0035f, .6f, 1.1f, {5.f, 4.6f, 4.8f}, {4.2f, 4.f, 4.6f}, .45f, FLAT}, {ME_CRYSTAL, .0045f, .5f, 1.6f, {.98f, .80f, .92f}, {.78f, .92f, 1.f}, .6f, WET}},
    /* Heart */ {{ME_HEARTTREE, .012f, .8f, 1.7f, {.86f, .06f, .24f}, {.52f, .06f, .46f}, .5f, GROVE | FLAT}, {ME_OBELISK, .0055f, .7f, 2.4f, {1, 1, 1}, {1, 1, 1}, .8f, 0, {1.3f, .10f, .44f}, 12}, {ME_SPIRE, .010f, .7f, 2.4f, {}, {}, .8f, ROCKY}, {ME_CRYSTAL, .012f, .7f, 2.6f, {1.f, .12f, .38f}, {.62f, .12f, 1.f}, .6f, 0, {1.0f, .08f, .40f}, 10}, {ME_GLOWPLANT, .016f, .8f, 1.6f, {1.f, .20f, .46f}, {.70f, .26f, 1.f}, 0, SMALL}, {ME_BRAMBLE, .0060f, 1, 1.6f, {.5f, .3f, .4f}, {.5f, .3f, .4f}, 0, FLAT | THORN}, {ME_VENT, .0035f, 1.2f, 1.4f, {.30f, .14f, .26f}, {.30f, .14f, .26f}, 0, FLAT | VENT_T}}};

void World::placeRing() {
    std::map<std::pair<int, int>, std::vector<Instance>> cells; const int per = int(2 * half / 96);
    auto put = [&](int mesh, vec3 p, float yaw, float s, vec3 tint = {1, 1, 1}, float sy = 1) { cells[{mesh, int((p.z + half) / 96) * per + int((p.x + half) / 96)}].push_back({p, yaw, {s, s * sy, s}, hashf(int(p.x * 7), int(p.z * 7)), tint, 0}); };
    auto inPool = [&](float x, float z, float pad) { for (auto& p : pools) if (hypotf(p.x - x, p.z - z) < p.r + pad) return true; return false; };
    auto open = [&](float x, float z) { for (vec2 o : {vec2{0, 0}, vec2{3, 0}, vec2{-3, 0}, vec2{0, 3}, vec2{0, -3}}) if (path(x + o.x, z + o.y) > .05f) return false; for (int b = OUTER; b < BIOMES; b++) if (dist2d(arena[b], {x, 0, z}) < 30) return false; for (int w = BIOMES; w < BOSSES; w++) if (dist2d(arena[w], {x, 0, z}) < 21) return false; return !inPool(x, z, 2); };
    const vec3 back = PEAK; auto crater = [&](float x, float z) { return hypotf(x - back.x, z - back.z) < 34; };
    for (int b = OUTER; b < BIOMES; b++) {
        Rng r(uint32_t(5000 + b * 37)); const float R = 330; auto& list = FLORA[b - OUTER];
        for (float gz = BI[b].cz - R; gz < BI[b].cz + R; gz += 4) for (float gx = BI[b].cx - R; gx < BI[b].cx + R; gx += 4) {
            const float x = gx + r.f(0, 4), z = gz + r.f(0, 4), yaw = r.f(0, TAU), v = r.f(), q = r.f(), cl = fbm(x * .02f, z * .02f, 2, 0, 91); float roll = r.f(); if (fabsf(x) > half - 20 || fabsf(z) > half - 20) continue; const float y = height(x, z); if (y < -3 || biome(x, z) != b || !open(x, z) || crater(x, z)) continue;
            const bool wet = y < .6f, flat = normal(x, z).y > .86f;
            for (auto& f : list) {
                if (wet != bool(f.how & WET) || ((f.how & FLAT) && !flat)) continue; float c = f.chance * (f.how & GROVE ? smooth(.34f, .60f, cl) * 1.5f : 1); if (roll >= c) { roll -= c; continue; }
                if (wet && y > -.15f && f.mesh == ME_LILY) break; const float s = mix(f.s0, f.s1, q * q * .6f + q * .4f); vec3 p{x, y - .1f, z}, tint = f.how & ROCKY ? BI[b].rock * 2.6f : mix(f.a, f.b, v); if (f.mesh == ME_LILY) p.y = .03f; if (f.how & ROCKY) p.y -= .2f * s;
                put(f.mesh, p, yaw, s, tint); if (f.solid > 0 && (!(f.how & ROCKY) || s > .55f)) addCollider(x, z, f.solid * s, y + (f.how & ROCKY ? .9f * s : f.mesh == ME_CRYSTAL || f.mesh == ME_GUMDROP || f.mesh == ME_PUMPKIN || f.mesh == ME_TOMB || f.mesh == ME_SHELL ? 1.6f * s : 7 * s));
                if (f.how & THORN) spikes.push_back({{x, y, z}, f.mesh == ME_CACTUS ? 1.15f : f.mesh == ME_URCHIN ? 1.f : 1.35f, 14}); if (f.how & (VENT_L | VENT_T | VENT_G)) vents.push_back({{x, y, z}, r.f(0, 6), f.how & VENT_L ? LAVA : f.how & VENT_T ? TOXIC : GAS});
                if (f.glowR > 0 && s > mix(f.s0, f.s1, .25f)) glows.push_back({p + vec3{0, 1.5f * s, 0}, f.glow, f.glowR * (.7f + .3f * s), false}); break; }
        }
        for (int i = 0; i < 11; i++) { float a = i * TAU / 11 + .2f, x = arena[b].x + cosf(a) * 27, z = arena[b].z + sinf(a) * 27; if (path(x, z) > .5f) continue; put(ME_STONE, {x, height(x, z) - .3f, z}, a + r.f(-.3f, .3f), r.f(1.f, 1.5f), BI[b].rock * 2.6f, r.f(.9f, 1.7f)); addCollider(x, z, 1.1f, height(x, z) + 4); }
        put(ME_ALTAR, arena[b], 0, 1, BI[b].rock * 2.6f); addCollider(arena[b].x, arena[b].z, 1.1f, arena[b].y + 1.5f);
    }
    // Something great to walk towards in every land.
    auto big = [&](int mesh, float x, float z, float s, vec3 tint, float cr, float dy = -.5f) { if (path(x, z) > 0) return; for (int w = BIOMES; w < BOSSES; w++) if (dist2d(arena[w], {x, 0, z}) < 24 + cr) return; float y = height(x, z); put(mesh, {x, y + dy * s, z}, x, s, tint); if (cr > 0) addCollider(x, z, cr, y + 30); };
    auto shine = [&](float x, float z, float up, vec3 c, float R) { glows.push_back({{x, height(x, z) + up, z}, c, R, false}); };
    big(ME_SHELL, -90, 1240, 7, {.98f, .76f, .72f}, 5); big(ME_FANCORAL, 95, 1140, 7, {.98f, .34f, .46f}, 0); big(ME_FANCORAL, -60, 1090, 6, {.98f, .62f, .26f}, 0);
    big(ME_LOLLIPOP, 620, 1080, 5, {1.f, .30f, .52f}, 1.6f); big(ME_CANE, 730, 1080, 5, {1, 1, 1}, 1.6f); big(ME_GUMDROP, 590, 1250, 9, {.50f, .84f, .56f}, 7); big(ME_LOLLIPOP, 770, 1220, 4, {.44f, .72f, 1.f}, 1.3f);
    big(ME_ACACIA, 1180, 930, 3.4f, {.40f, .42f, .12f}, 1.5f, -.1f); big(ME_TERMITE, 1330, 800, 6, {.58f, .32f, .17f}, 4.6f); big(ME_JUNGLE, 1330, 230, 2.8f, {.08f, .28f, .08f}, 2.6f, -.1f); big(ME_JUNGLE, 1460, 50, 2.5f, {.10f, .30f, .08f}, 2.3f, -.1f);
    big(ME_SKULL, 1180, -400, 9, {1, .97f, .90f}, 9); big(ME_RIBS, 1330, -440, 9, {1, .97f, .90f}, 0, -.1f); big(ME_RIBS, 1160, -590, 7.5f, {1, .95f, .86f}, 0, -.1f);
    big(ME_DRAGONEGG, 775, -1010, 6, {.76f, .12f, .14f}, 4.2f); shine(775, -1010, 7, {1.1f, .22f, .10f}, 22); big(ME_METEOR, 430, -1270, 8, {.40f, .40f, .62f}, 6.6f); shine(430, -1270, 7, {.50f, .56f, 1.7f}, 34); big(ME_METEOR, 560, -1440, 6, {.44f, .40f, .60f}, 5); shine(560, -1440, 6, {.62f, .42f, 1.6f}, 28);
    big(ME_ICESPIRE, -520, -1470, 10, {.30f, .95f, .80f}, 4); shine(-520, -1470, 13, {.18f, .95f, .70f}, 36); big(ME_ICESPIRE, -360, -1330, 7, {.52f, .66f, 1.f}, 3); shine(-360, -1330, 10, {.30f, .46f, 1.1f}, 28);
    big(ME_PUMPKIN, -960, -960, 9, {1.f, .42f, .05f}, 7.5f); shine(-960, -950, 8, {2.0f, .80f, .14f}, 34); big(ME_BURNT, -820, -1090, 3.4f, {1.1f, 1.f, 1.2f}, 1.5f, -.1f); big(ME_COGSTONE, -1370, -500, 9, {1, .92f, .72f}, 6); big(ME_PIPES, -1520, -500, 4.6f, {1, 1, 1}, 4); big(ME_COGSTONE, -1500, -680, 6, {.92f, .74f, .56f}, 4);
    big(ME_TREE_A, -1440, 250, 4, {.88f, .34f, .04f}, 2, -.1f); big(ME_TREE_B, -1580, 130, 3.6f, {.80f, .14f, .05f}, 1.8f, -.1f); big(ME_TORO, -1300, 800, 5, {1, 1, 1}, 2.6f, -.1f); shine(-1300, 800, 9, {1.6f, .84f, .30f}, 30); big(ME_BAMBOO, -1160, 900, 3, {.40f, .62f, .20f}, 1.7f, -.1f);
    big(ME_CRYSTAL, -620, 1090, 10, {.98f, .84f, .96f}, 6); shine(-620, 1090, 10, {.86f, .66f, .98f}, 30); big(ME_CRYSTAL, -720, 1270, 8, {.78f, .94f, 1.f}, 5); shine(-720, 1270, 9, {.60f, .80f, 1.f}, 26);
    for (int k = 0; k < 7; k++) { float a = k * TAU / 7 + .5f, x = 1590 + cosf(a) * 96, z = -1590 + sinf(a) * 96; big(ME_OBELISK, x, z, 5.5f, {1, 1, 1}, 2.6f, -.1f); shine(x, z, 9, {1.5f, .10f, .46f}, 26); } big(ME_HEARTTREE, 1540, -1660, 4.4f, {.96f, .05f, .22f}, 2, -.1f);
    // Towers of rock.
    for (int b = OUTER; b < BIOMES; b++) { if (b == CORAL || b == SUGAR || b == MIRROR || b == BAMBOO || b == AUTUMN) continue; Rng r(uint32_t(700 + b)); for (int t = 0, made = 0; t < 200 && made < 4; t++) { float a = r.f(0, TAU), d = r.f(110, 215), x = BI[b].cx + cosf(a) * d, z = BI[b].cz + sinf(a) * d, s = r.f(1.f, 1.6f); if (biome(x, z) != b || height(x, z) < 2 || path(x, z) > 0 || dist2d(arena[b], {x, 0, z}) < 46 || inPool(x, z, 12)) continue; bool ok = true; for (int w = BIOMES; w < BOSSES; w++) ok = ok && dist2d(arena[w], {x, 0, z}) > 38; for (float q = 0; q < TAU; q += .7f) ok = ok && path(x + cosf(q) * 13, z + sinf(q) * 13) < .02f; if (!ok) continue; put(ME_TOWER, {x, height(x, z) - 2.5f, z}, r.f(0, TAU), s, BI[b].rock * 2.6f); addCollider(x, z, 8.2f * s, height(x, z) + 40); made++; } }
    // Fire bowls in the Aurora Wastes.
    auto fire = [&](float x, float z) { float y = height(x, z); if (y < 1) return; put(ME_BRAZIER, {x, y, z}, x, 1); addCollider(x, z, .55f, y + 1.3f); glows.push_back({{x, y + 1.7f, z}, {1.9f, .85f, .26f}, 17, false, true}); };
    { Rng q(911); fire(arena[AURORA].x + 5, arena[AURORA].z + 32); for (int t = 0, made = 0; t < 1200 && made < 18; t++) { float x = BI[AURORA].cx + q.f(-230, 230), z = BI[AURORA].cz + q.f(-230, 230); if (biome(x, z) != AURORA || height(x, z) < 1.5f || normal(x, z).y < .92f || !open(x, z)) continue; bool ok = true; for (auto& g : glows) ok = ok && !(g.fire && hypotf(g.p.x - x, g.p.z - z) < 52); near(x, z, [&](const Collider& c) { ok = ok && hypotf(c.x - x, c.z - z) > c.r + 1.5f; }); if (ok) fire(x, z), made++; } }
    // Lamps along the causeways, and a stone frame around every gate.
    { Rng q(77); const float far_ = half - 30; for (float z = -far_; z < far_; z += 22) for (float x = -far_; x < far_; x += 22) { float X = x + q.f(-9, 9), Z = z + q.f(-9, 9); if (hypotf(X, Z) < 560 || height(X, Z) < 1.5f || height(X, Z) > 2.6f) continue; float side = path(X, Z); if (side < .10f || side > .80f) continue; int deep = 0; for (float a = 0; a < TAU; a += PI / 4) deep += height(X + cosf(a) * 30, Z + sinf(a) * 30) < -8; if (deep < 4) continue; bool ok = true; for (auto& g : glows) ok = ok && hypotf(g.p.x - X, g.p.z - Z) > 34; for (auto& g : gates) ok = ok && dist2d(g.p, {X, 0, Z}) > 9; if (!ok) continue; put(ME_LAMP, {X, height(X, Z), Z}, 0, 1); addCollider(X, Z, .2f, height(X, Z) + 3); glows.push_back({{X, height(X, Z) + 2.7f, Z}, {1.55f, .84f, .32f}, 13, true}); } }
    for (auto& g : gates) { put(ME_GATE, g.p + vec3{0, -.4f, 0}, atan2f(g.along.x, g.along.z), 1, mix(BI[g.land].rock * 2.4f, {.5f, .5f, .5f}, .3f)); vec3 s{g.along.z, 0, -g.along.x}; for (float e : {-1.f, 1.f}) addCollider(g.p.x + s.x * 4.6f * e, g.p.z + s.z * 4.6f * e, 1.1f, g.p.y + 9); }
    // Every keeper stands in a ring of stones, and the roads into the locked lands of the middle go through a stone frame like the ones at sea.
    for (int w = BIOMES; w < BOSSES; w++) { const vec3 o = arena[w]; const int b = landOf(w); Rng q(uint32_t(300 + w)); for (int k = 0; k < 9; k++) { const float a = k * TAU / 9 + .3f, x = o.x + cosf(a) * 21.5f, z = o.z + sinf(a) * 21.5f; if (path(x, z) > .15f || height(x, z) < .8f) continue; put(ME_STONE, {x, height(x, z) - .35f, z}, a + q.f(-.3f, .3f), q.f(.8f, 1.15f), BI[b].rock * 2.6f, q.f(.9f, 1.6f)); addCollider(x, z, .95f, height(x, z) + 3.5f); }
        if (b < OUTER) { const Gate& g = way_in[b]; const float yaw = atan2f(g.along.x, g.along.z); put(ME_GATE, g.p + vec3{0, -.4f, 0}, yaw, 1, mix(BI[b].rock * 2.4f, {.5f, .5f, .5f}, .3f)); const vec3 d{g.along.z, 0, -g.along.x}; for (float e : {-1.f, 1.f}) addCollider(g.p.x + d.x * 4.6f * e, g.p.z + d.z * 4.6f * e, 1.1f, g.p.y + 9); } }
    for (auto& i : islets) { Rng q(uint32_t(i.x * 3 + i.z)); for (int k = 0; k < 9; k++) { float a = q.f(0, TAU), d = q.f(5, 24), x = i.x + cosf(a) * d, z = i.z + sinf(a) * d, y = height(x, z); if (y < .8f) continue; float s = q.f(.8f, 1.4f); if (k < 4) put(ME_PALM, {x, y - .1f, z}, a, s, {.17f, .36f, .11f}), addCollider(x, z, .4f * s, y + 6); else if (k < 6) put(ME_ROCK_B, {x, y - .3f, z}, a, s * 1.3f, BI[SHORE].rock * 2.6f), addCollider(x, z, 1.1f * s, y + 1); else put(ME_BUSH, {x, y - .1f, z}, a, s * .7f, {.28f, .40f, .18f}); } }
    // Wild food and raw materials.
    Rng r(1417); for (int s = STEW + 1; s < FOODS; s++) { int b = FD[s].biome; for (int t = 0, made = 0; t < 7000 && made < 34; t++) { float x = BI[b].cx + r.f(-235, 235), z = BI[b].cz + r.f(-235, 235), y = height(x, z); if (biome(x, z) != b || y < 1 || normal(x, z).y < .88f || !open(x, z) || crater(x, z)) continue; bool ok = true; near(x, z, [&](const Collider& c) { ok = ok && hypotf(c.x - x, c.z - z) > c.r + 2.6f; }); for (auto& o : plants) ok = ok && dist2d(o.p, {x, 0, z}) > 9; if (!ok) continue;
        Plant p; p.sp = s; p.p = {x, y, z}; p.yaw = r.f(0, TAU); p.size = r.f(.9f, 1.15f); p.count = 3 + r.i(3); for (float& f : p.ripe) f = r.f(.4f, 1.6f); plants.push_back(p); made++; if (FD[s].form == TREE) addCollider(x, z, .35f, y + 5); } }
    for (int b = OUTER; b < BIOMES; b++) for (int m : FOUND_IN[b]) for (int t = 0, made = 0; t < 3000 && made < 14; t++) { float x = BI[b].cx + r.f(-235, 235), z = BI[b].cz + r.f(-235, 235); if (biome(x, z) == b && !crater(x, z) && fits(x, z, 12)) { nodes.push_back({{x, height(x, z), z}, m, r.f(0, TAU), r.f(.9f, 1.3f), MAT[m].hits}); made++; } }
    findGroves();
    for (auto& [key, l] : cells) { addRange(key.first, l); float z = 0; for (auto& q : l) z = std::max(z, q.scale.x); ranges.back().big = clampf(z / 2.4f, 1, 3); }
}
