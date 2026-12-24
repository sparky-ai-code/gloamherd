// The true shape of everything that stands around: rocks, towers, trees and houses. It says how high the top is at any spot, so you can land on it and stand there.
#include "world.h"
#include <algorithm>
namespace {
constexpr int N = 48; constexpr float NONE = -1e6f;
struct Shape { float wide = 0, low = 0; std::vector<float> top; }; // low: for trees. Whatever hangs lower than this is only leaves to walk through
std::vector<Shape> shapes(MESHES);
enum Sort { NOT, ROCK, TREE };
Sort sortOf(int m) {
    switch (m) {
    case ME_TREE_A: case ME_TREE_B: case ME_TREE_FAR: case ME_VIOLET_TREE: case ME_PALM: case ME_SHROOM_A: case ME_SHROOM_B: case ME_PINE: case ME_BLOSSOM: case ME_MANGROVE: case ME_ACACIA: case ME_JUNGLE: case ME_BAMBOO: case ME_HEARTTREE: case ME_BURNT: case ME_LOLLIPOP: case ME_ARCH: case ME_FANCORAL: case ME_RIBS: case ME_GEMTREE: case ME_CANE: case ME_BIGFLOWER: return TREE;
    case ME_ROCK_A: case ME_ROCK_B: case ME_TOWER: case ME_CRYSTAL: case ME_SPIRE: case ME_ICESPIRE: case ME_MARKET: case ME_WORKSHOP: case ME_MILL: case ME_ALTAR: case ME_STONE: case ME_STATUE: case ME_CACTUS: case ME_GUMDROP: case ME_SKULL: case ME_TOMB: case ME_PUMPKIN: case ME_PIPES: case ME_COGSTONE: case ME_METEOR: case ME_TORO: case ME_SHELL: case ME_DRAGONEGG: case ME_OBELISK: case ME_TERMITE: case ME_BENCH: case ME_SNOWMAN: case ME_LAMP: return ROCK;
    case ME_OAK: case ME_BAOBAB: case ME_SPINE: case ME_THORNSPIRE: case ME_CLOCK: case ME_CROOK: case ME_WRECK: return TREE;
    case ME_GEODE: case ME_ORGAN: case ME_HIVE: case ME_CAKE: case ME_PAGODA: case ME_GEARWHEEL: case ME_COLUMNS: case ME_HONEYPOT: case ME_WAXCOMB: case ME_PILLAR: case ME_SEARUIN: case ME_TABLECORAL: case ME_BRAINCORAL: return ROCK;
    default: return m >= ME_WINDPINE && m <= ME_CROOKTREE ? TREE : NOT;
    }
}
const Shape& shapeOf(int m) { // looks down on the model and remembers the highest point under every spot
    Shape& S = shapes[size_t(m)]; if (S.wide > 0) return S; const Mesh& M = g_mesh[m]; S.top.assign(N * N, NONE); for (auto& v : M.v) S.wide = std::max({S.wide, fabsf(v.p.x), fabsf(v.p.z)}); S.wide = std::max(S.wide, .01f) * 1.02f; S.low = sortOf(m) == TREE ? M.top * .30f : NONE;
    const float k = N / (2 * S.wide); auto put = [&](float x, float z, float y) { if (y < S.low) return; const int i = std::clamp(int((x + S.wide) * k), 0, N - 1), j = std::clamp(int((z + S.wide) * k), 0, N - 1); float& t = S.top[size_t(j * N + i)]; t = std::max(t, y); };
    for (size_t t = 0; t + 2 < M.i.size(); t += 3) { const vec3 a = M.v[M.i[t]].p, b = M.v[M.i[t + 1]].p, c = M.v[M.i[t + 2]].p; const float reach = std::max({hypotf(b.x - a.x, b.z - a.z), hypotf(c.x - a.x, c.z - a.z), hypotf(c.x - b.x, c.z - b.z)}); const int n = std::clamp(int(reach * k * 1.3f) + 1, 1, 60); for (int p = 0; p <= n; p++) for (int q = 0; q + p <= n; q++) { const float u = float(p) / n, w = float(q) / n; const vec3 o = a + (b - a) * u + (c - a) * w; put(o.x, o.z, o.y); } }
    if (S.low > NONE) { const std::vector<float> was = S.top; for (int j = 1; j < N - 1; j++) for (int i = 1; i < N - 1; i++) if (float& t = S.top[size_t(j * N + i)]; t <= NONE) for (int d : {-1, 1, -N, N}) t = std::max(t, was[size_t(j * N + i + d)]); } // close the small holes between the leaves
    return S;
}
} // namespace
bool World::climbable(int m) const { return sortOf(m) == ROCK && !(m >= ME_BLOCK && m <= ME_GEARWHEEL); }
float World::solidTop(const Solid& s, float x, float z) const { // NONE where there is nothing
    const Shape& S = shapeOf(s.mesh); const float dx = x - s.p.x, dz = z - s.p.z, c = cosf(s.yaw), n = sinf(s.yaw), lx = (dx * c - dz * n) / s.s.x, lz = (dx * n + dz * c) / s.s.z; if (std::max(fabsf(lx), fabsf(lz)) >= S.wide) return NONE;
    const float u = (lx + S.wide) * N / (2 * S.wide) - .5f, v = (lz + S.wide) * N / (2 * S.wide) - .5f; const int i = int(floorf(u)), j = int(floorf(v)); float sum = 0, w = 0; for (int b = 0; b < 2; b++) for (int a = 0; a < 2; a++) { if (i + a < 0 || j + b < 0 || i + a >= N || j + b >= N) continue; const float t = S.top[size_t((j + b) * N + i + a)], k = (a ? u - i : 1 - u + i) * (b ? v - j : 1 - v + j); if (t > NONE) sum += t * k, w += k; }
    return w < .3f ? NONE : s.p.y + sum / w * s.s.y;
}
void World::findSolids() {
    solids.clear(); solidAt.assign(size_t(nb * nb), {}); for (auto* list : {&ranges, &sea}) for (auto& r : *list) if (const Sort k = sortOf(r.mesh); k != NOT) { const Shape& S = shapeOf(r.mesh); const float top = g_mesh[r.mesh].top; for (uint32_t i = r.first; i < r.first + r.count; i++) { const Instance& q = props[i]; if (top * q.scale.y < .5f || S.wide * q.scale.x < .3f) continue; Solid s; s.p = q.pos; s.yaw = q.yaw; s.s = q.scale; s.mesh = r.mesh; const int id = int(solids.size()); solids.push_back(s);
        const float R = S.wide * 1.42f * std::max(q.scale.x, q.scale.z) + .5f; for (int b = std::max(0, int((s.p.z - R + half) / 16)); b <= std::min(nb - 1, int((s.p.z + R + half) / 16)); b++) for (int a = std::max(0, int((s.p.x - R + half) / 16)); a <= std::min(nb - 1, int((s.p.x + R + half) / 16)); a++) solidAt[size_t(b * nb + a)].push_back(id); } }
    for (auto& c : col) { c.solid = -1; float best = .35f; nearSolids(c.x, c.z, [&](const Solid& s, int id) { const float d = hypotf(s.p.x - c.x, s.p.z - c.z); if (d < best) best = d, c.solid = id; }); if (c.solid >= 0) { const Solid& s = solids[size_t(c.solid)]; c.top = s.p.y + g_mesh[s.mesh].top * s.s.y; } } // now nothing is taller than it looks
}
World::Stand World::stand(vec3& p, vec3 old, float t, bool ground) const { // keeps a body out of things, and says what it could stand on. old is where it was a moment ago
    constexpr float R = .42f, STEP = .55f; Stand s; s.y = NONE;
    auto under = [&](const Collider& c, float x, float z) { float y = solidTop(solids[size_t(c.solid)], x, z); if (y <= NONE) { const float d = std::max(.01f, hypotf(x - c.x, z - c.z)), k = std::min(1.f, c.r * .9f / d); y = solidTop(solids[size_t(c.solid)], c.x + (x - c.x) * k, c.z + (z - c.z) * k); } return y > NONE ? y : c.top; };
    near(p.x, p.z, [&](const Collider& c) { const float dx = p.x - c.x, dz = p.z - c.z, d = hypotf(dx, dz), m = c.r + R; if (d >= m || d < 1e-4f) return; if (c.solid < 0) { if (p.y > c.top - .3f) return; p.x = c.x + dx / d * m; p.z = c.z + dz / d * m; return; }
        auto shut = [&](float x, float z) { return hypotf(x - c.x, z - c.z) < m && std::max(p.y, old.y) < under(c, x, z) - STEP; }; if (!shut(p.x, p.z)) return;
        const vec3 in{-dx / d, 0, -dz / d}; if (climbable(solids[size_t(c.solid)].mesh)) s.to = in;
        if (hypotf(old.x - c.x, old.z - c.z) >= m - .05f || shut(old.x, old.z)) { const float out = std::min(m - d, std::max(.12f, hypotf(p.x - old.x, p.z - old.z) + .02f)); p.x -= in.x * out; p.z -= in.z * out; return; } // eased out, never thrown
        const vec3 go = p - old; const float into = go.x * in.x + go.z * in.z; if (into <= 0) return; /* leaving is always allowed */ const vec3 q = old + go - in * into; const float out = shut(q.x, q.z) ? std::min(m - d, hypotf(go.x, go.z) + .02f) : 0.f; p.x = q.x - in.x * out; p.z = q.z - in.z * out; }); // slide along it
    const float feet = std::max(p.y, old.y); nearSolids(p.x, p.z, [&](const Solid& q, int) { const float y = solidTop(q, p.x, p.z); if (y > s.y && y <= feet + (ground ? STEP : .3f)) s.y = y, s.on = ON_THING, s.kind = L_FIRM; });
    if (ground && s.on == ON_THING && s.y > old.y + .05f) { // too steep to walk up, but you can still jump
        const float dx = p.x - old.x, dz = p.z - old.z, l = hypotf(dx, dz); if (l > .004f && s.y - old.y > l * 1.9f + .10f) {
            auto top = [&](float x, float z) { float t_ = NONE; nearSolids(x, z, [&](const Solid& q, int) { const float y = solidTop(q, x, z); t_ = std::max(t_, y); }); return t_; }; constexpr float E = .30f; // which way is up, then go along the slope
            auto at = [&](float x, float z) { const float y = top(x, z); return y > NONE ? y : old.y - E; }; vec3 up{at(old.x + E, old.z) - at(old.x - E, old.z), 0, at(old.x, old.z + E) - at(old.x, old.z - E)}; const vec3 go{dx / l, 0, dz / l}; if (len(up) < .02f || dot(norm(up), go) < .3f) up = go; up = norm(up); bool rock = false; nearSolids(p.x, p.z, [&](const Solid& q, int) { if (climbable(q.mesh) && solidTop(q, p.x, p.z) >= s.y - .01f) rock = true; }); if (rock) s.to = up;
            const float into = std::max(0.f, dx * up.x + dz * up.z); vec3 q{old.x + dx - up.x * into, 0, old.z + dz - up.z * into}; const float y = top(q.x, q.z); if (y > old.y + l * 1.2f + .03f) q = old; p.x = q.x; p.z = q.z; s.y = NONE; s.on = ON_GROUND; nearSolids(p.x, p.z, [&](const Solid& w, int) { const float h_ = solidTop(w, p.x, p.z); if (h_ > s.y && h_ <= feet + .3f) s.y = h_, s.on = ON_THING; }); } }
    nearLedges(p.x, p.z, [&](const Ledge& l, int) { if (!ledgeThere(l, t)) return; const float top = l.p.y + ledgeLift(l, t); float dx = p.x - l.p.x, dz = p.z - l.p.z; bool in;
        if (l.r > 0) in = dx * dx + dz * dz < (l.r + .15f) * (l.r + .15f);
        else { const float c = cosf(l.yaw), n = sinf(l.yaw); float u = dx * c - dz * n, w = dx * n + dz * c; const float a = l.hx + R, b = l.hz + R; if (fabsf(u) >= a || fabsf(w) >= b) return; if (l.solid && feet < top - STEP && p.y + 1.7f > top - l.deep) { if (a - fabsf(u) < b - fabsf(w)) u = u < 0 ? -a : a; else w = w < 0 ? -b : b; p.x = l.p.x + u * c + w * n; p.z = l.p.z - u * n + w * c; return; } in = fabsf(u) < l.hx + .15f && fabsf(w) < l.hz + .15f; }
        if (in && feet >= top - STEP && top > s.y) s.y = top, s.on = ON_LEDGE, s.kind = l.kind; });
    return s;
}
