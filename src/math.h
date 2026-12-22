#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
constexpr float PI = 3.14159265f, TAU = 6.2831853f;
struct vec2 { float x = 0, y = 0; };
struct vec3 { float x = 0, y = 0, z = 0; };
struct vec4 { float x = 0, y = 0, z = 0, w = 0; };
inline vec2 operator+(vec2 a, vec2 b) { return {a.x + b.x, a.y + b.y}; }
inline vec2 operator-(vec2 a, vec2 b) { return {a.x - b.x, a.y - b.y}; }
inline vec2 operator*(vec2 a, float s) { return {a.x * s, a.y * s}; }
inline float dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }
inline float len(vec2 a) { return sqrtf(dot(a, a)); }
inline vec3 operator+(vec3 a, vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline vec3 operator-(vec3 a, vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline vec3 operator-(vec3 a) { return {-a.x, -a.y, -a.z}; }
inline vec3 operator*(vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline vec3 operator*(vec3 a, vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline vec3& operator+=(vec3& a, vec3 b) { return a = a + b; }
inline vec3& operator*=(vec3& a, float s) { return a = a * s; }
inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline vec3 cross(vec3 a, vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(vec3 a) { return sqrtf(dot(a, a)); }
inline vec3 norm(vec3 a) { float l = len(a); return l > 1e-7f ? a * (1 / l) : vec3{0, 1, 0}; }
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sat(float x) { return clampf(x, 0, 1); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline vec3 mix(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
inline float smooth(float a, float b, float x) { x = sat((x - a) / (b - a)); return x * x * (3 - 2 * x); }
// Frame-rate independent approach factor.
inline float damp(float rate, float dt) { return 1 - expf(-rate * dt); }
inline float wrapAngle(float a) { while (a > PI) a -= TAU; while (a < -PI) a += TAU; return a; }
inline float dist2d(vec3 a, vec3 b) { return hypotf(a.x - b.x, a.z - b.z); }
// yaw 0 looks toward +z.
inline vec3 yawDir(float yaw) { return {sinf(yaw), 0, cosf(yaw)}; }

struct mat4 { float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; };
inline mat4 operator*(const mat4& a, const mat4& b) {
    mat4 r;
    for (int c = 0; c < 4; c++) for (int i = 0; i < 4; i++) {
        float s = 0;
        for (int k = 0; k < 4; k++) s += a.m[k * 4 + i] * b.m[c * 4 + k];
        r.m[c * 4 + i] = s;
    }
    return r;
}
inline vec3 xform(const mat4& m, vec3 p) {
    return {m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z + m.m[12], m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z + m.m[13],
            m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z + m.m[14]};
}
inline vec3 xdir(const mat4& m, vec3 p) {
    return {m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z, m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z, m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z};
}
inline vec4 xform4(const mat4& m, vec3 p) {
    vec3 r = xform(m, p);
    return {r.x, r.y, r.z, m.m[3] * p.x + m.m[7] * p.y + m.m[11] * p.z + m.m[15]};
}
inline mat4 translate(vec3 t) { mat4 r; r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z; return r; }
inline mat4 scale(vec3 s) { mat4 r; r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z; return r; }
inline mat4 rotX(float a) { mat4 r; float c = cosf(a), s = sinf(a); r.m[5] = c; r.m[6] = s; r.m[9] = -s; r.m[10] = c; return r; }
inline mat4 rotY(float a) { mat4 r; float c = cosf(a), s = sinf(a); r.m[0] = c; r.m[2] = -s; r.m[8] = s; r.m[10] = c; return r; }
inline mat4 rotZ(float a) { mat4 r; float c = cosf(a), s = sinf(a); r.m[0] = c; r.m[1] = s; r.m[4] = -s; r.m[5] = c; return r; }
inline mat4 perspective(float fovy, float asp, float n, float f) {
    mat4 r; float t = 1 / tanf(fovy / 2);
    for (float& v : r.m) v = 0;
    r.m[0] = t / asp; r.m[5] = t; r.m[10] = (f + n) / (n - f); r.m[11] = -1; r.m[14] = 2 * f * n / (n - f);
    return r;
}
inline mat4 ortho(float l, float r_, float b, float t, float n, float f) {
    mat4 r; r.m[0] = 2 / (r_ - l); r.m[5] = 2 / (t - b); r.m[10] = -2 / (f - n);
    r.m[12] = -(r_ + l) / (r_ - l); r.m[13] = -(t + b) / (t - b); r.m[14] = -(f + n) / (f - n);
    return r;
}
inline mat4 lookAt(vec3 e, vec3 c, vec3 up) {
    vec3 f = norm(c - e), s = norm(cross(f, up)), u = cross(s, f);
    mat4 r;
    r.m[0] = s.x; r.m[4] = s.y; r.m[8] = s.z; r.m[1] = u.x; r.m[5] = u.y; r.m[9] = u.z;
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
    r.m[12] = -dot(s, e); r.m[13] = -dot(u, e); r.m[14] = dot(f, e);
    return r;
}
inline mat4 inverse(const mat4& a) {
    const float* m = a.m; float inv[16]; mat4 r;
    float aug[4][8];
    for (int i = 0; i < 4; i++) for (int j = 0; j < 8; j++) aug[i][j] = j < 4 ? m[j * 4 + i] : (j - 4 == i);
    for (int i = 0; i < 4; i++) {
        int p = i;
        for (int k = i + 1; k < 4; k++) if (fabsf(aug[k][i]) > fabsf(aug[p][i])) p = k;
        for (int j = 0; j < 8; j++) std::swap(aug[i][j], aug[p][j]);
        float d = 1 / aug[i][i];
        for (int j = 0; j < 8; j++) aug[i][j] *= d;
        for (int k = 0; k < 4; k++) if (k != i) {
            float f = aug[k][i];
            for (int j = 0; j < 8; j++) aug[k][j] -= f * aug[i][j];
        }
    }
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) inv[j * 4 + i] = aug[i][j + 4];
    for (int i = 0; i < 16; i++) r.m[i] = inv[i];
    return r;
}

struct Rng {
    uint32_t s;
    explicit Rng(uint32_t seed = 1) : s(seed * 2654435761u ^ 0x9E3779B9u) { if (!s) s = 1; next(); next(); }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (next() >> 8) * (1.f / 16777216.f); }
    float f(float a, float b) { return a + (b - a) * f(); }
    int i(int n) { return int(next() % uint32_t(n)); }
};
inline uint32_t hashi(int x, int y, int z = 0) {
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(z) * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16);
}
inline float hashf(int x, int y, int z = 0) { return (hashi(x, y, z) & 0xffffff) * (1.f / 16777215.f); }
// Value noise in 0..1; period > 0 makes it tile.
inline float vnoise(float x, float y, int period = 0, int seed = 0) {
    int xi = int(floorf(x)), yi = int(floorf(y));
    float fx = x - xi, fy = y - yi;
    fx = fx * fx * fx * (fx * (fx * 6 - 15) + 10); fy = fy * fy * fy * (fy * (fy * 6 - 15) + 10);
    auto w = [&](int v) { return period ? ((v % period) + period) % period : v; };
    float a = hashf(w(xi), w(yi), seed), b = hashf(w(xi + 1), w(yi), seed), c = hashf(w(xi), w(yi + 1), seed), d = hashf(w(xi + 1), w(yi + 1), seed);
    return mix(mix(a, b, fx), mix(c, d, fx), fy);
}
inline float fbm(float x, float y, int oct, int period = 0, int seed = 0) {
    float s = 0, a = .5f, t = 0;
    for (int i = 0; i < oct; i++) { s += a * vnoise(x, y, period, seed + i); t += a; x *= 2; y *= 2; period *= 2; a *= .5f; }
    return s / t;
}
