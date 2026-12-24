// Locked lands. Mist lies along their whole border until the keeper on the road is beaten, and in every land a grove of treasure opens only for whoever beats the boss of that land. Every boss drops one thing that nobody else has.
#include "game.h"
#include "rigs.h"
#include "net.h"
#include <algorithm>
#include <queue>
static const vec3 GOLDEN{1.f, .80f, .36f};
static vec4 lit(vec3 c, float a = 1) { return {c.x, c.y, c.z, a}; }
// ---- Where everything goes. The first way into each land is found by walking the roads from home, so there is always a keeper you can reach.
void World::findKeepers() {
    constexpr int STEP = 2; const int n = (grid - 1) / STEP; auto X = [&](int i) { return i * STEP * CELL - half; }; std::vector<int> from(size_t(n) * n, -1); std::vector<int> open, later, next; bool found[BIOMES] = {};
    auto id = [&](float x, float z) { return int((z + half) / (STEP * CELL)) * n + int((x + half) / (STEP * CELL)); }; for (vec2 s : {vec2{-74, -2}, vec2{74, -2}, vec2{4, 60}}) { const int k = id(s.x, s.y); from[size_t(k)] = k; open.push_back(k); }
    int entry[BIOMES]; std::fill_n(entry, int(BIOMES), -1);
    while (!open.empty() || !later.empty()) { if (open.empty()) std::swap(open, later); next.clear();
        for (int k : open) { const int ci = k % n, cj = k / n, was = biome(X(ci), X(cj)); for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) { const int i = ci + di, j = cj + dj; if (i < 0 || j < 0 || i >= n || j >= n) continue; const int q = j * n + i; if (from[size_t(q)] >= 0 || path(X(i), X(j)) < .30f) continue; from[size_t(q)] = k; const int b = biome(X(i), X(j)); if (b != was && wardenOf(b) >= 0) { if (!found[b]) found[b] = true, entry[b] = q; later.push_back(q); } else next.push_back(q); } }
        std::swap(open, next); }
    for (int w = BIOMES; w < BOSSES; w++) { const int b = landOf(w); int k = entry[b]; if (k < 0) { arena[w] = arena[b] + vec3{0, 0, 60}; way_in[b] = {arena[w], {0, 0, 1}, b, 0}; continue; }
        const vec3 e{X(k % n), 0, X(k / n)}; vec3 best = e; bool found_ = false; for (int lax = 0; lax < 2 && !found_; lax++) { float walked = 0; int at = k; // the second time a beach will do
        for (float most = 420; walked < most && from[size_t(at)] != at;) { const int p = from[size_t(at)]; walked += len(vec3{X(p % n) - X(at % n), 0, X(p / n) - X(at / n)}); at = p; const vec3 q{X(at % n), 0, X(at / n)}; if (walked < 34) { best = q; continue; }
            const float y = height(q.x, q.z); bool ok = !inYard(q.x, q.z, 60) && !inField(q.x, q.z, 24) && !inClimb(q.x, q.z, 24); for (float r : {11.f, 21.f}) for (float a = 0; a < TAU && ok; a += TAU / 12) { if (lax && r > 12) continue; const float h_ = height(q.x + cosf(a) * r, q.z + sinf(a) * r); ok = ok && h_ > (lax ? .5f : 1.f) && fabsf(h_ - y) < (r > 12 ? 7.f : 4.f); }
            for (auto& p2 : pools) ok = ok && hypotf(p2.x - q.x, p2.z - q.z) > p2.r + 22; for (int o = 0; o < w; o++) ok = ok && dist2d(arena[o], q) > 52; if (ok) { best = q; found_ = true; break; } } }
        best.y = height(best.x, best.z); arena[w] = best; vec3 d = e - best; d.y = 0; way_in[b] = {{e.x, height(e.x, e.z), e.z}, norm(d), b, 0}; }
}
void World::findGroves() {
    for (int b = 0; b < BIOMES; b++) { Rng r(uint32_t(8800 + b)); Grove& g = grove[b]; g = Grove(); for (float R = b < OUTER ? 27.f : 38.f; R > 15 && g.r == 0; R -= 4) for (int t = 0; t < 1500 && g.r == 0; t++) {
        const float x = BI[b].cx + r.f(-205, 205), z = BI[b].cz + r.f(-205, 205); if (biome(x, z) != b || hypotf(x, z) < 175 || inYard(x, z, R + 60) || inField(x, z, R + 12) || height(x, z) < 1.4f || inClimb(x, z, R + 6)) continue; bool ok = true; for (int w = 0; w < BOSSES; w++) ok = ok && dist2d(arena[w], {x, 0, z}) > R + (w < BIOMES ? 33 : 26);
        for (float q : {.5f, 1.f}) for (float a = 0; a < TAU && ok; a += TAU / 14) { const float px = x + cosf(a) * q * R, pz = z + sinf(a) * q * R; ok = biome(px, pz) == b && path(px, pz) < .05f && height(px, pz) > .8f && normal(px, pz).y > .80f; near(px, pz, [&](const Collider& c) { ok = ok && c.r < 3.2f; }); } for (auto& p : pools) ok = ok && (p.kind == ICE || hypotf(p.x - x, p.z - z) > p.r + R + 1); for (auto& i : gates) ok = ok && dist2d(i.p, {x, 0, z}) > R + 40; if (!ok) continue;
        auto room = [&](float px, float pz, float gap) { bool free = height(px, pz) > 1 && normal(px, pz).y > .86f; near(px, pz, [&](const Collider& c) { free = free && hypotf(c.x - px, c.z - pz) > c.r + gap; }); return free; };
        vec3 spot_[4]; for (int k = 0; k < 4 && ok; k++) { bool got = false; for (int s = 0; s < 60 && !got; s++) { const float a = k ? k * TAU / 3 + r.f(-.7f, .7f) : r.f(0, TAU), q = k ? r.f(.36f, .74f) * R : r.f(0, .24f) * R; const vec3 p{x + cosf(a) * q, 0, z + sinf(a) * q}; if (!room(p.x, p.z, k ? 1.3f : 2.2f)) continue; if (k && dist2d(p, spot_[0]) < 4) continue; spot_[k] = {p.x, height(p.x, p.z), p.z}; got = true; } ok = got; }
        if (!ok) continue; g.c = {x, height(x, z), z}; g.r = R; g.tree = spot_[0]; for (int k = 0; k < 3; k++) g.chest[k] = spot_[k + 1]; addCollider(g.tree.x, g.tree.z, .34f, g.tree.y + 3); } }
}
// ---- Rules
bool Game::roadOpen(int b) const { const int w = wardenOf(b); return w < 0 || bossDown[w] || bossDown[b]; }
bool Game::groveOpen(int b) const { return bossDown[b]; }
static std::string whereTo(vec3 from, vec3 to) { static const char* const N[8] = {"south", "southeast", "east", "northeast", "north", "northwest", "west", "southwest"}; const vec3 k = to - from; return std::to_string(int(hypotf(k.x, k.z) / 10 + .5f) * 10) + " m " + N[int(floorf(wrapAngle(atan2f(k.x, k.z)) / (PI / 4) + 8.5f)) % 8]; }
std::string Game::roadShut(int b) const {
    const int w = wardenOf(b); if (b == HEART && (bossesDown(0, HEART) < HEART || kinds() < HEART_KINDS)) { const int left = HEART - bossesDown(0, HEART); return left ? "The last keeper sleeps until every other boss is beaten. " + std::to_string(left) + " to go" : "The last keeper wants to see " + std::to_string(HEART_KINDS) + " kinds of friends. You know " + std::to_string(kinds()); }
    return std::string(BI[b].name) + " is locked. Beat " + BOSS[w].name + ", " + whereTo(p, g_world.arena[w]) + " of here";
}
bool Game::keepOut(vec3 old, float dt) { // mist pushes you back to the side you came from, on foot, swimming or in the air
    const World& W = g_world; bool hit_ = false; auto shut = [&](float x, float z) { const int b = W.biome(x, z); return b != W.biome(old.x, old.z) && !roadOpen(b); };
    if (shut(p.x, p.z)) { const int b = W.biome(p.x, p.z); if (!shut(p.x, old.z)) p.z = old.z, v.z = 0; else if (!shut(old.x, p.z)) p.x = old.x, v.x = 0; else p.x = old.x, p.z = old.z, v.x = v.z = 0; if (hintT <= 0) say(roadShut(b)), hintT = 4.5f, sfx(S_WARN, .3f, .7f); hit_ = true; }
    for (int b = 0; b < BIOMES; b++) if (const Grove& g = W.grove[b]; g.r > 0 && !groveOpen(b)) { const float d0 = dist2d(old, g.c), d1 = dist2d(p, g.c), edge = g.r + .4f; if (d1 >= edge || d0 < g.r - 1) continue; const vec3 k = d1 > .1f ? norm(vec3{p.x - g.c.x, 0, p.z - g.c.z}) : vec3{0, 0, 1}; p.x = g.c.x + k.x * edge; p.z = g.c.z + k.z * edge; const float in_ = std::min(0.f, v.x * k.x + v.z * k.z); v.x -= k.x * in_; v.z -= k.z * in_; if (hintT <= 0) say(std::string("A treasure grove. It opens when you beat ") + BOSS[b].name), hintT = 4.5f, sfx(S_WARN, .3f, .8f); hit_ = true; }
    for (int w = BIOMES; w < BOSSES; w++) if (!bossDown[w] && !(boss.on && boss.biome == w)) { vec3 k = p - W.arena[w]; k.y = 0; const float d = len(k), R = BOSS[w].size * .52f; if (d < R && d > .01f && p.y < W.arena[w].y + BOSS[w].size) p.x = W.arena[w].x + k.x / d * R, p.z = W.arena[w].z + k.z / d * R; }
    (void)dt; return hit_;
}
vec3 Game::relicSpot(int i) { vec3 q = g_world.arena[i] + vec3{0, 0, i < BIOMES ? 3.4f : 0.f}; q.y = isDeep(i) ? g_world.height(q.x, q.z) : std::max(0.f, g_world.height(q.x, q.z)); return q; }
void Game::updateRelics() { // whatever a boss dropped waits where it fell until somebody walks up to it
    if (guest()) return; for (int i = 0; i < ALLBOSSES; i++) if (bossDown[i] && !relic[i]) { const vec3 at = relicSpot(i); int who_ = -1; each([&](Player& q) { if (who_ < 0 && !q.dead() && dist2d(q.p, at) < 2.3f && fabsf(q.p.y - at.y) < 4) who_ = q.who; }); if (who_ < 0) continue;
        relic[i] = true; const uint32_t was = g_ears; g_ears = ~0u; announce(6, RELIC[i], BOSS[i].perk); toast(std::string("Only ") + BOSS[i].name + " drops this"); sfx(S_QUEST); sfx(S_UPGRADE, .7f); g_ears = was; listen(at); burst(at + vec3{0, 1.2f, 0}, PT_SPARK, 70, lit(GOLDEN), 8, .32f, 1.7f, 3); burst(at + vec3{0, 1.2f, 0}, PT_GLOW, 30, lit({1.f, .8f, .4f}), 5, .4f, 1.2f, 3); g_ears = was; save(); }
}
void Game::pickGems(int b) {
    if (guest()) { g_net.ask(C_GEM, b); return; } const Grove& g = g_world.grove[b]; if (g.r <= 0 || !groveOpen(b) || gemDay[b] == day || dist2d(g.tree, p) > 9) return; gemDay[b] = day; const int sp = nativeOf(b, 1);
    for (int k = 0; k < 12; k++) { Item it; it.id = {K_RUBY, int8_t(k % 3 ? sp : nativeOf(b))}; const float a = k * TAU / 12; it.p = g.tree + vec3{cosf(a) * .9f, 2.2f, sinf(a) * .9f}; it.v = {cosf(a) * 2.2f, 3, sinf(a) * 2.2f}; items.push_back(it); }
    sfx(S_RUBY); sfx(S_QUEST, .6f); burst(g.tree + vec3{0, 2.4f, 0}, PT_SPARK, 50, lit({.5f, 1.f, .8f}), 6, .3f, 1.5f, 3); toast("The gem tree grows new ones by tomorrow");
}
int Game::royalCoins(int b) const { return (600 + 550 * RULE[b].pay) * (relic[wardenOf(BONES)] ? 2 : 1); }
// ---- What it looks like
void Game::drawLocks(Scene& s) {
    for (int b = OUTER; b < BIOMES; b++) if (const vec3 at = g_world.arena[b]; !bossDown[b] && RULE[b].from >= 0 && !(boss.on && boss.biome == b) && dist2d(at, s.cam) < 130) for (int k = 0; k < 2; k++) if (bell[b][k] < RULE[b].gift) { const float a = time * .8f + k * PI; const vec3 q = at + vec3{sinf(a) * .75f, 3.5f + .10f * sinf(time * 2 + k), cosf(a) * .75f}; const vec3 c = SP[nativeOf(b, k)].rubyCol; s.add(ME_RUBY, q, time * 1.5f, {1.7f, 1.7f, 1.7f}, c); s.glow.push_back({q, .7f, {c.x, c.y, c.z, .30f}, PT_GLOW, 0}); } // what the bell still wants floats above it
    const World& W = g_world; const vec3 cam = s.cam; const vec4 mist{.62f, .84f, .96f, 2.f}, gold{1.f, .80f, .36f, 2.f}; auto wall = [&](vec3 a, vec3 b, float h, vec4 c) { const float y = std::max(-3.f, std::min(W.height(a.x, a.z), W.height(b.x, b.z)) - 3); a.y = b.y = y; s.walls.push_back({a, b, h, c}); };
    // Along the border: small squares around the camera, and in each the line where a locked land begins.
    bool shut[BIOMES], any = false; for (int b = 0; b < BIOMES; b++) shut[b] = !roadOpen(b), any = any || shut[b];
    if (any && !atTitle()) { constexpr int N = 40; constexpr float D = 12; const float x0 = (floorf(cam.x / D) - N / 2) * D, z0 = (floorf(cam.z / D) - N / 2) * D, lim = HALF_WORLD - 6; bool in[N + 1][N + 1]; auto at = [&](float x, float z) { return fabsf(x) < lim && fabsf(z) < lim && shut[W.biome(x, z)]; };
        for (int j = 0; j <= N; j++) for (int i = 0; i <= N; i++) in[j][i] = at(x0 + i * D, z0 + j * D);
        for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { const bool c[4] = {in[j][i], in[j][i + 1], in[j + 1][i + 1], in[j + 1][i]}; if (c[0] == c[1] && c[1] == c[2] && c[2] == c[3]) continue; const vec2 q[4] = {{x0 + i * D, z0 + j * D}, {x0 + (i + 1) * D, z0 + j * D}, {x0 + (i + 1) * D, z0 + (j + 1) * D}, {x0 + i * D, z0 + (j + 1) * D}}; vec3 hit_[4]; int n = 0;
            for (int k = 0; k < 4; k++) if (c[k] != c[(k + 1) % 4]) { vec2 a = q[k], b = q[(k + 1) % 4]; if (k > 1) std::swap(a, b); const bool ca = at(a.x, a.y); for (int t = 0; t < 5; t++) { const vec2 m{(a.x + b.x) / 2, (a.y + b.y) / 2}; (at(m.x, m.y) == ca ? a : b) = m; } hit_[n++] = {(a.x + b.x) / 2, 0, (a.y + b.y) / 2}; }
            for (int k = 0; k + 1 < n; k += 2) wall(hit_[k], hit_[k + 1], 34, mist); } }
    for (int b = 0; b < BIOMES; b++) if (const Grove& g = W.grove[b]; g.r > 0 && dist2d(g.c, cam) < 330) { const bool open = groveOpen(b); if (!open) for (int k = 0; k < 26; k++) wall(g.c + around_(k * TAU / 26, g.r), g.c + around_((k + 1) * TAU / 26, g.r), 15, gold);
        s.add(ME_GEMTREE, g.tree, g.c.x, {1.15f, 1.15f, 1.15f}); s.lights.push_back({g.tree + vec3{0, 2.6f, 0}, 13, {.42f, 1.0f, .80f}}); if (gemDay[b] != day) for (int k = 0; k < 12; k++) { const float a = k * TAU / 12 + .2f, z = 1.9f; const vec3 q = g.tree + around_(a, 1.05f + .42f * (k % 3), 2.05f + .34f * (k % 4) + .04f * sinf(time * 1.7f + k)); s.add(ME_RUBY, q, time * .6f + k, {z, z, z}, SP[nativeOf(b, k % 3 ? 1 : 0)].rubyCol); }
        for (int k = 0; k < 10; k++) { const float t = fmodf(time * .16f + k * .1f, 1.f), a = k * 2.4f + time * .2f; s.glow.push_back({g.c + around_(a, g.r * (.25f + .07f * k), .4f + 6 * t), .16f, {1.f, .82f, .42f, .55f * sinf(t * PI)}, PT_GLOW, 0}); } }
    for (int w = BIOMES; w < BOSSES; w++) if (!bossDown[w] && !(boss.on && boss.biome == w) && dist2d(W.arena[w], cam) < 330) { const float k = dist2d(p, W.arena[w]), z = BOSS[w].size, br = 1 + .012f * sinf(time * 1.6f + w); float yaw_ = atan2f(-W.way_in[landOf(w)].along.x, -W.way_in[landOf(w)].along.z); if (k < 30) yaw_ += wrapAngle(atan2f(p.x - W.arena[w].x, p.z - W.arena[w].z) - yaw_) * smooth(30, 16, k); drawKeeper(s, w, W.arena[w], yaw_, {z, z * br, z}, false); }
    for (int i = 0; i < ALLBOSSES; i++) if (bossDown[i] && !relic[i] && dist2d(W.arena[i], cam) < 330) { const vec3 q = relicSpot(i); const float z = 1.9f; s.add(ME_RELIC0 + i, q + vec3{0, .55f + .10f * sinf(time * 2), 0}, time * 1.1f, {z, z, z}); s.lights.push_back({q + vec3{0, 1.3f, 0}, 11, {1.3f, .92f, .42f}}); for (int k = 0; k < 16; k++) s.glow.push_back({q + vec3{0, .4f + k * .95f, 0}, .85f - .03f * k, {1.f, .80f, .38f, .20f * (1 - k / 16.f)}, PT_GLOW, 0}); s.discs.push_back({q, 1.2f, 4, {0, 0, 0, .4f}, 0}); }
}
void Game::drawKeeper(Scene& s, int w, vec3 at, float yaw_, vec3 z, bool hurt_) {
    const vec3 f = yawDir(yaw_); drawKeeperBody(s, w, landOf(w), at, yaw_, z, hurt_, boss.on && boss.biome == w ? &boss : nullptr, eyesNear(at));
    s.lights.push_back({at + f * (z.x * .8f) + vec3{0, z.y * .8f, 0}, 10, {1.1f, .78f, .34f}}); s.discs.push_back({at, z.x * .8f, 4, {0, 0, 0, .55f}, 0});
}
