#include "textures.h"
#include "math.h"
#include <thread>
struct Cell { float f1, f2, id; };
static Cell voronoi(float x, float y, int per, int seed, float jitter = .85f) {
    int xi = int(floorf(x)), yi = int(floorf(y)); Cell c{9, 9, 0};
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {
        int a = ((xi + i) % per + per) % per, b = ((yi + j) % per + per) % per;
        float px = xi + i + .5f + (hashf(a, b, seed) - .5f) * jitter, py = yi + j + .5f + (hashf(a, b, seed + 1) - .5f) * jitter, d = hypotf(px - x, py - y);
        if (d < c.f1) { c.f2 = c.f1; c.f1 = d; c.id = hashf(a, b, seed + 2); } else if (d < c.f2) c.f2 = d;
    }
    return c;
}
static vec2 layer(int l, float u, float v) { // u, v in 0..1; returns height, variation
    auto n = [&](int p, int oct, int seed) { return fbm(u * p, v * p, oct, p, seed); };
    switch (l) {
    case 0: { float s = vnoise(u * 90 + n(8, 2, 3) * 9, v * 30, 0, 4) * .0f + fbm(u * 64, v * 24, 3, 8, 5); return {.25f * n(6, 4, 1) + .55f * s + .2f * n(48, 2, 7), n(5, 3, 9)}; }
    case 1: { // flat stones pressed into dirt
        float wx = u + (n(10, 2, 11) - .5f) * .05f, wy = v + (n(10, 2, 12) - .5f) * .05f; float h = .18f + .22f * n(24, 4, 13), var = .35f * n(6, 3, 14) + .2f;
        for (int k = 0; k < 2; k++) { int p = k ? 13 : 7; Cell c = voronoi(wx * p, wy * p, p, 21 + k * 7, .8f); if (hashf(int(c.id * 9999), k) < (k ? .45f : .62f)) { float r = (k ? .34f : .44f) * mix(.7f, 1, c.id), e = smooth(r, r - .16f, c.f1); float q = e * (.62f + .18f * c.id + .16f * n(32, 3, 15)); if (q > h) { h = q; var = c.id; } } }
        return {h, var}; }
    case 2: { float w = n(4, 3, 31) * 2.2f + n(9, 2, 32) * .5f, s = sinf((v * 11 + w) * TAU); return {.5f + .30f * s * (.5f + n(5, 2, 33)) + .22f * (n(64, 2, 34) - .5f), n(4, 4, 35)}; }
    case 3: { float wx = u + (n(8, 3, 41) - .5f) * .10f, wy = v + (n(8, 3, 42) - .5f) * .10f; Cell c = voronoi(wx * 6, wy * 6, 6, 43), d = voronoi(wx * 15, wy * 15, 15, 47); float e = smooth(0, .13f, c.f2 - c.f1), e2 = smooth(0, .12f, d.f2 - d.f1); return {e * (.55f + .25f * c.id - .15f * c.f1) * (.80f + .20f * e2) + .20f * n(24, 4, 44) * e, c.id * .6f + .4f * n(6, 3, 45)}; }
    case 4: { float wx = u + (n(7, 3, 51) - .5f) * .16f, wy = v + (n(7, 3, 52) - .5f) * .16f; Cell c = voronoi(wx * 5, wy * 5, 5, 53), d = voronoi(wx * 12, wy * 12, 12, 57); float e = smooth(.0f, .10f, c.f2 - c.f1), e2 = smooth(0, .09f, d.f2 - d.f1); return {e * (.42f + .22f * c.id + .34f * n(20, 4, 54)) * (.72f + .28f * e2), .5f * c.id + .5f * n(5, 3, 55)}; }
    case 5: { Cell c = voronoi(u * 26, v * 26, 26, 61); float b = 1 - c.f1; return {.35f * n(7, 4, 62) + .45f * b * b + .2f * n(40, 2, 63), n(5, 4, 64)}; }
    case 6: { float r = fbm(u * 14 + (n(4, 2, 71) - .5f) * 2.f, v * 3, 4, 0, 72); float ridge = 1 - fabsf(sinf((u * 9 + n(3, 3, 73) * 1.1f) * PI)); return {sat(1 - powf(ridge, 2.5f) * .95f) * .7f + .3f * r, n(4, 3, 74)}; }
    case 8: { float w = n(3, 3, 91) * 1.6f, s = .5f + .5f * sinf((v * 7 + w + n(7, 2, 92) * .5f) * TAU); return {.42f + .30f * n(4, 4, 93) + .16f * powf(s, 1.6f) + .07f * (n(60, 2, 94) - .5f), n(6, 4, 95)}; } // wind-packed snow
    case 9: { // short grass with petals lying on it; petals are the ones with a variation above .8
        float h = .22f + .34f * fbm(u * 64, v * 24, 3, 8, 96) + .2f * n(48, 2, 97), var = .65f * n(5, 3, 98); for (int k = 0; k < 2; k++) { int p = k ? 23 : 15; Cell c = voronoi(u * p, v * p, p, 101 + k * 9, .95f); if (c.id > .42f && c.f1 < .20f + .09f * c.id) { h = .74f + .2f * (1 - c.f1 * 3); var = .82f + .16f * c.id; } } return {h, var}; }
    case 10: { // six-sided cells with a raised rim: honeycomb, and salt that dried
        const float X = u * 8, Y = v * 9; float best = 9, next = 9; int bi = 0, bj = 0; const int j0 = int(roundf(Y)); for (int j = j0 - 1; j <= j0 + 1; j++) { const float off = (j & 1) ? .5f : 0; const int i0 = int(roundf(X - off)); for (int i = i0 - 1; i <= i0 + 1; i++) { const float d = hypotf(X - (i + off), (Y - j) * .889f); if (d < best) next = best, best = d, bi = i, bj = j; else next = std::min(next, d); } }
        const float e = (next - best) * .5f, id = hashf(((bi % 8) + 8) % 8, ((bj % 9 + 9) % 9) * 7, 5), rim = smooth(.13f, .05f, e); return {sat(.30f + .14f * id + .50f * rim + .10f * n(24, 3, 111) + .12f * smooth(.13f, .45f, e)), .30f + .5f * id}; }
    case 11: { const float w = n(3, 3, 121) * .10f, f = v * 11 + w * 11, p = floorf(f), t = f - p, id = hashf(((int(p) % 11) + 11) % 11, 3, 7); const float lip = smooth(0, .10f, t) * smooth(1, .78f, t); return {sat(.16f + lip * (.34f + .34f * id) + .24f * n(30, 4, 122) * lip), sat(id * .75f + .25f * n(7, 3, 123))}; } // cliffs in layers, one band over another
    case 12: { const float X = u * 9 + (n(3, 2, 131) - .5f) * .35f, p = floorf(X), t = X - p, id = hashf(((int(p) % 9) + 9) % 9, 2, 9), side = fabsf(t - .5f) * 2; const float Y = v * 4 + id * 4, q = Y - floorf(Y); const float face = t < .3f ? .72f : t < .7f ? 1.f : .60f; return {sat((face * (.42f + .24f * id)) * smooth(1, .90f, side) * (.55f + .45f * smooth(0, .035f, q)) + .16f * n(28, 4, 132)), id * .7f + .3f * n(5, 3, 133)}; } // columns of basalt, cracked across
    case 13: { const float wx = u + (n(4, 2, 141) - .5f) * .05f, wy = v + (n(4, 2, 142) - .5f) * .05f; Cell c = voronoi(wx * 5, wy * 5, 5, 143, 1), d = voronoi(wx * 11, wy * 11, 11, 147, 1); const float a = c.id * 40, tilt = (sinf(a) * (wx * 5 - floorf(wx * 5) - .5f) + cosf(a) * (wy * 5 - floorf(wy * 5) - .5f)); return {sat(.50f + .10f * tilt + .26f * (c.id - .5f) + .12f * (d.id - .5f) + .22f * smooth(.07f, 0, c.f2 - c.f1)), c.id}; } // cut faces of crystal
    case 14: { const float X = u * 4, Y = v * 4, off = (int(floorf(Y)) & 1) ? .5f : 0, px = X + off - floorf(X + off), py = Y - floorf(Y), id = hashf(((int(floorf(X + off)) % 4) + 4) % 4, int(floorf(Y)), 11); const float ex = std::min(px, 1 - px), ey = std::min(py, 1 - py), e = std::min(ex, ey), k = hypotf(ex - .10f, ey - .10f); return {sat((.50f + .10f * id) * smooth(0, .025f, e) + .38f * smooth(.048f, .025f, k) + .10f * n(34, 3, 151) - .05f), sat(id * .6f + .4f * n(6, 4, 152))}; } // plates of brass with rivets
    case 15: { float h = .42f + .20f * n(5, 4, 161), var = .5f * n(4, 3, 162); for (int k = 0; k < 2; k++) { const int p = k ? 21 : 14; Cell c = voronoi(u * p, v * p, p, 163 + k * 7, .9f); if (c.id > .55f && c.f1 < .20f) { h = .80f + .15f * (1 - c.f1 * 4); var = .82f + .17f * fmodf(c.id * 9, 1.f); } } return {h, var}; } // icing with sprinkles in it
    default: { float f = v * 5, p = floorf(f), t = f - p; float gap = smooth(0, .035f, t) * smooth(1, .965f, t); float g = fbm(u * 3 + hashf(int(p), 5) * 9, v * 60, 3, 0, 81), ring = .5f + .5f * sinf((v * 38 + vnoise(u * 3, p * 3, 3, 82) * 6) * 2); return {gap * (.50f + .30f * g + .12f * ring + .10f * hashf(int(p), 9)), hashf(int(p), 7)}; }
    }
}
static uint8_t b8(float x) { return uint8_t(sat(x) * 255 + .5f); }
Textures bakeTextures() {
    Textures t; t.noise.resize(256 * 256 * 4); t.leaf.resize(256 * 256 * 4); t.ground.resize(size_t(TEX) * TEX * TEX_LAYERS * 4);
    std::vector<std::thread> th;
    for (int l = 0; l < TEX_LAYERS; l++) th.emplace_back([&, l] {
        std::vector<vec2> h(size_t(TEX) * TEX);
        for (int y = 0; y < TEX; y++) for (int x = 0; x < TEX; x++) h[size_t(y * TEX + x)] = layer(l, (x + .5f) / TEX, (y + .5f) / TEX);
        const float K = l == 3 || l == 4 ? 7.f : l == 2 ? 6.f : 5.f; uint8_t* o = &t.ground[size_t(l) * TEX * TEX * 4];
        for (int y = 0; y < TEX; y++) for (int x = 0; x < TEX; x++) {
            auto H = [&](int a, int b) { return h[size_t(((b + TEX) % TEX) * TEX + (a + TEX) % TEX)].x; };
            float dx = (H(x - 1, y) - H(x + 1, y)) * K, dy = (H(x, y - 1) - H(x, y + 1)) * K, L = sqrtf(1 + dx * dx + dy * dy); vec2 c = h[size_t(y * TEX + x)]; uint8_t* p = &o[(y * TEX + x) * 4];
            p[0] = b8(c.x); p[1] = b8(dx / L * .5f + .5f); p[2] = b8(dy / L * .5f + .5f); p[3] = b8(c.y);
        }
    });
    th.emplace_back([&] { for (int y = 0; y < 256; y++) for (int x = 0; x < 256; x++) { float u = x / 256.f, v = y / 256.f; uint8_t* p = &t.noise[size_t(y * 256 + x) * 4]; auto s = [](float q) { return b8((q - .5f) * 1.5f + .5f); }; p[0] = s(fbm(u * 6, v * 6, 5, 6, 101)); p[1] = s(fbm(u * 12, v * 12, 4, 12, 111)); p[2] = s(fbm(u * 24, v * 24, 3, 24, 121)); p[3] = b8(hashf(x, y, 5)); } });
    th.emplace_back([&] { // a painted cluster of broad leaves
        std::vector<float> A(256 * 256, 0), S(256 * 256, 0), D(256 * 256, 0); Rng r(5);
        for (int k = 0; k < 46; k++) {
            float a = r.f(0, TAU), R = 88 * sqrtf(r.f()) * (k < 14 ? 1.05f : .85f), cx = 128 + cosf(a) * R, cy = 128 + sinf(a) * R, dir = a + r.f(-.7f, .7f), L = r.f(24, 38), W = L * r.f(.42f, .56f), sh = r.f(.45f, 1) * mix(.7f, 1, k / 46.f);
            for (int y = std::max(0, int(cy - L - 2)); y < std::min(256, int(cy + L + 2)); y++) for (int x = std::max(0, int(cx - L - 2)); x < std::min(256, int(cx + L + 2)); x++) {
                float dx = x - cx, dy = y - cy, u = (dx * cosf(dir) + dy * sinf(dir)) / L, v = (-dx * sinf(dir) + dy * cosf(dir)) / W; float w = sqrtf(std::max(0.f, 1 - u * u)) * (1 - .35f * u); float e = w - fabsf(v); if (e <= 0 || fabsf(u) > 1) continue;
                size_t i = size_t(y * 256 + x); A[i] = std::max(A[i], sat(e * 9)); if (e > .06f) { S[i] = sh * (.80f + .20f * sat(v * 2 + .5f)) * (fabsf(v) < .06f ? .84f : 1); D[i] = float(k) / 46; } else S[i] *= .7f; } }
        for (int i = 0; i < 65536; i++) { uint8_t* p = &t.leaf[size_t(i) * 4]; p[0] = b8(S[size_t(i)]); p[1] = b8(D[size_t(i)]); p[2] = 128; p[3] = b8(A[size_t(i)]); }
    });
    for (auto& x : th) x.join();
    return t;
}
