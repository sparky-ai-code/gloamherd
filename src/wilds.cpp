// What makes the lands worth exploring: the moving steps of the great climbs, and the star on top of each one.
#include "util.h"
#include "net.h"
#include "lands.h"
static World& W = g_world;
int Game::stars() const { int n = 0; for (bool b : star) n += b; return n; }
static vec3 starSpot(int b) { return W.climb[b].top + vec3{0, 1.5f, 0}; }
void Game::updateStars() {
    if (guest()) return; for (int b = 0; b < BIOMES; b++) if (W.climb[b].r > 0 && !star[b]) { const vec3 at = starSpot(b); bool got = false; each([&](Player& q) { got = got || (!q.dead() && dist2d(q.p, at) < 2.1f && fabsf(q.p.y + 1 - at.y) < 2.4f); }); if (!got) continue;
        star[b] = true; const uint32_t was = g_ears; g_ears = ~0u; announce(6, COURSE[b].name, "A star! Everybody gets +5 health and +5 stamina"); toast(std::to_string(stars()) + " of " + std::to_string(BIOMES) + " stars found"); sfx(S_QUEST); sfx(S_WIN, .5f, 1.4f); g_ears = was; listen(at); burst(at, PT_SPARK, 70, c4(GOLD), 8, .32f, 1.7f, 3); burst(at, PT_GLOW, 30, {1, .9f, .5f, 1}, 5, .4f, 1.2f, 3); g_ears = was; save(); }
}
void Game::drawWilds(Scene& s) {
    const vec3 cam = s.cam; for (auto& l : W.ledges) if (l.mesh >= 0 && dist2d(l.p, cam) < 260) { // the steps that move or fade
        float z = 1; if (l.kind == L_FADE) { const float k = sinf(time * 1.05f + l.phase); z = smooth(-.58f, -.38f, k); if (z < .03f) continue; if (k < 0 && cosf(time * 1.05f + l.phase) < 0) z *= 1 - .06f * (1 + sinf(time * 30)); } // it trembles before it goes
        s.add(l.mesh, l.p + vec3{0, ledgeLift(l, time), 0}, l.yaw, vec3{l.s, l.s, l.s} * z, l.tint); }
    for (int b = 0; b < BIOMES; b++) if (W.climb[b].r > 0 && !star[b]) { const vec3 at = starSpot(b) + vec3{0, .16f * sinf(time * 1.8f + b), 0}; const float d = dist2d(at, cam); if (d > 420) continue; if (d < 200) s.add(ME_STAR, at, time * 1.1f, {1, 1, 1}); const float far_ = 1.6f + d * .012f; s.glow.push_back({at, far_ * (1 + .08f * sinf(time * 3)), {1.f, .78f, .30f, .55f}, PT_GLOW, 0}); for (int k = 0; k < 4; k++) s.glow.push_back({at + vec3{0, 2.f + k * 3.2f, 0}, far_ * (.9f - .16f * k), {1.f, .74f, .30f, .20f - .04f * k}, PT_GLOW, 0}); if (d < 60) s.lights.push_back({at, 11, {1.6f, 1.05f, .40f}}); }
}
