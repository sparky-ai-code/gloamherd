#include "builder.h"
Mesh g_mesh[MESHES];
namespace {
void tree(MeshId id, int seed, bool wide, bool lod, vec3 bark = BARK) {
    Builder b(g_mesh[id], uint32_t(seed));
    int seg = lod ? 5 : 9;
    vec3 top{.5f, 3.3f, .15f};
    b.mt(M_BARK).col(bark); b.wind = .1f;
    b.tube(bend({0, -.4f, 0}, {-.45f, 1.7f, .1f}, top, lod ? 3 : 8), [](float t) { return .46f * (1 - t) * (1 - t) + .19f + .32f * powf(1 - t, 9); }, seg, .6f);
    struct Clump { vec3 o, r; };
    std::vector<Clump> cl;
    if (wide) cl = {{{.4f, 4.9f, 0}, {1.7f, .95f, 1.7f}}, {{2.0f, 4.2f, .5f}, {1.35f, .75f, 1.3f}}, {{-1.5f, 4.35f, .7f}, {1.35f, .75f, 1.3f}}, {{.2f, 4.25f, -1.7f}, {1.35f, .75f, 1.3f}}, {{.5f, 4.15f, 1.75f}, {1.25f, .7f, 1.2f}}};
    else cl = {{{.4f, 5.4f, 0}, {1.4f, 1.25f, 1.4f}}, {{1.45f, 4.3f, .4f}, {1.15f, .95f, 1.15f}}, {{-.95f, 4.4f, .5f}, {1.2f, .95f, 1.15f}}, {{.3f, 4.3f, -1.2f}, {1.15f, .9f, 1.15f}}};
    if (!lod) for (size_t k = 1; k < cl.size(); k++) b.tube(bend(mix(vec3{.1f, 1.9f, .05f}, top, .3f * k / cl.size() + .3f), mix(top, cl[k].o, .5f) + vec3{0, -.5f, 0}, cl[k].o, 4), [](float t) { return mix(.17f, .05f, t); }, 5, .6f);
    b.mt(M_LEAF).col({1, 1, 1});
    for (auto& c : cl) b.canopy(c.o, c.r, lod ? 13 : 46, lod ? .95f : .56f, {.3f, 4.1f, 0});
}
void shroom(MeshId id, float capR, float capH, float stemH, vec3 top, int seed) {
    Builder b(g_mesh[id], uint32_t(seed));
    b.mt(M_BARK).col({.10f, .09f, .15f});
    b.tube(bend({0, -.4f, 0}, {.35f, stemH * .5f, .1f}, {0, stemH, 0}, 9), [](float t) { return .42f + .45f * powf(1 - t, 4) + .12f * powf(t, 6); }, 12, .5f);
    b.mt(M_MATTE).col({.12f, .10f, .20f}); // ragged skirt
    for (int k = 0; k < 13; k++) { float a = k * TAU / 13; b.blade({cosf(a) * .42f, stemH - .7f, sinf(a) * .42f}, {cosf(a), -.4f, sinf(a)}, {-sinf(a), 0, cosf(a)}, .85f, .2f, .6f, 3, .3f, .1f); }
    std::vector<vec2> cap; for (int i = 0; i <= 9; i++) { float t = i / 9.f; cap.push_back({capR * cosf(t * PI / 2) + .001f, stemH + capH * powf(sinf(t * PI / 2), .85f)}); }
    b.mt(M_MATTE).col(top); b.ex = 1; b.ao = 1;
    b.lathe(cap, 26, [&](vec3 q, float an) { q.y += .16f * sinf(an * 3 + seed) * q.x / capR + .10f * cosf(an * 2) * hypotf(q.x, q.z) / capR; return q; });
    b.ex = 0;
    std::vector<vec2> gill; for (int i = 0; i <= 6; i++) { float t = i / 6.f; gill.push_back({mix(.4f, capR, t), stemH + mix(.25f, 0.f, t) - .55f * sinf(t * PI) * .8f}); }
    std::reverse(gill.begin(), gill.end());
    b.mt(M_GLOW).col({1, 1, 1}, .80f);
    size_t v0 = b.m.v.size();
    b.lathe(gill, 26, [&](vec3 q, float an) { q.y += .16f * sinf(an * 3 + seed) * q.x / capR + .10f * cosf(an * 2) * hypotf(q.x, q.z) / capR; return q; });
    for (size_t k = v0; k < b.m.v.size(); k++) if (b.m.v[k].n.y > 0) b.m.v[k].n = -b.m.v[k].n;
    b.wind = .5f;
    for (int k = 0; k < 15; k++) { float a = k * TAU / 15 + b.r.f(0, .3f), R = capR * b.r.f(.55f, .95f), L = b.r.f(.5f, 1.6f); vec3 p{cosf(a) * R, stemH - .15f, sinf(a) * R};
        b.col({1, 1, 1}, .22f); b.tube({p, p + vec3{0, -L * .5f, 0}, p + vec3{0, -L, 0}}, [](float) { return .013f; }, 3); b.col({1, 1, 1}, .95f); b.ball(p + vec3{0, -L, 0}, {.06f, .08f, .06f}, 6, 4); }
}
void ling(int s) {
    Builder b(g_mesh[ME_LING0 + s], uint32_t(50 + s));
    const SpeciesDef& d = SP[s];
    b.mt(M_FACE).col(d.color);
    auto body = [&](std::vector<vec2> k, auto fn) { b.lathe(profile(k, 22), 30, fn, true); };
    auto none = [](vec3 q, float) { return q; };
    switch (s) {
    case 0: // teardrop with a sprout
        body({{0, 0}, {.40f, .0f}, {.60f, .14f}, {.57f, .42f}, {.36f, .74f}, {.13f, 1.0f}, {0, 1.12f}}, none);
        b.mt(M_MATTE).col({.10f, .17f, .05f}); b.tube(bend({0, 1.08f, 0}, {.02f, 1.25f, 0}, {.10f, 1.34f, 0}, 4), [](float) { return .018f; }, 5);
        b.col({.17f, .33f, .09f}); b.blade({.09f, 1.32f, 0}, {1, .5f, .2f}, {0, 0, 1}, .30f, .085f, .7f); b.blade({.07f, 1.31f, 0}, {-1, .55f, -.1f}, {0, 0, 1}, .24f, .07f, .7f);
        break;
    case 1: // squat, petal collar and bud
        body({{0, 0}, {.46f, 0}, {.68f, .16f}, {.63f, .42f}, {.42f, .66f}, {.20f, .76f}, {0, .80f}}, none);
        b.mt(M_MATTE);
        for (int k = 0; k < 9; k++) { float a = k * TAU / 9; b.col(k % 2 ? vec3{.74f, .52f, .58f} : vec3{.66f, .38f, .50f}); b.blade({sinf(a) * .22f, .70f, cosf(a) * .22f}, {sinf(a), .28f, cosf(a)}, {cosf(a), 0, -sinf(a)}, .40f, .17f, .85f, 6, .55f, .15f); }
        b.mt(M_SKIN).col({.60f, .15f, .30f}); b.lathe(profile({{.23f, .70f}, {.24f, .82f}, {.12f, .98f}, {0, 1.10f}}, 8), 14);
        b.mt(M_GLOW).col({.85f, .60f, .16f}, .12f); for (int k = 0; k < 9; k++) { float a = (k + .5f) * TAU / 9; b.ball({sinf(a) * .25f, .80f, cosf(a) * .25f}, {.03f, .03f, .03f}, 6, 4); }
        break;
    case 2: { // sand pear with a striped spiral shell hat
        body({{0, 0}, {.50f, 0}, {.72f, .13f}, {.64f, .38f}, {.42f, .62f}, {.25f, .78f}, {0, .86f}}, none);
        b.mt(M_STRIPE).col(CREAM); std::vector<vec3> p; const int n = 40;
        for (int i = 0; i <= n; i++) { float t = float(i) / n, a = t * TAU * 2.3f, R = .26f * (1 - t) + .02f; p.push_back({(t - .3f) * .34f, .92f + sinf(a) * R, cosf(a) * R}); }
        b.tube(p, [](float t) { return .17f * (1 - t) + .02f; }, 10, 4.2f);
        break; }
    case 3: { // crystal back
        body({{0, 0}, {.46f, 0}, {.64f, .17f}, {.60f, .46f}, {.40f, .74f}, {.18f, .88f}, {0, .92f}}, none);
        b.mt(M_CRYSTAL).col({.55f, .24f, .92f}, .35f);
        const vec4 c[] = {{0, .86f, -.04f, .50f}, {.22f, .72f, -.10f, .36f}, {-.22f, .72f, -.10f, .34f}, {.10f, .62f, -.36f, .34f}, {-.14f, .60f, -.38f, .30f}, {0, .40f, -.54f, .28f}};
        for (vec4 q : c) { mat4 T0 = b.T; vec3 up = norm(vec3{q.x * 1.6f, .75f, q.z * 1.4f}); b.T = translate({q.x, q.y - .06f, q.z}) * rotZ(-atan2f(up.x, up.y)) * rotX(atan2f(up.z, hypotf(up.x, up.y)));
            b.lathe({{.001f, 0}, {.075f, .02f}, {.095f, q.w * .62f}, {.001f, q.w}}, 6); b.T = T0; }
        break; }
    case 4: // flame with coal feet
        body({{0, 0}, {.42f, 0}, {.60f, .14f}, {.58f, .40f}, {.40f, .72f}, {.20f, 1.02f}, {0, 1.34f}}, [](vec3 q, float) { float t = sat((q.y - .55f) / .8f); q.x += t * t * .22f; q.z -= t * t * .10f; return q; });
        b.mt(M_ROCK).col({.09f, .05f, .04f}); for (int k = 0; k < 11; k++) { float a = k * TAU / 11 + .28f; b.ball({sinf(a) * .57f, .07f, cosf(a) * .57f}, {.085f, .075f, .06f}, 7, 5); }
        b.mt(M_GLOW).col({1.f, .48f, .08f}, .55f); b.blade({.02f, .95f, .22f}, {.1f, 1, .3f}, {1, 0, 0}, .26f, .07f, 0); b.blade({-.22f, .84f, .02f}, {-.4f, 1, 0}, {0, 0, 1}, .24f, .065f, 0);
        break;
    case 5: // moth: bell body, fur collar, wings
        body({{0, .02f}, {.40f, 0}, {.56f, .16f}, {.60f, .42f}, {.50f, .68f}, {.30f, .84f}, {0, .90f}}, [](vec3 q, float a) { if (q.y < .1f) q.y += .05f * sinf(a * 8); return q; });
        b.mt(M_MATTE).col({.27f, .22f, .40f}); for (int k = 0; k < 18; k++) { float a = k * TAU / 18; b.ball({sinf(a) * .47f, .70f + .02f * (k % 2), cosf(a) * .47f}, {.10f, .085f, .10f}, 7, 5); }
        for (float sx : {-1.f, 1.f}) {
            b.mt(M_MATTE).col({.30f, .16f, .42f}); b.blade({sx * .50f, .52f, -.1f}, {sx, .55f, -.35f}, {.35f * sx, -1, 0}, .72f, .27f, .1f, 6, .6f, .9f); b.col({.42f, .22f, .34f}); b.blade({sx * .50f, .38f, -.1f}, {sx, -.25f, -.35f}, {.1f, 1, 0}, .50f, .20f, .15f, 6, .6f, .9f);
            b.mt(M_GLOW).col({1.f, .55f, .18f}, .5f); b.ball({sx * .97f, .84f, -.27f}, {.075f, .075f, .03f}, 8, 5); b.ball({sx * .86f, .30f, -.24f}, {.05f, .05f, .03f}, 8, 5);
            b.mt(M_MATTE).col({.27f, .22f, .40f}); b.tube(bend({sx * .13f, .85f, .1f}, {sx * .16f, 1.1f, .14f}, {sx * .34f, 1.24f, .2f}, 5), [](float t) { return .022f * (1.3f - t); }, 5);
            b.mt(M_GLOW).col({.4f, .75f, 1.f}, .7f); b.ball({sx * .35f, 1.25f, .2f}, {.045f, .045f, .045f}, 7, 5);
        }
        break;
    case 6: // cloud
        body({{0, .02f}, {.42f, 0}, {.64f, .16f}, {.60f, .44f}, {.40f, .70f}, {.20f, .82f}, {0, .86f}}, none);
        b.mt(M_SKIN).col(d.color * 1.08f);
        for (int k = 0; k < 13; k++) { float a = k * TAU / 13; b.ball({sinf(a) * .52f, .10f, cosf(a) * .52f}, {.17f, .13f, .17f}, 9, 6); }
        b.ball({0, .88f, 0}, {.20f, .17f, .20f}, 12, 8); b.ball({.17f, .78f, -.04f}, {.15f, .13f, .15f}); b.ball({-.17f, .79f, -.02f}, {.15f, .13f, .15f}); b.ball({.03f, 1.05f, -.02f}, {.10f, .09f, .10f});
        for (int k = 0; k < 5; k++) { float a = PI + (k - 2) * .5f; b.ball({sinf(a) * .46f, .46f, cosf(a) * .46f}, {.20f, .18f, .16f}, 9, 6); }
        break;
    case BOINGLING: // egg on a spring, with bunny ears
        body({{0, .20f}, {.36f, .20f}, {.55f, .31f}, {.54f, .56f}, {.36f, .82f}, {.15f, .97f}, {0, 1.0f}}, none);
        { b.mt(M_BRASS).col({.62f, .50f, .22f}); std::vector<vec3> p; for (int i = 0; i <= 44; i++) { float t = i / 44.f, a = t * TAU * 3; p.push_back({cosf(a) * (.36f - .06f * t), .03f + t * .22f, sinf(a) * (.36f - .06f * t)}); } b.tube(p, [](float) { return .038f; }, 6); }
        for (float sx : {-1.f, 1.f}) {
            b.mt(M_SKIN).col(d.color); b.tube(bend({sx * .15f, .84f, 0}, {sx * .20f, 1.25f, -.04f}, {sx * .36f, 1.62f, -.02f}, 9), [](float t) { return .10f * sqrtf(std::max(.05f, 1 - powf(fabsf(t * 1.5f - .7f), 2.2f))); }, 10);
            b.col({.80f, .52f, .50f}); b.tube(bend({sx * .165f, .96f, .055f}, {sx * .21f, 1.25f, .03f}, {sx * .33f, 1.50f, .05f}, 7), [](float t) { return .055f * sqrtf(std::max(.04f, 1 - powf(fabsf(t * 2 - 1), 2.f))); }, 8);
            b.col(d.color * .8f); b.ball({sx * .26f, .06f, .24f}, {.17f, .075f, .27f}, 12, 7);
        }
        break;
    case MUNCHLING: // wide, chubby cheeks, a big belly and a bib
        body({{0, 0}, {.56f, 0}, {.84f, .15f}, {.82f, .40f}, {.56f, .70f}, {.28f, .84f}, {0, .88f}}, none);
        b.mt(M_SKIN).col({.93f, .76f, .58f}); b.ball({0, .12f, .56f}, {.40f, .15f, .29f}, 16, 9);
        b.col(d.color * 1.1f); for (float sx : {-1.f, 1.f}) { b.ball({sx * .62f, .36f, .44f}, {.20f, .17f, .17f}, 12, 8); b.ball({sx * .40f, .80f, 0}, {.15f, .16f, .09f}, 10, 7); b.ball({sx * .84f, .30f, .06f}, {.13f, .10f, .16f}, 9, 6); }
        b.mt(M_MATTE).col({.36f, .15f, .08f}); for (int k = 0; k < 3; k++) b.blade({0, .86f, 0}, {(k - 1) * .7f, 1, .1f}, {0, 0, 1}, .26f, .06f, .5f);
        b.mt(M_FRUIT).col({.86f, .13f, .10f}); b.ball({.05f, .93f, .10f}, {.11f, .10f, .11f}, 12, 8);
        break;
    case PEBBLING: // a mossy rock with a daisy
        body({{0, -.02f}, {.62f, -.02f}, {.76f, .14f}, {.70f, .46f}, {.46f, .74f}, {.22f, .84f}, {0, .86f}}, [](vec3 q, float a) { float k = 1 + .055f * sinf(a * 5 + q.y * 7) + .04f * sinf(a * 9 - q.y * 11); if (fabsf(a) < .9f) k = mix(1.f, k, sat(fabsf(a) / .9f)); return vec3{q.x * k, q.y, q.z * k}; });
        b.mt(M_ROCK).col({.33f, .35f, .33f}); for (int k = 0; k < 7; k++) { float a = 1.1f + k * .68f; b.ball({sinf(a) * .74f, .06f, cosf(a) * .74f}, {.17f, .13f, .16f}, 7, 5); }
        b.mt(M_MATTE).col({.17f, .33f, .08f}); b.lathe(profile({{.50f, .66f}, {.44f, .80f}, {.24f, .90f}, {0, .93f}}, 8), 18, [](vec3 q, float a) { q.y += .05f * sinf(a * 6); return q; }); for (int k = 0; k < 12; k++) { float a = k * TAU / 12; b.col(k % 2 ? vec3{.20f, .38f, .09f} : vec3{.14f, .29f, .07f}); b.ball({sinf(a) * .44f, .72f + .04f * (k % 3), cosf(a) * .44f}, {.13f, .08f, .13f}, 7, 5); }
        b.col({.18f, .36f, .09f}); b.tube(bend({.14f, .88f, 0}, {.18f, 1.05f, 0}, {.24f, 1.18f, .04f}, 4), [](float) { return .018f; }, 5);
        for (int k = 0; k < 8; k++) { float a = k * TAU / 8; b.col({.92f, .90f, .84f}); b.blade({.24f, 1.18f, .05f}, {cosf(a), sinf(a) * .8f + .25f, .35f}, {-sinf(a), cosf(a), .2f}, .15f, .05f, 0, 3); } b.mt(M_FRUIT).col({.92f, .62f, .08f}); b.ball({.24f, 1.18f, .07f}, {.05f, .05f, .04f}, 8, 6);
        break;
    case GRUMPLING: // horns, heavy brows, spikes down the back
        body({{0, 0}, {.52f, 0}, {.72f, .15f}, {.68f, .44f}, {.46f, .70f}, {.24f, .80f}, {0, .84f}}, none);
        for (float sx : {-1.f, 1.f}) {
            b.mt(M_FRUIT).col({.86f, .78f, .60f}); b.tube(bend({sx * .34f, .68f, .04f}, {sx * .66f, .80f, .10f}, {sx * .58f, 1.16f, .20f}, 8), [](float t) { return .125f * (1 - t) + .012f; }, 10);
            b.mt(M_MATTE).col({.10f, .02f, .03f}); b.rod({sx * .07f, .555f, .605f}, {sx * .35f, .70f, .47f}, .045f, .062f, 8);
            b.mt(M_FRUIT).col({.92f, .88f, .80f}); b.tube({{sx * .085f, .33f, .665f}, {sx * .085f, .385f, .675f}, {sx * .083f, .43f, .665f}}, [](float t) { return .034f * (1 - t) + .004f; }, 6);
            b.mt(M_SKIN).col(d.color * .75f); b.ball({sx * .32f, .05f, .40f}, {.19f, .09f, .24f}, 10, 6);
        }
        b.mt(M_FRUIT).col({.26f, .04f, .05f}); for (int k = 0; k < 5; k++) { float t = k / 4.f; vec3 r{0, .84f - .50f * t * t, -.10f - .52f * t}; b.tube({r, r + vec3{0, .11f - .03f * t, -.07f}, r + vec3{0, .25f - .12f * t, -.14f - .07f * t}}, [](float u) { return .095f * (1 - u) + .006f; }, 8); }
        break;
    case ZOOMLING: { // leans into the wind, goggles up, scarf flying
        auto lean = [](vec3 q, float) { float t = sat((q.y - .35f) / .8f); q.z -= t * t * .40f; return q; };
        body({{0, .06f}, {.38f, .05f}, {.58f, .18f}, {.56f, .42f}, {.38f, .70f}, {.18f, .90f}, {0, .98f}}, lean);
        b.mt(M_MATTE).col({.93f, .92f, .86f}); for (float sx : {-1.f, 1.f}) for (int k = 0; k < 2; k++) b.blade({sx * (.54f - .1f * k), .40f + .24f * k, -.10f - .10f * k}, {sx * .30f, .30f, -1}, {0, 1, 0}, .56f, .10f, .1f, 5, .3f);
        b.mt(M_MATTE).col({.90f, .22f, .10f}); b.torus({0, .13f, 0}, {0, 1, 0}, .52f, .072f, 26, 7); b.blade({.10f, .16f, -.50f}, {.35f, .25f, -1}, {1, 0, 0}, .72f, .12f, .12f, 6, .5f, .9f); b.blade({-.06f, .16f, -.50f}, {-.2f, .42f, -1}, {1, 0, 0}, .58f, .11f, .12f, 6, .5f, .9f);
        b.mt(M_BRASS).col({.30f, .22f, .14f}); b.torus({0, .70f, -.09f}, {0, .93f, .37f}, .375f, .035f, 24, 5); for (float sx : {-1.f, 1.f}) { b.mt(M_BRASS).col({.62f, .46f, .18f}); b.torus({sx * .155f, .735f, .275f}, norm(vec3{sx * .25f, .45f, 1}), .11f, .032f, 16, 6); b.mt(M_FRUIT).col({.55f, .85f, .95f}); b.ball({sx * .155f, .735f, .275f}, {.10f, .09f, .05f}, 10, 7); b.mt(M_SKIN).col({.95f, .55f, .12f}); b.ball({sx * .24f, .05f, .22f}, {.15f, .07f, .25f}, 10, 6); }
        break; }
    case MAGLING: // horseshoe magnet hat, bolts at the sides
        body({{0, 0}, {.48f, 0}, {.67f, .15f}, {.63f, .42f}, {.46f, .68f}, {.26f, .80f}, {0, .84f}}, none);
        { b.mt(M_FRUIT).col({.86f, .08f, .08f}); std::vector<vec3> p; for (int i = 0; i <= 18; i++) { float a = PI + i * PI / 18; p.push_back({cosf(a) * .30f, 1.16f + sinf(a) * .30f, 0}); } p.insert(p.begin(), {-.30f, 1.30f, 0}); p.push_back({.30f, 1.30f, 0}); b.tube(p, [](float) { return .105f; }, 12); }
        b.mt(M_FRUIT).col({.90f, .90f, .92f}); for (float sx : {-1.f, 1.f}) { b.rod({sx * .30f, 1.29f, 0}, {sx * .30f, 1.47f, 0}, .108f, .108f, 12); b.ball({sx * .30f, 1.47f, 0}, {.107f, .03f, .107f}, 12, 5); }
        b.mt(M_BRASS).col({.46f, .48f, .54f}); for (float sx : {-1.f, 1.f}) { b.rod({sx * .58f, .30f, 0}, {sx * .80f, .30f, 0}, .10f, .10f, 6); b.rod({sx * .79f, .30f, 0}, {sx * .87f, .30f, 0}, .15f, .15f, 6); }
        b.torus({0, .10f, 0}, {0, 1, 0}, .655f, .045f, 28, 6); for (int k = 0; k < 9; k++) { float a = (k + .5f) * TAU / 9; b.ball({sinf(a) * .70f, .10f, cosf(a) * .70f}, {.04f, .04f, .04f}, 7, 5); }
        break;
    case ZAPLING: { // round spark with zigzag ears and tail
        body({{0, .02f}, {.36f, .02f}, {.60f, .18f}, {.62f, .44f}, {.44f, .72f}, {.22f, .84f}, {0, .88f}}, none);
        auto zig = [&](std::vector<vec3> k, float r) { std::vector<vec3> p; for (size_t i = 0; i + 1 < k.size(); i++) for (int j = 0; j < 4; j++) p.push_back(mix(k[i], k[i + 1], j / 4.f)); p.push_back(k.back()); b.tube(p, [r](float t) { return r * (1 - t * .85f); }, 7); };
        for (float sx : {-1.f, 1.f}) { b.mt(M_GLOW).col({1.f, .86f, .20f}, .32f); zig({{sx * .26f, .76f, 0}, {sx * .46f, 1.02f, 0}, {sx * .30f, 1.12f, 0}, {sx * .56f, 1.46f, 0}}, .085f); b.mt(M_MATTE).col({.24f, .16f, .06f}); b.torus({sx * .29f, .80f, 0}, norm(vec3{sx * .6f, 1, 0}), .09f, .03f, 12, 5); b.mt(M_SKIN).col({.98f, .55f, .10f}); b.ball({sx * .46f, .30f, .36f}, {.10f, .085f, .06f}, 9, 6); }
        b.mt(M_GLOW).col({1.f, .86f, .20f}, .32f); zig({{0, .22f, -.52f}, {.12f, .50f, -.74f}, {-.10f, .54f, -.86f}, {.12f, .98f, -1.06f}}, .10f);
        b.mt(M_MATTE).col({.24f, .16f, .06f}); for (int k = 0; k < 3; k++) b.blade({0, .82f - .20f * k, -.24f - .16f * k}, {0, .35f, -1}, {1, 0, 0}, .20f, .15f, .2f, 4);
        break; }
    case LUMLING: { // carries its own lantern on a stalk
        body({{0, .02f}, {.40f, 0}, {.60f, .15f}, {.60f, .42f}, {.44f, .70f}, {.22f, .84f}, {0, .88f}}, [](vec3 q, float a) { if (q.y < .1f) q.y += .06f * sinf(a * 6); return q; });
        b.mt(M_SKIN).col(d.color * .8f); b.tube(bend({0, .82f, -.06f}, {-.02f, 1.62f, -.10f}, {0, 1.34f, .52f}, 12), [](float t) { return .055f - .025f * t; }, 8);
        b.mt(M_BRASS).col({.55f, .40f, .16f}); b.torus({0, 1.27f, .52f}, {0, 1, 0}, .10f, .025f, 14, 5); b.mt(M_GLOW).col({1.f, .80f, .32f}, .60f); b.ball({0, 1.13f, .52f}, {.16f, .17f, .16f}, 14, 9);
        for (float sx : {-1.f, 1.f}) { b.mt(M_MATTE).col({.52f, .60f, .54f}); b.blade({sx * .54f, .46f, -.06f}, {sx, .35f, -.45f}, {0, 1, 0}, .52f, .20f, .25f, 6, .55f, .8f); b.blade({sx * .16f, .80f, -.1f}, {sx * .8f, 1, -.2f}, {0, .3f, 1}, .34f, .08f, .5f, 5); }
        b.mt(M_GLOW).col({1.f, .86f, .45f}, .40f); for (int k = 0; k < 7; k++) { float a = 1.25f + k * .63f; b.ball({sinf(a) * .575f, .20f + .16f * (k % 2), cosf(a) * .575f}, {.05f, .05f, .05f}, 8, 5); }
        break; }
    case COMETLING: // midnight blue, gold ring and crown, a tail of light
        body({{0, .02f}, {.40f, .02f}, {.62f, .17f}, {.63f, .43f}, {.46f, .71f}, {.23f, .84f}, {0, .88f}}, none);
        b.mt(M_BRASS).col({.86f, .60f, .18f}); { vec3 ax = norm(vec3{.34f, 1, -.12f}); b.torus({0, .28f, 0}, ax, .96f, .050f, 44, 7); b.torus({0, .28f, 0}, ax, 1.10f, .024f, 44, 5); }
        for (int k = 0; k < 6; k++) { float a = k * TAU / 6; vec3 r{sinf(a) * .25f, .80f, cosf(a) * .25f}; b.mt(M_BRASS).col({.86f, .60f, .18f}); b.tube({r, r + vec3{sinf(a) * .04f, .13f, cosf(a) * .04f}, r + vec3{sinf(a) * .09f, .28f, cosf(a) * .09f}}, [](float t) { return .062f * (1 - t) + .008f; }, 7); b.mt(M_GLOW).col({1.f, .66f, .95f}, .5f); b.ball(r + vec3{sinf(a) * .095f, .31f, cosf(a) * .095f}, {.042f, .042f, .042f}, 8, 5); }
        b.mt(M_BRASS).col({.86f, .60f, .18f}); b.torus({0, .80f, 0}, {0, 1, 0}, .265f, .045f, 22, 6);
        for (int k = 0; k < 5; k++) { float x = (k - 2) * .16f; b.mt(M_GLOW).col(k % 2 ? vec3{.55f, .70f, 1.f} : vec3{1.f, .60f, .95f}, .28f); b.blade({x, .34f + .05f * (k % 2), -.52f}, {x * 1.4f, .24f, -1}, {1, .2f, 0}, 1.05f - .13f * fabsf(k - 2.f), .10f, .06f, 6, .25f, .8f); }
        b.mt(M_GLOW).col({1.f, .92f, .70f}, .45f); for (int k = 0; k < 14; k++) { float a = .95f + k * .335f, y = .18f + .5f * hashf(k, 3); float R = y > .45f ? .62f - (y - .45f) * .75f : .625f; b.ball({sinf(a) * R, y, cosf(a) * R}, {.024f, .024f, .024f}, 6, 4); }
        break;
    case PUFFLING: // round, spiky, small fins
        body({{0, 0}, {.42f, .01f}, {.66f, .18f}, {.68f, .42f}, {.50f, .70f}, {.24f, .84f}, {0, .87f}}, none);
        b.mt(M_SKIN).col({.93f, .90f, .80f}); b.ball({0, .12f, .42f}, {.36f, .15f, .26f}, 14, 8);
        b.mt(M_FRUIT).col({.95f, .84f, .52f}); for (int j = 0; j < 4; j++) for (int k = 0; k < 11; k++) { float a = (k + .5f * (j & 1)) * TAU / 11, y = .22f + j * .18f, R = (j < 2 ? .67f : j == 2 ? .57f : .36f); if (j < 3 && fabsf(wrapAngle(a)) < .85f) continue; vec3 o{sinf(a) * R, y, cosf(a) * R}, n = norm(vec3{sinf(a), (y - .34f) * 1.6f, cosf(a)}); b.tube({o - n * .03f, o + n * .07f, o + n * .17f}, [](float t) { return .045f * (1 - t) + .004f; }, 6); }
        b.mt(M_MATTE); for (float sx : {-1.f, 1.f}) { b.col({.95f, .58f, .16f}); b.blade({sx * .62f, .32f, .06f}, {sx, .15f, -.25f}, {0, 1, .1f}, .40f, .20f, .1f, 5, .6f, .8f); } b.blade({0, .34f, -.62f}, {0, .3f, -1}, {0, 1, .3f}, .44f, .24f, 0, 5, .7f, .8f); b.blade({0, .82f, -.05f}, {0, 1, -.6f}, {0, .5f, 1}, .36f, .15f, 0, 5, .5f);
        break;
    case MIMLING: { // jester hat in two colours, ruff collar
        body({{0, 0}, {.46f, 0}, {.64f, .15f}, {.60f, .42f}, {.42f, .70f}, {.24f, .82f}, {0, .86f}}, none);
        const vec3 h1{.50f, .16f, .72f}, h2{.12f, .56f, .58f}; b.mt(M_MATTE); for (int k = 0; k < 16; k++) { float a = k * TAU / 16; b.col(k % 2 ? vec3{.95f, .92f, .86f} : k % 4 ? h1 : h2); b.blade({sinf(a) * .55f, .10f, cosf(a) * .55f}, {sinf(a), -.15f, cosf(a)}, {cosf(a), 0, -sinf(a)}, .26f, .13f, .2f, 4, .6f); }
        b.mt(M_SKIN).col(h1); b.lathe(profile({{.43f, .655f}, {.42f, .74f}, {.27f, .86f}, {0, .92f}}, 8), 20);
        for (int k = 0; k < 3; k++) { float a = k == 0 ? -1.35f : k == 1 ? 1.35f : PI; vec3 o{sinf(a), 0, cosf(a)}, tip = o * .74f + vec3{0, .86f, 0}; b.mt(M_SKIN).col(k == 1 ? h2 : k ? vec3{.90f, .60f, .16f} : h1); b.tube(bend(o * .14f + vec3{0, .80f, 0}, o * .46f + vec3{0, 1.36f, 0}, tip, 10), [](float t) { return .19f * (1 - t * .8f); }, 11); b.mt(M_BRASS).col({.86f, .62f, .20f}); b.ball(tip + vec3{0, -.05f, 0}, {.075f, .075f, .075f}, 10, 7); }
        b.mt(M_BRASS).col({.86f, .62f, .20f}); b.torus({0, .665f, 0}, {0, 1, 0}, .435f, .035f, 26, 6);
        break; }
    default: // digger: miner's helmet with a lamp, big claws
        body({{0, 0}, {.52f, 0}, {.70f, .14f}, {.66f, .42f}, {.48f, .68f}, {.26f, .82f}, {0, .86f}}, none);
        b.mt(M_BRASS).col({.78f, .56f, .12f}); b.lathe(profile({{.56f, .625f}, {.57f, .67f}, {.47f, .69f}, {.44f, .84f}, {.26f, .98f}, {0, 1.02f}}, 14), 26); b.tube(bend({0, .74f, .44f}, {0, 1.12f, .10f}, {0, .74f, -.46f}, 9), [](float) { return .045f; }, 7);
        b.mt(M_BRASS).col({.35f, .30f, .26f}); b.rod({0, .82f, .36f}, {0, .84f, .52f}, .11f, .14f, 14); b.mt(M_GLOW).col({1.f, .88f, .52f}, .55f); b.ball({0, .84f, .52f}, {.115f, .115f, .05f}, 14, 7);
        b.mt(M_FRUIT).col({.90f, .42f, .44f}); b.ball({0, .405f, .665f}, {.075f, .055f, .05f}, 10, 7);
        for (float sx : {-1.f, 1.f}) { b.mt(M_SKIN).col(d.color * .8f); b.ball({sx * .66f, .20f, .22f}, {.17f, .13f, .17f}, 11, 7); b.mt(M_FRUIT).col({.90f, .85f, .72f}); for (int k = -1; k <= 1; k++) { vec3 o{sx * (.69f + k * .075f), .19f, .36f}; b.tube({o, o + vec3{0, -.03f, .11f}, o + vec3{0, -.10f, .21f}}, [](float t) { return .036f * (1 - t) + .004f; }, 6); } }
        b.mt(M_SKIN).col(d.color * .7f); b.tube(bend({0, .12f, -.60f}, {0, .10f, -.85f}, {.12f, .26f, -.98f}, 6), [](float t) { return .06f * (1 - t * .6f); }, 7);
    }
}
void shingles(Builder& b, float R, float y0, float y1, int rows, vec3 col, bool curl) {
    // Cone roof built from overlapping rounded tiles.
    for (int k = 0; k < rows; k++) {
        float t = float(k) / rows, rr = R * (1 - t) + .05f, y = mix(y0, y1, powf(t, curl ? 1.25f : 1.f)); int n = std::max(6, int(rr * 9));
        for (int i = 0; i < n; i++) {
            float a = (i + .5f * (k & 1)) * TAU / n; vec3 o{sinf(a), 0, cosf(a)}; float w = PI * rr / n * 1.12f;
            b.col(col * b.r.f(.78f, 1.15f));
            float slope = (y1 - y0) / R; vec3 dn = norm(vec3{o.x, -slope, o.z}); vec3 top = o * (rr - R / rows * .4f) + vec3{0, y + (y1 - y0) / rows * .9f, 0};
            b.blade(top, dn, {o.z, 0, -o.x}, hypotf(R / rows, (y1 - y0) / rows) * 2.1f, w, -.05f, 3, .8f, 0);
        }
    }
}
void buildings() {
    { // Cottage: round plank walls, tall crooked roof, warm windows.
        Builder b(g_mesh[ME_HOUSE], 5);
        b.mt(M_ROCK).col({.30f, .27f, .25f}); b.lathe({{4.3f, -.6f}, {4.3f, .45f}, {4.1f, .6f}, {0, .6f}}, 28);
        b.mt(M_WOOD).col(vec3{.40f, .29f, .19f}); b.lathe({{3.9f, .5f}, {3.95f, 2.f}, {3.8f, 3.6f}}, 28);
        b.mt(M_WOOD).col(WOOD * .75f); for (int i = 0; i < 10; i++) { float a = i * TAU / 10 + .31f; b.rod({sinf(a) * 4, .3f, cosf(a) * 4}, {sinf(a) * 3.9f, 3.7f, cosf(a) * 3.9f}, .16f, .13f, 7); }
        b.mt(M_MATTE); shingles(b, 5.3f, 3.1f, 8.6f, 13, {.22f, .12f, .22f}, true);
        b.mt(M_MATTE).col({.12f, .07f, .12f}); b.lathe({{4.9f, 3.35f}, {.1f, 8.7f}, {0, 9.4f}}, 20);
        b.mt(M_WOOD).col({.24f, .14f, .09f}); b.box({0, 1.75f, 3.9f}, {.85f, 1.25f, .16f}); b.ball({0, 3.0f, 3.86f}, {.85f, .55f, .19f}, 16, 8);
        b.mt(M_BRASS).col(BRASS); b.ball({.55f, 1.7f, 4.1f}, {.09f, .09f, .09f});
        b.mt(M_ROCK).col({.28f, .25f, .24f}); for (int k = 0; k < 3; k++) b.box({0, .42f - .2f * k, 4.4f + .4f * k}, {1.3f, .12f, .35f});
        for (float a : {-.75f, .75f, 2.2f, -2.2f}) { vec3 o{sinf(a) * 3.93f, 2.1f, cosf(a) * 3.93f}; b.mt(M_GLOW).col({1.f, .60f, .22f}, .34f); b.ball(o, {.55f, .62f, .55f}, 14, 8); b.mt(M_WOOD).col(WOOD * .6f); vec3 ax{sinf(a), 0, cosf(a)}; b.torus(o + ax * .22f, ax, .58f, .085f, 18, 6); b.rod(o + ax * .55f + vec3{0, -.5f, 0}, o + ax * .55f + vec3{0, .5f, 0}, .035f, .035f, 5); }
        b.mt(M_ROCK).col({.27f, .23f, .22f}); b.rod({2.3f, 4.5f, -1.2f}, {2.5f, 8.f, -1.3f}, .5f, .42f, 9);
    }
    for (int kind = 0; kind < 2; kind++) { // Market and workshop share the stall frame.
        Builder b(g_mesh[kind ? ME_WORKSHOP : ME_MARKET], 9);
        b.mt(M_WOOD).col(WOOD); for (float x : {-2.1f, 2.1f}) for (float z : {-1.2f, 1.2f}) b.rod({x, -.3f, z}, {x * .97f, z > 0 ? 2.7f : 3.3f, z}, .12f, .10f, 7);
        b.box({0, .55f, .9f}, {2.1f, .55f, .3f}); b.col(WOOD * 1.25f); b.box({0, 1.14f, .95f}, {2.35f, .07f, .5f});
        b.col(WOOD * .6f); b.box({0, 1.5f, -1.15f}, {2.f, 1.6f, .06f});
        vec3 c0 = kind ? vec3{.11f, .24f, .30f} : vec3{.45f, .13f, .13f}; // striped awning
        b.mt(M_MATTE); for (int i = 0; i < 9; i++) { float x = -2.5f + i * 5.f / 9, w = 5.f / 18; b.col(i % 2 ? CREAM * .85f : c0); mat4 T0 = b.T; b.T = translate({x + w, 3.03f, .12f}) * rotX(.235f); b.box({0, 0, 0}, {w, .05f, 1.65f}); b.T = T0; b.ball({x + w, 2.62f, 1.72f}, {w, .24f, .05f}, 8, 6); }
        if (!kind) {
            b.mt(M_BRASS).col(BRASS); b.lathe({{.18f, 1.2f}, {.22f, 1.35f}, {.62f, 1.85f}, {.68f, 1.9f}, {.60f, 1.88f}, {.16f, 1.38f}}, 20); // selling funnel
            b.mt(M_CRYSTAL); const vec3 g[] = {{.8f, .15f, .25f}, {.15f, .7f, .6f}, {.55f, .25f, .9f}}; for (int i = 0; i < 9; i++) b.col(g[i % 3], .1f), b.ball({-1.4f + .14f * (i % 5), 1.27f + .1f * (i / 5), .9f + .1f * (i % 2)}, {.09f, .1f, .09f}, 5, 3);
            b.mt(M_WOOD).col(WOOD * .8f); b.box({1.35f, 1.35f, .9f}, {.4f, .14f, .28f});
        } else {
            b.mt(M_BRASS).col({.20f, .20f, .22f}); b.box({1.1f, 1.38f, .95f}, {.34f, .1f, .16f}); b.box({1.1f, 1.27f, .95f}, {.18f, .08f, .14f});
            b.mt(M_BRASS).col(BRASS); b.torus({-1.f, 2.2f, -1.02f}, {0, 0, 1}, .42f, .08f, 22, 6); for (int i = 0; i < 10; i++) { float a = i * TAU / 10; b.box({-1.f + cosf(a) * .54f, 2.2f + sinf(a) * .54f, -1.02f}, {.06f, .06f, .05f}); }
            b.mt(M_GLASS + 0).col({.2f, .5f, .5f}); b.mt(M_FRUIT).col({.12f, .38f, .42f}); b.ball({-1.2f, 1.42f, .9f}, {.18f, .2f, .18f}); b.col({.45f, .2f, .4f}); b.ball({-.7f, 1.36f, 1.f}, {.13f, .15f, .13f});
            b.mt(M_WOOD).col(WOOD * .8f); b.rod({.3f, 1.25f, 1.1f}, {.8f, 1.3f, .7f}, .035f, .035f, 6); b.mt(M_BRASS).col({.22f, .22f, .24f}); b.box({.82f, 1.32f, .7f}, {.12f, .08f, .08f});
        }
        b.mt(M_GLOW).col({1.f, .62f, .24f}, .45f); b.ball({1.8f, 2.35f, 1.2f}, {.13f, .17f, .13f}, 9, 6); b.ball({-1.8f, 2.35f, 1.2f}, {.13f, .17f, .13f}, 9, 6);
    }
    { // Windmill
        Builder b(g_mesh[ME_MILL], 12);
        b.mt(M_ROCK).col({.42f, .37f, .31f}); b.lathe({{2.7f, -.8f}, {2.55f, .5f}, {2.1f, 4.5f}, {1.7f, 8.5f}}, 22);
        b.mt(M_WOOD).col(WOOD * .8f); b.torus({0, 8.4f, 0}, {0, 1, 0}, 1.8f, .16f, 22, 6); b.box({0, 1.2f, 2.35f}, {.6f, 1.1f, .2f}); b.rod({0, 8.6f, 0}, {0, 8.6f, 2.5f}, .17f, .15f, 8);
        b.mt(M_GLOW).col({1.f, .60f, .22f}, .32f); b.ball({0, 5.4f, 1.85f}, {.34f, .42f, .2f});
        b.mt(M_MATTE); shingles(b, 2.5f, 8.2f, 11.4f, 8, {.40f, .13f, .10f}, false); b.col({.18f, .07f, .06f}); b.lathe({{2.2f, 8.4f}, {.1f, 11.4f}, {0, 11.9f}}, 14);
    }
    { Builder b(g_mesh[ME_MILL_BLADES], 13);
        b.mt(M_BRASS).col(BRASS); b.ball({0, 0, .1f}, {.32f, .32f, .22f});
        for (int k = 0; k < 6; k++) { mat4 T0 = b.T; b.T = rotZ(k * TAU / 6); b.mt(M_WOOD).col(WOOD); b.rod({0, 0, 0}, {0, 4.6f, 0}, .09f, .05f, 6); b.mt(M_MATTE).col(k % 2 ? vec3{.50f, .16f, .12f} : CREAM * .9f); b.T = b.T * rotY(.32f); b.box({.52f, 2.8f, 0}, {.48f, 1.7f, .035f}); b.T = T0; }
    }
}
void props() {
    tree(ME_TREE_A, 21, true, false); tree(ME_TREE_B, 22, false, false); tree(ME_TREE_FAR, 23, true, true);
    { // Violet weeping tree
        Builder b(g_mesh[ME_VIOLET_TREE], 31); b.mt(M_BARK).col({.13f, .09f, .17f}); b.wind = .1f;
        vec3 top{-.3f, 4.6f, .2f}; b.tube(bend({0, -.4f, 0}, {.9f, 2.2f, -.2f}, top, 9), [](float t) { return .5f * (1 - t) * (1 - t) + .2f + .35f * powf(1 - t, 8); }, 9, .6f);
        for (int k = 0; k < 6; k++) { float a = k * TAU / 6 + .3f; vec3 e{top.x + cosf(a) * 1.9f, 4.7f + .4f * (k % 2), top.z + sinf(a) * 1.9f}; b.mt(M_BARK).col({.13f, .09f, .17f}); b.tube(bend(top + vec3{0, -.6f, 0}, mix(top, e, .5f) + vec3{0, .7f, 0}, e, 5), [](float t) { return mix(.16f, .05f, t); }, 5, .6f);
            b.mt(M_LEAF).col({1, 1, 1}); b.canopy(e, {1.15f, .6f, 1.15f}, 26, .52f, {top.x, 4.2f, top.z});
            for (int j = 0; j < 4; j++) { float q = a + (j - 1.5f) * .45f; vec3 s{top.x + cosf(q) * 2.6f, 4.5f, top.z + sinf(q) * 2.6f}; for (int l = 0; l < 4; l++) b.canopy(s + vec3{cosf(q) * .1f * l, -.55f * l, sinf(q) * .1f * l}, {.12f, .2f, .12f}, 2, .36f - .05f * l, {top.x, 4.2f, top.z}); } }
        b.canopy({top.x, 5.4f, top.z}, {1.5f, .75f, 1.5f}, 42, .56f, {top.x, 4.2f, top.z});
    }
    { // Palm
        Builder b(g_mesh[ME_PALM], 33); b.mt(M_BARK).col({.27f, .18f, .11f}); b.wind = .15f; vec3 top{1.3f, 6.f, .2f};
        b.tube(bend({0, -.5f, 0}, {-.2f, 3.4f, 0}, top, 16), [](float t) { return .2f + .17f * powf(1 - t, 3) + .035f * (int(t * 16) % 2); }, 9, .8f);
        b.mt(M_MATTE).col({1, 1, 1}); b.ex = 1;
        for (int k = 0; k < 11; k++) { float a = k * TAU / 11 + b.r.f(-.15f, .15f), el = k % 2 ? .75f : .25f; vec3 d = norm(vec3{cosf(a), el, sinf(a)}); b.blade(top, d, {-sinf(a), 0, cosf(a)}, 3.2f, .62f, .85f, 9, .4f, .9f); }
        b.ex = 0; b.mt(M_FRUIT).col({.24f, .14f, .08f}); for (int k = 0; k < 4; k++) b.ball(top + vec3{cosf(k * 1.6f) * .28f, -.25f, sinf(k * 1.6f) * .28f}, {.18f, .2f, .18f}, 8, 6);
    }
    { // Charred tree with ember cracks
        Builder b(g_mesh[ME_BURNT], 35); b.mt(M_BARK).col({.075f, .045f, .04f}); vec3 top{.3f, 4.2f, -.3f};
        b.tube(bend({0, -.4f, 0}, {-.6f, 2, .3f}, top, 9), [](float t) { return .4f * (1 - t) + .07f + .3f * powf(1 - t, 8); }, 8, .6f);
        for (int k = 0; k < 7; k++) { float a = k * 2.4f, y = 1.7f + k * .36f; vec3 s{-.25f + .08f * k, y, .1f - .05f * k}, e = s + vec3{cosf(a) * 1.5f, .9f, sinf(a) * 1.5f}; b.tube(bend(s, mix(s, e, .6f) + vec3{0, -.2f, 0}, e, 4), [](float t) { return .12f * (1 - t) + .015f; }, 5, .6f); }
        b.mt(M_LEAF).col({.62f, .20f, .05f}); for (int k = 0; k < 7; k++) { float a = k * 2.4f; b.canopy({-.25f + .08f * k + cosf(a) * 1.4f, 2.7f + k * .36f, .1f - .05f * k + sinf(a) * 1.4f}, {.4f, .3f, .4f}, 6, .3f, {0, 3, 0}); }
    }
    shroom(ME_SHROOM_A, 3.5f, 1.7f, 6.6f, {.10f, .13f, .24f}, 3); shroom(ME_SHROOM_B, 2.6f, 2.1f, 5.6f, {.17f, .08f, .25f}, 8);
    { Builder b(g_mesh[ME_ROCK_A]); b.mt(M_ROCK); b.rock({0, .35f, 0}, {1, .8f, .9f}, .18f, 16, 10, 3); }
    { Builder b(g_mesh[ME_ROCK_B]); b.mt(M_ROCK); b.rock({0, .2f, 0}, {1.2f, .62f, .85f}, .2f, 16, 10, 8); b.rock({.9f, .1f, .5f}, {.45f, .4f, .4f}, .2f, 10, 7, 5); }
    { // Rock tower with a grassy cap, like a stump of cliff
        Builder b(g_mesh[ME_TOWER]); b.mt(M_ROCK); b.ex = 1; std::vector<vec2> p; for (int i = 0; i <= 16; i++) { float t = i / 16.f; p.push_back({9.4f - 3.0f * powf(t, .7f) + .35f * sinf(t * 17), t * 22}); } p.push_back({4.8f, 22.7f}); p.push_back({0, 23});
        b.lathe(p, 44, [](vec3 q, float a) { float k = 1 + .34f * (vnoise(cosf(a) * 1.7f + 9, sinf(a) * 1.7f + q.y * .06f, 0, 2) - .5f) * 2 + .07f * (vnoise(cosf(a) * 6 + 9, sinf(a) * 6 + q.y * .35f, 0, 4) - .5f); q.x *= k; q.z *= k; return q; });
        b.ex = 0; b.mt(M_LEAF).col({.16f, .24f, .09f}); b.ao = 1; for (int k = 0; k < 90; k++) { float a = b.r.f(0, TAU), R = 6.4f * sqrtf(b.r.f()); if (k < 40) R = b.r.f(5.8f, 6.9f); b.canopy({cosf(a) * R, 22.5f + .3f * (1 - R / 7), sinf(a) * R}, {.3f, .2f, .3f}, 1, .75f, {0, 18, 0}); }
        b.col({.44f, .19f, .30f}); for (int k = 0; k < 4; k++) b.canopy({cosf(k * 1.9f) * 4, 23.4f, sinf(k * 1.9f) * 4}, {.9f, .7f, .9f}, 16, .55f, {cosf(k * 1.9f) * 4, 22.6f, sinf(k * 1.9f) * 4});
    }
    { Builder b(g_mesh[ME_CRYSTAL], 41); b.mt(M_CRYSTAL).col({1, 1, 1}, .30f);
        for (int k = 0; k < 7; k++) { float a = k * 2.4f, tilt = k ? b.r.f(.25f, .6f) : .05f, h = k ? b.r.f(.8f, 1.6f) : 2.5f, w = h * .17f; mat4 T0 = b.T; b.T = translate({cosf(a) * .3f * (k > 0), -.2f, sinf(a) * .3f * (k > 0)}) * rotY(-a) * rotZ(-tilt); b.lathe({{.001f, 0}, {w * .8f, .02f}, {w, h * .74f}, {.001f, h}}, 6); b.T = T0; } }
    { Builder b(g_mesh[ME_BUSH], 42); b.mt(M_LEAF).col({1, 1, 1}); b.canopy({0, .55f, 0}, {.95f, .62f, .95f}, 34, .42f, {0, .1f, 0}); b.canopy({.7f, .35f, .3f}, {.55f, .4f, .55f}, 14, .36f, {0, 0, 0}); }
    { Builder b(g_mesh[ME_FERN], 43); b.mt(M_MATTE).col({1, 1, 1}); b.ex = 1; for (int k = 0; k < 9; k++) { float a = k * TAU / 9 + b.r.f(-.2f, .2f), el = b.r.f(.7f, 1.7f); b.blade({0, 0, 0}, {cosf(a), el, sinf(a)}, {-sinf(a), 0, cosf(a)}, b.r.f(.9f, 1.3f), .17f, .65f, 6, .4f, .7f); } }
    { Builder b(g_mesh[ME_FLOWER], 44); for (int f = 0; f < 5; f++) { float a = f * 2.4f, R = .12f + .1f * f, h = b.r.f(.30f, .52f); vec3 o{cosf(a) * R, h, sinf(a) * R}; b.mt(M_MATTE).col({.10f, .17f, .06f}); b.ex = 0; b.wind = .7f; b.tube({{o.x, 0, o.z}, {o.x, h * .5f, o.z}, o}, [](float) { return .012f; }, 3); b.ex = 1; b.col({1, 1, 1});
            for (int k = 0; k < 6; k++) { float q = k * TAU / 6; b.blade(o, {cosf(q), .5f, sinf(q)}, {-sinf(q), 0, cosf(q)}, .12f, .045f, .3f, 2, .6f, 0); } for (size_t v = b.m.v.size() - 54; v < b.m.v.size(); v++) b.m.v[v].wind = 178;
            b.ex = 0; b.mt(M_GLOW).col({.80f, .55f, .12f}, .05f); b.ball(o + vec3{0, .03f, 0}, {.03f, .025f, .03f}, 5, 4); } }
    { // Giant dandelion clock
        Builder b(g_mesh[ME_DANDELION], 45); b.mt(M_MATTE).col({.16f, .25f, .10f}); b.wind = .5f; b.tube(bend({0, -.2f, 0}, {.3f, 2.5f, 0}, {0, 4.6f, 0}, 8), [](float) { return .055f; }, 6); b.mt(M_MATTE).col({.45f, .32f, .16f}); b.ball({0, 4.65f, 0}, {.14f, .14f, .14f}, 8, 6);
        for (int k = 0; k < 90; k++) { float y = 1 - 2 * (k + .5f) / 90, a = k * 2.4f, q = sqrtf(1 - y * y); vec3 d{q * cosf(a), y, q * sinf(a)}, o{0, 4.65f, 0}, s = norm(cross(d, vec3{.3f, 1, .1f})), e = o + d * .82f; b.col({.50f, .49f, .44f}); b.blade(o + d * .12f, d, s, .7f, .008f, 0, 1, .5f, .02f); b.col({.68f, .66f, .60f}); b.blade(e - s * .10f, s, cross(d, s), .2f, .06f, 0, 2, .5f, 0); b.blade(e - cross(d, s) * .10f, cross(d, s), s, .2f, .06f, 0, 2, .5f, 0); }
        for (auto& v : b.m.v) if (v.p.y > 3.7f) v.wind = 128;
    }
    { Builder b(g_mesh[ME_CORAL], 46); b.mt(M_MATTE).col({1, 1, 1}); b.ex = 1; for (int k = 0; k < 6; k++) { float a = k * 1.05f; vec3 e{cosf(a) * .45f, b.r.f(.7f, 1.2f), sinf(a) * .45f}; b.tube(bend({0, -.1f, 0}, {cosf(a) * .1f, .5f, sinf(a) * .1f}, e, 4), [](float t) { return mix(.09f, .035f, t); }, 6); b.tube(bend(e * .6f, e * .85f, e + vec3{sinf(a) * .25f, -.05f, cosf(a) * .25f}, 3), [](float t) { return mix(.05f, .03f, t); }, 5); b.ball(e, {.06f, .06f, .06f}, 6, 4); } }
    { Builder b(g_mesh[ME_REED], 47); b.wind = .8f; for (int k = 0; k < 7; k++) { float a = k * 2.4f, R = .08f * k; vec3 o{cosf(a) * R, 0, sinf(a) * R}; float h = b.r.f(1.5f, 2.4f); b.mt(M_MATTE).col({.17f, .24f, .10f}); b.blade(o, {cosf(a) * .12f, 1, sinf(a) * .12f}, {-sinf(a), 0, cosf(a)}, h, .035f, .02f, 5); if (k % 2) { b.col({.20f, .11f, .06f}); b.rod(o + vec3{0, h * .75f, 0}, o + vec3{0, h * .97f, 0}, .05f, .05f, 6); } } }
    { // Bramble: thorny hoops
        Builder b(g_mesh[ME_BRAMBLE], 48); for (int k = 0; k < 7; k++) { float a = k * 2.4f; vec3 s{cosf(a) * 1.1f, -.1f, sinf(a) * 1.1f}, e{cosf(a + 2.3f) * 1.0f, -.1f, sinf(a + 2.3f) * 1.0f}; auto p = bend(s, {b.r.f(-.4f, .4f), b.r.f(1.3f, 2.2f), b.r.f(-.4f, .4f)}, e, 10); b.mt(M_BARK).col({.20f, .09f, .09f}); b.tube(p, [](float) { return .065f; }, 6, .8f); b.mt(M_MATTE).col({.55f, .20f, .13f}); for (size_t i = 1; i + 1 < p.size(); i++) { vec3 d = norm(vec3{b.r.f(-1, 1), b.r.f(-.2f, 1), b.r.f(-1, 1)}); b.rod(p[i], p[i] + d * .24f, .035f, .003f, 4); } } }
    { Builder b(g_mesh[ME_URCHIN], 49); b.mt(M_MATTE).col({.10f, .05f, .14f}); b.ball({0, .2f, 0}, {.4f, .32f, .4f}); for (int k = 0; k < 60; k++) { float y = 1 - 1.4f * (k + .5f) / 60, a = k * 2.4f, q = sqrtf(std::max(0.f, 1 - y * y)); vec3 d{q * cosf(a), y, q * sinf(a)}; b.col({.36f, .12f, .32f}); b.rod(vec3{0, .2f, 0} + d * .3f, vec3{0, .2f, 0} + d * .85f, .028f, .004f, 4); } }
    { Builder b(g_mesh[ME_SPIRE]); b.mt(M_ROCK); b.lathe({{1.1f, -.4f}, {.95f, .6f}, {.62f, 1.9f}, {.5f, 2.8f}, {.22f, 3.9f}, {0, 4.4f}}, 11, [](vec3 q, float a) { float k = 1 + .28f * (vnoise(cosf(a) * 2 + 4, sinf(a) * 2 + q.y * .7f, 0, 6) - .5f) * 2; q.x = q.x * k + .12f * q.y * .4f; q.z *= k; return q; }); }
    { Builder b(g_mesh[ME_GLOWPLANT], 51); for (int k = 0; k < 5; k++) { float a = k * 1.3f; vec3 e{cosf(a) * .4f, b.r.f(.6f, 1.2f), sinf(a) * .4f}; b.mt(M_MATTE).col({.05f, .13f, .16f}); b.wind = .5f; b.tube(bend({0, 0, 0}, {cosf(a) * .05f, e.y, sinf(a) * .05f}, e, 5), [](float) { return .022f; }, 4); b.mt(M_GLOW).col({1, 1, 1}, .8f); b.ball(e + vec3{0, -.08f, 0}, {.09f, .13f, .09f}, 8, 6); } }
    { Builder b(g_mesh[ME_VENT]); b.mt(M_ROCK); b.lathe({{1.3f, -.3f}, {1.0f, .25f}, {.55f, .72f}, {.42f, .74f}, {.36f, .45f}, {0, .2f}}, 16, [](vec3 q, float a) { float k = 1 + .14f * sinf(a * 5); q.x *= k; q.z *= k; return q; }); b.mt(M_GLOW).col({1, 1, 1}, .3f); b.ex = 1; b.ball({0, .32f, 0}, {.38f, .1f, .38f}, 12, 6); }
    { // Lamp post
        Builder b(g_mesh[ME_LAMP]); b.mt(M_WOOD).col(WOOD * .8f); b.tube(bend({0, -.3f, 0}, {.05f, 2.f, 0}, {.05f, 2.9f, 0}, 6), [](float t) { return mix(.11f, .06f, t); }, 7); b.tube(bend({.05f, 2.75f, 0}, {.05f, 3.1f, .25f}, {0, 2.95f, .5f}, 5), [](float) { return .04f; }, 5); b.mt(M_BRASS).col(BRASS); b.lathe({{.0f, 2.92f}, {.20f, 2.80f}, {.19f, 2.76f}}, 12); for (auto& v : b.m.v) if (v.mat == M_BRASS) v.p.z += .5f; b.mt(M_GLOW).col({1.f, .60f, .22f}, .7f); b.ball({0, 2.62f, .5f}, {.14f, .17f, .14f}, 10, 7); }
    { Builder b(g_mesh[ME_FENCE], 53); b.mt(M_WOOD).col(WOOD * .85f); b.rod({-1.5f, -.3f, 0}, {-1.5f, 1.15f, 0}, .1f, .08f, 7); b.mt(M_MATTE).col({.33f, .27f, .19f}); for (float y : {.95f, .55f}) b.tube(bend({-1.5f, y, 0}, {0, y - .25f, 0}, {1.5f, y, 0}, 7), [](float) { return .026f; }, 5); }
    buildings();
    { // Pen post with an orb
        Builder b(g_mesh[ME_PENPOST]); b.mt(M_BARK).col({.20f, .14f, .14f}); b.tube(bend({0, -.4f, 0}, {.1f, 1.8f, 0}, {0, 3.4f, 0}, 7), [](float t) { return .24f - .08f * t + .12f * powf(1 - t, 6); }, 9, .7f); b.mt(M_MATTE).col({.40f, .33f, .22f}); b.torus({.05f, 1.9f, 0}, {0, 1, 0}, .20f, .035f, 14, 5); b.torus({.04f, 3.2f, 0}, {0, 1, 0}, .18f, .035f, 14, 5); b.mt(M_GLOW).col({1, 1, 1}, .16f); b.ball({0, 3.75f, 0}, {.36f, .36f, .36f}, 16, 10); b.mt(M_MATTE).col({.33f, .26f, .17f}); b.torus({0, 3.75f, 0}, {1, 0, 0}, .37f, .025f, 20, 4); b.torus({0, 3.75f, 0}, {0, 0, 1}, .37f, .025f, 20, 4); }
    { Builder b(g_mesh[ME_PLAQUE]); b.mt(M_WOOD).col(WOOD * .8f); b.rod({0, -.3f, 0}, {0, 1.2f, 0}, .09f, .08f, 7); b.T = translate({0, 1.3f, .05f}) * rotX(-.5f); b.mt(M_STRIPE).col(CREAM); std::vector<vec2> p{{0, -.05f}, {.45f, -.05f}, {.5f, 0}, {.45f, .06f}, {0, .08f}}; mat4 T0 = b.T; b.T = T0 * rotX(PI / 2); b.lathe(p, 20); }
    { // Altar bell
        Builder b(g_mesh[ME_ALTAR]); b.mt(M_ROCK); b.lathe({{1.5f, -.3f}, {1.4f, .3f}, {1.1f, .35f}, {.9f, .95f}, {1.05f, 1.05f}, {0, 1.1f}}, 14); b.mt(M_WOOD).col(WOOD * .6f); b.rod({-.8f, 1, 0}, {-.7f, 2.9f, 0}, .08f, .07f, 7); b.rod({.8f, 1, 0}, {.7f, 2.9f, 0}, .08f, .07f, 7); b.rod({-.95f, 2.85f, 0}, {.95f, 2.85f, 0}, .08f, .08f, 7); b.mt(M_BRASS).col(BRASS); b.lathe({{.48f, 1.7f}, {.40f, 1.78f}, {.30f, 2.2f}, {.20f, 2.5f}, {0, 2.6f}}, 18); b.ball({0, 1.7f, 0}, {.1f, .12f, .1f}); }
    { Builder b(g_mesh[ME_STONE]); b.mt(M_ROCK); b.rock({0, 1.6f, 0}, {.75f, 2.2f, .5f}, .14f, 14, 12, 12); }
    { Builder b(g_mesh[ME_FEEDER]); b.mt(M_WOOD).col(WOOD); b.rod({0, -.2f, 0}, {0, 1.1f, 0}, .12f, .1f, 8); b.mt(M_BRASS).col(BRASS); b.lathe({{.12f, 1.1f}, {.5f, 1.6f}, {.55f, 2.1f}, {.35f, 2.35f}, {0, 2.45f}}, 16); b.torus({0, .35f, 0}, {0, 1, 0}, .55f, .07f, 18, 6); }
    { Builder b(g_mesh[ME_CHEST]); b.mt(M_WOOD).col(WOOD); b.box({0, .32f, 0}, {.6f, .32f, .4f}); b.ball({0, .62f, 0}, {.6f, .28f, .4f}, 16, 8); b.mt(M_BRASS).col(BRASS); for (float x : {-.45f, 0.f, .45f}) b.box({x, .33f, 0}, {.05f, .34f, .42f}); b.mt(M_CRYSTAL).col({.8f, .15f, .3f}, .3f); b.ball({0, .55f, .42f}, {.1f, .1f, .06f}, 6, 4); }
    { Builder b(g_mesh[ME_MUSIC]); b.mt(M_WOOD).col(WOOD * .9f); b.box({0, .3f, 0}, {.4f, .3f, .4f}); b.mt(M_BRASS).col(BRASS); b.tube(bend({0, .6f, 0}, {0, 1.2f, -.3f}, {0, 1.35f, .35f}, 10), [](float t) { return .06f + .36f * t * t * t; }, 14, 1, false); }
    { Builder b(g_mesh[ME_SPARK]); b.mt(M_GLOW).col({1, 1, 1}, 1); b.ball({0, 0, 0}, {.14f, .14f, .14f}, 10, 6); }
    { // Shade: ragged ghost with horns
        Builder b(g_mesh[ME_SHADE], 61); b.mt(M_FACE).col({1, 1, 1}); b.ex = 1;
        b.lathe(profile({{.62f, 0}, {.55f, .12f}, {.52f, .38f}, {.50f, .72f}, {.34f, 1.0f}, {0, 1.10f}}, 18), 28, [](vec3 q, float a) { if (q.y < .3f) q.y -= .16f * fabsf(sinf(a * 4)) * (1 - q.y / .3f); return q; }, true);
        b.ex = 1; b.mt(M_MATTE).col({.8f, .8f, .8f}); for (float sx : {-1.f, 1.f}) b.tube(bend({sx * .26f, .92f, 0}, {sx * .50f, 1.1f, 0}, {sx * .44f, 1.48f, .08f}, 6), [](float t) { return .10f * (1 - t) + .01f; }, 7); }
    { // Boss body: lumpy with a spiked back and claws
        Builder b(g_mesh[ME_BOSS], 63); b.mt(M_FACE).col({1, 1, 1}); b.ex = 1;
        b.lathe(profile({{0, 0}, {.52f, 0}, {.70f, .15f}, {.68f, .46f}, {.54f, .80f}, {.30f, 1.02f}, {0, 1.08f}}, 26), 40, [](vec3 q, float a) { float back = sat(-cosf(a)); float k = 1 + .10f * (vnoise(cosf(a) * 3 + 5, sinf(a) * 3 + q.y * 4, 0, 6) - .5f) * 2 * (.3f + back); q.x *= k; q.z *= k; return q; }, true);
        b.mt(M_ROCK).col({.30f, .27f, .27f}); for (int k = 0; k < 16; k++) { float a = PI + (k % 4 - 1.5f) * .55f, y = .25f + .2f * (k / 4); vec3 d = norm(vec3{sinf(a), .35f, cosf(a)}); float R = mix(.66f, .40f, sat((y - .3f) / .7f)); vec3 o{sinf(a) * R, y, cosf(a) * R}; b.rod(o - d * .05f, o + d * .30f, .09f, .008f, 6); }
        for (float sx : {-1.f, 1.f}) { b.tube(bend({sx * .28f, .92f, .02f}, {sx * .75f, 1.05f, 0}, {sx * .62f, 1.55f, .22f}, 9), [](float t) { return .13f * (1 - t) + .012f; }, 9, 1); b.ball({sx * .58f, .06f, .38f}, {.20f, .11f, .24f}, 10, 6); } }
    { Builder b(g_mesh[ME_BOSS_CROWN]); b.mt(M_BRASS).col(BRASS); b.torus({0, 0, 0}, {0, 1, 0}, .34f, .05f, 24, 6); for (int k = 0; k < 7; k++) { float a = k * TAU / 7; b.rod({cosf(a) * .34f, 0, sinf(a) * .34f}, {cosf(a) * .42f, .34f, sinf(a) * .42f}, .06f, .01f, 5); } }
    { Builder b(g_mesh[ME_STATUE]); b.mt(M_BRASS).col(BRASS * 1.1f); b.ball({0, 1.6f, 0}, {.5f, .5f, .5f}); }
    // Viewmodel: horn along -z, bell at the front, tail curling back towards the hand.
    { Builder b(g_mesh[ME_HORN], 71); std::vector<vec3> p; const int n = 54;
        for (int i = 0; i <= n; i++) { float t = float(i) / n; if (t < .45f) { float s = t / .45f; p.push_back({s * s * .05f, -s * s * .05f, -.95f + s * .95f}); } else { float s = (t - .45f) / .55f, a = s * TAU * 1.05f; p.push_back({.05f + .19f * s + .05f * sinf(a), -.05f - .20f * (1 - cosf(a)) * .75f, s * .22f + .17f * sinf(a)}); } }
        b.mt(M_STRIPE).col(CREAM); b.tube(p, [](float t) { float s = sat(t / .45f); float bell = .285f * powf(1 - s, 1.5f); return t < .45f ? .105f + bell + .02f * sinf(s * 40) * (1 - s) * .5f : mix(.105f, .03f, (t - .45f) / .55f); }, 30, 5.2f, false);
        for (int k = 0; k < 13; k++) { float a = k * TAU / 13; vec3 o{cosf(a) * .37f, sinf(a) * .37f, -.95f}; b.blade(o + vec3{0, 0, .03f}, {cosf(a) * .7f, sinf(a) * .7f, -1}, {-sinf(a), cosf(a), 0}, .13f, .095f, 0, 4, .3f, 0); } // scalloped lip
        b.mt(M_MATTE).col({.10f, .04f, .07f}); { std::vector<vec3> q; for (int i = 0; i <= 8; i++) q.push_back({0, 0, -.96f + i * .06f}); size_t i0 = b.m.i.size(), v0 = b.m.v.size(); b.ao = .5f; b.tube(q, [](float t) { return .36f * powf(1 - t, 1.3f) + .02f; }, 24); b.ao = 1; for (size_t i = i0; i < b.m.i.size(); i += 3) std::swap(b.m.i[i], b.m.i[i + 1]); for (size_t v = v0; v < b.m.v.size(); v++) b.m.v[v].n = -b.m.v[v].n; }
        b.mt(M_BRASS).col(BRASS); for (float s : {.30f, .56f, .80f}) { float R = .108f + .285f * powf(1 - s, 1.5f); b.torus({s * s * .05f, -s * s * .05f, -.95f + s * .95f}, {0, 0, 1}, R + .006f, .017f, 28, 7); }
        b.lathe({{.10f, .12f}, {.13f, .135f}, {.105f, .16f}, {.12f, .185f}, {.07f, .20f}}, 20); b.lathe({{.09f, .47f}, {.10f, .485f}, {.04f, .515f}, {.02f, .54f}, {0, .55f}}, 20); // jar foot and cap
        for (int k = 0; k < 3; k++) { float a = k * TAU / 3 + .5f; b.tube(bend({cosf(a) * .10f, .18f, sinf(a) * .10f}, {cosf(a) * .28f, .33f, sinf(a) * .28f}, {cosf(a) * .08f, .49f, sinf(a) * .08f}, 8), [](float) { return .008f; }, 5); }
        for (auto& v : b.m.v) if (v.mat == M_BRASS && v.p.y > .115f && v.p.z > -.2f) v.p.z -= .16f; }
    { Builder b(g_mesh[ME_JAR]); b.mt(M_GLASS).col({.5f, .6f, .6f}); b.lathe(profile({{.08f, .19f}, {.165f, .24f}, {.185f, .34f}, {.14f, .44f}, {.06f, .49f}}, 14), 24); for (auto& v : b.m.v) v.p.z -= .16f; }
    { Builder b(g_mesh[ME_JARFILL]); b.mt(M_FRUIT).col({1, 1, 1}, .1f); b.ex = 1; b.lathe(profile({{0, .195f}, {.10f, .20f}, {.155f, .24f}, {.172f, .32f}, {.165f, .37f}, {0, .372f}}, 14), 20); for (auto& v : b.m.v) v.p.z -= .16f; }
    // Food
    { Builder b(g_mesh[ME_FOOD0 + 0]); b.mt(M_FRUIT).col(FD[0].col); b.ball({0, 0, 0}, {.21f, .20f, .21f}, 16, 10); b.mt(M_MATTE).col({.12f, .08f, .04f}); b.rod({0, .18f, 0}, {.03f, .28f, 0}, .018f, .012f, 5); b.col({.16f, .30f, .08f}); b.blade({.02f, .25f, 0}, {1, .3f, .2f}, {0, 0, 1}, .2f, .06f, .5f); }
    for (int s : {1, 5}) { Builder b(g_mesh[ME_FOOD0 + s], uint32_t(s)); bool g = s == 5; b.T = translate({0, -.18f, 0}); b.mt(M_MATTE).col(g ? vec3{.30f, .42f, .46f} : vec3{.62f, .54f, .42f}); b.lathe({{.09f, 0}, {.065f, .1f}, {.07f, .22f}}, 10); b.mt(g ? M_GLOW : M_FRUIT).col(FD[s].col, g ? .55f : 0); b.lathe(profile({{.06f, .19f}, {.20f, .17f}, {.215f, .22f}, {.13f, .36f}, {0, .40f}}, 10), 16); if (!g) { b.mt(M_MATTE).col({.80f, .72f, .60f}); for (int k = 0; k < 6; k++) { float a = k * 1.1f; b.ball({sinf(a) * .13f, .33f, cosf(a) * .13f}, {.028f, .016f, .028f}, 6, 4); } } }
    { Builder b(g_mesh[ME_FOOD0 + 2]); b.mt(M_FRUIT).col(FD[2].col); b.lathe(profile({{0, -.30f}, {.05f, -.2f}, {.13f, .0f}, {.15f, .12f}, {.05f, .19f}, {0, .2f}}, 14), 12); b.mt(M_MATTE).col({.15f, .33f, .17f}); for (int k = 0; k < 6; k++) { float a = k * TAU / 6; b.blade({0, .17f, 0}, {cosf(a) * .5f, 1, sinf(a) * .5f}, {-sinf(a), 0, cosf(a)}, .26f, .035f, .3f, 4); } }
    { Builder b(g_mesh[ME_FOOD0 + 3]); b.mt(M_FRUIT).col(FD[3].col); const vec3 o[] = {{0, 0, 0}, {.13f, .04f, 0}, {-.12f, .05f, .02f}, {.02f, .06f, .12f}, {0, .05f, -.12f}, {.06f, -.11f, .04f}, {-.07f, -.10f, -.03f}, {.02f, .14f, 0}}; for (vec3 q : o) b.ball(q, {.10f, .10f, .10f}, 9, 6); b.mt(M_MATTE).col({.16f, .27f, .12f}); for (int k = 0; k < 3; k++) { float a = k * 2.1f; b.blade({0, .2f, 0}, {cosf(a), .4f, sinf(a)}, {-sinf(a), 0, cosf(a)}, .18f, .06f, .4f, 3); } }
    { Builder b(g_mesh[ME_FOOD0 + 4]); b.mt(M_FRUIT).col(FD[4].col); b.tube(bend({0, .16f, 0}, {.02f, -.1f, 0}, {.16f, -.28f, 0}, 9), [](float t) { return .115f * sqrtf(std::max(0.f, 1 - t * t)) + .008f; }, 11); b.ball({0, .15f, 0}, {.115f, .06f, .115f}, 11, 6); b.mt(M_MATTE).col({.14f, .26f, .08f}); b.rod({0, .18f, 0}, {-.03f, .31f, 0}, .025f, .018f, 6); }
    { Builder b(g_mesh[ME_FOOD0 + 6]); b.mt(M_FRUIT).col(FD[6].col); b.lathe(profile({{0, -.2f}, {.15f, -.18f}, {.20f, -.05f}, {.13f, .1f}, {.08f, .2f}, {0, .24f}}, 14), 16); b.mt(M_MATTE).col({.80f, .80f, .82f}); for (int k = 0; k < 7; k++) { float a = k * TAU / 7; b.ball({sinf(a) * .06f, .22f, cosf(a) * .06f}, {.055f, .045f, .055f}, 7, 5); } }
    { // Cut gem
        Builder b(g_mesh[ME_RUBY]); b.mt(M_CRYSTAL).col({1, 1, 1}, .22f); auto ring = [](float r, float y, int n, float o) { std::vector<vec3> p; for (int i = 0; i < n; i++) { float a = (i + o) * TAU / n; p.push_back({cosf(a) * r, y, sinf(a) * r}); } return p; };
        auto A = ring(.11f, .15f, 8, 0), B = ring(.20f, .06f, 8, .5f), C = ring(.20f, .02f, 8, .5f); vec3 t{0, .15f, 0}, d{0, -.19f, 0};
        auto f = [&](vec3 x, vec3 y, vec3 z) { vec3 n = norm(cross(y - x, z - x)); if (dot(n, x + y + z) < 0) { std::swap(y, z); n = -n; } uint32_t i = b.vert(x, n); b.vert(y, n); b.vert(z, n); b.tri(i, i + 1, i + 2); };
        for (int i = 0; i < 8; i++) { int j = (i + 1) % 8; f(t, A[i], A[j]); f(A[j], B[i], B[j]); f(A[i], A[j], B[i]); f(B[i], B[j], C[i]); f(B[j], C[i], C[j]); f(d, C[i], C[j]); } }
    { Builder b(g_mesh[ME_PLANT_BUSH], 81); b.mt(M_LEAF).col({1, 1, 1}); b.canopy({0, .55f, 0}, {.72f, .5f, .72f}, 30, .34f, {0, .1f, 0}); b.mt(M_BARK).col(BARK); b.rod({0, -.2f, 0}, {0, .5f, 0}, .08f, .05f, 6); }
    for (int k = 0; k < 2; k++) { Builder b(g_mesh[k ? ME_PLANT_PEAR : ME_PLANT_TREE], uint32_t(82 + k)); b.mt(M_BARK).col(BARK); b.tube(bend({0, -.3f, 0}, {k ? -.3f : .3f, 1.2f, 0}, {0, 2.2f, 0}, 6), [](float t) { return .2f * (1 - t) + .08f; }, 8, .7f); b.mt(M_LEAF).col({1, 1, 1}); if (k) b.canopy({0, 3.0f, 0}, {.95f, 1.25f, .95f}, 60, .42f, {0, 2.6f, 0}); else { b.canopy({0, 2.75f, 0}, {1.35f, .72f, 1.35f}, 62, .44f, {0, 2.3f, 0}); } }
    // What two creatures turn into while they combine. The shader makes it wobble; the drop has no face.
    { Builder b(g_mesh[ME_GOO]); b.mt(M_GOO).col({1, 1, 1}); b.lathe(profile({{0, 0}, {.42f, 0}, {.66f, .15f}, {.68f, .42f}, {.52f, .72f}, {.27f, .90f}, {0, .95f}}, 30), 48, true); }
    { Builder b(g_mesh[ME_EGG]); b.mt(M_FRUIT).col({1, 1, 1}); b.lathe(profile({{0, 0}, {.20f, .015f}, {.38f, .16f}, {.42f, .38f}, {.34f, .66f}, {.19f, .87f}, {0, .95f}}, 26), 36, true); // tinted with the baby's colour, spots a shade darker
      b.col({.42f, .42f, .46f}); for (int k = 0; k < 15; k++) { float y = .14f + .70f * hashf(k, 3), an = k * 2.399f, r = .415f * sqrtf(std::max(.05f, 1 - powf(fabsf(y - .38f) / (y > .38f ? .60f : .42f), 2.2f))), z = .045f + .05f * hashf(k, 8); b.ball({cosf(an) * (r - .035f), y, sinf(an) * (r - .035f)}, {z, z, z}, 12, 8); } }
    { Builder b(g_mesh[ME_GOO_DROP]); b.mt(M_GOO).col({1, 1, 1}); b.ball({0, 0, 0}, {.5f, .5f, .5f}, 22, 14); for (auto& v : b.m.v) v.uv.x = 1; }
    { Builder b(g_mesh[ME_COIN]); b.mt(M_BRASS).col({.75f, .50f, .14f}); b.T = rotX(PI / 2); b.lathe({{0, -.02f}, {.13f, -.02f}, {.15f, 0}, {.13f, .02f}, {0, .02f}}, 18); }
}
} // namespace
vec3 fruitOffset(int sp, int i) {
    float a = i * TAU / FRUITS_PER_PLANT + sp;
    switch (FD[sp].form) {
    case TREE: return FD[sp].tall ? vec3{cosf(a) * .82f, 2.45f + .22f * (i % 3), sinf(a) * .82f} : vec3{cosf(a) * 1.02f, 2.12f + .13f * (i % 2), sinf(a) * 1.02f};
    case BUSH: return {cosf(a) * .74f, .50f + .28f * (i % 2), sinf(a) * .74f};
    default: return {cosf(a) * (.45f + .28f * (i % 2)), .16f, sinf(a) * (.45f + .28f * (i % 2))};
    }
}
void buildMeshes() {
    props(); farProps(); farFoods(); machineModels(); rancher();
    for (int s = 0; s < SPECIES; s++) if (s <= DIGLING) ling(s); else farLing(s);
    for (Mesh& m : g_mesh) { m.radius = .01f; for (auto& v : m.v) m.radius = std::max(m.radius, len(v.p)), m.top = std::max(m.top, v.p.y), m.wide = std::max(m.wide, fabsf(v.p.x)); }
}
