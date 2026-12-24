#pragma once
#include "mesh.h"
// The tools every model is built with.
struct Builder {
    Mesh& m; mat4 T; vec3 c{1, 1, 1}; float a = 0; uint8_t mat = M_MATTE; float wind = 0, ao = 1, ex = 0; Rng r{7};
    explicit Builder(Mesh& mm, uint32_t seed = 7) : m(mm), r(seed) {}
    static uint8_t b(float x) { return uint8_t(sat(x) * 255 + .5f); }
    Builder& col(vec3 cc, float aa = 0) { c = cc; a = aa; return *this; }
    Builder& mt(uint8_t mm) { mat = mm; return *this; }
    uint32_t vert(vec3 p, vec3 n, vec2 uv = {}, float w = -1, float o = -1) {
        Vertex v; v.p = xform(T, p); v.n = norm(xdir(T, n)); v.uv = uv; v.mat = mat;
        v.col[0] = b(c.x); v.col[1] = b(c.y); v.col[2] = b(c.z); v.col[3] = b(a);
        v.wind = b(w < 0 ? wind : w); v.ao = b(o < 0 ? ao : o); v.ex = b(ex);
        m.v.push_back(v); return uint32_t(m.v.size() - 1);
    }
    void tri(uint32_t x, uint32_t y, uint32_t z) { m.i.insert(m.i.end(), {x, y, z}); }
    void quad(uint32_t x, uint32_t y, uint32_t z, uint32_t w) { tri(x, y, z); tri(x, z, w); }
    void smoothNormals(size_t v0, size_t i0) {
        std::vector<vec3> n(m.v.size() - v0);
        for (size_t i = i0; i < m.i.size(); i += 3) {
            vec3 p0 = m.v[m.i[i]].p, f = cross(m.v[m.i[i + 1]].p - p0, m.v[m.i[i + 2]].p - p0);
            for (int k = 0; k < 3; k++) n[m.i[i + k] - v0] += f;
        }
        // Weld by position so seams stay invisible.
        for (size_t i = 0; i < n.size(); i++) {
            vec3 s = n[i];
            for (size_t j = 0; j < n.size(); j++) if (j != i && len(m.v[v0 + i].p - m.v[v0 + j].p) < 1e-4f) s += n[j];
            m.v[v0 + i].n = norm(s);
        }
    }
    // Surface of revolution from (radius, y) points, bottom to top. fn may push points around.
    template <class F> void lathe(const std::vector<vec2>& p, int seg, F fn, bool face = false) {
        size_t v0 = m.v.size(), i0 = m.i.size();
        float y0 = p.front().y, y1 = p.back().y;
        for (size_t k = 0; k < p.size(); k++) for (int s = 0; s <= seg; s++) {
            float t = float(s) / seg, an = (t - .5f) * TAU;
            vec3 q{sinf(an) * p[k].x, p[k].y, cosf(an) * p[k].x};
            float v = (p[k].y - y0) / (y1 - y0);
            vert(fn(q, an), {0, 1, 0}, face ? vec2{an / PI, v} : vec2{t, float(k) / (p.size() - 1)}, -1, ao * mix(.55f, 1, sat(v * 2.2f)));
        }
        uint32_t w = uint32_t(seg + 1), o = uint32_t(v0);
        for (uint32_t k = 0; k + 1 < p.size(); k++) for (uint32_t s = 0; s < uint32_t(seg); s++) quad(o + k * w + s, o + k * w + s + 1, o + (k + 1) * w + s + 1, o + (k + 1) * w + s);
        smoothNormals(v0, i0);
    }
    void lathe(const std::vector<vec2>& p, int seg, bool face = false) { lathe(p, seg, [](vec3 q, float) { return q; }, face); }
    void ball(vec3 o, vec3 rr, int seg = 12, int rings = 8) {
        uint32_t v0 = uint32_t(m.v.size());
        for (int j = 0; j <= rings; j++) for (int s = 0; s <= seg; s++) {
            float ph = PI * j / rings, an = TAU * s / seg;
            vec3 n{sinf(ph) * sinf(an), -cosf(ph), sinf(ph) * cosf(an)};
            vert(o + n * rr, {n.x / rr.x, n.y / rr.y, n.z / rr.z}, {float(s) / seg, float(j) / rings}, -1, ao * mix(.6f, 1, sat(n.y * .5f + .7f)));
        }
        uint32_t w = uint32_t(seg + 1);
        for (uint32_t j = 0; j < uint32_t(rings); j++) for (uint32_t s = 0; s < uint32_t(seg); s++) quad(v0 + j * w + s, v0 + j * w + s + 1, v0 + (j + 1) * w + s + 1, v0 + (j + 1) * w + s);
    }
    template <class R> void tube(const std::vector<vec3>& p, R rad, int seg, float vscale = 1, bool cap = true) {
        uint32_t v0 = uint32_t(m.v.size()); size_t n = p.size(); vec3 u{1, 0, 0}; float L = 0;
        for (size_t k = 0; k < n; k++) {
            vec3 d = norm(p[std::min(k + 1, n - 1)] - p[k ? k - 1 : 0]);
            if (k == 0) u = norm(cross(d, fabsf(d.y) > .9f ? vec3{1, 0, 0} : vec3{0, 1, 0}));
            u = norm(u - d * dot(u, d)); vec3 w = cross(d, u);
            if (k) L += len(p[k] - p[k - 1]);
            float rr = rad(float(k) / (n - 1));
            for (int s = 0; s <= seg; s++) {
                float an = TAU * s / seg; vec3 q = u * cosf(an) + w * sinf(an);
                vert(p[k] + q * rr, q, {float(s) / seg, L * vscale}, wind * float(k) / (n - 1));
            }
        }
        uint32_t w = uint32_t(seg + 1);
        for (uint32_t k = 0; k + 1 < n; k++) for (uint32_t s = 0; s < uint32_t(seg); s++) quad(v0 + k * w + s, v0 + k * w + s + 1, v0 + (k + 1) * w + s + 1, v0 + (k + 1) * w + s);
        if (cap) {
            vec3 d = norm(p[n - 1] - p[n - 2]); uint32_t c0 = vert(p[n - 1] + d * rad(1) * .4f, d);
            for (uint32_t s = 0; s < uint32_t(seg); s++) tri(c0, v0 + uint32_t(n - 1) * w + s, v0 + uint32_t(n - 1) * w + s + 1);
        }
    }
    void rod(vec3 p, vec3 q, float r0, float r1, int seg = 8) { tube({p, mix(p, q, .5f), q}, [&](float t) { return mix(r0, r1, t); }, seg); }
    void box(vec3 o, vec3 h, float bevelAo = 1) {
        const vec3 N[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
        for (vec3 n : N) {
            vec3 u = fabsf(n.y) > .5f ? vec3{1, 0, 0} : vec3{0, 1, 0}, w = cross(n, u);
            uint32_t k[4]; const float sx[4] = {-1, 1, 1, -1}, sy[4] = {-1, -1, 1, 1};
            float lu = fabsf(dot(u, h)), lw = fabsf(dot(w, h));
            for (int i = 0; i < 4; i++) k[i] = vert(o + (n + u * sx[i] + w * sy[i]) * h, n, {sy[i] * lw, sx[i] * lu}, -1, ao * bevelAo);
            quad(k[0], k[1], k[2], k[3]);
        }
    }
    void torus(vec3 o, vec3 axis, float R, float rr, int seg = 20, int sides = 7) {
        vec3 u = norm(cross(axis, fabsf(axis.y) > .9f ? vec3{1, 0, 0} : vec3{0, 1, 0})), w = cross(axis, u);
        uint32_t v0 = uint32_t(m.v.size());
        for (int i = 0; i <= seg; i++) for (int j = 0; j <= sides; j++) {
            float A = TAU * i / seg, B = TAU * j / sides; vec3 d = u * cosf(A) + w * sinf(A), n = d * cosf(B) + axis * sinf(B);
            vert(o + d * R + n * rr, n, {float(i) / seg, float(j) / sides});
        }
        uint32_t s = uint32_t(sides + 1);
        for (uint32_t i = 0; i < uint32_t(seg); i++) for (uint32_t j = 0; j < uint32_t(sides); j++) quad(v0 + i * s + j, v0 + i * s + j + 1, v0 + (i + 1) * s + j + 1, v0 + (i + 1) * s + j);
    }
    // Curved leaf or petal: a strip with a crease, drawn from both sides by the shader.
    void blade(vec3 root, vec3 dir, vec3 side, float L, float W, float droop, int seg = 5, float peak = .45f, float w = .6f) {
        uint32_t v0 = uint32_t(m.v.size()); dir = norm(dir); side = norm(side); vec3 up = norm(cross(side, dir)); if (up.y < 0) up = -up;
        for (int k = 0; k <= seg; k++) {
            float t = float(k) / seg, ww = W * (t < peak ? mix(.35f, 1, sinf(t / peak * PI / 2)) : cosf((t - peak) / (1 - peak) * PI / 2) + .02f);
            vec3 q = root + dir * (L * t) + vec3{0, -droop * t * t * L, 0}, n = norm(up + dir * (droop * t));
            for (int s = -1; s <= 1; s++) vert(q + side * (ww * s) + up * (fabsf(float(s)) * ww * .22f), norm(n - side * (.35f * s)), {s * .5f + .5f, t}, w * t, ao * mix(.5f, 1, t));
        }
        for (uint32_t k = 0; k < uint32_t(seg); k++) for (uint32_t s = 0; s < 2; s++) { uint32_t o = v0 + k * 3 + s; quad(o, o + 1, o + 4, o + 3); }
    }
    void rock(vec3 o, vec3 rr, float rough, int seg, int rings, int seed, float flatTop = 9) {
        size_t v0 = m.v.size(), i0 = m.i.size();
        for (int j = 0; j <= rings; j++) for (int s = 0; s <= seg; s++) {
            float ph = PI * j / rings, an = TAU * (s % seg) / seg;
            vec3 n{sinf(ph) * sinf(an), -cosf(ph), sinf(ph) * cosf(an)};
            float d = 1 + rough * (vnoise(n.x * 1.9f + 7 + seed, n.y * 1.9f + n.z * 2.3f + 5, 0, seed) - .5f) * 2 + rough * .5f * (vnoise(n.x * 5 + n.y * 4, n.z * 5 + 3, 0, seed + 3) - .5f);
            // Knock corners off to get planed faces.
            for (int f = 0; f < 7; f++) { Rng q(uint32_t(seed * 31 + f)); vec3 k = norm(vec3{q.f(-1, 1), q.f(-.5f, 1), q.f(-1, 1)}); float lim = q.f(.72f, .95f), e = dot(n, k) * d; if (e > lim) d *= lim / e; }
            vec3 p = o + n * rr * d; if (p.y > flatTop) p.y = flatTop + (p.y - flatTop) * .15f;
            vert(p, n, {float(s) / seg, float(j) / rings}, -1, mix(.45f, 1, sat(n.y * .6f + .75f)));
        }
        uint32_t w = uint32_t(seg + 1), b0 = uint32_t(v0);
        for (uint32_t j = 0; j < uint32_t(rings); j++) for (uint32_t s = 0; s < uint32_t(seg); s++) quad(b0 + j * w + s, b0 + j * w + s + 1, b0 + (j + 1) * w + s + 1, b0 + (j + 1) * w + s);
        smoothNormals(v0, i0);
    }
    // Ball of leaf cards with normals bent outwards, so it lights like one soft volume.
    void canopy(vec3 o, vec3 rr, int cards, float size, vec3 centre) {
        for (int k = 0; k < cards; k++) {
            float y = 1 - 2 * (k + .5f) / cards, a = k * 2.39996f + r.f(-.3f, .3f), q = sqrtf(std::max(0.f, 1 - y * y));
            vec3 d{q * cosf(a), y, q * sinf(a)}, p = o + d * rr * r.f(.72f, 1.f);
            vec3 face = norm(d + vec3{r.f(-.55f, .55f), r.f(-.3f, .6f), r.f(-.55f, .55f)}), u = norm(cross(face, vec3{r.f(-1, 1), r.f(-1, 1), r.f(-1, 1)})), w = cross(face, u);
            float s = size * r.f(.75f, 1.25f); vec3 n = norm(norm(p - centre) + d * .6f + vec3{0, .25f, 0});
            float shade = sat(.42f + .42f * d.y + .30f * (p.y - centre.y) / std::max(rr.y, .1f));
            uint32_t i0 = vert(p - u * s - w * s, n, {0, 0}, .7f, shade), i1 = vert(p + u * s - w * s, n, {1, 0}, .8f, shade), i2 = vert(p + u * s + w * s, n, {1, 1}, .9f, shade), i3 = vert(p - u * s + w * s, n, {0, 1}, .8f, shade);
            quad(i0, i1, i2, i3);
        }
    }
};
inline std::vector<vec3> bend(vec3 a, vec3 b, vec3 c, int n) {
    std::vector<vec3> p;
    for (int i = 0; i <= n; i++) { float t = float(i) / n; p.push_back(a * ((1 - t) * (1 - t)) + b * (2 * t * (1 - t)) + c * (t * t)); }
    return p;
}
inline const vec3 BARK{.17f, .115f, .085f}, WOOD{.27f, .175f, .10f}, BRASS{.52f, .36f, .13f}, CREAM{.62f, .54f, .42f}, REDCORAL{.52f, .17f, .13f};

inline std::vector<vec2> profile(const std::vector<vec2>& k, int n) { // Catmull-Rom through (radius, y)
    std::vector<vec2> o; int m = int(k.size()) - 1;
    for (int i = 0; i <= n; i++) {
        float f = float(i) / n * m; int s = std::min(int(f), m - 1); float t = f - s, t2 = t * t, t3 = t2 * t;
        auto P = [&](int q) { return k[size_t(std::clamp(q, 0, m))]; };
        vec2 v = (P(s) * 2 + (P(s + 1) - P(s - 1)) * t + (P(s - 1) * 2 - P(s) * 5 + P(s + 1) * 4 - P(s + 2)) * t2 + (P(s) * 3 - P(s - 1) - P(s + 1) * 3 + P(s + 2)) * t3) * .5f;
        o.push_back({std::max(v.x, .001f), v.y});
    }
    return o;
}
inline vec3 around(float a, float r, float y = 0) { return {sinf(a) * r, y, cosf(a) * r}; }
inline auto even(float r) { return [r](float) { return r; }; }
inline void gear(Builder& b, vec3 o, vec3 axis, float R, float w, int teeth) {
    vec3 u = norm(cross(axis, fabsf(axis.y) > .9f ? vec3{1, 0, 0} : vec3{0, 1, 0})), v = cross(axis, u);
    b.rod(o - axis * w, o + axis * w, R, R, 22); for (float e : {-1.f, 1.f}) { uint32_t c = b.vert(o + axis * (w * e), axis * e); uint32_t p0 = 0; for (int k = 0; k <= 22; k++) { float a = k * TAU / 22; uint32_t p = b.vert(o + axis * (w * e) + (u * cosf(a) + v * sinf(a)) * R, axis * e); if (k) b.tri(c, p0, p); p0 = p; } }
    for (int k = 0; k < teeth; k++) { float a = k * TAU / teeth; vec3 d = u * cosf(a) + v * sinf(a); b.tube({o + d * (R * .85f), o + d * (R * 1.12f), o + d * (R * 1.30f)}, [&](float t) { return w * (1.25f - .35f * t); }, 4); }
    b.torus(o, axis, R * .52f, w * .9f, 18, 5);
}
void shingles(Builder& b, float R, float y0, float y1, int rows, vec3 col, bool curl); void houseModels(); /* house.cpp */ void farLing(int s); void ringLing(int s); void ringProps(); void ringFoods(); /* models3.cpp */ void landModels(); /* models4.cpp */ void rigModels(); /* models5.cpp */ void hornModels(); void trimEverything(); void relicModels(); /* relics.cpp */ /* gear.cpp */ void farProps(); void farFoods(); void machineModels(); void rancher(); // models2.cpp
