#include "util.h"
#include "net.h"
#include <algorithm>
#define W g_world
// Living in the houses: who sleeps where, the storage everybody shares, and the upgrades.
extern std::vector<vec4> homeWindows(int wide, int kind);
static vec3 spotOf(const Home& H, const Thing& t) { return {H.c.x + t.p.x, H.level(t.floor) + t.p.y, H.c.z + t.p.z}; }
static const Thing* bedThing(int bed, const Home*& H) { const size_t i = size_t(bed / BEDS_PER_HOME); if (i >= g_homes.all.size()) return nullptr; H = &g_homes.all[i]; for (auto& t : H->things) if (t.use == U_BED && t.floor == 1 + bed % BEDS_PER_HOME) return &t; return nullptr; }
void Game::layHomes() {
    g_homes.lay(bedsMade, homeWide, homeTall); std::vector<vec3> bare; std::vector<vec4> lanes; for (auto& H : g_homes.all) bare.push_back({H.c.x, H.c.z, H.R() + WALL + .9f});
    if (g_homes.all.size() > 1) { const float x = 10.1f, far_ = g_homes.all.back().door().z + 1.6f; lanes = {{x, -26, x, far_}, {1.5f, -17.4f, x, -26}}; for (size_t i = 1; i < g_homes.all.size(); i++) { const float z = g_homes.all[i].door().z + 1.6f; lanes.push_back({x, z, 0, z}); } } // a path past the first house to the doors behind it
    W.clearGround(bare, lanes);
}
int Game::assignBed(const Player& o) { // everybody keeps the bed they had. New friends get a free one, or a new room is built
    for (int b = 1; b < BEDS; b++) if (beds[b].owner == o.id) { beds[b].name = o.name; beds[b].tint = o.tint; bedsMade = std::max(bedsMade, b + 1); return b; }
    int at = -1; for (int b = 1; b < BEDS && at < 0; b++) if (!beds[b].owner) at = b;
    for (int b = 1; b < BEDS && at < 0; b++) if (std::none_of(others.begin(), others.end(), [&](const Player& q) { return q.id == beds[b].owner; })) at = b;
    if (at < 0) at = BEDS - 1; beds[at] = {o.id, o.tint, o.name};
    if (at + 1 > bedsMade) { const bool house = at / BEDS_PER_HOME > (bedsMade - 1) / BEDS_PER_HOME; bedsMade = at + 1; layHomes(); const uint32_t was = g_ears; g_ears = ~0u; toast(house ? "A new house was built for " + o.name : "Your house got a floor for " + o.name); sfx(S_BUILD); g_ears = was; }
    return at;
}
void Game::goToBed() {
    const Home* H = nullptr; const Thing* t = bedThing(bed, H); if (!t) { sleep(); return; }
    if (inBed) return; if (g_homes.inside(p) < 0) black = 1; inBed = true; bedT = 0; p = spotOf(*H, *t); v = {}; ground = true; sucking = flying = swim = false; yaw = t->yaw; pitch = .30f; panel = PANEL_NONE; prompt.clear(); sfx(S_LAND, .25f);
}
float Game::standUp(Player& q) { // out of bed and onto the floor beside it; the way to look when you wake up
    if (!q.inBed) return q.yaw; q.inBed = false; q.v = {}; q.ground = true; const Home* H = nullptr; const Thing* t = bedThing(q.bed, H); if (!t) return q.yaw; q.p = spotOf(*H, *t) + yawDir(t->yaw) * 1.75f; return t->yaw;
}
float Game::getUp(bool wake) { // wake: nobody waits for this one any more
    const float a = standUp(*this);
    if (wake) { if (guest()) g_net.ask(C_WAKE); else nap = 0; }
    return a;
}
void Game::lieInBed(const Input& in, float dt) {
    bedT += dt; yaw = wrapAngle(yaw + in.dyaw); pitch = clampf(pitch + in.dpitch, -.6f, 1.45f); v = {}; hp = std::min(maxHp(), hp + 6 * dt); st = maxSt();
    if (bedT > BED_FALL && bedT - dt <= BED_FALL) { sleep(); return; }
    if (bedT > .7f && (in.jump || fabsf(in.fwd) + fabsf(in.side) > .5f)) getUp(true);
}
void Game::sleep() {
    if (guest()) { g_net.ask(C_SLEEP); return; }
    if (others.empty()) { morning(); return; }
    // With friends around the night only passes once everybody has gone to bed.
    if (nap > 0) return; nap = 1; if (everybodyInBed()) return; int in = 0, all = 0; each([&](Player& q) { if (!q.dead()) all++, in += q.nap > 0; });
    const uint32_t was = g_ears; g_ears = ~0u; toast(name + " went to bed, " + std::to_string(in) + " of " + std::to_string(all) + " are in"); g_ears = was;
}
bool Game::everybodyInBed() { if (others.empty() || guest()) return false; int in = 0, all = 0; each([&](Player& q) { if (!q.dead()) all++, in += q.nap > 0; }); if (!all || in < all) return false; morning(); return true; }

// ---------------------------------------------------------------- storage
int Game::storeSlots() const { return std::min(STORE_MOST, 12 + 6 * homeWide + 6 * homeTall + 6 * ((bedsMade - 1) / BEDS_PER_HOME)); }
bool Game::storeIn(int s, int n) { // from bag slot s, as many as n
    if (s < 0 || s >= SLOTS || n < 1) return false; if (guest()) return g_net.ask(C_STOREIN, s, n);
    Slot& b = bag[s]; n = std::min(n, b.n); int put = 0;
    for (int pass = 0; pass < 2 && put < n; pass++) for (int i = 0; i < storeSlots() && put < n; i++) { Slot& q = store[i]; if (pass ? q.n > 0 : !(q.n > 0 && q.id == b.id)) continue; const int k = std::min(n - put, STORE_STACK - q.n); if (k <= 0) continue; if (!q.n) q = {b.id, 0, {}}; for (int j = 0; j < k && b.id.kind == K_LING; j++) if (!b.builds.empty()) q.builds.push_back(b.builds.back()), b.builds.pop_back(); q.n += k; put += k; b.n -= k; }
    if (b.n <= 0) b = {}; if (put) { sfx(S_POP, .8f, .8f); return true; } sfx(S_ERROR); say("The storage is full. A bigger house has more room"); return false;
}
bool Game::storeOut(int i, int n) {
    if (i < 0 || i >= STORE_MOST || n < 1) return false; if (guest()) return g_net.ask(C_STOREOUT, i, n);
    Slot& q = store[i]; int got = 0; while (q.n > 0 && got < n && addToBag(q.id)) { if (q.id.kind == K_LING && !q.builds.empty()) bag[bagJolt].builds.push_back(q.builds.back()), q.builds.pop_back(); q.n--; got++; }
    if (q.n <= 0) q = {}; if (got) { sfx(S_POP, .8f, 1.1f); return true; } sfx(S_ERROR); say("Your bag is full"); return false;
}
void Game::storeAll() { bool any = false; for (int s = 0; s < SLOTS; s++) if (bag[s].n > 0) any = storeIn(s, 999) || any; if (!any) sfx(S_ERROR); }
bool Game::buyHouse(int kind) { // 0 wider, 1 taller
    if (guest()) return g_net.ask(C_HOUSE, kind); int& lv = kind ? homeTall : homeWide; const int most = kind ? TALLEST : WIDTHS - 1; if (lv >= most) return false; const int c = kind ? TALL_COST[lv] : WIDE_COST[lv]; if (coins < c) { sfx(S_ERROR); say("Not enough coins"); return false; }
    coins -= c; lv++; layHomes(); const uint32_t was = g_ears; if (!others.empty()) g_ears = ~0u; sfx(S_UPGRADE); sfx(S_BUILD, .8f); announce(5, kind ? lv == 1 ? "A trophy room!" : "A creature gallery!" : "A wider house!", "Storage for " + std::to_string(storeSlots()) + " stacks"); g_ears = was; for (auto& H : g_homes.all) burst(H.door() + vec3{0, 2.5f, 1}, PT_SPARK, 50, c4(GOLD), 8, .3f, 1.6f, 3); save(); return true;
}

// ---------------------------------------------------------------- inside
bool Game::findIndoors() { // what can be used in the room you are in; true while you are inside
    const int i = g_homes.inside(p); auto test = [&](vec3 q, float r, int k, int n, const std::string& s) { vec3 d = q - eye(); const float l = len(d); if (l < r && l < indoorBest && dot(d * (1 / l), aim()) > .55f) indoorBest = l, interactKind = k, interactIdx = n, prompt = s; }; indoorBest = 9;
    if (i < 0) { for (size_t k = 0; k < g_homes.all.size(); k++) if (const vec3 d = g_homes.all[k].door(); p.z > d.z && p.y < d.y + 2) test(d + vec3{0, 1.3f, 0}, 3.4f, I_HOUSE, int(k), "Go to bed"); return false; }
    const Home& H = g_homes.all[size_t(i)]; const int k = H.floorAt(p.y);
    for (auto& t : H.things) if (t.use != U_NONE && t.floor == k) { const vec3 q = spotOf(H, t) + vec3{0, .75f, 0}; const int b = i * BEDS_PER_HOME + k - 1;
        if (t.use == U_STORE) test(q, 3.1f, I_STORE, 0, "Storage"); else if (t.use == U_PLANS) test(q, 3.1f, I_PLANS, 0, "House plans"); else test(q, 3.4f, I_BED, b, b == bed ? "Sleep until morning" : beds[b].name.empty() ? "Not your bed" : beds[b].name + "'s bed"); }
    return true;
}
void Game::updateDoors(float dt) { for (size_t i = 0; i < g_homes.all.size(); i++) { const Home& H = g_homes.all[i]; bool open = false; auto by = [&](vec3 q) { if (dist2d(q, H.door()) < 2.7f && fabsf(q.y - H.base()) < 2) open = true; }; by(p); for (auto& o : others) by(o.shown); float& d = doorT[i]; if (open != (doorTo[i] > .5f)) { doorTo[i] = open; if (dist2d(p, H.door()) < 14) sfx(S_CLICK, .35f, open ? .55f : .45f); } d += clampf(doorTo[i] - d, -dt * 3.2f, dt * 3.2f); } }
void Game::drawHomes(Scene& s) {
    const float night = isNight() ? 1.f : hour > 18 || hour < 7 ? .6f : 0.f; const int in = g_homes.inside(s.cam); static const std::vector<vec4> win[WIDTHS][3] = {{homeWindows(0, 0), homeWindows(0, 1), homeWindows(0, 2)}, {homeWindows(1, 0), homeWindows(1, 1), homeWindows(1, 2)}, {homeWindows(2, 0), homeWindows(2, 1), homeWindows(2, 2)}, {homeWindows(3, 0), homeWindows(3, 1), homeWindows(3, 2)}};
    s.indoors = in >= 0; bool full[BEDS] = {}; if (inBed) full[bed] = true; // a blanket lies higher with somebody under it
    for (int b = 0; b < bedsMade; b++) { const Home* H = nullptr; if (const Thing* t = bedThing(b, H)) for (auto& o : others) if (o.nap > 0 && len(o.p - spotOf(*H, *t)) < 1.5f) full[b] = true; }
    for (size_t i = 0; i < g_homes.all.size(); i++) {
        const Home& H = g_homes.all[i]; const float d = dist2d(H.c, s.cam); if (d > 420) continue; const int top = H.floors() - 1; const bool here = in == int(i); const vec3 host = COAT[beds[i * BEDS_PER_HOME].tint];
        for (int k = 0; k <= top; k++) { const int kind = k == 0 ? 0 : k == top ? 2 : 1; const vec3 o{H.c.x, H.level(k), H.c.z}; s.add((kind == 0 ? ME_HALL0 : kind == 1 ? ME_STOREY0 : ME_ATTIC0) + H.wide, o, 0, {1, 1, 1}); if (!here) for (auto& q : win[H.wide][kind]) s.add(ME_PANE, o + vec3{q.x, q.y, q.z}, atan2f(q.x, q.z), {q.w, q.w, 1}); }
        if (H.tall) s.add(ME_FINIAL, {H.c.x, H.roof(0) + .1f, H.c.z}, .4f * sinf(time * .23f), {1, 1, 1}, {1, 1, 1}, float(finishOf(H.tall, TALLEST)));
        const float a = doorT[i] * doorT[i] * (3 - 2 * doorT[i]) * 1.9f; s.add(ME_DOOR, {H.c.x - DOOR_HALF + .02f, H.base(), H.c.z + H.R() + .14f}, a, {1, 1, 1});
        if (d < 60) s.lights.push_back({H.door() + vec3{1.22f, 2.0f, .5f}, 8, vec3{1.3f, .78f, .34f} * night});
        if (!here && (d > 22 || doorT[i] < .02f)) continue;
        // What stands in the rooms you can see: this floor and the ones next to it, or the hall through the open door.
        const int at = here ? H.floorAt(s.cam.y - 1.3f) : 0;
        for (int k = std::max(0, at - 1); k <= std::min(top, here ? at + 1 : 0); k++) { const float ceil_ = H.room(k) == R_ATTIC ? 1.9f + (H.R() - 2) * .55f : FLOOR_H - .22f; s.lights.push_back({{H.c.x, H.level(k) + ceil_ - .75f, H.c.z}, 7.f + H.R() * 1.05f, vec3{1.20f, .80f, .44f} * (.85f + .25f * night + .14f * H.wide + (H.room(k) == R_ATTIC ? .25f : 0.f))}); }
        for (auto& t : H.things) if (abs(t.floor - at) <= (here ? 1 : 0)) {
            const vec3 q = spotOf(H, t); const RoomKind room = H.room(t.floor); const int b = int(i) * BEDS_PER_HOME + (room == R_BED ? t.floor - 1 : 0); const vec3 tone = t.tone ? room == R_BED ? COAT[beds[b].tint] : host : vec3{1, 1, 1}; const float z = t.s; s.add(t.mesh, q, t.yaw, t.mesh == ME_RUG ? vec3{z, 1, z} : vec3{z, z, z}, t.mesh == ME_COT ? vec3{1, 1, 1} : t.tone ? tone * 1.15f : tone);
            if (t.mesh == ME_COT) s.add(full[b] ? ME_QUILT_FULL : ME_QUILT, q, t.yaw, {1, 1, 1}, tone * 1.15f);
            if (t.mesh == ME_HEARTH) { const vec3 f = q + yawDir(t.yaw) * .25f + vec3{0, .5f, 0}; s.lights.push_back({f + yawDir(t.yaw) * .5f, 6.5f, vec3{1.5f, .62f, .18f} * (.8f + .12f * sinf(time * 9) + .08f * sinf(time * 23))}); if (t.floor == at) for (int k = 0; k < 6; k++) { const float u = fmodf(time * .8f + k * .167f, 1); s.glow.push_back({f + vec3{.12f * sinf(k * 5 + time * 3), u * .7f - .15f, 0}, .10f * (1 - u), {1, .5f, .14f, .8f * (1 - u)}, PT_GLOW, 0}); } }
            if (t.mesh == ME_STAND) { // the outfit of the ranch, as good as it is now
                auto look = [&](int u) { return float(finishOf(shop[u], SHOP[u].max)); }; const vec3 o = q + vec3{0, .12f, 0}; s.inst[ME_STAND].back().pos = o; s.inst[ME_STAND].back().extra = look(SU_GLOVES); s.add(ME_LEGS0, o, t.yaw, {1, 1, 1}, {1, 1, 1}, look(SU_BOOTS)); s.add(ME_COAT, o, t.yaw, {1, 1, 1}, host); s.add(ME_HELDHORN, o, t.yaw, {1, 1, 1}, {1, 1, 1}, look(SU_HORN)); for (auto [u, m] : {std::pair{SU_COAT, ME_COATTRIM}, {SU_MASK, ME_MASK}, {SU_LANTERN, ME_BELTGEAR}}) if (shop[u]) s.add(m, o, t.yaw, {1, 1, 1}, {1, 1, 1}, look(u)); if (shop[SU_JETPACK]) s.add(ME_JETPACK, o, t.yaw, {1, 1, 1}, host, look(SU_JETPACK)); }
            if (t.floor != at) continue;
            if (t.mesh == ME_PLINTH && t.slot >= 0) { if (relic[t.slot]) s.add(ME_RELIC0 + t.slot, q + vec3{0, .92f, 0}, time * .5f + t.slot, {.85f, .85f, .85f}); if (const int w = wardenOf(t.slot); w >= 0 && relic[w]) s.add(ME_RELIC0 + w, q + vec3{0, 1.62f, 0}, -time * .5f + t.slot, {.55f, .55f, .55f}); } // what the bosses dropped
            if (t.mesh == ME_DISPLAY) { const vec3 u{cosf(t.yaw), 0, -sinf(t.yaw)}; for (int j = 0; j < 12 && t.slot + j < SPECIES; j++) if (const int sp = t.slot + j; met[sp]) { const float k = .30f; s.add(ME_LING0 + sp, q + u * ((j % 4 - 1.5f) * .37f) + vec3{0, .33f + .62f * (2 - j / 4), 0} + yawDir(t.yaw) * .03f, t.yaw + .25f * sinf(time * .7f + j), {k, k, k}); } }
        }
    }
}
bool Game::bedOf(const Player& o, vec3& at, float& turn_) const { const Home* H = nullptr; const Thing* best = nullptr; vec3 q; float d = 1.5f; for (int b = 0; b < bedsMade; b++) if (const Thing* t = bedThing(b, H)) { const vec3 k = spotOf(*H, *t); if (len(k - o.p) < d) d = len(k - o.p), best = t, q = k; } if (!best) return false; at = q + vec3{0, .69f, 0}; turn_ = best->yaw; return true; }
