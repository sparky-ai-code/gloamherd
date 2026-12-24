// What makes each land a place of its own: the shape of its ground, and its great climb.
#include "lands.h"
#include <map>
const vec2 BELL_AT[BIOMES] = {{46, -222}, {-60, 415}, {-505, -20}, {505, -40}, {-360, -470}, {360, -480}, {20, -860}, {650, 410}, {-650, 430}, {-870, -290},
    {10, 1230}, {690, 1180}, {1270, 890}, {1400, 130}, {1250, -520}, {815, -925}, {450, -1400}, {-440, -1400}, {-880, -1010}, {-1450, -590}, {-1510, 200}, {-1240, 890}, {-690, 1180}, {1622, -1622}};
const vec3 PEAK{905, 0, -1098};
// ---- Tools
static float ridged(float x, float z, int seed) { return 1 - fabsf(fbm(x, z, 4, 0, seed) * 2 - 1); }
static float steps(float c, float step, float lo) { float k = floorf(c / step), f = c / step - k; return (k + smooth(lo, 1.f, f)) * step; }
struct Blob { float d = 1e9f, d2 = 1e9f, id = 0; vec2 c; float ang(float x, float z) const { return atan2f(x - c.x, z - c.y); } }; // the nearest of many scattered points
static Blob blob(float x, float z, float size, int seed, float jitter = .7f) {
    const int i0 = int(floorf(x / size)), j0 = int(floorf(z / size)); Blob b;
    for (int j = j0 - 1; j <= j0 + 1; j++) for (int i = i0 - 1; i <= i0 + 1; i++) { const vec2 c{(i + .5f + (hashf(i, j, seed) - .5f) * jitter) * size, (j + .5f + (hashf(i, j, seed + 1) - .5f) * jitter) * size}; const float d = hypotf(x - c.x, z - c.y); if (d < b.d) b.d2 = b.d, b.d = d, b.c = c, b.id = hashf(i, j, seed + 2); else b.d2 = std::min(b.d2, d); }
    return b;
}
struct Hex { vec2 c; float edge, id; }; // the cell of a honeycomb, and how far the nearest wall is
static Hex hex(float x, float z, float w, int seed) { // w: from wall to wall
    const float h = w * .8660254f; Hex b{{}, 0, 0}; float best = 1e9f, next = 1e9f; const int j0 = int(roundf(z / h));
    for (int j = j0 - 1; j <= j0 + 1; j++) { const float off = j & 1 ? .5f : 0; const int i0 = int(roundf(x / w - off)); for (int i = i0 - 1; i <= i0 + 1; i++) { const vec2 c{(i + off) * w, j * h}; const float d = hypotf(x - c.x, z - c.y); if (d < best) next = best, best = d, b.c = c, b.id = hashf(i, j, seed); else next = std::min(next, d); } }
    b.edge = (next - best) * .5f; return b;
}
struct Crater { float x, z, r; };
static const Crater CRATER[] = {{330, -1330, 42}, {520, -1300, 32}, {560, -1440, 50}, {370, -1500, 38}, {300, -1430, 26}, {470, -1530, 28}, {430, -1270, 24}};
static float bowl(float d, float r, float deep, float rim) { const float q = d / r; return q < 1 ? mix(-r * deep, r * rim, q * q * q) : r * rim * smooth(1.5f, 1, q); }

float landShape(int b, float x, float z) {
    const float n = fbm(x * .011f, z * .011f, 4, 0, 1), big = fbm(x * .0045f, z * .0045f, 3, 0, 5), dx = x - BI[b].cx, dz = z - BI[b].cz, d = hypotf(dx, dz);
    const float calm = smooth(34, 66, hypotf(x - BELL_AT[b].x, z - BELL_AT[b].y)); // the great shapes keep away from the bells
    const float wob = (fbm(x * .06f, z * .06f, 2, 0, 211) - .5f) * 5;
    switch (b) {
    case MEADOW: return 2.2f + 9 * n * big * 1.7f;
    case SHORE: { float y = 1.f + 3.4f * n - 3.4f * calm * smooth(.60f, .70f, fbm(x * .028f, z * .028f, 2, 0, 213)); const Blob s = blob(x, z, 60, 215); if (s.id > .42f) y += calm * (7 + 15 * s.id) * smooth(4.5f + 6 * s.id + 2.4f, 4.5f + 6 * s.id - .8f, s.d + wob * .5f); return y; } // tide pools and stacks of rock
    case VIOLET: { float y = 5 + 26 * powf(ridged(x * .012f, z * .012f, 31), 3.4f) * big * 1.7f; const Blob g = blob(x, z, 118, 221); const float R = 19 + 11 * g.id, q = (g.d + wob * .6f) / R, gap = smooth(.62f, .86f, cosf(g.ang(x, z) - g.id * 40)); // broken geodes, each open on one side
        y = mix(y, 4.5f, calm * smooth(1.08f, .86f, q) * .85f); return y + calm * (11 + 9 * g.id) * expf(-powf((q - 1) / .17f, 2.f)) * (1 - gap); }
    case CINDER: { const Hex c = hex(x, z, 8.5f, 231); const float at = 8 + 27 * fbm(c.c.x * .0085f, c.c.y * .0085f, 3, 0, 41), tall = smooth(.54f, .66f, fbm(c.c.x * .021f, c.c.y * .021f, 2, 0, 233)); return floorf(at / 1.25f) * 1.25f + calm * tall * floorf(c.id * 6) * 1.7f + smooth(.75f, 1, c.id) * .7f + n * .5f; } // six-sided columns of cooled lava
    case HOLLOW: { float y = 13 + 12 * n * big + 5 * powf(ridged(x * .02f, z * .02f, 241), 5.f); const Blob p = blob(x, z, 82, 243); const float a = cosf(p.ang(x, z) - p.id * 30), R = (16 + 9 * p.id) * (1 + 1.1f * powf(std::max(0.f, a), 4.f)); return y - calm * 14 * smooth(R, R * .52f, p.d + wob); } // sinkholes, with a way down on one side
    case HIGHFELL: { float y = 25 + 12 * big + 5 * n; const Blob p = blob(x, z, 47, 251); if (p.id > .22f) { const float R = 6.5f + 6 * p.id, H = 14 + 24 * fabsf(sinf(p.id * 37)); y += calm * H * smooth(R + 3.4f, R - .6f, p.d + wob * .7f); } return y; } // a forest of stone pillars
    case FROST: { float y = steps(6 + 24 * big + 5 * n, 5.6f, .84f) + 30 * powf(ridged(x * .0075f, z * .0075f, 131), 4.f) * big + n; const float line = fabsf(fbm(x * .011f, z * .011f, 3, 0, 261) - .5f); return y - calm * 12 * smooth(.020f, .007f, line) * smooth(.40f, .54f, fbm(x * .017f, z * .017f, 2, 0, 263)); } // shelves of ice, and cracks in the glacier
    case DUNES: { const float du = ridged(x * .0052f + z * .0026f + n * .22f, z * .0125f - x * .004f, 133); float y = 2.6f + 19 * powf(du, 2.4f) * (.35f + big) + 2.2f * n; const Blob m = blob(x, z, 140, 271); if (m.id > .30f) { const float R = 15 + 13 * m.id; y = mix(y, std::max(y, 19 + 7 * m.id + 1.2f * n), calm * smooth(R + 3.6f, R - 1.2f, m.d + wob * 1.6f)); } return y; } // long dunes and red table mountains
    case BLOSSOM: { float y = 3.2f + 13 * n * big * 1.6f; const Hex c = hex(x, z, 12, 281); const float comb = smooth(.52f, .58f, fbm(c.c.x * .013f, c.c.y * .013f, 2, 0, 283)); return y + calm * comb * (1.2f + floorf(c.id * 5) * 1.5f + 1.5f * smooth(1.9f, .7f, c.edge)); } // hills of honeycomb with walls of wax
    case FEN: { const Blob i = blob(x, z, 25, 291); const float R = 6.4f + 5 * i.id; return -2.7f + 1.2f * n + 3.7f * smooth(R + 2.6f, R - 2.2f, i.d + wob * .5f) + 3.6f * smooth(.54f, .64f, n) + 3.2f * (1 - calm); } // a maze of small islands
    case CORAL: { const float r = d + (n - .5f) * 70; return -3.3f + 6.4f * smooth(-.30f, .55f, sinf(r * .082f + .7f)) + 2.8f * n + 2.5f * (1 - calm); } // rings of sand around lagoons
    case SUGAR: { float y = 3.2f + 8 * big * n * 1.5f + 2.6f * sinf(x * .06f) * sinf(z * .06f); const Blob c = blob(x, z, 92, 301); if (c.id > .16f) { const float q = 19 + 12 * c.id - c.d - wob * .25f; y += calm * 3.7f * (smooth(0, 1.7f, q) + smooth(7, 8.7f, q) + smooth(14, 15.7f, q)); } return y; } // cakes in layers
    case SAVANNA: { float y = 4 + 4.5f * n; const Blob k = blob(x, z, 116, 311); const float R = 15 + 15 * k.id; if (k.id > .28f) { const float q = (k.d + wob * .5f) / R; y += calm * (q < 1 ? .64f * R * powf(1 - q * q, .45f) : 0); } else y -= calm * 6.5f * smooth(15, 5, k.d + wob); return y; } // round domes of bare rock, and water holes
    case JUNGLE: { const float y = steps(6 + 34 * big * n * 1.4f, 7.5f, .80f) + 2.5f * n, river = smooth(.060f, .022f, fabsf(fbm(x * .0062f, z * .0062f, 3, 0, 143) - .5f)); return mix(y, -2.6f, river * calm); } // green shelves above deep rivers
    case BONES: { const float c = fabsf(fbm(x * .0060f, z * .0060f, 3, 0, 145) - .5f); return mix(5 + 2 * n, steps(23 + 7 * (big - .5f), 4.4f, .5f) + 1.5f * n, smooth(.016f, .070f, c) * mix(.4f, 1.f, calm)) ; } // a high plain cut by canyons
    case DRAGON: { const float p = hypotf(x - PEAK.x, z - PEAK.z) + wob * .8f, a = atan2f(x - PEAK.x, z - PEAK.z) / TAU, H = 84 * powf(sat(1 - p / 165), 1.35f), st = 7.5f; float y = 6 + 8 * n + (H > .3f ? mix(H, steps(H + st * a, st, .60f) - st * a, smooth(.3f, 5, H)) : H) + calm * 12 * powf(ridged(x * .018f, z * .018f, 321), 7.f) * smooth(150, 190, p); return p < 27 ? y - 17 * smooth(27, 12, p) : y; } // the volcano, with a way winding up around it
    case STARFALL: { float y = 7 + 9 * n * (.4f + big); for (auto& c : CRATER) { const float q = hypotf(x - c.x, z - c.z); y += bowl(q, c.r, .26f, .13f) * (q < c.r * 1.5f ? 1.f : 0.f); if (c.r > 35) y += 7 * smooth(9, 1, q); } const Blob k = blob(x, z, 58, 331); y += calm * bowl(k.d, 9 + 11 * k.id, .30f, .16f) * (k.d < (9 + 11 * k.id) * 1.5f); return y; } // craters inside craters
    case AURORA: { const Blob p = blob(x, z, 36, 341, .85f); const float a = p.id * 40; const float tilt = (x - p.c.x) * cosf(a) + (z - p.c.y) * sinf(a); return 7 + 15 * big + 26 * powf(ridged(x * .0085f, z * .0085f, 147), 4.f) * big + calm * (9 * p.id - 4 + tilt * .42f) + 1.6f * n; } // plates of ice pushed up on end
    case HAUNT: { float y = 3.4f + 9 * n * big * 1.3f; const Blob m = blob(x, z, 80, 351); const float R = 21 + 11 * m.id; if (m.id > .20f) { const float q = (m.d + wob * .4f) / R, a = m.ang(x, z) / TAU, st = 3.8f, H = q < 1 ? (15 + 13 * m.id) * powf(1 - q, 1.15f) : 0; if (H > 0) y += calm * mix(H, steps(H + st * a, st, .64f) - st * a, smooth(.2f, 3, H)); } return y; } // crooked hills with a path curling up each
    case BRASSWORKS: { const float S = 27; const int i = int(floorf(x / S)), j = int(floorf(z / S)); auto H = [&](int a, int c) { return 4 + floorf(9 * fbm(a * .33f, c * .33f, 2, 0, 361)) * 2.9f; }; const float u = x - (i + .5f) * S, v = z - (j + .5f) * S, h0 = H(i, j); float y = h0; // square decks at different heights, with ramps between them
        if (fabsf(v) < 3.6f && fabsf(u) > 4) y = mix(h0, (h0 + H(i + (u > 0 ? 1 : -1), j)) / 2, (fabsf(u) - 4) / (S / 2 - 4)); else if (fabsf(u) < 3.6f && fabsf(v) > 4) y = mix(h0, (h0 + H(i, j + (v > 0 ? 1 : -1))) / 2, (fabsf(v) - 4) / (S / 2 - 4)); return y + n * .5f; }
    case AUTUMN: { const float w = .5f + .5f * sinf((x * .72f + z * .55f) * .062f + n * 6), line = fabsf(fbm(x * .0085f, z * .0085f, 3, 0, 371) - .5f); return 4 + 8 * big + 10 * powf(w, 1.7f) * calm - calm * 11 * smooth(.026f, .010f, line) * smooth(.38f, .5f, fbm(x * .015f, z * .015f, 2, 0, 373)); } // long ridges of leaves with ravines through them
    case BAMBOO: return steps(4 + 30 * big * n * 1.6f, 2.3f, .86f) + n * .4f; // rice terraces
    case MIRROR: { float y = mix(-.30f, 2.4f + 2.4f * n, smooth(.46f, .57f, n)); const Blob t = blob(x, z, 74, 381); if (t.id > .40f) { const float R = 4 + 5 * t.id; y += calm * (8 + 13 * t.id) * smooth(R + 2.2f, R - .8f, t.d + wob * .3f); } return y; } // clear water one hand deep, and towers of salt
    default: { const Blob p = blob(x, z, 44, 391, .85f); const float crack = smooth(4.6f, 1.6f, (p.d2 - p.d) * .5f) * smooth(.42f, .55f, fbm(x * .014f, z * .014f, 2, 0, 393)); return 6 + 9 * n + 34 * powf(ridged(x * .0095f, z * .0095f, 151), 3.5f) * big + 13 * smooth(190, 60, d) + calm * (floorf(p.id * 5) * 2.6f - 13 * crack); } // a land that has burst
    }
}
const Giant GIANT[BIOMES][2] = {
    {{ME_OAK, 34, .055f, {.14f, .30f, .08f}}, {ME_TOWER, 40, .36f, {.52f, .54f, .46f}}},
    {{ME_ARCH, 30, 0, {.86f, .78f, .62f}}, {ME_SHELL, 24, .30f, {.96f, .84f, .74f}}},
    {{ME_GEODE, 38, .55f, {.62f, .30f, 1.f}, {.7f, .3f, 1.3f}}, {ME_CRYSTAL, 34, .30f, {.72f, .36f, 1.f}, {.6f, .3f, 1.2f}}},
    {{ME_ORGAN, 44, .26f, {.56f, .42f, .40f}, {1.5f, .4f, .08f}}, {ME_SPIRE, 40, .16f, {.40f, .28f, .26f}, {1.5f, .4f, .08f}}},
    {{ME_SHROOM_A, 40, .10f, {.16f, .74f, .66f}, {.2f, .9f, .7f}}, {ME_SHROOM_B, 32, .10f, {.44f, .32f, 1.f}, {.4f, .4f, 1.3f}}},
    {{ME_ARCH, 42, 0, {.60f, .62f, .68f}}, {ME_TOWER, 58, .32f, {.56f, .58f, .66f}}},
    {{ME_ICESPIRE, 46, .24f, {.45f, .78f, 1.f}, {.3f, .7f, 1.2f}}, {ME_PINE, 38, .04f, {.70f, .84f, .92f}}},
    {{ME_ARCH, 40, 0, {.92f, .54f, .28f}}, {ME_CACTUS, 30, .12f, {.30f, .46f, .18f}}},
    {{ME_HIVE, 38, .24f, {1, 1, 1}, {1.3f, .8f, .2f}}, {ME_BIGFLOWER, 32, .02f, {.98f, .42f, .60f}}},
    {{ME_WILLOW, 32, .05f, {.30f, .40f, .10f}}, {ME_MANGROVE, 30, .10f, {.18f, .28f, .07f}}},
    {{ME_FANCORAL, 34, .05f, {.98f, .38f, .46f}, {1.f, .4f, .5f}}, {ME_TUBES, 26, .22f, {.98f, .66f, .28f}}},
    {{ME_LOLLIPOP, 36, .03f, {1.f, .32f, .56f}}, {ME_CAKE, 30, .28f, {1, 1, 1}}},
    {{ME_BAOBAB, 34, .12f, {.42f, .46f, .13f}}, {ME_TERMITE, 34, .22f, {.72f, .40f, .20f}}},
    {{ME_JUNGLE, 52, .05f, {.09f, .32f, .08f}}, {ME_BIGFERN, 22, .03f, {.12f, .44f, .12f}}},
    {{ME_RIBS, 26, 0, {1, .96f, .86f}}, {ME_SKULL, 26, .45f, {1, .95f, .84f}}},
    {{ME_THORNSPIRE, 46, .08f, {.60f, .34f, .30f}, {1.6f, .4f, .1f}}, {ME_DRAGONEGG, 26, .30f, {.80f, .14f, .12f}, {1.4f, .3f, .1f}}},
    {{ME_METEOR, 26, .40f, {.44f, .42f, .74f}, {.6f, .6f, 1.7f}}, {ME_CRYSTAL, 40, .28f, {.50f, .56f, 1.f}, {.5f, .6f, 1.6f}}},
    {{ME_ICESPIRE, 52, .22f, {.30f, .96f, .78f}, {.2f, 1.2f, .8f}}, {ME_COLUMNS, 32, .30f, {.56f, .86f, .90f}}},
    {{ME_CROOK, 42, .10f, {1, 1, 1}, {.8f, .4f, 1.4f}}, {ME_PUMPKIN, 22, .52f, {1.f, .44f, .06f}, {1.7f, .7f, .1f}}},
    {{ME_CLOCK, 48, .11f, {1, 1, 1}, {1.4f, .8f, .3f}}, {ME_PIPES, 28, .28f, {1.f, .84f, .60f}}},
    {{ME_OAK, 38, .055f, {.88f, .34f, .05f}}, {ME_TREE_A, 34, .04f, {.92f, .60f, .10f}}},
    {{ME_PAGODA, 46, .16f, {1, 1, 1}, {1.4f, .7f, .3f}}, {ME_BAMBOO, 46, .02f, {.44f, .68f, .22f}}},
    {{ME_CRYSTAL, 46, .28f, {.96f, .88f, 1.f}, {.9f, .7f, 1.2f}}, {ME_GLASSTREE, 32, .04f, {.86f, .92f, 1.f}}},
    {{ME_THORNSPIRE, 56, .08f, {1, 1, 1}, {1.6f, .1f, .5f}}, {ME_HEARTTREE, 36, .05f, {.96f, .05f, .22f}, {1.5f, .1f, .4f}}},
};
