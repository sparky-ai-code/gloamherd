#include "util.h"
#include "net.h"
#include "rigs.h"
#include <fstream>
#include <sstream>
#include <ctime>
static World& W = g_world;
static Rng R(20261);
static bool darkLand(int b) { return b >= 0 && RULE[b].dark > 0; }

const std::vector<Quest> QUESTS = {
    {"A first friend", "Pick 1 for your Dusk Plums. Throw one at a teal Dewling with the left mouse button to tame it.", 1, [](const Game& g) { return g.tot.tamed; }},
    {"Take a breath in", "Hold the right mouse button to draw 2 tame creatures into your horn. Wild ones must be fed first.", 2, [](const Game& g) { return g.tot.sucked; }},
    {"Somewhere to live", "Go home and press E at the sign of an empty plot, then build a pen.", 1, [](const Game& g) { return g.tot.pens; }},
    {"Move them in", "Select your creatures and blow 2 of them into the pen.", 2, [](const Game& g) { return g.tot.penned; }},
    {"Breakfast", "Dewlings eat Dusk Plums from trees. Roslings eat Buttoncaps from the ground. Feed 3 creatures in the pen.", 3, [](const Game& g) { return g.tot.fedInPen; }},
    {"First rubies", "Well fed creatures drop rubies. Draw in 3 rubies.", 3, [](const Game& g) { return g.tot.rubies; }},
    {"Market day", "Take rubies to the red striped market. Blow them into the brass funnel or press E. Sell 5.", 5, [](const Game& g) { return g.tot.sold; }},
    {"Green thumb", "Build a garden on another plot and plant any food in it.", 1, [](const Game& g) { return g.tot.planted; }},
    {"Twice the shine", "Buy Twin Rubies for a pen to double what they give.", 1, [](const Game& g) { return g.tot.twins; }},
    {"Two become one", "Press E at a pen and choose Combine. A Dewling and a Rosling make something very bouncy.", 1, [](const Game& g) { return g.tot.combined; }},
    {"Teach them tricks", "Press B to open your creature book and train any creature once.", 1, [](const Game& g) { return g.tot.trained; }},
    {"Bare hands", "Look for fallen logs near home. Aim at the glint and press E to knock wood loose. Gather 6.", 6, [](const Game& g) { return g.tot.mats; }},
    {"Handmade", "Go to the workbench beside your house and make a part. Steady hands get two.", 1, [](const Game& g) { return g.tot.crafted; }},
    {"The purple road", "Follow the west road to the Violet Reach. Watch out for toxic vents.", 1, [](const Game& g) { return int(g.seen[VIOLET]); }},
    {"Thorns and all", "Ring the bell north of home and beat Old Bramblemaw. Pick 5 to shoot sparks.", 1, [](const Game& g) { return int(g.bossDown[MEADOW]); }},
    {"New faces", "Tame 4 different kinds of creature.", 4, [](const Game& g) { int n = 0; for (bool b : g.met) n += b; return n; }},
    {"A machine of your own", "Pick a building ground south of home and nail a machine together, part by part.", 1, [](const Game& g) { return g.tot.machines; }},
    {"The far lands", "Follow a road past the lands you know and find 2 of the four far lands.", 2, [](const Game& g) { return g.seen[FROST] + g.seen[DUNES] + g.seen[BLOSSOM] + g.seen[FEN]; }},
    {"Into the dark", "Buy the Warden Lantern at the workshop, beat the keeper Duskward on the north west road and enter the Hollow.", 1, [](const Game& g) { return int(g.shop[SU_LANTERN] && g.seen[HOLLOW]); }},
    {"It runs itself", "Have 3 machines working on your ranch.", 3, [](const Game& g) { return g.tot.machines; }},
    {"Ten bells", "Beat the boss of each of the ten lands around your home.", OUTER, [](const Game& g) { return g.bossesDown(0, OUTER); }},
    {"Beyond the sea", "Roads of stone lead out over the water. Find a land of the outer ring.", 1, [](const Game& g) { int n = 0; for (int b = OUTER; b < BIOMES; b++) n += g.seen[b]; return n; }},
    {"What the bell wants", "The bells out there ask for rubies from their own land first. Beat one boss of the outer ring.", 1, [](const Game& g) { return g.bossesDown(OUTER, BIOMES); }},
    {"Forty friends", "Know 40 kinds of creature. Combine new ones with each other.", 40, [](const Game& g) { return g.kinds(); }},
    {"Up, up and away", "Save 100,000 coins and buy the jetpack at the workshop. Everybody in your world gets one.", 1, [](const Game& g) { return g.shop[SU_JETPACK]; }},
    {"Treasure islands", "Small islands lie far out at sea. Open 60 chests anywhere in the world.", 60, [](const Game& g) { return g.tot.treasure; }},
    {"Halfway round", "Beat 7 bosses of the outer ring.", 7, [](const Game& g) { return g.bossesDown(OUTER, BIOMES); }},
    {"Master of the book", "Train your creatures 60 times.", 60, [](const Game& g) { return g.tot.trained; }},
    {"The whole ring", "Beat 13 bosses of the outer ring. The last road opens after that.", 13, [](const Game& g) { return g.bossesDown(OUTER, BIOMES); }},
    {"Everybody's friend", "The mist before the Gloamheart lets you pass when you know 60 kinds of creature.", HEART_KINDS, [](const Game& g) { return g.kinds(); }},
    {"The heart of the gloom", "Bring the last bell what it wants, then beat The First Gloam.", 1, [](const Game& g) { return int(g.bossDown[HEART]); }},
    {"Every colour", "Combine the rarest creature of all, the Rainbling.", 1, [](const Game& g) { return int(g.met[RAINBLING]); }},
    {"The complete book", "Know every kind of creature there is.", SPECIES, [](const Game& g) { return g.kinds(); }},
};

int Game::cap() const { static const int size[8] = {12, 22, 32, 42, 52, 70, 92, 119}; return size[std::clamp(shop[SU_BAG], 0, 7)] + (relic[SHORE] ? 8 : 0) + (relic[AUTUMN] ? 8 : 0); }
// ---- Every bell of the outer ring wants rubies from its own land before it rings. The mist and the keepers are in locks.cpp.
int Game::carried(ItemId id) const { int n = 0; for (auto& s : bag) if (s.n > 0 && s.id == id) n += s.n; return n; }
int Game::atHome(ItemId id) const { int n = 0; for (int i = 0; i < storeSlots(); i++) if (store[i].n > 0 && store[i].id == id) n += store[i].n; if (id.kind == K_RUBY) for (auto& q : plot) n += q.chest[id.sp]; return n; } // in the storage of the house, and in the chests of the pens
std::string Game::bellAsks(int b) const { std::string s; for (int k = 0; k < 2; k++) if (const int left = RULE[b].gift - bell[b][k]; left > 0) s += (s.empty() ? "" : " and ") + std::to_string(left) + " " + SP[nativeOf(b, k)].ruby + (left > 1 ? "s" : ""); if (const size_t y = s.find("Rubys"); y != std::string::npos) s.replace(y, 5, "Rubies"); if (const size_t y = s.find("Rubys"); y != std::string::npos) s.replace(y, 5, "Rubies"); return s; }
bool Game::payBell(int b) { // true once it has everything
    int gave = 0; for (int k = 0; k < 2; k++) for (auto& q : bag) if (q.n > 0 && q.id == ItemId{K_RUBY, int8_t(nativeOf(b, k))}) { const int n = std::clamp(RULE[b].gift - bell[b][k], 0, q.n); bell[b][k] += n; q.n -= n; gave += n; if (!q.n) q = {}; }
    const std::string want = bellAsks(b); const vec3 at = W.arena[b] + vec3{0, 2.2f, 0}; if (gave) sfx(S_RUBY), sfx(S_BELL, .5f, want.empty() ? 1.f : 1.4f), burst(at, PT_SPARK, std::min(60, 8 + gave), c4(bright(SP[nativeOf(b)].rubyCol)), 5, .28f, 1.2f, 2), popup(at + vec3{0, .8f, 0}, "+" + std::to_string(gave), c4(GOLD)), saveT = 99;
    if (want.empty()) return true; if (!gave) sfx(S_ERROR); toast("This bell still wants " + want); return false;
}
float Game::reach() const { return 9.5f + 3.5f * shop[SU_HORN] + (relic[wardenOf(JUNGLE)] ? 5 : 0); }
vec3 Player::muzzle() const { return eye() + aim() * .75f + right() * .26f + vec3{0, -.24f, 0}; }
int Game::penCount(int i) const { int n = 0; for (auto& l : lings) n += l.pen == i && !l.dead; return n; }
int Game::plotCost(PlotType t) const { int n = 0; for (auto& q : plot) n += q.type != P_EMPTY; return int((t == P_TANK ? 700 : t == P_PEN ? 150 : 100) * (1 + .5f * n)); }
int Game::price(ItemId id) const {
    if (id.kind == K_FOOD) return 1;
    float m = .82f + .45f * hashf(day, id.sp, 77); // the market moves a little every day
    m *= 1 + .2f * shop[SU_DEAL]; if (relic[wardenOf(SAVANNA)]) m *= 1.1f; if (relic[MEADOW] && id.kind == K_RUBY) m *= 1.15f; if (id.kind == K_RUBY) m *= (1 + trader) * (relic[CORAL] ? 1.1f : 1) * (relic[HEART] ? 2 : 1);
    return std::max(1, int((id.kind == K_RUBY ? SP[id.sp].rubyValue : SP[id.sp].lingValue) * m + .5f));
}
void Game::toast(const std::string& s) { if (g_net.sharing()) g_net.toast(s); if (!(g_ears & 1)) return; toasts.push_back({s, 4}); if (toasts.size() > 5) toasts.erase(toasts.begin()); }
void Game::say(const std::string& s) { if (g_net.sharing()) g_net.say(s); if (others.empty() || guest()) hint = s, hintT = 3.2f; else each([&](Player& q) { if (g_ears >> q.who & 1) q.hint = s, q.hintT = 3.2f; }); }
void Game::popup(vec3 at, const std::string& s, vec4 c) { if (g_net.sharing()) g_net.popup(at, s, c); popups.push_back({at, s, c, 0}); }
void Game::earn(int n, bool sale) { coins += n; if (n > 0) { tot.earned += n; coinPop = 1; } (void)sale; }
void Game::burst(vec3 at, int type, int n, vec4 col, float speed, float size, float life, float grav, bool add) {
    if (g_net.sharing()) g_net.burst(at, type, n, col, speed, size, life, grav, add);
    if (parts.size() > 2200) return;
    for (int i = 0; i < n; i++) {
        vec3 d = norm(vec3{R.f(-1, 1), R.f(-.3f, 1), R.f(-1, 1)}); float l = life * R.f(.6f, 1.2f);
        parts.push_back({at + d * .15f, d * (speed * R.f(.4f, 1)), l, l, size * R.f(.7f, 1.2f), size * .2f, col, type, grav, R.f(-2, 2), add});
    }
}
void Game::emit(const Part& q) { if (g_net.sharing()) g_net.part(q); if (parts.size() < 2400) parts.push_back(q); }
void Game::announce(float t, const std::string& a, const std::string& b) { if (g_net.sharing()) g_net.banner(t, a, b); if (g_ears & 1 && !remote()) banner = t, bannerIn = 0, bannerA = a, bannerB = b; }
void Game::quake(float k) { if (g_net.sharing()) g_net.quake(k); if (g_ears & 1 && !remote()) shake = std::min(1.f, shake + k); }
bool Game::addToBag(ItemId id, int n) {
    int s = -1;
    for (int i = 0; i < slots() && s < 0; i++) if (bag[i].n > 0 && bag[i].id == id && bag[i].n + n <= cap()) s = i;
    for (int i = 0; i < slots() && s < 0; i++) if (bag[i].n == 0) s = i;
    if (s < 0) return false;
    bag[s].id = id; bag[s].n += n; bagJolt = s; bagT = 1; return true;
}

void Game::reset() {
    Panel keep = panel; WorldInfo w = info; bool on = playing; *this = Game(); panel = keep; info = w; playing = on; id = g_me.id; name = g_me.name; tint = g_me.tint;
    bag[0] = {{K_FOOD, 0}, 4}; p = {0, 4, -17}; yaw = 0; fog.assign(size_t(FOG_N * FOG_N), 0); for (auto& n : W.nodes) n.hp = MAT[n.mat].hits, n.back = n.shake = 0; coinShow = 250; hour = 7.6f;
    while (!W.plants.empty() && W.plants.back().plot >= 0) W.plants.pop_back(); beds[0] = {0, tint, name}; layHomes();
    // Hidden chests reward wandering off the road.
    Rng r(616);
    auto hide = [&](Rng& r, int b, int want) { for (int k = 0, t = 0; k < want && t < 400; t++) {
        float x = BI[b].cx + r.f(-190, 190), z = BI[b].cz + r.f(-190, 190); if (std::max(fabsf(x), fabsf(z)) > HALF_WORLD - 30) continue;
        if (W.biome(x, z) != b || W.height(x, z) < 1 || W.normal(x, z).y < .9f || W.path(x, z) > 0 || dist2d({x, 0, z}, W.arena[b]) < 40 || hypotf(x, z) < 130) continue;
        bool ok = true; for (auto& q : W.pools) ok = ok && hypotf(q.x - x, q.z - z) > q.r + 3; W.near(x, z, [&](const Collider& c) { ok = ok && hypotf(c.x - x, c.z - z) > c.r + 1.5f; }); if (!ok) continue;
        loot.push_back({{x, W.height(x, z), z}, false}); k++;
    } };
    for (int b = 0; b < OUTER; b++) hide(r, b, 5); Rng r2(1616); for (int b = OUTER; b < BIOMES; b++) hide(r2, b, 6); // the new ones come last, saves count on the order
    for (auto& i : W.islets) loot.push_back({i, false}); for (auto& g : W.grove) if (g.r > 0) for (auto& c : g.chest) loot.push_back({c, false, true}); // three in every treasure grove
    for (auto& c : W.climb) loot.push_back({c.top + norm(vec3{c.top.x - c.c.x, 0, c.top.z - c.c.z + .01f}) * 1.9f, c.r <= 0, false, T_CLIMB}); for (auto& q : W.perch) loot.push_back({q, false, false, T_PERCH}); for (auto& q : W.sunken) loot.push_back({q, false, false, T_SUNKEN}); for (auto& q : W.clams) loot.push_back({q, false, false, T_CLAM});
    // Two friendly faces wait outside the west gate.
    for (int i = 0; i < 5; i++) { Ling l; l.sp = i % 3 == 2 ? 1 : 0; l.p = {-70.f - i * 3.4f, 0, (i % 2 ? 5.f : -7.f)}; l.p.y = W.height(l.p.x, l.p.z); l.seed = R.f(); lings.push_back(l); }
    for (int i = 0; i < 3; i++) { Ling l; l.sp = 0; l.p = {i * 3.f - 2, 0, 50.f + i * 4}; l.p.y = W.height(l.p.x, l.p.z); l.seed = R.f(); lings.push_back(l); }
}

// ---------------------------------------------------------------- plots
void Game::refreshGarden(int i) {
    auto& pl = W.plants;
    pl.erase(std::remove_if(pl.begin(), pl.end(), [&](const Plant& q) { return q.plot == i; }), pl.end());
    if (plot[i].type != P_GARDEN || plot[i].crop < 0) return;
    for (int k = 0; k < 4; k++) {
        Plant q; q.sp = plot[i].crop; q.p = W.plot[i].c + vec3{k % 2 ? 3.1f : -3.1f, 0, k / 2 ? 3.1f : -3.1f}; q.yaw = k * 1.7f; q.plot = i; q.size = 1.05f; q.growth = plot[i].up[GU_ROOTS] ? 1.f : .05f; q.count = plot[i].up[GU_SOIL] ? 6 : 3; pl.push_back(q);
    }
    std::stable_sort(pl.begin(), pl.end(), [](const Plant& a, const Plant& b) { return a.plot < b.plot; }); // the same order on every computer
}
bool Game::atRanch(float x, float z, float pad) const {
    if (W.inYard(x, z, pad)) return true; if (bedsMade > BEDS_PER_HOME && fabsf(x) < 12 + pad && z < 0 && z > g_homes.all.back().c.z - 11 - pad) return true;
    for (int f = 0; f < FIELDS; f++) if (land[f] && W.field[f].has(x, z, pad)) return true;
    return false;
}
bool Game::buyField(int f) {
    if (guest()) return g_net.ask(C_FIELD, f);
    if (land[f]) return false; int c = fieldCost(); if (coins < c) { sfx(S_ERROR); say("Not enough coins"); return false; }
    coins -= c; land[f] = true; sfx(S_UPGRADE); sfx(S_BUILD, .7f); burst(W.field[f].sign + vec3{0, 1.6f, 0}, PT_SPARK, 50, c4(GOLD), 7, .3f, 1.5f, 3); toast(std::string("The ") + FIELD_NAME[f] + " is yours. Four new plots");
    return true;
}
bool Game::build(int i, PlotType t) {
    if (guest()) return g_net.ask(C_BUILD, i, t);
    int c = plotCost(t); if (plot[i].type != P_EMPTY || !ownsPlot(i)) return false;
    if (coins < c) { sfx(S_ERROR); say("Not enough coins"); return false; }
    coins -= c; plot[i] = PlotState(); plot[i].type = t; sfx(S_BUILD); burst(W.plot[i].c + vec3{0, 1, 0}, PT_SMOKE, 26, {.5f, .45f, .35f, .6f}, 5, 1.6f, 1.2f, 0, false); burst(W.plot[i].c + vec3{0, 2, 0}, PT_SPARK, 30, c4(GOLD), 6, .25f, 1.1f, 3);
    if (isPen(t)) tot.pens++, toast(t == P_TANK ? "Water pen built. It is for creatures from the sea" : "Pen built. Blow tame creatures in"); else tot.gardens++, toast("Garden ready. Plant a food in it");
    return true;
}
void Game::clearPlot(int i) {
    if (guest()) { g_net.ask(C_CLEAR, i); return; }
    if (isPen(plot[i].type) && penCount(i)) { sfx(S_ERROR); say("Move the creatures out first"); return; }
    for (int s = 0; s < SPECIES; s++) if (plot[i].chest[s] > 0) { sfx(S_ERROR); say("Empty the ruby chest first"); return; }
    plot[i] = PlotState(); refreshGarden(i); earn(60); sfx(S_BUILD); toast("Plot cleared, 60 coins back");
}
bool Game::buyPlotUp(int i, int u) {
    if (guest()) return g_net.ask(C_PLOTUP, i, u);
    auto& q = plot[i]; if (u < 0 || u >= (q.type == P_TANK ? int(PEN_UPGRADES) : q.type == P_PEN ? int(PU_PUMP) : q.type == P_GARDEN ? int(GARDEN_UPGRADES) : 0)) return false;
    const PenUpgrade& d = q.type == P_TANK ? TANK_UP[u] : q.type == P_PEN ? PEN_UP[u] : GARDEN_UP[u];
    if (q.up[u] || (d.needs >= 0 && !q.up[d.needs])) return false; if (coins < d.cost) { sfx(S_ERROR); say("Not enough coins"); return false; }
    coins -= d.cost; q.up[u] = true; sfx(S_UPGRADE); burst(W.plot[i].c + vec3{0, 2, 0}, PT_SPARK, 40, c4(GOLD), 7, .28f, 1.3f, 3); toast(std::string("Upgrade: ") + d.name);
    if (isPen(q.type) && u == PU_TWIN) tot.twins++;
    if (q.type == P_GARDEN) for (auto& pl : W.plants) if (pl.plot == i) { if (u == GU_SOIL) pl.count = 6; if (u == GU_ROOTS) pl.growth = 1; }
    return true;
}
bool Game::plantCrop(int i, int sp) {
    if (sp == STEW) { sfx(S_ERROR); say("You cannot plant a stew"); return false; }
    if (guest()) return g_net.ask(C_PLANT, i, sp);
    for (auto& b : bag) if (b.n > 0 && b.id == ItemId{K_FOOD, int8_t(sp)}) { b.n--; plot[i].crop = sp; refreshGarden(i); tot.planted++; sfx(S_BUILD); burst(W.plot[i].c + vec3{0, .5f, 0}, PT_PETAL, 24, {.25f, .5f, .15f, 1}, 4, .2f, 1.4f, 5, false); toast(std::string("Planted ") + FD[sp].name); return true; }
    sfx(S_ERROR); return false;
}
bool Game::buyShop(int u) {
    if (guest()) return g_net.ask(C_SHOP, u);
    if (shop[u] >= SHOP[u].max) return false; int c = SHOP[u].cost[shop[u]]; if (coins < c) { sfx(S_ERROR); say("Not enough coins"); return false; }
    coins -= c; shop[u]++; sfx(S_UPGRADE); toast(std::string("Bought ") + SHOP[u].name); if (u == SU_JETPACK) { const uint32_t was = g_ears; if (!others.empty()) g_ears = ~0u; announce(6, shop[u] > 1 ? "A bigger tank!" : "Jetpacks for everybody!", "Hold Space in the air to fly"); sfx(S_WIN, .8f); g_ears = was; save(); } if (u == SU_HEART) hp = maxHp(); return true;
}
void Game::sellSlot(int s) {
    if (guest()) { g_net.ask(C_SELL, s); return; }
    auto& b = bag[s]; if (b.n <= 0 || b.id.kind == K_FOOD) { sfx(S_ERROR); return; }
    int g = price(b.id) * b.n; earn(g, true); tot.sold += b.n; sfx(S_COIN); popup(W.market + vec3{0, 2.6f, 0}, "+" + std::to_string(g), c4(GOLD)); b = {};
}
void Game::sellAllRubies() { if (guest()) { g_net.ask(C_RUBIES); return; } bool any = false; for (int i = 0; i < SLOTS; i++) if (bag[i].n > 0 && bag[i].id.kind == K_RUBY) sellSlot(i), any = true; if (!any) sfx(S_ERROR), say("No rubies in your bag"); }
void Game::takeChest(int i) { if (guest()) { g_net.ask(C_TAKE, i); return; } bool any = false; for (int s = 0; s < SPECIES; s++) while (plot[i].chest[s] > 0 && addToBag({K_RUBY, int8_t(s)})) plot[i].chest[s]--, tot.rubies++, any = true; if (any) sfx(S_RUBY); else sfx(S_ERROR); }
void Game::sellChest(int i) { if (guest()) { g_net.ask(C_SELLCHEST, i); return; } int g = 0; for (int s = 0; s < SPECIES; s++) { g += plot[i].chest[s] * price({K_RUBY, int8_t(s)}); tot.sold += plot[i].chest[s]; plot[i].chest[s] = 0; } if (g) earn(g, true), sfx(S_COIN), toast("Sold the chest for " + std::to_string(g)); else sfx(S_ERROR); }
void Game::fillFeeder(int i) { if (guest()) { g_net.ask(C_FEEDER, i); return; } auto& q = plot[i]; int n = 0; for (int f : q.feeder) n += f; bool any = false; for (auto& b : bag) while (b.n > 0 && b.id.kind == K_FOOD && n < feederCap(i)) b.n--, q.feeder[b.id.sp]++, n++, any = true; if (any) sfx(S_POP); else sfx(S_ERROR); }
void Game::morning() {
    const uint32_t was = g_ears; if (!others.empty()) g_ears = ~0u, g_net.morning(); each([&](Player& q) { if (q.panel == PANEL_DEAD) return; q.nap = 0; q.hp = maxHp(); q.st = maxSt(); if (!q.who) standUp(q), q.black = 1, q.panel = PANEL_NONE; }); // the last one to go to bed may be a guest, so this is not always the turn of the host
    if (hour > 6.5f) day++; hour = 6.5f; foes.clear(); sfx(S_BELL, .6f);
    for (auto& l : lings) if (l.tame) l.hunger = std::min(1.f, l.hunger + .15f);
    for (auto& q : W.plants) for (float& f : q.ripe) f = std::min(1.f, f + .6f);
    toast("Good morning. Day " + std::to_string(day)); g_ears = was; save();
}
void Game::travel(vec3 to) { inBed = false; p = to; p.y = W.height(p.x, p.z); v = {}; black = 1; panel = PANEL_NONE; sfx(S_BELL); if (guest() || !others.empty()) return; foes.clear(); shots.clear(); lings.erase(std::remove_if(lings.begin(), lings.end(), [](const Ling& l) { return !l.tame; }), lings.end()); }

// ---------------------------------------------------------------- damage and death
void Game::hitPlayer(float dmg, const char* why, vec3 from, bool dot) {
    if (panel == PANEL_DEAD || hp <= 0) return;
    if (!remote() && relic[wardenOf(AURORA)]) dmg *= .8f;
    if (remote()) { if (!dot) { if (iframes > 0) return; iframes = .7f; } g_net.hit(dmg, why, from, dot); return; } // that player's own computer looks after their body
    if (!dot) { if (iframes > 0) return; iframes = .7f; vec3 k = p - from; k.y = 0; v += norm(k) * 7 + vec3{0, 3, 0}; ground = false; quake(.35f); sfx(S_HURT); }
    hp -= dmg; hurt = std::max(hurt, dot ? .45f : .9f); cause = why; if (hp <= 0) die();
}
void Game::die() {
    hp = 0; panel = PANEL_DEAD; deadT = 0; sfx(S_DEATH); lost.clear();
    const bool keep = relic[wardenOf(HAUNT)]; if (keep) lost = "nothing at all, thanks to the Spirit Jar"; else for (auto& b : bag) { if (b.n > 0) { const SpeciesDef& s = SP[b.id.sp]; lost += (lost.empty() ? "" : ", ") + std::to_string(b.n) + " " + (b.id.kind == K_FOOD ? FD[b.id.sp].name : b.id.kind == K_RUBY ? s.ruby : s.name); } b = {}; }
    if (int n = keep ? 0 : satchelCount()) { lost += (lost.empty() ? "" : ", ") + std::to_string(n) + " raw materials"; for (int& q : satchel) q = 0; }
    if (guest()) { g_net.ask(C_DIED); return; } tot.deaths++; if (craft.on && remote()) craftOver(craft.part, -1), craft = Craft();
    if (others.empty()) boss.on = false, foes.clear(), shots.clear(), strikes.clear(), rings.clear(); else { const uint32_t was = g_ears; g_ears = ~(1u << who); toast(name + " blacked out"); g_ears = was; } // the others fight on
}
void Game::respawn() { p = {0, 4, -17}; v = {}; yaw = 0; pitch = 0; inBed = true; yaw = getUp(false); hp = maxHp(); st = maxSt(); spark = 40; hurt = gloom = burnT = cold = sink = 0; air = 1; diving = false; black = 1; panel = PANEL_NONE; if (others.empty() && !guest()) items.clear(); sel = 0; toast("You woke up at home"); save(); }

// ---------------------------------------------------------------- player
void Game::updatePlayer(const Input& in, float dt) {
    yaw = wrapAngle(yaw + in.dyaw); pitch = clampf(pitch + in.dpitch, -1.45f, 1.45f);
    sway[0] = mix(sway[0], clampf(in.dyaw * 3, -.12f, .12f), damp(10, dt)); sway[1] = mix(sway[1], clampf(in.dpitch * 3, -.1f, .1f), damp(10, dt));
    if (rideBoat(in, dt)) return;
    vec3 f = yawDir(yaw), wish = f * in.fwd + right() * in.side; float wl = len(wish); if (wl > 1) wish *= 1 / wl;
    bool free = relic[HIGHFELL], run = in.sprint && in.fwd > 0 && (st > 1 || free) && wl > .1f;
    float gy = W.bed(p); swim = gy < -1.05f && p.y < -.8f; if (!swim || ground) diving = false; else if (in.dive || (pitch < -.60f && in.fwd > .5f && p.y > -1.3f)) diving = true; const bool wet = swim && diving;
    const bool fish = relic[wardenOf(CORAL)]; float sp = (swim ? (fish ? 7.2f : 4.6f) * (in.sprint && wl > .1f && st > 1 ? fish ? 1.7f : 2.05f : 1.f) : run ? 10.4f : 6.1f) * (relic[SAVANNA] && !swim ? 1.2f : 1); if (sucking) sp *= .8f;
    // The jetpack: hold the jump key once you are off the ground. It fills up again on firm ground, and slowly while you fall.
    const float tank = g_homes.inside(p) >= 0 ? 0 : jetSeconds(), top = std::max(gy, 0.f) + 75; burnOut -= dt; if (!in.rise && !in.jump) jetReady = !ground; else if (!ground && v.y < 1.5f) jetReady = true; // press again in the air, or keep holding past the top of the jump
     flying = tank > 0 && in.rise && jetReady && !ground && fuel > 0 && burnOut <= 0; if (swim && !diving && tank > 0 && in.rise && fuel > .1f && burnOut <= 0) flying = true, p.y += .25f, v.y = 5;
    if (flying) { fuel -= dt / tank * (boss.on && dist2d(p, boss.p) < 62 ? 2.2f : 1); /* a boss shakes the air */ if (fuel <= 0) fuel = 0, burnOut = 1.2f, flying = false, sfx(S_ERROR, .5f), say("The jetpack needs a rest"); } else if (tank > 0) fuel = std::min(1.f, fuel + dt / (ground ? 5.f : 22.f) * (relic[STARFALL] ? 2 : 1)); jet = mix(jet, flying ? 1.f : 0.f, damp(10, dt));
    const bool airborne = tank > 0 && !ground && !swim; if (airborne) sp = std::max(sp, (flying ? in.sprint ? 19.f : 14.f : 12.f) * (relic[SAVANNA] ? 1.2f : 1)), swim = false;
    climbT -= dt; const bool gripping = climbT > 0; if (gripping) { if (!free) st -= (in.sprint ? 19 : 11) * dt; } else if (run && !swim && !free) st -= 11 * dt; else if (swim) st -= (in.sprint && wl > .1f ? free ? 0.f : 6.5f : fish || wet ? -6.f : 2.2f) * dt, st = std::min(st, maxSt()); else st = std::min(maxSt(), st + (wl > .1f ? 14 : 24) * dt);
    if (st < 0) { st = 0; if (swim && !wet && !in.sprint) hitPlayer(6 * dt, "You were too tired to swim", p, true); }
    if (wet) { const float up = in.rise ? 4.4f : in.dive ? -4.4f : in.fwd * sp * sinf(pitch) + .15f, flat = in.rise || in.dive ? .8f : in.fwd > 0 ? std::max(.25f, cosf(pitch)) : 1.f; v.y = mix(v.y, up, damp(5, dt)); wish *= flat; }
    greetZone(dt); fovKick = mix(fovKick, run && (!swim || st > 1) ? 1.f : 0.f, damp(7, dt)); if (swim && run) { bob += dt * 5.2f; if (R.f() < dt * 34) burst(p + vec3{R.f(-.4f, .4f), wet ? .8f : .85f, R.f(-.4f, .4f)} - f * .5f, PT_GLOW, 1, {.80f, .96f, 1.f, .6f}, wet ? .6f : 1.6f, .08f, .7f, wet ? -2.f : 7.f); if (fmodf(bob, 2.6f) < dt * 5.2f) sfx(S_SPLASH, wet ? .10f : .22f, 1.5f); }
    bool ice = false; for (auto& q : W.pools) if (q.kind == ICE && ground && !standOn && hypotf(q.x - p.x, q.z - p.z) < q.r - 1) ice = true; const bool slick = ground && standOn && standKind == L_ICE;
    float ac = airborne ? 2.6f : ice ? 1.3f : slick ? 3.4f : ground || swim ? 11.f : 3.2f; v.x = mix(v.x, wish.x * sp, damp(ac, dt)); v.z = mix(v.z, wish.z * sp, damp(ac, dt));
    vec3 n = W.normal(p.x, p.z); if (ground && !standOn && n.y < .50f && !gripping) { if (st > 1 && !in.dive) st -= 24 * dt + (free ? 0.f : 3 * dt); else v.x += n.x * 26 * dt, v.z += n.z * 26 * dt; } // you hold on to a steep face until you are tired
    if (in.jump && ground && !swim) { v.y = relic[wardenOf(HIGHFELL)] ? 9.8f : 7.0f; ground = false; sfx(S_JUMP, .5f); }
    float lw[BIOMES]; W.weights(p.x, p.z, lw); const float pull_ = 18 * (1 - lw[STARFALL] * (1 - RULE[STARFALL].gravity)); // things fall slower among the stars
    if (flying) v.y = mix(v.y, p.y > top ? -1.f : 8.f, damp(3.2f, dt)); else if (!wet) v.y -= pull_ * dt; if (tank > 0) v.y = std::max(v.y, -17.f); vec3 old = p; p += v * dt; const World::Stand on = W.stand(p, old, time, ground); const Footing foot = g_homes.walk(old, p, .42f);
    auto push = [&](vec3 o, float r, float h) { vec3 k = p - o; k.y = 0; float d = len(k); if (d < r + .42f && d > .01f && p.y < o.y + h) { k *= (r + .42f) / d; p.x = o.x + k.x; p.z = o.z + k.z; } };
    for (auto& q : W.nodes) if (q.back <= 0 && q.mat != MT_FIBRE && fabsf(q.p.x - p.x) < 3 && fabsf(q.p.z - p.z) < 3) push(q.p, .72f * q.size, 1.f);
    for (int i = 0; i < MACHINES; i++) if (mach[i].level > 0 || mach[i].nailed > 0) push(W.pad[i], 1.45f, 3.5f);
    p.x = clampf(p.x, -HALF_WORLD + 10, HALF_WORLD - 10); p.z = clampf(p.z, -HALF_WORLD + 10, HALF_WORLD - 10);
    for (auto& g : W.gates) if (!roadOpen(g.land)) { // the mist pushes you back to the side you came from
        const vec3 k0 = old - g.p, k1 = p - g.p; const float a0 = k0.x * g.along.x + k0.z * g.along.z, a1 = k1.x * g.along.x + k1.z * g.along.z, off = k1.x * g.along.z - k1.z * g.along.x; if (fabsf(off) > GATE_HALF || p.y > g.p.y + g.top || fabsf(a0) > 30 || (fabsf(a1) > .8f && (a0 < 0) == (a1 < 0))) continue;
        const float to = a0 < 0 ? -.8f : .8f; p.x += g.along.x * (to - a1); p.z += g.along.z * (to - a1); v.x = v.z = 0; if (hintT <= 0) say(roadShut(g.land)), hintT = 4, sfx(S_WARN, .3f, .7f); }
    keepOut(old, dt); if (swim) caveWalls(old);
    const float land_ = W.bed(p); gy = foot.any ? std::max(foot.ground, land_) : land_; const bool up_ = on.on && on.y > gy; if (up_) gy = on.y; if (p.y + 1.78f > foot.ceil) p.y = std::max(gy, foot.ceil - 1.78f), v.y = std::min(v.y, 0.f);
    // Too steep to walk up: go along it instead. Whoever pushes on climbs, as long as the stamina lasts.
    vec3 to = on.to; if (len(to) < .5f && ground && standOn && len(wish) > .5f && dist2d(p, old) < .004f) to = norm(vec3{wish.x, 0, wish.z}); /* caught in a corner: up is the way out */ if (!swim && !foot.any && !up_ && land_ >= -1) { const float feet = ground ? old.y : p.y; const vec3 m = W.normal(p.x, p.z); const float flat = hypotf(m.x, m.z);
        if (m.y < .62f && flat > .01f && gy > feet + .02f) { const vec3 h{-m.x / flat, 0, -m.z / flat}; const float into = (p.x - old.x) * h.x + (p.z - old.z) * h.z, slope = flat / std::max(.1f, m.y);
            if (into > -.001f) { vec3 q{p.x - h.x * std::max(0.f, into), 0, p.z - h.z * std::max(0.f, into)}; for (int k = 0; k < 3; k++) if (const float over = W.height(q.x, q.z) - feet; over > .01f) q = q - h * std::min(over / slope, .15f); const float go = hypotf(p.x - old.x, p.z - old.z); if (W.height(q.x, q.z) > feet + go * .8f + .03f) q = old; p.x = q.x; p.z = q.z; gy = W.height(p.x, p.z); to = h; }
            else if (const float go = hypotf(p.x - old.x, p.z - old.z); go > .001f && gy > feet + go * 1.9f + .10f) { to = {(p.x - old.x) / go, 0, (p.z - old.z) / go}; p.x = old.x; p.z = old.z; gy = W.height(p.x, p.z); } } } // over a sharp edge the slope lies, the height does not
    if (len(to) > .5f && !swim && !flying) { const float into = v.x * to.x + v.z * to.z; const bool push_ = in.fwd > 0 && wish.x * to.x + wish.z * to.z > .35f * len(wish) && len(wish) > .1f; if (into > 0) v.x -= to.x * into, v.z -= to.z * into;
        if (push_ && st > 1 && !sucking) { const float c = in.sprint ? 5.2f : 3.5f; if (!gripping && climbed <= 0) say("Keep walking into the rock to climb it. Let go before you are tired"); climbT = .15f; if (wish.x * to.x + wish.z * to.z > .6f * len(wish)) { const vec3 side_{v.x - to.x * (v.x * to.x + v.z * to.z), 0, v.z - to.z * (v.x * to.x + v.z * to.z)}; v.x -= side_.x; v.z -= side_.z; p.x -= side_.x * dt; p.z -= side_.z * dt; const float gy_ = W.height(p.x, p.z); if (!up_) gy = std::min(gy_, old.y + c * dt); } /* a firm grip: straight up, not round the rock */ v.y = c; v.x += to.x * c * .7f; v.z += to.z * c * .7f; p.y = std::max(p.y, old.y + c * dt); climbed += c * dt; if (climbed > 1.1f) climbed = .01f, sfx(S_STEP, .35f, .8f); bob += c * dt * 1.4f; ground = false; } }
    bool was = ground; float vy = v.y; const float y0 = p.y;
    standOn = up_ ? on.on : 0; standKind = on.kind;
    if (up_ && on.kind == L_BOUNCE && p.y <= gy + .02f && v.y <= .1f) { p.y = gy; v.y = sqrtf(2 * pull_ * 4.5f); ground = false; fallV = 0; sfx(S_POP, .7f, .55f); sfx(S_JUMP, .5f, 1.3f); burst(p, PT_RING, 2, {1, .8f, .9f, .6f}, 1, .5f, .5f); }
    else if (gy < -1.05f && p.y < (wet ? -.90f : -.95f)) { // in the water: floating, or diving
        if (!swim) { const float k = sat(-vy / 14); sfx(S_SPLASH, .5f + .5f * k); burst({p.x, 0, p.z}, PT_RING, 3, {.6f, .8f, .8f, .5f}, 1, .8f, .8f); burst({p.x, .1f, p.z}, PT_GLOW, int(10 + 26 * k), {.75f, .92f, 1.f, .7f}, 3 + 4 * k, .10f, .8f, 11); if (vy < -8) diving = true, v.y = vy * .55f; else v.y = 0; } // a jump from high up carries you under
        if (diving) { if (p.y < gy + .02f) p.y = gy + .02f, v.y = std::max(v.y, 0.f); if (p.y > -1.04f) { p.y = -1.04f; if (v.y > 0) v.y = 0, diving = in.dive; } } else p.y = mix(p.y, std::max(gy, -1.02f + .05f * sinf(time * 2)), damp(8, dt)), v.y = 0; ground = false; swim = true; }
    else if (p.y <= gy || (was && v.y <= 0 && p.y - gy < .45f)) {
        p.y = gy; v.y = 0; ground = true;
        if (!was && vy < -6) { sfx(S_LAND, sat(-vy / 20)); quake(sat((-vy - 8) / 24)); if (vy < -17 && tank <= 0) hitPlayer(std::min((-vy - 17) * 5.5f, W.inClimb(p.x, p.z, 8) ? std::max(1.f, hp - 5) : 1e6f), "That was a long way down", p + vec3{0, -1, 0}, false); }
    } else ground = false;
    if (const float up = p.y - y0; !swim && riding < 0 && up > .10f && up < 1.5f) eyeLag = std::min(.9f, eyeLag + up); eyeLag = mix(eyeLag, 0, damp(13, dt)); // the eyes follow a step up smoothly
    if (const bool under_ = swim && eye().y < -.06f; under_) { const float was_ = air; air = std::max(0.f, air - dt / airSeconds()); airWarn -= dt; if (was_ > .3f && air <= .3f) say("Swim up for air"), sfx(S_WARN, .6f); if (air <= 0) { hitPlayer(maxHp() * .13f * dt, "You ran out of air", p, true); if (airWarn <= 0) airWarn = 1.1f, sfx(S_WARN, .5f, .7f); } if (R.f() < dt * 5) burst(eye() + aim() * .7f - vec3{0, .25f, 0}, PT_GLOW, 1, {.75f, .95f, 1.f, .55f}, .3f, .05f, 1.4f, -3); if (iframes <= 0 && stung()) iframes = 1.2f, hitPlayer(9, "A jellyfish stung you", p, true), v *= -.6f, sfx(S_ZAP, .6f); }
    else air = std::min(1.f, air + dt * .7f);
    if (swim && relic[SB_QUEEN]) air = 1; else if (swim && diving && breatheSpring()) { if (air < .5f && hintT <= 0) say("You breathe the bubbles"); air = std::min(1.f, air + dt * .40f); }
    float hs = hypotf(v.x, v.z); if (ground && hs > 1) { bob += hs * dt * 1.15f; step += hs * dt; if (step > 2.5f) { step = 0; sfx(S_STEP, .32f, W.path(p.x, p.z) > .4f ? 1.35f : 1); } }
    hp = std::min(maxHp(), hp + (atRanch(p.x, p.z) ? 6.f : hurt > .05f ? 0.f : relic[AURORA] ? 5.f : 1.1f) * dt); spark = std::min(40.f, spark + 4.6f * (relic[wardenOf(HOLLOW)] ? 2 : 1) * dt); explore();
}
void Game::explore() { // lift the fog around the player and greet new lands
    for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) if (i * i + j * j <= 10) { int cx = int((p.x + HALF_WORLD) / FOG_CELL) + i, cz = int((p.z + HALF_WORLD) / FOG_CELL) + j; if (cx >= 0 && cz >= 0 && cx < FOG_N && cz < FOG_N && !fog[size_t(cz * FOG_N + cx)]) fog[size_t(cz * FOG_N + cx)] = 1, mapDirty = true; }
    int b = atRanch(p.x, p.z) ? -1 : int(W.biome(p.x, p.z));
    if (b != biome) {
        float w[BIOMES]; W.weights(p.x, p.z, w);
        if (b < 0 || w[b] > .72f) { biome = b; if (guest()) return; announce(4.5f, b < 0 ? "Lantern Rest" : BI[b].name, b < 0 ? "Home" : BI[b].sub); if (b >= 0 && !seen[b]) { seen[b] = true; if (b != MEADOW) { const uint32_t was = g_ears; if (!others.empty()) g_ears = ~0u; const int gift_ = b < OUTER ? 60 : 400; earn(gift_); toast("New land found, +" + std::to_string(gift_) + " coins"); toast(BI[b].danger); sfx(S_QUEST); g_ears = was; } } }
    }
}

void Game::beam(const Player& q, float dt) { // the breath drawn into a horn
    const vec3 m = q.muzzle(), a = q.aim(), e = q.eye(); const float rch = reach(); if (R.f() < dt * 46) { vec3 u = norm(cross(a, {0, 1, 0})), w = cross(u, a); float an = R.f(0, TAU), rr = R.f(.6f, 1.7f), d = R.f(3, rch * .8f); vec3 o = e + a * d + (u * cosf(an) + w * sinf(an)) * rr; float l = d / 13; parts.push_back({o, (m - o) * (1 / l) + (w * cosf(an) - u * sinf(an)) * 2.f, l, l, .10f, .02f, {.75f, .85f, .9f, .30f}, PT_GLOW, 0, 0, true}); }
}
void Game::updateHorn(const Input& in, float dt) {
    if (in.slot >= 0 && (in.slot == SLOTS || in.slot < slots())) { if (sel != in.slot) sfx(S_CLICK, .4f, 1.3f); sel = in.slot; }
    if (in.wheel) { const int n = slots() + 1; int at = sel == SLOTS ? 4 : sel < 4 ? sel : sel + 1; at = ((at - in.wheel) % n + n) % n; sel = at == 4 ? SLOTS : at < 4 ? at : at - 1; /* on screen the sparks sit fifth */ sfx(S_CLICK, .4f, 1.3f); }
    const bool indoors = g_homes.inside(p) >= 0; if (indoors && (in.suck || in.shoot) && hintT <= 0 && !remote()) say("Not in the house. Put things in the storage"), hintT = 3;
    sucking = in.suck && !indoors; suckT = mix(suckT, sucking ? 1.f : 0.f, damp(9, dt)); recoil = mix(recoil, 0, damp(9, dt)); shootT -= dt; fruitT -= dt;
    if (sucking && !remote()) beam(*this, dt);
    if (guest()) { if (in.shoot && !indoors && shootT <= 0 && !sucking && (sel == SLOTS ? spark >= 1 : bag[sel].n > 0)) shootT = .2f, recoil = sel == SLOTS ? .5f : 1.f; return; } // the host moves the creatures and the food
    vec3 m = muzzle(), a = aim(), e = eye(); float rch = reach();
    auto pull = [&](vec3 q, float& d) { vec3 k = q - e; d = len(k); return d < rch && (d < 1.6f || dot(k * (1 / d), a) > .90f); };
    if (sucking) {
        for (auto& pl : W.plants) if (fruitT <= 0 && pl.growth > .95f && dist2d(pl.p, p) < rch + 2) for (int i = 0; i < pl.count; i++) if (pl.ripe[i] >= 1) {
            vec3 o = fruitOffset(pl.sp, i) * pl.size; float c = cosf(pl.yaw), s = sinf(pl.yaw); vec3 q = pl.p + vec3{o.x * c + o.z * s, o.y, -o.x * s + o.z * c}; float d; if (!pull(q, d)) continue;
            pl.ripe[i] = R.f() < petal ? .99f : 0.f; Item it; it.id = {K_FOOD, int8_t(pl.sp)}; it.p = q; it.v = norm(m - q) * 4; it.age = 1; it.deep = q.y < -.4f; items.push_back(it); if (pl.plot >= 0) tot.harvested++; fruitT = .10f; sfx(S_POP, .5f, R.f(.8f, 1)); burst(q, PT_PETAL, 4, {.2f, .35f, .1f, 1}, 2, .1f, .7f, 5, false); break; }
        for (auto& it : items) { float d; if (it.dead || (it.thrown && it.age < .55f) || !pull(it.p, d)) continue; vec3 k = norm(m - it.p); it.v = mix(it.v, k * (9 + 5 * (1 - d / rch)), damp(9, dt)); it.age = std::max(it.age, .6f);
            if (len(m - it.p) < 1.1f) { if (addToBag(it.id)) { it.dead = true; sfx(it.id.kind == K_RUBY ? S_RUBY : S_POP, .8f, R.f(.92f, 1.1f)); if (it.id.kind == K_RUBY) tot.rubies++; } else { it.v = a * 6; it.age = 0; it.thrown = true; if (hintT <= 0) say("Your bag is full"), sfx(S_ERROR); } } }
        for (auto& l : lings) { float d; if (l.dead || l.born > 0 || l.under > 0 || l.noPull > 0 || !pull(l.p + vec3{0, .4f, 0}, d)) continue;
            if (l.pen >= 0 && l.pen < PLOTS) { const vec3 c = W.plot[l.pen].c; if (fabsf(p.x - c.x) > PEN_HALF || fabsf(p.z - c.z) > PEN_HALF) { bool busy = false; float k; for (auto& it : items) busy |= !it.dead && pull(it.p, k); if (!busy && hintT <= 0) say("Step into the pen to pick up its creatures"); continue; } } // from outside the horn only takes rubies and food
            if (!l.tame) { l.sq = mix(l.sq, 1.15f + .08f * sinf(time * 40), damp(10, dt)); l.startle = 1.5f; if (hintT <= 0) say(std::string("This ") + SP[l.sp].name + " is wild. Feed it a " + FD[favourite(l.sp)].name + " first"); continue; }
            vec3 k = norm(m - l.p - vec3{0, .3f, 0}); l.v = mix(l.v, k * (7 + 5 * (1 - d / rch)), damp(7, dt)); l.sucked = .25f; l.ground = false;
            if (len(m - l.p) < 1.35f) { if (addToBag({K_LING, int8_t(l.sp)})) { bag[bagJolt].builds.push_back(l.build); l.dead = true; tot.sucked++; sfx(S_POP, 1, .7f); sfx(S_CHIRP, .6f, 1.2f); } else { l.v = a * 6; l.noPull = 1; if (hintT <= 0) say("Your bag is full"), sfx(S_ERROR); } } }
    }
    if (in.shoot && !indoors && shootT <= 0 && !sucking) {
        // Aim from the horn to whatever sits under the crosshair.
        float t = 30; for (float s = 2; s < 30; s += .5f) { vec3 q = e + a * s; if (q.y < W.height(q.x, q.z)) { t = s; break; } } vec3 dir = norm(e + a * std::max(t, 5.f) - m);
        if (sel == SLOTS) {
            shootT = .20f; if (spark < 1) { shootT = .4f; sfx(S_ERROR, .5f); say("Sparks are recharging"); } else { spark -= 1; shots.push_back({m, dir * 44, .16f, sparkDmg(), 1.7f, false, SPARK}); recoil = .5f; sfx(S_SPARK, .6f, R.f(.94f, 1.08f)); burst(m, PT_GLOW, 3, c4(SPARK, .7f), 2, .16f, .2f); }
        } else if (bag[sel].n > 0) {
            shootT = .20f; auto& b = bag[sel]; ItemId id = b.id; b.n--; recoil = 1; sfx(S_SHOOT, .8f, R.f(.92f, 1.08f)); bagJolt = sel; bagT = .6f;
            if (id.kind == K_LING) { Ling l; l.sp = id.sp; if (!b.builds.empty()) l.build = b.builds.back(), b.builds.pop_back(); l.tame = true; l.p = m + dir * .4f + vec3{0, -.2f, 0}; l.v = dir * 13 + v * .4f; l.yaw = yaw + PI; l.noPull = .7f; l.seed = R.f(); l.hunger = .6f; l.sq = 1.4f; lings.push_back(l); sfx(S_CHIRP, .7f, R.f(.9f, 1.2f)); }
            else { Item it; it.id = id; it.p = m + dir * .3f; it.v = dir * 17 + v * .4f; it.thrown = true; it.deep = m.y < -.4f || isSeaFood(id.kind == K_FOOD ? id.sp : 0); items.push_back(it); }
        } else { shootT = .3f; sfx(S_ERROR, .3f); if (hintT <= 0) say("Nothing in this slot"); }
    }
}

// ---------------------------------------------------------------- ranch life
void Game::updatePlants(float dt) {
    const float wet = (mach[MA_RAIN].level ? 1 + MACH[MA_RAIN].val[mach[MA_RAIN].level - 1] / 100 : 1.f) * (relic[BLOSSOM] ? 1.4f : 1) * (relic[JUNGLE] ? 1.4f : 1) * (relic[wardenOf(AUTUMN)] ? 1.3f : 1);
    for (auto& q : W.plants) {
        bool g = q.plot >= 0; if (g && q.growth < 1) { q.growth = std::min(1.f, q.growth + wet * dt / (plot[q.plot].up[GU_WATER] ? 26.f : 40.f)); continue; }
        float r = dt / (g ? (plot[q.plot].up[GU_WATER] ? 34.f : 52.f) / ((1 + rain) * wet) : 100.f); for (int i = 0; i < q.count; i++) if (q.ripe[i] < 1) q.ripe[i] = std::min(1.f, q.ripe[i] + r * (.8f + .4f * hashf(i, int(q.p.x))));
    }
    for (int i = 0; i < PLOTS; i++) {
        auto& q = plot[i]; if (!isPen(q.type)) continue; vec3 c = W.plot[i].c;
        if (q.up[PU_FEEDER]) { q.feedT -= dt; if (q.feedT <= 0) { q.feedT = 1.2f; for (auto& l : lings) if (l.pen == i && l.born <= 0 && l.hunger > HUNGER_EAT + .03f && l.order <= 0) { listen(c); int fk = -1; for (int k = 0; k < FOODS; k++) if (q.feeder[k] > 0 && eats(l.sp, k)) fk = k; if (fk < 0) continue; q.feeder[fk]--; l.order = 5; Item it; it.id = {K_FOOD, int8_t(fk)}; it.p = c + vec3{-5, 2.2f, -5}; vec3 k = l.p - it.p; it.v = {k.x * 1.1f, 3.6f, k.z * 1.1f}; it.age = .1f; items.push_back(it); sfx(S_POP, .25f); break; } } }
    }
}
void Game::updateItems(float dt) {
    vec3 fun = W.market + vec3{0, 1.9f, 0};
    for (auto& it : items) {
        listen(it.p); it.age += dt; it.spin += dt * (it.id.kind == K_RUBY ? 1.4f : .4f); const bool pool_ = inTank(it.p), sea_ = it.p.y < -.04f && W.height(it.p.x, it.p.z) < -.5f; if (pool_ || sea_) { const float up_ = it.deep || pool_ ? -1.0f : clampf((-.03f - it.p.y) * 5, -1, 3); it.v = {it.v.x * (1 - damp(1.6f, dt)), mix(it.v.y, up_, damp(2.6f, dt)), it.v.z * (1 - damp(1.6f, dt))}; } else it.v.y -= 14 * dt; it.p += it.v * dt; const float gy = W.bed(it.p) + .2f;
        if (it.p.y < gy) { it.p.y = gy; if (it.lob) it.lob = false, it.v.x *= .1f, it.v.z *= .1f, it.v.y *= .5f; if (it.v.y < -2.5f) it.v.y *= -.38f; else it.v.y = 0; float k = damp(6, dt); it.v.x -= it.v.x * k; it.v.z -= it.v.z * k; }
        int home = -1; if (it.id.kind == K_RUBY && !it.thrown && !it.lob && it.age > 1.4f) { float best = 6; for (int i = 0; i < PLOTS; i++) if (isPen(plot[i].type) && plot[i].up[PU_COLLECT]) { const vec3 c = W.plot[i].c; const float out = std::max(fabsf(it.p.x - c.x), fabsf(it.p.z - c.z)) - PEN_HALF; if (out < (it.pen == i ? 40.f : best)) { home = i; best = std::min(best, out); if (it.pen == i) break; } } } // the collector also fetches what rolled out under the fence
        if (home >= 0) { const vec3 c = W.plot[home].c, box_ = c + vec3{5, .8f, -5}; const bool out = std::max(fabsf(it.p.x - c.x), fabsf(it.p.z - c.z)) > PEN_HALF - .2f; vec3 to = box_; if (out && it.p.y < c.y + 2.6f && !pulled(it.p)) to = {mix(it.p.x, c.x, .12f), c.y + 4, mix(it.p.z, c.z, .12f)}; const vec3 k = to - it.p; if (!out || !pulled(it.p)) { it.v = norm(k) * 6; it.v.y += 14 * dt; } if (len(box_ - it.p) < .8f) { it.dead = true; plot[home].chest[it.id.sp]++; continue; } }
        if (!it.lob && home < 0) collide(it.p, .12f, it.p.y - .3f);
        if (it.id.kind != K_FOOD && len(it.p - fun) < 1.9f && it.thrown) { int g = price(it.id); earn(g, true); tot.sold++; it.dead = true; sfx(S_COIN, .8f, R.f(.95f, 1.12f)); popup(fun + vec3{R.f(-.4f, .4f), .9f, 0}, "+" + std::to_string(g), c4(GOLD)); burst(fun + vec3{0, .2f, 0}, PT_SPARK, 8, c4(GOLD), 3, .2f, .7f, 3); continue; }
        for (int i = 0; i < PLOTS; i++) if (isPen(plot[i].type)) {
            vec3 c = W.plot[i].c; float dx = it.p.x - c.x, dz = it.p.z - c.z; if (fabsf(dx) > PEN_HALF || fabsf(dz) > PEN_HALF || (it.lob && it.p.y > c.y + 2)) continue; float h = PEN_HALF - .3f; if ((it.age > .6f || it.pen == i) && !pulled(it.p)) it.p.x = c.x + clampf(dx, -h, h), it.p.z = c.z + clampf(dz, -h, h);
            if (it.id.kind == K_FOOD && plot[i].up[PU_FEEDER] && it.age > 7) { int n = 0; for (int f : plot[i].feeder) n += f; if (n < feederCap(i)) { plot[i].feeder[it.id.sp]++; it.dead = true; } }
        }
        if (it.age > 240 && !atRanch(it.p.x, it.p.z)) it.dead = true;
        // Lings thrown or not, plants take a food shot straight into an unplanted garden.
        if (it.id.kind == K_FOOD && it.id.sp != STEW && it.thrown && it.v.y == 0) for (int i = 0; i < PLOTS; i++) if (plot[i].type == P_GARDEN && plot[i].crop < 0 && fabsf(it.p.x - W.plot[i].c.x) < 6.5f && fabsf(it.p.z - W.plot[i].c.z) < 6.5f && !it.dead) { it.dead = true; plot[i].crop = it.id.sp; refreshGarden(i); tot.planted++; sfx(S_BUILD); toast(std::string("Planted ") + FD[it.id.sp].name); }
    }
    std::erase_if(items, [](const Item& i) { return i.dead; });
}

// ---------------------------------------------------------------- danger
void Game::updateFoes(float dt) {
    bool night = hour > 20.2f || hour < 5.2f;
    each([&](Player& who_) { // shades gather around every player who is away from home
    // Shades come as a visit of one to three, and leave the player in peace for a good while afterwards.
    const vec3 p = who_.p; const int b = W.biome(p.x, p.z), want = night ? BI[b].foesNight : BI[b].foesDay; const bool safe = who_.dead() || atRanch(p.x, p.z, 55) || (boss.on && dist2d(p, W.arena[boss.biome]) < 70); who_.foeTurn -= dt;
    if (safe || !want) { who_.foeT = std::max(who_.foeT, 35.f); return; } if (std::any_of(foes.begin(), foes.end(), [&](const Foe& f) { return dist2d(f.p, p) < 62; })) { who_.foeT = std::max(who_.foeT, night ? R.f(45, 80) : R.f(80, 140)); return; }
    who_.foeT -= dt; if (who_.foeT > 0) return;
    vec3 c = p; for (int t = 0; t < 12; t++) { const float an = R.f(0, TAU), d = R.f(26, 36); c = {p.x + cosf(an) * d, 0, p.z + sinf(an) * d}; if (W.height(c.x, c.z) > .5f && W.normal(c.x, c.z).y > .8f && std::none_of(W.pools.begin(), W.pools.end(), [&](const auto& k) { return hypotf(k.x - c.x, k.z - c.z) < k.r + 2; })) break; } who_.foeT = 2; // somewhere level
    for (int n = 0; n < want; n++) { vec3 q = c + vec3{cosf(n * 2.1f), 0, sinf(n * 2.1f)} * (n ? 3.5f : 0.f); q.y = W.height(q.x, q.z); bool ok = q.y > .5f && !atRanch(q.x, q.z, 45); for (auto& k : W.pools) ok = ok && hypotf(k.x - q.x, k.z - q.z) > k.r + 2;
        if (ok) { Foe f; f.biome = W.biome(q.x, q.z); f.p = q; f.maxHp = f.hp = foeHp(f.biome); f.seed = R.f(); foes.push_back(f); burst(q + vec3{0, .8f, 0}, PT_SMOKE, 12, {.1f, .08f, .16f, .8f}, 2, 1.1f, 1, -.5f, false); }
    } });
    std::vector<Foe> born; for (auto& f : foes) {
        Player& N = nearest(f.p); const vec3& p = N.p; listen(f.p); const BiomeDef& B = BI[f.biome]; f.fade = std::min(1.f, f.fade + dt * 1.5f); f.timer -= dt; f.shot -= dt; f.flash -= dt; vec3 k = p - f.p; float d = len(k); vec3 dir = norm(vec3{k.x, 0, k.z});
        const float flat = hypotf(k.x, k.z); f.moodT -= dt; f.bored -= dt; f.blind -= dt; const bool lost_ = f.mood == F_ROAM && f.bored <= 0;
        if (d > 62 || lost_ || atRanch(f.p.x, f.p.z, 14) || (!night && B.foesDay == 0)) { f.dead = true; burst(f.p + vec3{0, .8f, 0}, PT_SMOKE, 10, {.1f, .08f, .16f, .7f}, 2, 1, 1, -.5f, false); continue; }
        auto hop = [&](vec3 to, float speed, float up, float rest) { f.v = to * speed; f.v.y = up; f.ground = false; f.sqv = 5; f.timer = rest; }; const vec3 side{dir.z, 0, -dir.x}; if (f.mood != F_ROAM) f.yaw += wrapAngle(atan2f(dir.x, dir.z) - f.yaw) * damp(6, dt);
        switch (f.mood) {
        case F_ROAM: // strolling about, more or less this way
            if (f.ground && f.timer <= 0) { const vec3 to = norm(dir * (d > 15 ? .5f : 0.f) + vec3{R.f(-1, 1), 0, R.f(-1, 1)}); f.yaw = atan2f(to.x, to.z); hop(to, 2.4f, 3.2f, R.f(1.3f, 2.6f)); }
            if (f.fade >= 1 && !N.dead() && ((d < (night ? 16.f : 12.f) && f.blind <= 0) || f.hp < f.maxHp)) { f.mood = F_NOTICE; f.moodT = f.hp < f.maxHp ? .3f : .9f; popup(f.p + vec3{0, 1.9f, 0}, "!", c4(GOLD)); sfx(S_WARN, .45f * sat(1 - d / 40), 1.3f); } break;
        case F_NOTICE: if (f.moodT > 0) break; f.mood = F_CHASE; f.bored = 16; f.shot = f.hp < f.maxHp ? .1f : .7f; if (f.biome == MIRROR && !f.split) { f.split = true; for (float e : {-1.f, 1.f}) { Foe c = f; c.id = ++g_ids; c.fake = true; c.hp = c.maxHp = 1; c.p += side * (2.4f * e); c.shot = 1.4f + .3f * e; born.push_back(c); } } break; // two reflections step out of it
        case F_CHASE: { // slower than a walk, so there is always a way out
            if (N.dead() || flat > 30 || f.bored <= 0) { if (f.fake) { f.hp = 0; break; } f.mood = F_ROAM; f.blind = 60; f.bored = 8; f.maxHp = f.hp; break; } // had enough, wanders off
            const bool high = p.y > f.p.y + 4.5f; const FoeStyle& S = FOE_STYLE[high ? int(BIOMES) : f.biome]; f.dodge -= dt; // out of reach above it: then it shoots at the sky
            if (f.ground && N.foeTurn <= 0 && f.shot <= 0 && flat < S.reach) { f.mood = F_WINDUP; f.moodT = f.biome < OUTER ? .7f : .55f; f.aim = dir; f.style = high && f.biome != HIGHFELL ? int(BIOMES) : f.biome == HEART ? R.i(HEART) : f.biome; N.foeTurn = foes.size() > 2 ? 1.3f : 1.7f; sfx(S_WARN, .3f * sat(1 - d / 40), 1.7f); break; } // one at a time
            if (f.biome == BAMBOO && f.ground && f.dodge <= 0 && N.sel == SLOTS && d < 24 && dot(N.aim(), norm(f.p + vec3{0, .7f, 0} - N.eye())) > .992f) { f.dodge = 1.5f; hop(side * (R.f() < .5f ? 1.f : -1.f), 8, 3.4f, .4f); break; } // it sees you aiming
            if (f.ground && f.timer <= 0) { const float want = S.stay; hop(norm(dir * (flat > want ? 1.f : flat < want - 2 ? -1.f : 0.f) + side * (R.f() < .5f ? -.5f : .5f)), 4.f, 3.8f, R.f(.65f, .95f)); } break; }
        case F_WINDUP: if (f.moodT > .3f) f.aim = dir; if (f.moodT > 0) break; f.mood = F_ACT; f.step = 0; f.act = 0; break;
        case F_ACT: if (foeFight(f, N, dt) || f.act > 6) { const bool worn = f.style == SAVANNA || f.style == AUTUMN; f.under = 0; f.mood = F_REST; f.moodT = worn ? 2.6f : 1.3f; f.shot = R.f(1.2f, 2.4f); } break;
        case F_REST: if (f.moodT <= 0 && f.ground) f.mood = F_CHASE; break;
        }
        f.v.y -= 16 * dt; f.p += f.v * dt; if (f.under <= 0) collide(f.p, .5f, f.p.y); float gy = std::max(W.height(f.p.x, f.p.z), -.2f); f.hot -= dt; f.fade = std::min(f.small ? .62f : 1.f, f.fade); if (f.p.y <= gy) { f.p.y = gy; if (!f.ground) f.sqv = -5; f.ground = true; f.v = f.v * (1 - damp(f.hot > 0 && f.mood == F_ACT ? 1.2f : 8.f, dt)); f.v.y = 0; } else f.ground = false; // a leap carries on uphill
        if (f.style == HAUNT && f.mood == F_ACT) f.p.y = std::max(f.p.y, gy + .1f);
        f.sqv += ((f.mood == F_WINDUP ? .66f : f.mood == F_REST && f.ground ? .84f : 1) - f.sq) * 200 * dt; f.sqv -= f.sqv * damp(11, dt); f.sq = clampf(f.sq + f.sqv * dt, .6f, 1.5f);
        if (f.hot > 0 && f.under <= 0 && hypotf(p.x - f.p.x, p.z - f.p.z) < 1.35f && fabsf(p.y - f.p.y) < 1.7f) f.hot = 0, hit(N, foeDmg(f.biome), "A shade caught you", f.p);
        if (f.hp <= 0 && f.fake) { f.dead = true; sfx(S_ZAP, .5f, 2); burst(f.p + vec3{0, .8f, 0}, PT_SPARK, 20, {.9f, .95f, 1, 1}, 5, .22f, .7f, 4); continue; }
        if (f.hp <= 0 && f.biome == SUGAR && !f.small) for (float e : {-1.f, 1.f}) { Foe c = f; c.id = ++g_ids; c.small = true; c.hp = c.maxHp = f.maxHp * .35f; c.mood = F_CHASE; c.under = 0; c.shot = 1.2f + .5f * e; c.bored = 14; c.v = side * (4 * e) + vec3{0, 5, 0}; c.ground = false; c.flash = 0; born.push_back(c); } // the sweet ones come apart
        if (f.hp <= 0) { f.dead = true; tot.foes++; int c = int(2 * (4 + 4 * RULE[f.biome].pay + R.i(5)) * (relic[HOLLOW] ? 3 : 1) * (relic[HAUNT] ? 2 : 1)); { Item it; it.id = {K_RUBY, int8_t(nativeOf(f.biome))}; it.p = f.p + vec3{0, .8f, 0}; it.v = {R.f(-1.5f, 1.5f), 5, R.f(-1.5f, 1.5f)}; items.push_back(it); } earn(c); popup(f.p + vec3{0, 1.6f, 0}, "+" + std::to_string(c), c4(GOLD)); sfx(S_FOEDIE, .8f); burst(f.p + vec3{0, .7f, 0}, PT_SMOKE, 18, c4(B.foe, .8f), 4, 1.2f, 1, -.5f, false); burst(f.p + vec3{0, .7f, 0}, PT_GLOW, 22, c4(SPARK), 6, .2f, .8f, 5); }
    }
    for (size_t i = 0; i < foes.size(); i++) for (size_t j = i + 1; j < foes.size(); j++) { vec3 k = foes[j].p - foes[i].p; k.y = 0; float d = len(k); if (d < 1.3f && d > .01f) { k *= (1.3f - d) * .5f / d; foes[i].p = foes[i].p - k; foes[j].p += k; } }
    std::erase_if(foes, [](const Foe& f) { return f.dead; }); for (auto& f : born) foes.push_back(f);
}
void Game::startBoss(int b) {
    if (guest()) { g_net.ask(C_BOSS, b); return; } if (boss.on && !others.empty()) return; if (bossDown[b]) return; const bool keeper = b >= BIOMES; if (keeper ? b == wardenOf(HEART) && (bossesDown(0, HEART) < HEART || kinds() < HEART_KINDS) : !roadOpen(b)) { sfx(S_ERROR); say(roadShut(landOf(b))); return; } if (!keeper && RULE[b].from >= 0 && !payBell(b)) return; int crowd = 0; each([&](Player& q) { crowd += !q.dead() && dist2d(q.p, W.arena[b]) < 62; }); // two at the bell make it tougher, though not twice as tough
    const uint32_t was = g_ears; listen(W.arena[b]); boss = Boss(); boss.on = true; boss.biome = b; boss.hp = boss.maxHp = bossHp(b) * (1 + .6f * std::max(0, crowd - 1)); boss.p = W.arena[b] + vec3{0, 14, -12}; boss.v = {0, 0, 0}; boss.air = true; boss.t = 1.8f; if (keeper) boss.p = W.arena[b], boss.v.y = 9; foes.clear(); announce(4, BOSS[b].name, std::string("It carries the ") + RELIC[b]); sfx(S_BELL); sfx(S_ROAR, 1, .8f); quake(.5f); g_ears = was; }
void Game::hurtBoss(float d, vec3 at) {
    if (!boss.on || boss.hp <= 0) return; if (boss.guard > 0) { sfx(S_CLANG, .4f, 1.6f); burst(at, PT_SPARK, 4, {1, 1, 1, 1}, 4, .14f, .4f, 5); return; } if (isDeep(boss.biome) && boss.quiet) d *= 2; /* stunned */ boss.hp -= d; boss.flash = .10f; sfx(S_HIT, .5f, R.f(.9f, 1.1f)); burst(at, PT_GLOW, 5, c4(SPARK), 4, .14f, .4f, 5); if (R.f() < .35f) popup(at + vec3{R.f(-.5f, .5f), .6f, 0}, std::to_string(int(d + .5f)), {1, .85f, .55f, 1});
    if (boss.hp <= 0) {
        int b = boss.biome; boss.on = false; bossDown[b] = true; const int land_ = landOf(b); const bool keeper = b >= BIOMES; if (!keeper) tot.bosses++; earn(BOSS[b].coins); foes.clear(); shots.clear(); strikes.clear(); rings.clear(); quake(1); sfx(S_ROAR, 1, .6f); sfx(S_WIN);
        vec3 c = boss.p + vec3{0, BOSS[b].size * .5f, 0}; burst(c, PT_SMOKE, 50, c4(BOSS[b].col, .9f), 9, 2.6f, 2, -.5f, false); burst(c, PT_GLOW, 90, c4(bright(BOSS[b].col)), 13, .5f, 1.8f, 5); burst(c, PT_SPARK, 60, c4(GOLD), 10, .5f, 2.2f, 4);
        const int sp = isDeep(b) ? b == SB_QUEEN ? LEVILING : b == SB_EEL ? OCTOLING : CRABLING : nativeOf(land_); for (int i = 0; i < 14; i++) { Item it; it.id = {K_RUBY, int8_t(sp)}; it.p = c; float a = i * TAU / 14; it.v = {cosf(a) * R.f(2, 5), R.f(5, 9), sinf(a) * R.f(2, 5)}; it.deep = isDeep(b); items.push_back(it); }
        popup(c + vec3{0, 1.5f, 0}, "+" + std::to_string(BOSS[b].coins), c4(GOLD)); announce(6, std::string(BOSS[b].name) + " is beaten", std::string("It dropped the ") + RELIC[b] + ". Pick it up!"); each([&](Player& q) { if (!q.dead() && dist2d(q.p, boss.p) < 90) q.hp = maxHp(); });
        if (isDeep(b)) toast("The cave is safe now. Its chests are yours"); else if (keeper) toast(std::string(BI[land_].name) + " is open"), toast("Its treasure grove stays shut until you beat " + std::string(BOSS[land_].name)); else { toast("This bell can now take you home, and the map can bring you back"); if (W.grove[b].r > 0) toast("The treasure grove of this land is open"); if (b != HEART && bossesDown(0, HEART) == HEART) toast("Far in the northeast, the last keeper wakes"); }
        if (tot.bosses >= BIOMES && !won) { won = true; if (!dead()) panel = PANEL_WIN; if (!others.empty()) g_ears = ~0u, g_net.win(); } save();
    }
}
void Game::updateBoss(float dt) {
    if (!boss.on) return; if (isDeep(boss.biome)) return updateDeep(dt); Boss& b = boss; const BossDef& D = BOSS[b.biome]; vec3 arena = W.arena[b.biome]; listen(arena); Player& N = nearest(b.p); const vec3 &p = N.p, &v = N.v; vec3 k = p - b.p; float d = hypotf(k.x, k.z); vec3 dir = norm(vec3{k.x, 0, k.z}); const float DMG = bossDmg(b.biome); const bool rage = b.phase > 0; const float haste = 1 + .2f * b.phase; const bool high = p.y > W.height(p.x, p.z) + 4.5f; vec3 col = bright(D.col); if (landOf(b.biome) == HOLLOW) col = {.45f, .35f, 1.f};
    if (N.dead() || dist2d(p, arena) > 62) { b.on = false; shots.clear(); strikes.clear(); rings.clear(); toast(std::string(D.name) + " lost interest"); return; }
    b.t -= dt * haste; b.flash -= dt; b.guard -= dt; float r = D.size; if (const int ph = b.hp < b.maxHp * .34f ? 2 : b.hp < b.maxHp * .67f ? 1 : 0; ph > b.phase && b.st == B_IDLE && !b.air) bossPhase();
    auto ring = [&](float dmg) { rings.push_back({b.p, 1, 13 * haste, 24, dmg, 0, col}); sfx(S_SLAM); quake(.45f); burst(b.p + vec3{0, .2f, 0}, PT_SMOKE, 22, {.4f, .35f, .3f, .7f}, 7, 1.8f, 1.1f, 0, false); };
    auto shot = [&](vec3 dv, float sp, float sz) { shots.push_back({b.p + vec3{0, r * .55f, 0} + dv * r * .7f, dv * sp, sz, DMG * .8f, 5, true, col}); shots.back().grav = 1.2f; };
    const bool own = b.st == B_ACT && b.attack == A_OWN; if ((b.st != B_ACT || b.attack != A_CHARGE) && !(own && (b.style == HOLLOW || b.style == FROST || b.style == SAVANNA || b.style == AUTUMN))) b.yaw += wrapAngle(atan2f(dir.x, dir.z) - b.yaw) * damp(4, dt);
    if (b.st == B_IDLE && !b.air) {
        if (b.t <= 0) { int opts[8], n = 0; for (int a = 1; a <= A_RAIN; a <<= 1) if ((D.attacks & a) && (a != b.attack || D.attacks == a) && !(a == A_SUMMON && foes.size() > 2)) opts[n++] = a; b.attack = b.turn++ % 2 ? int(A_OWN) : opts[R.i(n)]; if (high && R.f() < .65f) b.attack = A_SKY; b.st = B_WARN; b.t = b.attack == A_CHARGE ? 1.f : .75f; b.step = 0; sfx(S_WARN, .8f); }
        else if (d > 9) { b.v.x = dir.x * 3.4f * haste; b.v.z = dir.z * 3.4f * haste; } else b.v.x = b.v.z = 0;
    } else if (b.st == B_WARN) {
        b.v.x = b.v.z = 0; b.sqv += (.72f - b.sq) * 260 * dt; if (b.attack == A_CHARGE && R.f() < dt * 40) burst(b.p + vec3{0, .3f, 0}, PT_SMOKE, 1, {.4f, .35f, .3f, .7f}, 3, 1.2f, .7f, 0, false);
        if (b.t <= 0) { b.st = B_ACT; b.step = 0; b.t = 0; b.act = 0; b.style = landOf(b.biome) == HEART ? R.i(HEART) : landOf(b.biome); if (b.attack == A_SLAM) { float jt = 1.05f; b.v = {k.x / jt, 9.5f, k.z / jt}; b.air = true; b.sqv = 6; strikes.push_back({p, r * 1.25f, jt, jt, DMG, col}); } if (b.attack == A_CHARGE) b.v = dir * 21, b.t = 1.25f, sfx(S_ROAR, .6f, 1.2f); }
    } else if (b.st == B_ACT) {
        auto done = [&](float rest) { b.st = B_IDLE; b.t = rest; };
        switch (b.attack) {
        case A_SLAM: if (!b.air) done(1.5f); break;
        case A_OWN: if (bossFight(N, dt) || b.act > 14) { b.under = b.fly = 0; b.quiet = false; done(1.7f); } break;
        case A_SKY: if (b.t <= 0) { const vec3 o = b.p + vec3{0, r * .8f, 0}; Shot s{o, norm(p + vec3{0, 1, 0} - o + vec3{R.f(-3, 3), 0, R.f(-3, 3)}) * 15, .42f, DMG * .8f, 5, true, col}; s.home = 1.5f; shots.push_back(s); sfx(S_ZAP, .6f, 1.5f); b.t = .42f; b.sq = .85f; if (++b.step >= 5 + 2 * b.phase) done(1.2f); } break; // nobody is safe up there
        case A_VOLLEY: if (b.t <= 0) { vec3 o = b.p + vec3{0, r * .55f, 0}; vec3 q = norm(p + vec3{0, 1, 0} + v * (d / 20) - o); shot(q, 18, .42f); sfx(S_ZAP, .6f); b.t = .22f; b.sq = .85f; if (++b.step >= (rage ? 9 : 6)) done(1.3f); } break;
        case A_RING: if (b.t <= 0) { int n = rage ? 20 : 14; for (int i = 0; i < n; i++) { float a = (i + b.step * .5f) * TAU / n; shot(norm(vec3{cosf(a), -.10f, sinf(a)}), 10, .40f); } sfx(S_ZAP, .8f, .7f); b.t = .55f; b.sq = .75f; if (++b.step >= (rage ? 4 : 3)) done(1.6f); } break;
        case A_CHARGE: if (b.t <= 0 || dist2d(b.p, arena) > (b.biome < BIOMES ? 25 : 19)) { b.v = {0, 0, 0}; ring(DMG * .7f); if (rage && b.step++ < 1) { b.st = B_WARN; b.t = .7f; } else done(1.8f); } else each([&](Player& q) { if (hypotf(q.p.x - b.p.x, q.p.z - b.p.z) < r * .75f + .6f && fabsf(q.p.y - b.p.y) < r) hit(q, DMG * 1.25f, D.name, b.p); }); break;
        case A_SUMMON: for (int i = 0; i < 3; i++) { Foe f; f.biome = landOf(b.biome); float a = i * TAU / 3 + time; f.p = arena + vec3{cosf(a) * 14, 0, sinf(a) * 14}; f.p.y = W.height(f.p.x, f.p.z); f.maxHp = f.hp = foeHp(f.biome) * .6f; f.mood = F_CHASE; f.bored = 60; f.shot = 1 + i * .5f; f.seed = R.f(); foes.push_back(f); burst(f.p + vec3{0, .8f, 0}, PT_SMOKE, 12, {.1f, .08f, .16f, .8f}, 2, 1.1f, 1, -.5f, false); } sfx(S_ROAR, .7f, 1.4f); done(2.2f); break;
        case A_STRIKE: if (b.t <= 0) { vec3 q = p + vec3{v.x * .5f, 0, v.z * .5f}; if (b.step % 2) q += vec3{R.f(-6, 6), 0, R.f(-6, 6)}; strikes.push_back({q, 2.6f, 1.05f, 1.05f, DMG, col}); sfx(S_WARN, .4f, 1.5f); b.t = .32f; if (++b.step >= (rage ? 11 : 7)) done(1.6f); } break;
        case A_SPIRAL: if (b.t <= 0) { const int arms = rage ? 3 : 2; for (int i = 0; i < arms; i++) { const float a = b.step * .30f * (b.seed_ ? 1 : -1) + i * TAU / arms; shot(norm(vec3{cosf(a), -.10f, sinf(a)}), 9.5f, .36f); } if (b.step % 3 == 0) sfx(S_ZAP, .45f, 1.1f); b.t = .10f; b.sq = .92f; if (++b.step >= (rage ? 44 : 32)) b.seed_ = !b.seed_, done(1.8f); } break; // arms of light that turn: walk along with them
        case A_RAIN: if (b.t <= 0) { const float a = R.f(0, TAU), q = b.step % 4 ? R.f(2.5f, 17) : 0; vec3 at = (b.step % 4 ? arena : p) + vec3{cosf(a) * q, 0, sinf(a) * q}; strikes.push_back({at, 2.3f, 1.25f, 1.25f, DMG * .85f, col}); if (b.step % 3 == 0) sfx(S_WARN, .3f, 1.7f); b.t = .11f; if (++b.step >= (rage ? 34 : 24)) done(1.7f); } break; // all over the place: watch the ground
        }
    }
    if (b.fly > 0) b.v.y = 0, b.p.y = mix(b.p.y, W.height(b.p.x, b.p.z) + b.fly, damp(3, dt)); else b.v.y -= 19 * dt; b.p += b.v * dt; float gy = W.height(b.p.x, b.p.z);
    if (b.p.y <= gy) { b.p.y = gy; if (b.air) { b.air = false; b.v = {0, 0, 0}; b.sqv = -9; if (!b.quiet) ring(b.st == B_ACT ? DMG * .8f : 0); } b.v.y = 0; }
    vec3 off = b.p - arena; off.y = 0; float keep = 1.2f + r * .6f; if (b.biome < BIOMES && !b.air && b.under <= 0 && b.p.y < arena.y + 1 && len(off) < keep) { off = (len(off) > .05f ? norm(off) : vec3{0, 0, 1}) * keep; if (const float go = hypotf(b.v.x, b.v.z) * dt / keep; go > 0) { const float s = sinf(off.z * b.v.x - off.x * b.v.z >= 0 ? go : -go), c = cosf(go); off = {off.x * c + off.z * s, 0, off.z * c - off.x * s}; } /* and it walks round it */ b.p.x = arena.x + off.x; b.p.z = arena.z + off.z; } // the bell altar is solid
    if (const float most = b.biome < BIOMES ? 26.f : 20.f; len(off) > most) { off = norm(off) * most; b.p.x = arena.x + off.x; b.p.z = arena.z + off.z; }
    b.sqv += (1 - b.sq) * 150 * dt; b.sqv -= b.sqv * damp(9, dt); b.sq = clampf(b.sq + b.sqv * dt, .6f, 1.4f);
    if (b.under <= 0) each([&](Player& q) { vec3 to = others.empty() ? k : q.p - b.p; to.y = 0; const float d = len(to); if (d < r * .62f + .5f && q.p.y < b.p.y + r * .9f) { hit(q, DMG, D.name, b.p); float m = r * .62f + .5f; vec3 o = d > .05f ? norm(to) : vec3{0, 0, 1}; q.p.x = b.p.x + o.x * m; q.p.z = b.p.z + o.z * m; } });
}
void Game::bossPhase() { // at two thirds and at one third it gets angry
    Boss& b = boss; b.phase++; b.guard = 1.3f; b.t = 1.1f; const BossDef& D = BOSS[b.biome]; const vec3 col = landOf(b.biome) == HOLLOW ? vec3{.45f, .35f, 1.f} : bright(D.col); sfx(S_ROAR, 1, .7f); quake(.8f); announce(2.2f, D.name, b.phase == 1 ? "is getting angry" : "is furious"); b.sqv = 9;
    rings.push_back({b.p, 1, 12, 26, bossDmg(b.biome) * .7f, 0, col}); const int n = 14 + 4 * b.phase; for (int i = 0; i < n; i++) { const float a = i * TAU / n; shots.push_back({b.p + vec3{0, D.size * .55f, 0}, vec3{cosf(a), -.08f, sinf(a)} * 11, .40f, bossDmg(b.biome) * .8f, 5, true, col}); } burst(b.p + vec3{0, D.size * .5f, 0}, PT_GLOW, 60, c4(col), 12, .4f, 1.2f, 3);
}
void Game::updateShots(float dt) {
    for (auto& s : shots) {
        listen(s.p); s.life -= dt; s.age += dt; s.v.y -= s.grav * dt; if (s.back > 0) { if (s.age <= dt * 1.5f) s.side = norm(s.v) * -1.f; s.v += s.side * (s.back * dt); } else if (s.sway != 0) s.p += s.side * (s.sway * cosf(s.age * 4.2f) * dt);
        if (s.home > 0 && s.age > .25f) { const Player& q = nearest(s.p); if (!q.dead()) { const float sp = len(s.v); const vec3 at = norm(q.p + vec3{0, .95f, 0} - s.p), now = norm(s.v); s.v = norm(now + at * (s.home * dt * (dot(at, now) > -.2f ? 1.f : .35f))) * sp; } } s.p += s.v * dt;
        if (s.foe) each([&](Player& q) { if (s.life > 0 && s.dmg > 0 && !q.dead() && len(s.p - (q.p + vec3{0, .95f, 0})) < s.r + .62f) { hit(q, s.dmg, "You were blasted", s.p); s.life = -1; } });
        else {
            for (auto& f : foes) if (len(s.p - (f.p + vec3{0, .7f, 0})) < .95f && s.life > 0 && f.under <= 0) { if (foeGuards(f, s)) { s.life = -1; sfx(S_CLANG, .5f, 1.5f); burst(s.p, PT_SPARK, 6, {1, .95f, .8f, 1}, 4, .16f, .4f, 5); if (hintT <= 0) say(f.biome == HAUNT ? "Sparks go right through it. Wait until it attacks!" : "Its iron front stops your sparks. Hit it from behind, or when it attacks!"), hintT = 6; continue; } f.hp -= s.dmg; f.flash = .12f; f.v += norm(vec3{s.v.x, 0, s.v.z}) * 2.4f; s.life = -1; sfx(S_HIT, .6f, R.f(.9f, 1.2f)); popup(f.p + vec3{R.f(-.3f, .3f), 1.7f, 0}, std::to_string(int(s.dmg + .5f)), {1, .85f, .55f, 1}); burst(s.p, PT_GLOW, 6, c4(SPARK), 4, .13f, .35f, 4); }
            if (boss.on && s.life > 0 && boss.biome == SB_EEL) for (size_t k = 0; k < tail.size() && s.life > 0; k++) if (len(s.p - tail[k]) < 1.6f) { hurtBoss(s.dmg * .6f, s.p); s.life = -1; if (!boss.on) return; }
            if (boss.on && s.life > 0 && boss.under <= 0) { float r = BOSS[boss.biome].size; if (len(s.p - (boss.p + vec3{0, r * .52f, 0})) < r * .72f) { hurtBoss(s.dmg, s.p); s.life = -1; if (!boss.on) return; } }
            for (auto& l : lings) if (!l.tame && s.life > 0 && len(s.p - l.p - vec3{0, .3f, 0}) < .6f) { l.startle = 3; s.life = -1; } // sparks only spook them
        }
        if (s.life > 0 && (s.p.y < W.height(s.p.x, s.p.z) || W.rock(s.p))) { s.life = -1; burst(s.p, PT_GLOW, 5, c4(s.col, .8f), 3, .14f, .35f, 4); }
        if (s.life > 0) W.near(s.p.x, s.p.z, [&](const Collider& c) { if (s.p.y < c.top && hypotf(s.p.x - c.x, s.p.z - c.z) < c.r) { s.life = -1; burst(s.p, PT_GLOW, 5, c4(s.col, .8f), 3, .14f, .35f, 4); } });
    }
    std::erase_if(shots, [](const Shot& s) { return s.life <= 0; });
    for (auto& s : strikes) { s.t -= dt; if (s.t <= 0) { vec3 q = s.p; q.y = W.height(q.x, q.z); burst(q, PT_STREAK, 5, c4(s.col), 2, 3.6f, .35f); burst(q + vec3{0, .3f, 0}, PT_GLOW, 26, c4(s.col), 8, .35f, .7f, 6); burst(q, PT_SMOKE, 10, {.3f, .28f, .3f, .7f}, 4, 1.5f, 1, 0, false); each([&](Player& o) { float d = dist2d(o.p, q); if (!others.empty()) g_ears = 1u << o.who; sfx(S_SLAM, .7f * sat(1 - d / 50), 1.3f); quake(.3f * sat(1 - d / 20)); if (d < s.r && (s.tall || o.p.y < q.y + 3)) hit(o, s.dmg, boss.on ? BOSS[boss.biome].name : "You stood in the wrong spot", q); }); } }
    std::erase_if(strikes, [](const Strike& s) { return s.t <= 0; });
    for (auto& r : rings) { r.r += r.speed * dt; const bool ball = r.p.y < -5; each([&](Player& q) { const vec3 p = q.p; float d = ball ? len(p + vec3{0, .9f, 0} - r.p) : dist2d(p, r.p); if (!(r.hit >> q.who & 1) && r.dmg > 0 && fabsf(d - r.r) < .8f && (ball || p.y - W.height(p.x, p.z) < .55f)) hit(q, r.dmg, "A shockwave knocked you out", r.p), r.hit |= 1u << q.who; }); }
    std::erase_if(rings, [](const Ring& r) { return r.r > r.maxR; });
}
void Game::updateHazards(float dt) {
    if (hp <= 0) return; const int boots = shop[SU_BOOTS]; bool mask = shop[SU_MASK];
    bool stuck = false;
    for (auto& q : W.pools) if (q.kind != ICE && hypotf(q.x - p.x, q.z - p.z) < q.r - .8f && p.y < q.y + .25f) {
        if (q.kind == LAVA) { if (boots < 2) hitPlayer((boots ? 8 : 34) * dt, "Lava does not make a good bath", p, true), burnT = 1; if (ground) v.y = 4.5f, ground = false; if (R.f() < dt * 30) burst(p, PT_GLOW, 2, {1, .45f, .08f, 1}, 3, .3f, .7f, -2); }
        else if (q.kind == SYRUP) { if (relic[wardenOf(SUGAR)]) continue; stuck = true; const float k = damp(8, dt); v.x *= 1 - k; v.z *= 1 - k; if (hintT <= 0 && R.f() < dt) say("Syrup! Jump to get out"); if (R.f() < dt * 8) burst(p, PT_RING, 1, {1.f, .62f, .74f, .6f}, .5f, .3f, .8f); }
        else if (q.kind == QUICKSAND) { if (relic[wardenOf(SUGAR)]) continue; stuck = true; float k = damp(9, dt); v.x *= 1 - k; v.z *= 1 - k; if (hypotf(v.x, v.z) < .9f && ground) sink += dt; if (sink > .5f && hintT <= 0) say("Quicksand! Keep moving and jump"); if (sink > 1.6f) hitPlayer(16 * dt, "The quicksand swallowed you", p, true); if (R.f() < dt * 8) burst(p, PT_RING, 1, {.75f, .55f, .28f, .6f}, .5f, .3f, .8f); }
        else if (!mask) { hitPlayer(17 * dt, "The poison pool got you", p, true); if (R.f() < dt * 16) burst(p, PT_GLOW, 1, {.6f, .2f, 1, .8f}, 2, .3f, .8f, -1); }
        v.x *= 1 - damp(3, dt); v.z *= 1 - damp(3, dt); }
    sink = stuck ? sink : 0;
    if (burnT > 0) { burnT -= dt; hitPlayer((boots > 1 ? 0.f : boots ? 1.f : 4.f) * dt, "You burned to a crisp", p, true); }
    for (auto& q : W.vents) { float d = dist2d(q.p, p); if (d > 90) continue; float t = fmodf(time + q.phase, 6.f); bool on = t < 2.2f;
        if (on && R.f() < dt * 26) { bool L = q.kind == LAVA; vec4 c = L ? vec4{1, .40f, .06f, .9f} : q.kind == GAS ? vec4{.62f, .78f, .20f, .70f} : vec4{.55f, .16f, .80f, .75f}; float l = R.f(.8f, 1.4f); parts.push_back({q.p + vec3{R.f(-.2f, .2f), .7f, R.f(-.2f, .2f)}, {R.f(-.8f, .8f), R.f(4, 7), R.f(-.8f, .8f)}, l, l, L ? .3f : .6f, L ? .1f : 2.0f, c, L ? PT_GLOW : PT_SMOKE, L ? 7.f : .5f, R.f(-1, 1), L}); }
        if (on && d < 2.5f && p.y < q.p.y + 5 && !(q.kind != LAVA && mask)) hitPlayer((q.kind == LAVA ? (boots > 1 ? 3 : boots ? 7 : 26) : 15) * dt, q.kind == LAVA ? "A fire vent cooked you" : q.kind == GAS ? W.biome(p.x, p.z) == BRASSWORKS ? "A steam pipe burst" : "Marsh gas put you to sleep" : "You breathed in a toxic vent", p, true); }
    for (auto& q : W.spikes) if (dist2d(q.p, p) < q.r && fabsf(p.y - q.p.y) < 1.4f) hitPlayer(q.dmg, "Mind the thorns", q.p);
    // Gloom: the Hollow drains you unless a mushroom, pool of light or lantern is near.
    float w[BIOMES]; W.weights(p.x, p.z, w); const int land_ = int(std::max_element(w, w + BIOMES) - w); const LandRule& rule = RULE[land_]; const bool deep = w[land_] > .6f;
    bool dark = deep && rule.dark > shop[SU_LANTERN] && lampNear <= 0; // some lands want a better lantern, and the first one only slows the gloom down there
    if (dark) for (auto& g : W.glows) if (!g.night && !g.fire && dist2d(g.p, p) < g.r * .55f) dark = false; if (boss.on) dark = false;
    gloom = clampf(gloom + (dark ? dt / (shop[SU_LANTERN] ? 16 : 7) : -dt / 2), 0, 1); if (gloom >= 1) { hitPlayer(9 * dt, "The gloom swallowed you", p, true); } if (dark && gloom > .3f && hintT <= 0) say(land_ == HOLLOW ? "The gloom is closing in. Get to a glowing mushroom!" : shop[SU_LANTERN] ? "The gloom here is stronger than your lantern. Get to a light!" : "The gloom is closing in. Get to a light!");
    // Frostmere: warm up at a fire, or wear the coat. Nights are colder.
    bool chill = deep && rule.cold > shop[SU_COAT] && !boss.on; float warm = 1; if (chill) for (auto& g : W.glows) if (g.fire && dist2d(g.p, p) < 9) chill = false, warm = 4; for (auto& l : lings) if (l.tame && l.pen < 0 && l.born <= 0 && (gives(l.sp) == EMBLING || gives(l.sp) == DRAKELING || l.sp == PHOENLING || l.sp == MAGMALING) && dist2d(l.p, p) < 5) chill = false;
    cold = clampf(cold + (chill ? dt / ((isNight() ? 24.f : 38.f) * (shop[SU_COAT] ? 1.4f : 1)) : -dt * warm / 8), 0, 1); if (cold >= 1) hitPlayer(7 * dt, "You froze solid", p, true); if (chill && cold > .35f && hintT <= 0) say(cold > .8f ? "You are freezing! Run to a fire" : "It is getting cold. Look for a fire bowl");
    if (!guest()) updateStorm(dt);
}
void Game::updateStorm(float dt) { // lightning in Highfell, falling stars in the Crater, and worse further out
    const LandRule& L = RULE[W.biome(p.x, p.z)]; if (L.strike > 0 && !boss.on) { strikeT -= dt; if (strikeT <= 0) { strikeT = R.f(3.5f, 8); vec3 q = p + vec3{R.f(-7, 7) + v.x * .6f, 0, R.f(-7, 7) + v.z * .6f}; strikes.push_back({q, 2.8f, 1.5f, 1.5f, L.strike, L.strikeCol}); sfx(S_WARN, .35f, 1.6f); } }
}
void Game::updateAmbient(float dt) {
    bool night = hour > 19.4f || hour < 5.4f; int b = W.biome(p.x, p.z); ambT += dt * (b == AURORA ? 50.f : b == HAUNT || b == AUTUMN || b == STARFALL || b == HEART || b == DRAGON || b == JUNGLE || b == HOLLOW || b == VIOLET || b == CINDER || b == BLOSSOM || b == DUNES ? 34.f : b == FROST ? 60.f : 20.f);
    while (ambT > 1) { ambT -= 1; float a = R.f(0, TAU), d = R.f(3, 26); vec3 q{p.x + cosf(a) * d, 0, p.z + sinf(a) * d}; q.y = std::max(W.height(q.x, q.z), 0.f) + R.f(.3f, 5); if (g_homes.inside(q) >= 0) continue; float l = R.f(3, 6); auto put = [&](vec3 vv, float s, vec4 c, int t, bool add) { parts.push_back({q, vv, l, l, s, s, c, t, 0, R.f(-1.5f, 1.5f), add}); };
        if (b == HOLLOW) put({R.f(-.3f, .3f), R.f(.05f, .4f), R.f(-.3f, .3f)}, .07f, R.f() < .7f ? vec4{.25f, 1, .7f, .8f} : vec4{.5f, .6f, 1, .8f}, PT_GLOW, true);
        else if (b == VIOLET) put({R.f(-.4f, .4f), R.f(.1f, .5f), R.f(-.4f, .4f)}, .06f, {.75f, .35f, 1, .7f}, PT_GLOW, true);
        else if (b == AURORA) { q.y += 3; put({R.f(.4f, 1.4f), R.f(-1.4f, -.7f), R.f(-.5f, .5f)}, R.f(.03f, .06f), night ? vec4{.60f, 1, .86f, .85f} : vec4{.86f, .96f, 1, .85f}, PT_GLOW, false); }
        else if (b == HAUNT) put({R.f(-.5f, .5f), R.f(.1f, .6f), R.f(-.5f, .5f)}, .075f, R.f() < .6f ? vec4{1, .56f, .14f, .8f} : vec4{.66f, .42f, 1, .8f}, PT_GLOW, true);
        else if (b == AUTUMN) put({R.f(.4f, 1.8f), R.f(-1.f, -.4f), R.f(.1f, .9f)}, .095f, R.f() < .5f ? vec4{.94f, .44f, .08f, .95f} : R.f() < .5f ? vec4{.96f, .72f, .16f, .95f} : vec4{.78f, .16f, .06f, .95f}, PT_PETAL, false);
        else if (b == BAMBOO && !night) put({R.f(.3f, 1.2f), R.f(-.8f, -.3f), R.f(.1f, .6f)}, .07f, {.62f, .84f, .34f, .9f}, PT_PETAL, false);
        else if (b == STARFALL) put({R.f(-.2f, .2f), R.f(.1f, .5f), R.f(-.2f, .2f)}, .07f, R.f() < .5f ? vec4{.66f, .72f, 1, .85f} : vec4{1, .92f, .62f, .85f}, R.f() < .4f ? PT_SPARK : PT_GLOW, true);
        else if (b == HEART) put({R.f(-.5f, .5f), R.f(.3f, 1.4f), R.f(-.5f, .5f)}, .07f, R.f() < .7f ? vec4{1, .14f, .38f, .85f} : vec4{.62f, .16f, 1, .85f}, PT_GLOW, true);
        else if (b == JUNGLE) put({R.f(-.5f, .5f), R.f(-.2f, .4f), R.f(-.5f, .5f)}, .06f, night ? vec4{.70f, 1, .34f, .85f} : vec4{.96f, .94f, .56f, .6f}, PT_GLOW, true);
        else if (b == SUGAR && !night) put({R.f(.2f, .8f), R.f(-.5f, -.2f), R.f(.1f, .5f)}, .075f, R.f() < .5f ? vec4{1, .72f, .84f, .95f} : vec4{.72f, .90f, 1, .95f}, PT_PETAL, false);
        else if (b == MIRROR) put({R.f(-.1f, .1f), R.f(.05f, .3f), R.f(-.1f, .1f)}, .06f, {1, .88f, 1, .8f}, PT_SPARK, true);
        else if (b == CORAL && !night) put({R.f(-.1f, .1f), R.f(.3f, .8f), R.f(-.1f, .1f)}, .07f, {.72f, .96f, 1, .5f}, PT_RING, true);
        else if (b == BONES || b == SAVANNA || b == BRASSWORKS) { if (night) put({R.f(-.5f, .5f), R.f(-.2f, .3f), R.f(-.5f, .5f)}, .06f, {1, .84f, .40f, .8f}, PT_GLOW, true); else put({R.f(2, 4), R.f(.0f, .4f), R.f(.5f, 1.5f)}, R.f(.03f, .05f), b == BRASSWORKS ? vec4{.96f, .86f, .72f, .5f} : vec4{.94f, .80f, .56f, .5f}, PT_GLOW, false); }
        else if (b == CINDER || b == DRAGON) put({R.f(.2f, 1), R.f(.5f, 1.8f), R.f(-.4f, .4f)}, .05f, {1, .42f, .08f, .9f}, PT_GLOW, true);
        else if (b == FROST) { q.y += 3; put({R.f(.4f, 1.6f), R.f(-1.7f, -.9f), R.f(-.5f, .5f)}, R.f(.035f, .065f), {.86f, .93f, 1, .85f}, PT_GLOW, false); }
        else if (b == DUNES && !night) { q.y = std::max(W.height(q.x, q.z), 0.f) + R.f(.1f, 1.6f); l = R.f(1, 2.4f); put({R.f(5, 9), R.f(.0f, .4f), R.f(1.5f, 3)}, R.f(.03f, .05f), {.92f, .74f, .46f, .55f}, PT_GLOW, false); }
        else if (b == BLOSSOM) put({R.f(.5f, 1.8f), R.f(-.8f, -.25f), R.f(.1f, .9f)}, .085f, R.f() < .7f ? vec4{.98f, .56f, .66f, .95f} : vec4{1.f, .86f, .88f, .95f}, PT_PETAL, false);
        else if (b == FEN) put({R.f(-.4f, .4f), R.f(-.1f, .3f), R.f(-.4f, .4f)}, .065f, R.f() < .75f ? vec4{1.f, .72f, .20f, .85f} : vec4{.62f, 1.f, .30f, .8f}, PT_GLOW, true);
        else if (night) put({R.f(-.5f, .5f), R.f(-.2f, .3f), R.f(-.5f, .5f)}, .06f, {.85f, 1, .35f, .8f}, PT_GLOW, true);
        else if (b != SHORE) put({R.f(.6f, 1.6f), R.f(-.6f, -.1f), R.f(.2f, .8f)}, .07f, R.f() < .5f ? vec4{.75f, .45f, .52f, .9f} : vec4{.80f, .78f, .66f, .9f}, PT_PETAL, false); }
    for (auto& q : parts) { q.life -= dt; q.v.y -= q.grav * dt; q.p += q.v * dt; if (q.type != PT_PETAL && q.grav != 0) q.v = q.v * (1 - damp(1.2f, dt)); }
    std::erase_if(parts, [](const Part& q) { return q.life <= 0; });
}

// ---------------------------------------------------------------- interaction and quests
static const char* const VERB[MATERIALS] = {"Chop wood", "Break stone", "Cut fibre", "Dig clay", "Mine iron ore", "Tap sap", "Break off a shard", "Scoop sand"};
void Game::findInteract() {
    prompt.clear(); interactKind = I_NONE; if (riding >= 0) { if (fabsf(boat.v) < 1.5f) prompt = "Get off"; return; } if (findIndoors()) return; float best = std::min(3.2f, indoorBest); vec3 a = aim();
    auto test = [&](vec3 q, float r, int k, int i, const std::string& s) { vec3 d = q - eye(); float l = len(d); if (l < r && l < best + r && dot(d * (1 / l), a) > .55f) { best = l; interactKind = k; interactIdx = i; prompt = s; } };
    for (int i = 0; i < PLOTS; i++) if (std::none_of(lings.begin(), lings.end(), [&](const Ling& l) { return l.pen == i && l.born > 0; })) test(W.plot[i].plaque + vec3{0, 1.3f, 0}, 4.2f, ownsPlot(i) ? I_PLOT : I_LAND, ownsPlot(i) ? i : fieldOf(i), !ownsPlot(i) ? "Buy this field" : plot[i].type == P_EMPTY ? "Build here" : isPen(plot[i].type) ? "Manage pen" : "Manage garden");
    for (int f = 0; f < FIELDS; f++) if (!land[f]) test(W.field[f].sign + vec3{0, 1.9f, 0}, 4.6f, I_LAND, f, "Buy this field");
    test(W.market + vec3{0, 1.4f, -1}, 4.2f, I_MARKET, 0, "Market"); test(W.shop + vec3{0, 1.4f, -1}, 4.2f, I_SHOP, 0, "Workshop");
    if (!boss.on) for (int b = 0; b < BIOMES; b++) test(W.arena[b] + vec3{0, 1.6f, 0}, 4.2f, I_ALTAR, b, bossDown[b] ? "Ring the bell to go home" : RULE[b].from >= 0 && !bellAsks(b).empty() ? std::string("Give the bell what it wants") : std::string("Ring the bell to face ") + BOSS[b].name);
    if (!boss.on) for (int w = BIOMES; w < BOSSES; w++) if (!bossDown[w] && dist2d(W.arena[w], p) < 9) test(W.arena[w] + vec3{0, 1.7f, 0}, 7.f, I_KEEPER, w, std::string("Wake ") + BOSS[w].name + ", keeper of " + BI[landOf(w)].name);
    if (!boss.on && diving) for (int w = BOSSES; w < ALLBOSSES; w++) if (!bossDown[w] && len(W.arena[w] - p) < 13) test(W.arena[w] + vec3{0, 1.8f, 0}, 12.f, I_KEEPER, w, std::string("Wake ") + BOSS[w].name);
    for (int b = 0; b < BIOMES; b++) if (const Grove& g = W.grove[b]; g.r > 0 && bossDown[b] && dist2d(g.tree, p) < 6) test(g.tree + vec3{0, 1.6f, 0}, 5.f, I_GEM, b, gemDay[b] == day ? "New gems grow by tomorrow" : "Shake the gem tree");
    for (size_t i = 0; i < loot.size(); i++) if (!loot[i].open) test(loot[i].p + vec3{0, .5f, 0}, 3.4f, I_LOOT, int(i), loot[i].kind == T_CLAM ? "Take the pearl" : loot[i].royal ? "Open the royal chest" : "Open chest");
    for (size_t i = 0; i < W.nodes.size(); i++) if (auto& n = W.nodes[i]; n.back <= 0 && fabsf(n.p.x - p.x) < 5 && fabsf(n.p.z - p.z) < 5) test(n.p + vec3{0, .45f, 0}, 3.5f, I_NODE, int(i), VERB[n.mat]);
    test(W.bench + vec3{0, 1.2f, .4f}, 4.2f, I_BENCH, 0, "Workbench");
    for (int i = 0; i < MACHINES; i++) { const auto& q = mach[i]; int k = partAt(i, std::min(q.level, 2), q.nailed); std::string s = q.level ? MACH[i].name : std::string("Blueprint: ") + MACH[i].name;
        if (q.nails > 0) s = q.nails > 1 ? "Hammer it in" : "Hammer it in, one more"; else if (q.level < 3 && k >= 0 && parts_[k] > 0 && (working == i || (!q.level))) s = std::string("Put on ") + PART[k].name + ", " + std::to_string(q.nailed + 1) + " of " + std::to_string(partsTotal(i, q.level)); test(W.pad[i] + vec3{0, 1.2f, -1.2f}, 4.8f, I_PAD, i, s); }
    if (boat.out && dist2d(boat.p, p) < 6.5f) { test(boat.p + vec3{0, .6f, 0}, 7, I_BOAT, 0, boat.crew[0] < 0 ? "Steer the boat" : "Climb aboard"); }
    if (interactKind == I_NONE && boat.level > 0 && riding < 0 && !diving && (!boat.out || dist2d(boat.p, p) > 25) && std::all_of(boat.crew, boat.crew + SEATS, [](int c) { return c < 0; }) && W.height(p.x, p.z) < 2.5f && W.height(p.x + a.x * 7, p.z + a.z * 7) < -1.2f && W.height(p.x + a.x * 11, p.z + a.z * 11) < -1.2f) interactKind = I_LAUNCH, prompt = boat.out ? "Bring your boat here" : "Put your boat into the water";
    if (interactKind != I_NODE) spotNode = -1; else if (spotNode != interactIdx) { spotNode = interactIdx; const auto& n = W.nodes[size_t(spotNode)]; float an = atan2f(p.x - n.p.x, p.z - n.p.z) + R.f(-.9f, .9f); spot = n.p + vec3{sinf(an) * .62f, R.f(.25f, .75f), cosf(an) * .62f} * n.size; }
}
void Game::doInteract() {
    switch (interactKind) {
    case I_PLOT: panel = PANEL_PLOT; panelPlot = interactIdx; sfx(S_CLICK); break;
    case I_LAND: panel = PANEL_LAND; sfx(S_CLICK); break;
    case I_MARKET: panel = PANEL_MARKET; sfx(S_CLICK); break;
    case I_SHOP: panel = PANEL_SHOP; sfx(S_CLICK); break;
    case I_HOUSE: goToBed(); break; case I_BED: if (interactIdx == bed) goToBed(); else say("This bed is taken. Yours is somewhere else"), sfx(S_ERROR); break; case I_STORE: panel = PANEL_STORE; sfx(S_CLICK); break; case I_PLANS: panel = PANEL_HOUSE; sfx(S_CLICK); break; case I_NODE: hitNode(interactIdx); break; case I_BENCH: panel = PANEL_BENCH; sfx(S_CLICK); break; case I_PAD: workPad(interactIdx); break;
    case I_ALTAR: if (bossDown[interactIdx]) travel({0, 4, -16}), yaw = 0; else startBoss(interactIdx); break;
    case I_LOOT: openLoot(interactIdx); break; case I_KEEPER: startBoss(interactIdx); break; case I_GEM: pickGems(interactIdx); break; case I_BOAT: boatCommand(2); break; case I_LAUNCH: boatCommand(1); break;
    default: break;
    }
}
void Game::openLoot(int i) {
    if (guest()) { g_net.ask(C_LOOT, i); return; } auto& t = loot[size_t(i)]; if (t.open || dist2d(t.p, p) > 9) return; t.open = true; if (t.kind == T_CLAM) { const int c = int((110 + R.i(70) + 16 * RULE[W.biome(t.p.x, t.p.z)].pay) * (relic[wardenOf(BONES)] ? 2 : 1)); earn(c); popup(t.p + vec3{0, 1.2f, 0}, "+" + std::to_string(c), c4(GOLD)); toast("A pearl, +" + std::to_string(c) + " coins. It grows back tomorrow"); sfx(S_RUBY, .9f, 1.3f); burst(t.p + vec3{0, .9f, 0}, PT_GLOW, 24, {1, .92f, 1, .9f}, 2.4f, .12f, 1.2f, -1); return; } tot.treasure++; int b = W.biome(t.p.x, t.p.z); const bool far_ = b == SHORE && std::max(fabsf(t.p.x), fabsf(t.p.z)) > 760; if (far_) b = OUTER + R.i(HEART - OUTER); int c = (far_ ? 900 + R.i(700) : 40 + 35 * RULE[b].pay + R.i(40)) * (relic[wardenOf(BONES)] ? 2 : 1); if (t.kind == T_CLIMB) c *= 5, parts_[PA_CORE]++, toast("A power core for your machines"); if (t.kind == T_PERCH) c = c * 3 / 2; if (t.kind == T_SUNKEN) { c = c * 2 + 260; if (R.f() < .4f) parts_[PA_CORE]++, toast("A power core for your machines"); } if (t.royal) { c = royalCoins(b); parts_[PA_CORE] += 2; toast("Two power cores for your machines"); for (int k = 0; k < 8; k++) { Item it; it.id = {K_RUBY, int8_t(nativeOf(b, 1))}; it.p = t.p + vec3{0, .9f, 0}; it.v = {R.f(-3, 3), 6, R.f(-3, 3)}; items.push_back(it); } } earn(c); popup(t.p + vec3{0, 1.2f, 0}, "+" + std::to_string(c), c4(GOLD)); int sp = nativeOf(b); for (int i = 0; i < 4; i++) { Item it; it.id = {K_RUBY, int8_t(sp)}; it.p = t.p + vec3{0, .8f, 0}; it.v = {R.f(-2, 2), 5, R.f(-2, 2)}; items.push_back(it); } sfx(S_COIN); sfx(S_QUEST, .6f); burst(t.p + vec3{0, .8f, 0}, PT_SPARK, 30, c4(GOLD), 5, .3f, 1.2f, 3);
}
void Game::updateQuests(float dt) {
    questT += dt; if (quest < int(QUESTS.size()) && QUESTS[size_t(quest)].have(*this) >= QUESTS[size_t(quest)].goal) { int r = quest <= 20 ? 30 + 25 * quest : 1500 * (quest - 20); toast(std::string("Done: ") + QUESTS[size_t(quest)].title + ", +" + std::to_string(r)); earn(r); quest++; while (quest < questHad && QUESTS[size_t(quest)].have(*this) >= QUESTS[size_t(quest)].goal) quest++; questT = 0; sfx(S_QUEST); }
}
// ---------------------------------------------------------------- playing together
bool Game::guest() const { return g_net.role == GUEST; }
bool Game::remote() const { return who != 0 && g_net.role != GUEST; } // on the host: this turn belongs to somebody at another computer
Player& Game::nearest(vec3 q) { // the closest player who is awake
    Player* best = this; if (others.empty()) return *best; float d = 1e18f; each([&](Player& o) { const float k = dist2d(o.p, q) + (o.dead() ? 1e6f : 0); if (k < d) d = k, best = &o; }); return *best;
}
bool Game::pulled(vec3 q) const { const float r = reach(); if (sucking && len(q - eye()) < r) return true; for (auto& o : others) if (o.sucking && len(q - o.eye()) < r) return true; return false; }
void Game::listen(vec3 q) { if (others.empty()) return; g_ears = 0; each([&](Player& o) { if (dist2d(o.p, q) < 75) g_ears |= 1u << o.who; }); }
void Game::hit(Player& q, float dmg, const char* why, vec3 from) { if (&q == this) { const uint32_t was = g_ears; g_ears = 1; hitPlayer(dmg, why, from); g_ears = was; } else as(q, [&] { hitPlayer(dmg, why, from); }); }
void Game::joinPlayer(Player& o) { // a guest arrives, perhaps not for the first time
    const Player was = o; auto old = std::find_if(away.begin(), away.end(), [&](const Player& a) { return a.id == o.id; }); const bool back = old != away.end(); if (back) o = *old, away.erase(old); else o.bag[0] = {{K_FOOD, 0}, 4};
    o.who = was.who; o.id = was.id; o.name = was.name; o.tint = was.tint; if (!back || o.hp <= 0) o.p = {o.who % 2 ? 2.4f : -2.4f, 4, -17}, o.yaw = 0, o.hp = maxHp(); o.panel = PANEL_NONE; o.biome = -2; o.shown = o.p; o.placed = true; o.spark = 40; o.inBed = false; o.bed = assignBed(o); others.push_back(o); g_ears = ~0u; toast(o.name + (back ? " is back" : " joined")); g_ears = 1; saveT = 40;
}
void Game::partPlayer(int w) {
    for (size_t i = 0; i < others.size(); i++) if (others[i].who == w) { Player& o = others[i]; if (o.craft.on) craftOver(o.craft.part, -1), o.craft = Craft(); o.sucking = false; o.nap = 0; const std::string n = o.name; away.push_back(o); if (away.size() > 40) away.erase(away.begin()); others.erase(others.begin() + long(i)); g_ears = ~0u; toast(n + " left"); g_ears = 1; saveT = 99; return; }
}
void Game::serveGuest(Player& o, const Input& in, float dt) { // the part of a guest's turn that changes the world
    as(o, [&] { iframes -= dt; hintT -= dt; swingT = std::max(0.f, swingT - dt); sucking = false; if (dead()) return; spark = std::min(40.f, spark + 4.6f * (relic[wardenOf(HOLLOW)] ? 2 : 1) * dt); explore(); updateHorn(in, dt); unload(); updateStorm(dt); });
}
void Game::watchOthers(float dt) { // smooth walking and the breath of their horns, on every computer
    for (auto& o : others) {
        if (!o.placed || len(o.p - o.shown) > 9) o.shown = o.walkFrom = o.p, o.shownYaw = o.yaw, o.placed = true;
        o.walkFrom = o.shown; o.shown = mix(o.shown, o.p, damp(13, dt)); o.shownYaw += wrapAngle(o.yaw - o.shownYaw) * damp(14, dt); const float sp = dist2d(o.shown, o.walkFrom) / std::max(dt, 1e-4f); o.pace = mix(o.pace, sp, damp(12, dt)); o.stride += o.pace * dt; o.suckT = mix(o.suckT, o.sucking ? 1.f : 0.f, damp(9, dt));
        if (o.sucking && !o.dead() && dist2d(o.p, p) < 60) beam(o, dt);
    }
}
void Game::updateMirror(float dt) { // a guest's copy of the world: glide to where the host says things are
    auto glide = [&](Mirror& m, vec3& q, vec3 lead) { m.age += dt; const float t = m.age < .1f ? m.age : std::max(0.f, .2f - m.age); q = mix(q, m.to + m.v * t + lead, damp(16, dt)); };
    for (auto& l : lings) { const vec3 was = l.p; if (l.born > 0) { l.born = std::max(.001f, l.born - dt); l.p = l.net.to; l.yaw = l.net.yaw; l.net.age += dt; continue; } glide(l.net, l.p, {}); l.v = (l.p - was) * (1 / std::max(dt, 1e-4f)); l.yaw += wrapAngle(l.net.yaw - l.yaw) * damp(14, dt); l.blink -= dt; if (l.blink < -2 - 4 * l.seed) l.blink = .16f; }
    for (auto& i : items) { glide(i.net, i.p, {}); i.age += dt; i.spin += dt * (i.id.kind == K_RUBY ? 1.4f : .4f); }
    for (auto& f : foes) glide(f.net, f.p, {}), f.yaw += wrapAngle(f.net.yaw - f.yaw) * damp(14, dt), f.flash -= dt;
    if (boss.on) glide(boss.net, boss.p, {}), boss.yaw += wrapAngle(boss.net.yaw - boss.yaw) * damp(12, dt), boss.flash -= dt;
    for (auto& s : shots) if (s.life > 0) { s.life -= dt; s.v.y -= s.grav * dt; s.p += s.v * dt; } for (auto& s : strikes) s.t = std::max(0.f, s.t - dt); for (auto& r : rings) r.r = std::min(r.maxR, r.r + r.speed * dt);
    for (int m = 0; m < MACHINES; m++) { auto& q = mach[m]; q.kick = std::max(0.f, q.kick - dt * 3); if (!q.level) continue; if (m == MA_RAIN) q.yaw += dt * 1.6f; if (m == MA_DRILL) q.yaw += dt * 7; if (m == MA_KETTLE) q.yaw += dt * (pantryCount() ? 1.7f : .2f); if (m == MA_CART) q.yaw += dt * .55f; }
    for (auto& n : W.nodes) n.shake = std::max(0.f, n.shake - dt * 4);
    lampNear = 0; for (auto& l : lings) if (gives(l.sp) == LUMLING && l.tame && l.born <= 0 && dist2d(l.p, p) < gift(l.sp)) lampNear = 1;
}
void Game::update(const Input& in, float dt) {
    const bool together = g_net.role != ALONE; const uint32_t all = others.empty() ? 1 : ~0u; g_ears = 1; // a world with friends in it does not stop for one player's menu
    if (panel == PANEL_NONE && watch > 0) { watch -= dt; if (fabsf(in.dyaw) + fabsf(in.dpitch) > .004f) watch = 0; else { vec3 k = watchAt + right() * .7f + vec3{0, .55f, 0} - eye(); yaw += wrapAngle(atan2f(k.x, k.z) - yaw) * damp(5, dt); pitch += (atan2f(k.y, hypotf(k.x, k.z)) - pitch) * damp(5, dt); } }
    time += dt; hurt = mix(hurt, 0, damp(2.5f, dt)); black = std::max(0.f, black - dt * .9f); iframes -= dt; shake = mix(shake, 0, damp(4.5f, dt)); banner -= dt; bannerIn += dt; hintT -= dt; bagT -= dt * 4; coinPop = std::max(0.f, coinPop - dt * 3); coinShow += (coins - coinShow) * damp(7, dt);
    for (auto& t : toasts) t.t -= dt; std::erase_if(toasts, [](const Toast& t) { return t.t <= 0; }); for (auto& q : popups) q.t += dt, q.p.y += dt * .9f; std::erase_if(popups, [](const Popup& q) { return q.t > 1.3f; });
    Beds bd; bd.master = g_set.volume;
    if (atTitle() || (panel == PANEL_WIN && !together)) { bd.wind = .3f; bd.night = .5f; audioBeds(bd); hour = atTitle() ? fmodf(hour + dt * .10f, 24) : hour; updateAmbient(dt); return; }
    if (!together && (panel == PANEL_PAUSE || panel == PANEL_SETTINGS || panel == PANEL_KEYS || panel == PANEL_HELP || panel == PANEL_MAP || panel == PANEL_BOOK || panel == PANEL_RELICS)) { bd.wind = .15f; audioBeds(bd); return; }
    const bool out = panel == PANEL_DEAD; if (out) { deadT += dt; if (deadT > 5.5f || (deadT > 1.6f && (in.interact || in.jump))) respawn(); if (!together) { audioBeds(bd); return; } }
    hour += dt / DAY_SECONDS * 24; if (hour >= 24) { hour -= 24; if (!guest()) day++; } if (!guest() && day != tideDay) { tideDay = day; for (auto& l : loot) if (l.kind == T_CLAM) l.open = false; } // new pearls every day
    Input i2 = in; if (panel != PANEL_NONE || out) i2 = Input();
    updateDoors(dt); if (!out && inBed) lieInBed(i2, dt), sucking = false, suckT = 0; else if (!out) { updatePlayer(i2, dt); if (panel == PANEL_DEAD) { if (!together) return; } else updateHorn(i2, dt); } else sucking = false, suckT = 0;
    if (guest()) { updateMirror(dt); followTail(dt); swingT = std::max(0.f, swingT - dt); questT += dt; g_ears = 1; updateCraft(dt); }
    else {
        g_ears = all; updatePlants(dt); g_ears = all; updateLings(dt); g_ears = all; updateItems(dt); g_ears = 1; if (!dead()) swingT = std::max(0.f, swingT - dt); updateNodes(dt); if (!dead()) unload(); g_ears = all; updateMachines(dt); g_ears = 1; updateCraft(dt);
        g_ears = all; updateFoes(dt); g_ears = all; updateBoss(dt); followTail(dt); g_ears = all; updateShots(dt); g_ears = 1;
    }
    if (panel != PANEL_DEAD || !together) updateHazards(dt); updateAmbient(dt); updateBoat(dt); watchOthers(dt); if (!guest()) g_ears = all, updateQuests(dt), g_ears = 1; updateRelics(); updateStars();
    if (!guest() && !others.empty() && nap > 0) everybodyInBed(); if (inBed) prompt.clear(); else if (panel == PANEL_NONE) { findInteract(); if (in.interact) doInteract(); } else prompt.clear();
    saveT += dt; if (saveT > 45 && !boss.on && (panel == PANEL_NONE || (together && panel != PANEL_DEAD))) saveT = 0, save();
    float n = hour > 20 || hour < 5 ? 1.f : hour > 18.5f ? (hour - 18.5f) / 1.5f : hour < 6.5f ? (6.5f - hour) / 1.5f : 0.f; float w[BIOMES]; W.weights(p.x, p.z, w);
    float sea = sat(1 - p.y / 12) * (w[SHORE] + .25f * sat((hypotf(p.x, p.z) - 480) / 150)); const bool tank_ = jetSeconds() > 0 && !ground; bd.suck = suckT; bd.wind = (riding >= 0 ? .5f * sat(fabsf(boat.v) / 22) : 0) + .16f + .5f * w[HIGHFELL] + .1f * w[HOLLOW] + .55f * w[FROST] + .35f * w[DUNES] + .5f * w[AURORA] + .3f * (w[BONES] + w[HAUNT] + w[SAVANNA] * .6f) + (tank_ ? .5f * sat(hypotf(v.x, v.z) / 18) : 0); bd.jet = jet; bd.night = n * (w[MEADOW] + w[SHORE] * .5f + w[VIOLET] * .5f + w[BLOSSOM] + w[FEN] * 1.2f + w[JUNGLE] * 1.2f + w[SAVANNA] + w[AUTUMN] + w[BAMBOO] + w[SUGAR] * .7f + w[HAUNT]) * .8f + w[JUNGLE] * .35f; bd.sea = sat(sea + .5f * w[CORAL]); bd.rumble = w[CINDER] * .6f + w[DRAGON] * .8f + w[BRASSWORKS] * .35f + w[HEART] * .5f; bd.boss = boss.on && (!together || dist2d(p, boss.p) < 90) ? 1.f : 0.f; bd.gloom = std::max((w[HOLLOW] + w[HAUNT] + w[HEART]) * .5f, gloom); bd.scale = w[HAUNT] > .5f || w[HEART] > .5f || w[DRAGON] > .5f || w[STARFALL] > .5f || w[HOLLOW] > .5f || w[VIOLET] > .5f || w[CINDER] > .5f || w[FEN] > .5f ? 1 : 0; audioBeds(bd);
}

// ---------------------------------------------------------------- what to draw
// What you see in your own hands. Every upgrade of the workshop that belongs there has a part, in the finish of its level.
void Game::holdHorn(Scene& s) {
    auto look = [&](int u) { return float(finishOf(shop[u], SHOP[u].max)); }; auto& P = s.vm.parts; const vec3 coat = COAT[tint];
    if (s.vm.hand) { P.push_back({ME_FIST, look(SU_GLOVES)}); P.push_back({ME_FISTSLEEVE, 0, coat}); return; }
    P.push_back({ME_HORN, look(SU_HORN)}); P.push_back({ME_JARCAGE, look(SU_BAG)}); P.push_back({ME_COIL, look(SU_SPARK)}); P.push_back({ME_GLOVE, look(SU_GLOVES)}); P.push_back({ME_SLEEVE, 0, coat});
    if (shop[SU_COAT]) P.push_back({ME_SLEEVEFUR, look(SU_COAT)}); if (shop[SU_HEART]) P.push_back({ME_HEARTGEM, look(SU_HEART)}); if (shop[SU_WIND]) P.push_back({ME_BELLOWS, look(SU_WIND)}); if (shop[SU_LANTERN]) P.push_back({ME_HORNLAMP, look(SU_LANTERN)}); for (int k = 0; k < shop[SU_POCKET]; k++) P.push_back({ME_POUCH + k, look(SU_POCKET)});
}
void Game::drawPlayers(Scene& s) {
    auto look = [&](int u) { return float(finishOf(shop[u], SHOP[u].max)); };
    if (s.vm.show && pitch < -.40f && !flying) { const bool walk = ground && hypotf(v.x, v.z) > .7f; s.own.push_back({ME_LEGS0 + (!ground ? LEG_STEPS + 1 : walk ? 1 + int(fmodf(bob / TAU, 1.f) * LEG_STEPS) % LEG_STEPS : 0), {p - yawDir(yaw) * .30f, yaw, {1, 1, 1}, .3f, {1, 1, 1}, look(SU_BOOTS)}}); } // your own boots, when you look down
    if (shop[SU_DEAL] && dist2d(W.market, s.cam) < 230) s.add(ME_MARKETTRIM, W.market, PI, {1, 1, 1}, {1, 1, 1}, look(SU_DEAL));
    for (auto& o : others) { if (o.dead() || dist2d(o.shown, s.cam) > 240) continue; if (vec3 q; o.nap > 0 && bedOf(o, q, o.shownYaw)) { s.add(ME_SLEEPER, q, o.shownYaw, {1, 1, 1}); s.add(ME_SLEEPCOAT, q, o.shownYaw, {1, 1, 1}, COAT[o.tint]); continue; } const bool walk = o.pace > .7f; const float full = o.pace > 7.5f ? 4.2f : 2.7f; const int pose = o.swim || !o.ground ? LEG_STEPS + 1 : walk ? 1 + int(o.stride / full * LEG_STEPS) % LEG_STEPS : 0; const float up = walk && o.ground ? .035f * fabsf(sinf(o.stride / full * TAU)) : 0, breathe = 1 + .008f * sinf(time * 2 + float(o.who)); const vec3 c = COAT[o.tint];
        const vec3 at = o.shown, body = at + vec3{0, up, 0}; s.add(ME_LEGS0 + pose, at, o.shownYaw, {1, 1, 1}, {1, 1, 1}, look(SU_BOOTS)); s.add(ME_RANCHER, body, o.shownYaw, {1, breathe, 1}, {1, 1, 1}, look(SU_GLOVES)); s.add(ME_HELDHORN, body, o.shownYaw, {1, breathe, 1}, {1, 1, 1}, look(SU_HORN)); for (auto [u, m] : {std::pair{SU_COAT, ME_COATTRIM}, {SU_MASK, ME_MASK}, {SU_LANTERN, ME_BELTGEAR}}) if (shop[u]) s.add(m, body, o.shownYaw, {1, breathe, 1}, {1, 1, 1}, look(u)); s.add(ME_COAT, body, o.shownYaw, {1, breathe, 1}, c); s.discs.push_back({at, .55f, 4, {0, 0, 0, .45f}, 0}); if (dist2d(at, s.cam) < 60 && (hour > 19 || hour < 6 || darkLand(W.biome(at.x, at.z)))) s.lights.push_back({at + vec3{0, 1.5f, 0} + yawDir(o.shownYaw) * .7f, shop[SU_LANTERN] ? 14.f : 8.f, vec3{1.1f, .72f, .38f} * (shop[SU_LANTERN] ? 1.f : .5f)});
        if (shop[SU_HELMET] && o.shown.y < -1.2f && W.height(o.shown.x, o.shown.z) < -1.05f) s.add(ME_HELMET, body, o.shownYaw, {1, breathe, 1}, {1, 1, 1}, look(SU_HELMET));
        if (shop[SU_JETPACK]) { s.add(ME_JETPACK, body, o.shownYaw, {1, breathe, 1}, COAT[o.tint], look(SU_JETPACK)); if (o.flying) for (float e : {-1.f, 1.f}) { const vec3 q = body + vec3{0, .78f, 0} - yawDir(o.shownYaw) * .36f + vec3{cosf(o.shownYaw), 0, -sinf(o.shownYaw)} * (.13f * e); for (int k = 0; k < 4; k++) s.glow.push_back({q - vec3{0, .10f + .17f * k, 0}, .17f - .025f * k + .02f * sinf(time * 50 + k), k < 2 ? vec4{.8f, .85f, 1, .9f} : vec4{1, .55f, .15f, .7f}, PT_GLOW, 0}); s.lights.push_back({q, 7, {1.2f, .7f, .3f}}); } } }
}
// What the boss of each land wears on its head. The shades of the outer ring wear a small one.
const Ornament ORNAMENT[BIOMES] = {{ME_BRAMBLE, .28f, {1, 1, 1}}, {ME_CORAL, .34f, {.60f, .22f, .22f}}, {ME_CRYSTAL, .34f, {.65f, .25f, .95f}}, {ME_CRYSTAL, .34f, {1, .40f, .06f}}, {ME_GLOWPLANT, .34f, {.5f, .4f, 1.f}}, {ME_CRYSTAL, .34f, {.6f, .75f, 1.f}}, {ME_ICESPIRE, .34f, {.45f, .78f, 1.f}}, {ME_BARREL, .62f, {.32f, .42f, .14f}}, {ME_BIGFLOWER, .24f, {.98f, .42f, .58f}}, {ME_GLOWPLANT, .34f, {1.f, .70f, .20f}},
    {ME_FANCORAL, .34f, {.98f, .40f, .46f}}, {ME_LOLLIPOP, .17f, {1.f, .36f, .58f}}, {ME_TERMITE, .22f, {.72f, .42f, .20f}}, {ME_BIGFERN, .34f, {.12f, .44f, .12f}}, {ME_SKULL, .20f, {1, .96f, .86f}}, {ME_CRYSTAL, .38f, {1.f, .26f, .04f}}, {ME_METEOR, .22f, {.44f, .44f, .70f}}, {ME_ICESPIRE, .36f, {.30f, .96f, .78f}}, {ME_PUMPKIN, .34f, {1.f, .44f, .06f}}, {ME_COGSTONE, .26f, {1, .90f, .70f}},
    {ME_BURNT, .16f, {3.2f, 1.7f, .8f}}, {ME_BAMBOO, .12f, {.40f, .66f, .24f}}, {ME_CRYSTAL, .36f, {.98f, .86f, .98f}}, {ME_OBELISK, .20f, {1, 1, 1}}};
vec3 Game::eyesNear(vec3 q) const { vec3 at = eye(); float best = dead() ? 1e9f : dist2d(p, q); for (auto& o : others) if (!o.dead() && dist2d(o.p, q) < best) best = dist2d(o.p, q), at = o.eye(); return at; } // what a monster looks at
void Game::scene(Scene& s) {
    s.clear(); s.time = time; s.hour = hour; s.feet = p; s.mill = time * .5f; s.underwater = false; s.hurt = hurt; s.gloom = gloom; s.dark = 0; s.cold = cold; s.black = black; s.roll = 0;
    if (atTitle()) { float a = time * .035f + 2.4f; s.cam = {cosf(a) * 46, 0, sinf(a) * 40 - 4}; s.cam.y = std::max(W.height(s.cam.x, s.cam.z) + 4.5f, 10.f); vec3 k = vec3{0, 6.2f, -10} - s.cam; s.yaw = atan2f(k.x, k.z); s.pitch = atan2f(k.y, hypotf(k.x, k.z)); s.fov = 1.0f; s.vm.show = false; s.hurt = s.gloom = s.cold = 0; }
    else {
        s.cam = eye() + vec3{0, ground ? .045f * sinf(bob * 2) : 0, 0} + right() * (ground ? .03f * cosf(bob) : 0); float q = shake * shake * .06f; s.yaw = yaw + q * sinf(time * 61); s.pitch = clampf(pitch + q * sinf(time * 53 + 1), -1.5f, 1.5f); s.roll = q * .6f * sinf(time * 47); s.fov = 1.10f + .13f * fovKick - .03f * suckT; s.underwater = s.cam.y < -.04f && W.height(s.cam.x, s.cam.z) < s.cam.y; s.dark = caveDark(s.cam);
        if (float bedYaw = yaw; inBed) { vec3 k; bedOf(*this, k, bedYaw); s.cam = p + vec3{0, .98f, 0} - yawDir(bedYaw) * .62f; s.roll = 0; if (others.empty() && !guest()) s.black = std::max(s.black, smooth(BED_FALL - .8f, BED_FALL - .1f, bedT)); }
        if (panel == PANEL_DEAD) { float t = sat(deadT / 1.3f); s.cam.y = mix(s.cam.y, p.y + .35f, t * t); s.roll = t * .5f; s.black = sat((deadT - .5f) / 1.1f); }
        float bx = .012f * cosf(bob), by = .012f * fabsf(sinf(bob)), jit = suckT * .0035f; s.vm.show = panel != PANEL_DEAD && !inBed;
        s.vm.m = translate({.40f + bx - sway[0] * .5f + jit * sinf(time * 70), -.322f - by - sway[1] * .4f + jit * cosf(time * 83) - .012f * sinf(time * 1.3f), -.76f + recoil * .09f + suckT * .02f}) * rotY(.30f - sway[0]) * rotX(.10f + sway[1] + recoil * .10f) * rotZ(suckT * .05f * sinf(time * 9)) * scale({.48f, .48f, .48f * (1 - .05f * recoil)});
        if (swingT > 0) { float t = 1 - swingT / .34f, a = t < .35f ? -1.1f * sinf(t / .35f * PI / 2) : mix(-1.1f, .75f, smooth(.35f, .55f, t)) * (1 - smooth(.7f, 1, t)); s.vm.hand = true; s.vm.m = translate({.30f, -.36f + .10f * sinf(t * PI), -.62f}) * rotY(.18f) * rotZ(.25f) * rotX(-a) * scale({.62f, .62f, .62f}); } else s.vm.hand = false;
        ItemId id = sel < SLOTS && bag[sel].n > 0 ? bag[sel].id : ItemId{}; s.vm.hasFill = bool(id) || sel == SLOTS; s.vm.fill = sel == SLOTS ? vec3{.75f, .38f, .08f} * (.25f + spark / 53) : id.kind == K_FOOD ? FD[id.sp].col * .42f : id.kind == K_RUBY ? SP[id.sp].rubyCol * .45f : SP[id.sp].color * .6f;
        holdHorn(s);
        if (shop[SU_LANTERN]) s.lights.push_back({eye() + aim() * .8f, shop[SU_LANTERN] > 1 ? 23.f : 17.f, vec3{1.25f, .82f, .42f} * std::max(sat((hour > 19 || hour < 6) ? 1.f : 0.f), darkLand(biome) ? 1.f : 0.f)}); else if (hour > 19.6f || hour < 5.6f || darkLand(biome)) s.lights.push_back({eye() + aim() * .8f, 9, {.42f, .30f, .18f}});
    }
    vec3 cam = s.cam; auto near_ = [&](vec3 q, float d) { return dist2d(q, cam) < d; };
    for (auto& l : lings) if (l.born > 0) l.bred ? drawEgg(s, l) : drawMix(s, l); else if (near_(l.p, 130)) { float z = l.size() * l.grow, w = z / sqrtf(l.sq * std::max(l.flat, .4f)), br = 1 + .025f * sinf(time * 2.4f + l.seed * 20); float mood = l.happy > 0 ? 1.f : l.sp == GRUMPLING || (l.tame && l.hunger > .8f) ? 2.f : 0.f; if (gives(l.sp) == LUMLING) { float n = isNight() || darkLand(biome) ? 1.f : .25f; s.lights.push_back({l.p + vec3{sinf(l.yaw) * .4f, 1, cosf(l.yaw) * .4f}, l.tame ? gift(l.sp) + 4 : 9, vec3{1.3f, .95f, .45f} * n}); } if (l.sp == DISCOLING && near_(l.p, 50)) for (int c = 0; c < 3; c++) { const float a = time * 1.6f + c * TAU / 3; s.lights.push_back({l.p + vec3{cosf(a) * 2.4f, .2f, sinf(a) * 2.4f}, 5, {c == 0 ? 1.3f : .2f, c == 1 ? 1.2f : .2f, c == 2 ? 1.4f : .3f}}); } if (l.sp == RAINBLING || l.sp == PHOENLING) s.lights.push_back({l.p + vec3{0, .6f, 0}, 8, l.sp == PHOENLING ? vec3{1.2f, .55f, .12f} : vec3{.9f, .8f, 1.f}}); if (l.sp == COMETLING) s.lights.push_back({l.p + vec3{0, .6f, 0}, 8, {.75f, .5f, .95f}}); s.add(ME_LING0 + l.sp, l.p, l.yaw, {w, z * l.sq * l.flat * br, w}, {1, 1, 1}, mood * 2 + (l.blink > 0 ? .95f : 0), l.seed); s.discs.push_back({l.p, z * .95f, 4, {0, 0, 0, .42f}, 0}); }
    for (auto& f : foes) { if (f.under > 0 || f.fade < .02f) continue; float g = f.fade * (f.biome == CINDER ? .95f : 1.05f); (void)g; drawShade(s, f, eyesNear(f.p)); s.discs.push_back({f.p, .95f, 4, {0, 0, 0, .5f}, 0}); }
    if (boss.on && (boss.under > 0 || isDeep(boss.biome))) {}
    else if (boss.on && boss.biome >= BIOMES) { const float r = BOSS[boss.biome].size, w = r / sqrtf(boss.sq); drawKeeper(s, boss.biome, boss.p, boss.yaw, {w, r * boss.sq, w}, boss.flash > 0); }
    else if (boss.on) { const BossDef& D = BOSS[boss.biome]; float r = D.size, w = r / sqrtf(boss.sq), h = r * boss.sq; (void)w; (void)h; (void)D; const Ornament& O = ORNAMENT[boss.biome]; drawBoss(s, boss, eyesNear(boss.p));
        s.lights.push_back({boss.p + vec3{0, r, 0}, 15, bright(O.col) * .9f}); s.discs.push_back({boss.p, r, 4, {0, 0, 0, .55f}, 0}); }
    for (auto& i : items) if (near_(i.p, 90)) { bool rb = i.id.kind == K_RUBY; float z = rb ? 1.35f : 1.f; s.add(rb ? int(ME_RUBY) : ME_FOOD0 + i.id.sp, i.p + vec3{0, rb ? .10f + .05f * sinf(time * 2 + i.p.x) : 0, 0}, i.spin, {z, z, z}, rb ? SP[i.id.sp].rubyCol : vec3{1, 1, 1}); }
    for (auto& q : W.plants) if (near_(q.p, FD[q.sp].form == TREE ? 260.f : 130.f)) {
        float g = q.size * smooth(0, 1, q.growth) * .94f + .06f; const FoodDef& S = FD[q.sp];
        if (isSeaFood(q.sp)) { const float z = g * (q.sp == KELPBULB ? 1.7f : 1.15f); s.add(q.sp == REEFBERRY ? ME_ANEMONE : q.sp == KELPBULB ? ME_SEAGRASS : ME_GLOWPLANT, q.p, q.yaw, {z, z, z}, S.leaf); if (q.sp == ABYSSPLUM && s.lights.size() < 40 && near_(q.p, 40)) s.lights.push_back({q.p + vec3{0, .9f, 0}, 6, {.20f, .36f, .9f}}); } else if (S.form == TREE) s.add(S.tall ? ME_PLANT_PEAR : ME_PLANT_TREE, q.p, q.yaw, {g, g, g}, S.leaf); else if (S.form == BUSH) s.add(ME_PLANT_BUSH, q.p, q.yaw, {g, g, g}, S.leaf); else s.add(ME_FERN, q.p, q.yaw, vec3{.42f, .30f, .42f} * g, S.leaf);
        if (q.growth > .9f) for (int i = 0; i < q.count; i++) if (q.ripe[i] > .12f) { vec3 o = fruitOffset(q.sp, i) * q.size; float c = cosf(q.yaw), n = sinf(q.yaw), z = 1.15f * powf(sat(q.ripe[i]), .6f); s.add(ME_FOOD0 + q.sp, q.p + vec3{o.x * c + o.z * n, o.y, -o.x * n + o.z * c}, i * 1.3f, {z, z, z}); } }
    if (s.cam.y < 3 || W.height(p.x, p.z) < -4) seaLife(s), drawDeep(s);
    drawBoat(s);
    for (auto& t : loot) if (t.kind != T_CLAM && (t.kind != T_SUNKEN || s.underwater) && near_(t.p, t.kind == T_SUNKEN ? 80 : 140)) { { const float z = t.royal ? 1.7f : 1.f; s.add(ME_CHEST, t.p, t.p.x, {z, z * (t.open ? .55f : 1), z}, {1, 1, 1}, t.royal ? 4.f : 0.f); } if (!t.open) s.lights.push_back({t.p + vec3{0, 1, 0}, 5, {.8f, .5f, .15f}}); }
    drawLocks(s); drawWilds(s); drawMachines(s); drawPlayers(s); drawHomes(s);
    for (int f = 0; f < FIELDS; f++) if (vec3 q = W.field[f].sign; !land[f] && near_(q, 180)) { // a sign and a rope across the gate until you buy it
        float sz = q.z > 0 ? 1.f : -1.f; s.add(ME_PLAQUE, q, sz > 0 ? PI : 0, {1.7f, 1.5f, 1.7f}); for (float x : {-1.5f, 1.5f}) s.add(ME_FENCE, {q.x + x, 4, q.z + 1.4f * sz}, 0, {1, 1, 1});
    }
    for (auto& g : W.gates) if (dist2d(g.p, p) < 620 && !roadOpen(g.land)) { const vec3 side{g.along.z, 0, -g.along.x}; for (float o : {-1.5f, 1.5f}) s.walls.push_back({g.p - side * GATE_HALF + g.along * o - vec3{0, 5, 0}, g.p + side * GATE_HALF + g.along * o - vec3{0, 5, 0}, GATE_TOP + 5, {.62f, .84f, .96f, 1.5f}}); }
    for (int i = 0; i < PLOTS; i++) {
        vec3 c = W.plot[i].c; auto& q = plot[i]; if (!near_(c, 230)) continue; const vec3 col[4] = {{.12f, .52f, .48f}, {.44f, .22f, .62f}, {.55f, .28f, .24f}, {.20f, .36f, .62f}}; vec3 k = col[i % 4];
        if (q.type == P_TANK) s.add(ME_SANDFLOOR, c, 0, {1, 1, 1}), drawTank(s, i);
        else if (q.type == P_PEN) {
            vec3 cr[4] = {{-1, 0, -1}, {1, 0, -1}, {1, 0, 1}, {-1, 0, 1}}; for (int e = 0; e < 4; e++) { vec3 a = c + cr[e] * PEN_HALF, b = c + cr[(e + 1) % 4] * PEN_HALF; s.add(ME_PENPOST, a, e * 1.3f, {1, 1, 1}, k * 1.3f); if (q.up[PU_ROOM] || q.up[PU_HUGE]) s.add(ME_PENCROWN, a, e * 1.3f, {1, 1, 1}, {1, 1, 1}, penFinish(q.up[PU_HUGE] ? PU_HUGE : PU_ROOM)); s.walls.push_back({a, b, 3.6f, c4(k, 1)}); }
            if (near_(c, 60)) s.lights.push_back({c + vec3{0, 3.4f, 0}, 12, k * (hour > 19 || hour < 6 ? 1.5f : .2f)});
            if (q.up[PU_FEEDER] || q.up[PU_SILO]) { float z = q.up[PU_SILO] ? 1.75f : 1.1f; s.add(ME_FEEDER, c + vec3{-5, 0, -5}, 0, {z, z, z}, {1, 1, 1}, penFinish(q.up[PU_SILO] ? PU_SILO : PU_FEEDER)); } if (q.up[PU_COLLECT]) s.add(ME_CHEST, c + vec3{5, 0, -5}, -.6f, {1.2f, 1.2f, 1.2f}, {1, 1, 1}, penFinish(PU_COLLECT)); if (q.up[PU_MUSIC]) s.add(ME_MUSIC, c + vec3{-5, 0, 5}, 2.2f, {1.2f, 1.2f, 1.2f}, {1, 1, 1}, penFinish(PU_MUSIC)); if (q.up[PU_TWIN]) for (int e = 0; e < 4; e++) s.add(ME_RUBY, c + cr[e] * PEN_HALF + vec3{0, 4.42f, 0}, e * 1.3f, {1.7f, 1.7f, 1.7f}, {.95f, .16f, .30f}); // a gem on each post, out of reach so nobody mistakes it for loot
        } else if (q.type == P_GARDEN) { for (int e = 0; e < 4; e++) for (int h = 0; h < 4; h++) { float t = -PEN_HALF + 1.75f + h * 3.5f; vec3 o = e == 0 ? vec3{t, 0, -PEN_HALF} : e == 1 ? vec3{t, 0, PEN_HALF} : e == 2 ? vec3{-PEN_HALF, 0, t} : vec3{PEN_HALF, 0, t}; s.add(ME_ROCK_B, c + o + vec3{0, -.12f, 0}, h * 2.1f + e, {.95f, .5f, .55f}, {.50f, .45f, .40f}); } for (int h = 0; h < 4; h++) { const vec3 o = c + vec3{h % 2 ? 3.1f : -3.1f, 0, h / 2 ? 3.1f : -3.1f}; if (q.up[GU_SOIL]) s.add(ME_SOILBED, o, h * 1.7f, {1, 1, 1}); if (q.up[GU_ROOTS]) s.add(ME_ROOTS, o, h * 2.3f, {1, 1, 1}); } if (q.up[GU_WATER]) { const float a = time * 1.4f; s.add(ME_SPRINKLER, c, a, {1, 1, 1}, {1, 1, 1}, 6); if (near_(c, 70)) for (int h = 0; h < 3; h++) for (int j = 0; j < 9; j++) { const float t = fmodf(time * 1.1f + j / 9.f, 1.f), b = a + h * TAU / 3 - t * 1.5f; s.glow.push_back({c + vec3{sinf(b) * (.95f + 3.6f * t), 1.70f + 1.5f * t - 3.1f * t * t, cosf(b) * (.95f + 3.6f * t)}, .10f, {.35f, .65f, 1.f, .55f * (1 - t * .6f)}, PT_GLOW, 0}); } } }
    }
    for (auto& h : shots) { float z = h.r / .14f; s.add(ME_SPARK, h.p, 0, {z, z, z}, h.col); s.glow.push_back({h.p, h.r * 3.6f, c4(h.col, .5f), PT_GLOW, 0}); if (s.lights.size() < 10) s.lights.push_back({h.p, h.foe ? 6.f : 8.f, h.col * 1.1f}); }
    for (auto& k : strikes) s.discs.push_back({{k.p.x, W.height(k.p.x, k.p.z), k.p.z}, k.r, 3, c4(k.col, .9f), 1 - k.t / k.total});
    for (auto& r : rings) if (r.dmg > 0 && r.p.y > -5) s.discs.push_back({r.p, r.r, 2, c4(r.col, sat(2 - 2 * r.r / r.maxR)), 0});
    for (auto& q : parts) { float t = q.life / q.max, a = sat(t * 3) * sat((1 - t) * 8 + (q.type == PT_PETAL || q.max < 1 ? 1 : 0)); Particle o{q.p, mix(q.s1, q.s0, t), {q.col.x, q.col.y, q.col.z, q.col.w * a}, float(q.type), q.type == PT_HEART || q.type == PT_STREAK ? 0 : q.spin * (q.max - q.life)}; if (q.type == PT_STREAK) o.p.y += q.s0 * .8f; (q.add ? s.glow : s.soft).push_back(o); }
}

// ---------------------------------------------------------------- saving
void Game::save() {
    if (guest()) return; if (who) { saveT = 1e6f; return; } // a guest's turn: write it down a moment later, when the owner's own bag is back in place
    std::ostringstream o; auto w = [&](auto x) { o << x << ' '; }; info.day = day; info.coins = coins; info.played = int64_t(std::time(nullptr)); o << worldHeader(info);
    w("GLOAM8"); for (int c : {int(SPECIES), int(sizeof(Totals) / sizeof(int)), int(FOODS), int(BIOMES), int(PEN_UPGRADES), int(SHOP_UPGRADES), SLOTS, int(MATERIALS), int(PARTS), int(MACHINES), FOG_N, PLOTS, FIELDS}) w(c); /* how long each list is, so later versions can grow them */ for (float f : {p.x, p.y, p.z, yaw, hp, st, hour}) w(f); w(day); w(coins); w(quest); w(questHad); w(sel); w(int(won)); o << '\n';
    for (auto& b : bag) w(int(b.id.kind)), w(int(b.id.sp)), w(b.n), w(b.builds.size()); for (auto& b : bag) for (float q : b.builds) w(q); for (int s : shop) w(s); for (int b = 0; b < BIOMES; b++) w(int(bossDown[b])); for (bool b : seen) w(int(b)); for (bool b : met) w(int(b)); for (int v_ : level) w(v_); o << '\n';
    for (auto& q : plot) { w(int(q.type)); w(q.crop); for (bool u : q.up) w(int(u)); for (int f : q.feeder) w(f); for (int c : q.chest) w(c); } for (bool b : land) w(int(b)); for (auto& b : bell) w(b[0]), w(b[1]); o << '\n';
    static_assert(sizeof(Totals) % sizeof(int) == 0); const int* t = &tot.tamed; for (size_t i = 0; i < sizeof(Totals) / sizeof(int); i++) w(t[i]); o << '\n';
    int n = 0; for (auto& l : lings) n += l.tame; w(n); for (auto& l : lings) if (l.tame) { w(l.sp); w(l.build); w(l.p.x); w(l.p.y); w(l.p.z); w(l.hunger); w(l.pen); } o << '\n';
    for (int c : satchel) w(c); for (int c : shed) w(c); for (int c : parts_) w(c); for (int c : pantry) w(c); for (auto& m : mach) w(m.level), w(m.nailed), w(m.nails); o << '\n';
    w(loot.size()); for (auto& l : loot) w(int(l.open)); o << '\n'; for (uint8_t f : fog) o << char('0' + f); o << "\nEND\n";
    // Everybody else who has played here, with what they carry.
    std::vector<const Player*> rest; for (auto& q : others) rest.push_back(&q); for (auto& q : away) rest.push_back(&q); w("PLAYERS"); w(rest.size()); w(SLOTS); w(int(MATERIALS)); o << '\n';
    for (auto q : rest) { w(q->id); w(q->tint); for (float f : {q->p.x, q->p.y, q->p.z, q->yaw, q->hp}) w(f); w(q->sel); for (auto& b : q->bag) { w(int(b.id.kind)); w(int(b.id.sp)); w(b.n); w(b.builds.size()); for (float f : b.builds) w(f); } for (int c : q->satchel) w(c); o << cleanName(q->name, NAME_MOST) << '\n'; }
    w("HOUSE"); w(homeWide); w(homeTall); w(bedsMade); w(int(BEDS)); w(STORE_MOST); o << '\n'; for (int b = 0; b < BEDS; b++) { w(b ? beds[b].owner : 0); w(b ? beds[b].tint : tint); o << cleanName(b ? beds[b].name : name, NAME_MOST) << '\n'; }
    for (auto& b : store) { w(int(b.id.kind)); w(int(b.id.sp)); w(b.n); w(b.builds.size()); for (float f : b.builds) w(f); } o << '\n';
    w("LOCKS"); w(int(BIOMES)); w(WARDENS); for (int i = BIOMES; i < BOSSES; i++) w(int(bossDown[i])); for (int k = 0; k < BOSSES; k++) w(int(relic[k])); for (int d : gemDay) w(d); o << '\n';
    w("WILDS"); w(int(BIOMES)); for (bool b : star) w(int(b)); w(boat.level); w(int(boat.out)); w(boat.p.x); w(boat.p.z); w(boat.yaw); w(tideDay); for (int k = BOSSES; k < ALLBOSSES; k++) w(int(bossDown[k])), w(int(relic[k])); o << '\n';
    // Write to a side file first so a crash cannot ruin the old save.
    std::string tmp = info.file + ".tmp"; { std::ofstream f(tmp, std::ios::binary); f << o.str(); if (!f.good()) { toast("Could not save the game"); return; } } MoveFileExA(tmp.c_str(), info.file.c_str(), MOVEFILE_REPLACE_EXISTING);
}
bool Game::load() {
    std::ifstream f(info.file, std::ios::binary); std::string tag, first; WorldInfo head = info; if (f.peek() == 'W' && std::getline(f, first) && !readHeader(first, head)) return false; if (!(f >> tag) || tag.size() != 6 || tag.substr(0, 5) != "GLOAM" || tag[5] < '1' || tag[5] > '8') return false;
    // Older versions had shorter lists: the first knew seven species and sixteen totals, the second added combined creatures, the third the far lands and machines, the fourth land to buy, the fifth the outer ring, the sixth houses to walk into and more fields, the seventh keepers, treasure groves and what the bosses drop.
    const int ver = tag[5] - '0'; enum { N_SP, N_TOT, N_FOOD, N_BIO, N_PEN, N_SHOP, N_SLOT, N_MAT, N_PART, N_MACH, N_FOG, N_PLOT, N_FIELD, COUNTS }; int c[COUNTS] = {7, 16, 7, 6, 5, 9, 4, 0, 0, 0, 64, YARD_PLOTS, 0};
    const int most[COUNTS] = {SPECIES, sizeof(Totals) / sizeof(int), FOODS, BIOMES, PEN_UPGRADES, SHOP_UPGRADES, SLOTS, MATERIALS, PARTS, MACHINES, FOG_N, PLOTS, FIELDS}; for (int i = 0; i < (ver == 1 ? 0 : ver == 2 ? 2 : ver == 3 ? int(N_PLOT) : int(COUNTS)); i++) f >> c[i]; if (!f) return false; for (int i = 0; i < COUNTS; i++) if (c[i] < 0 || c[i] > most[i]) return false;
    Game g; g.panel = panel; g.playing = playing; g.info = head; g.reset(); int won_ = 0, x = 0; f >> g.p.x >> g.p.y >> g.p.z >> g.yaw >> g.hp >> g.st >> g.hour >> g.day >> g.coins >> g.quest; if (ver >= 3) f >> g.questHad; f >> g.sel >> won_; g.won = won_;
    auto ints = [&](int* to, int n) { for (int i = 0; i < n; i++) f >> to[i]; }; auto flags = [&](bool* to, int n) { for (int i = 0; i < n; i++) f >> x, to[i] = x; };
    for (int i = 0; i < c[N_SLOT]; i++) { auto& b = g.bag[i]; int k, s; f >> k >> s >> b.n; size_t nb = 0; if (ver > 1) f >> nb; if (!f || nb > 999 || k < 0 || k > K_LING || s < 0 || s >= (k == K_FOOD ? int(FOODS) : int(SPECIES))) return false; b.builds.assign(nb, 1); b.id = {Kind(k), int8_t(s)}; }
    for (auto& b : g.bag) for (float& q : b.builds) f >> q, q = clampf(q, .5f, 2);
    ints(g.shop, c[N_SHOP]); flags(g.bossDown, c[N_BIO]); flags(g.seen, c[N_BIO]); flags(g.met, c[N_SP]); if (ver > 1) ints(g.level, c[N_SP]); for (int& q : g.level) q = std::clamp(q, 0, 3);
    for (int i = 0; i < c[N_PLOT]; i++) { auto& q = g.plot[i]; f >> x; q.type = PlotType(x); f >> q.crop; flags(q.up, c[N_PEN]); ints(q.feeder, c[N_FOOD]); ints(q.chest, c[N_SP]); if (q.crop == STEW || q.crop >= FOODS) return false; }
    flags(g.land, c[N_FIELD]); if (ver >= 5) for (int i = 0; i < c[N_BIO]; i++) ints(g.bell[i], 2); if (c[N_BIO] < BIOMES) g.won = false; ints(&g.tot.tamed, c[N_TOT]);
    int n = 0; f >> n; if (!f || n < 0 || n > 5000) return false; g.lings.clear(); for (int i = 0; i < n; i++) { Ling l; f >> l.sp; if (ver > 1) f >> l.build; l.build = clampf(l.build, .5f, 2); f >> l.p.x >> l.p.y >> l.p.z >> l.hunger >> l.pen; if (l.sp < 0 || l.sp >= SPECIES || l.pen >= PLOTS) return false; l.tame = true; l.seed = R.f(); l.timer = R.f(0, 2); g.lings.push_back(l); }
    ints(g.satchel, c[N_MAT]); ints(g.shed, c[N_MAT]); ints(g.parts_, c[N_PART]); if (ver >= 3) ints(g.pantry, c[N_FOOD]); for (int i = 0; i < c[N_MACH]; i++) { auto& m = g.mach[i]; f >> m.level >> m.nailed >> m.nails; m.level = std::clamp(m.level, 0, 3); if (m.level == 3 || m.nailed < 0 || m.nailed >= partsTotal(i, m.level)) m.nailed = m.nails = 0; }
    size_t m = 0; f >> m; for (size_t i = 0; i < m; i++) { f >> x; if (i < g.loot.size()) g.loot[i].open = x; } std::string s, end; f >> s >> end; const int N = c[N_FOG], off = (FOG_N - N) / 2; if (end != "END" || int(s.size()) != N * N) return false; for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) g.fog[size_t((j + off) * FOG_N + i + off)] = uint8_t(s[size_t(j * N + i)] - '0'); // the old map sits in the middle of the new one
    if (size_t n = 0, slots_ = 0, mats = 0; f >> s >> n >> slots_ >> mats && s == "PLAYERS" && n <= 60 && slots_ <= SLOTS && mats <= MATERIALS) for (size_t i = 0; i < n; i++) {
        Player q; f >> q.id >> q.tint >> q.p.x >> q.p.y >> q.p.z >> q.yaw >> q.hp >> q.sel; for (size_t j = 0; j < slots_; j++) { auto& b = q.bag[j]; int k = 0, sp = 0; size_t nb = 0; f >> k >> sp >> b.n >> nb; if (!f || nb > 999 || b.n < 0 || k < 0 || k > K_LING || sp < 0 || sp >= (k == K_FOOD ? int(FOODS) : int(SPECIES))) { f.setstate(std::ios::failbit); break; } b.id = {Kind(k), int8_t(sp)}; b.builds.assign(nb, 1); for (float& u : b.builds) f >> u, u = clampf(u, .5f, 2); } for (size_t j = 0; j < mats; j++) f >> q.satchel[j]; std::getline(f, q.name); q.name = cleanName(q.name, NAME_MOST);
        if (!f) break; q.tint = std::clamp(q.tint, 0, TINTS - 1); q.sel = std::clamp(q.sel, 0, SLOTS); q.panel = PANEL_NONE; g.away.push_back(q); }
    if (ver >= 6) { int n_beds = 0, n_store = 0; f.clear(); if (!(f >> s >> g.homeWide >> g.homeTall >> g.bedsMade >> n_beds >> n_store) || s != "HOUSE" || n_beds < 0 || n_beds > BEDS || n_store < 0 || n_store > STORE_MOST) return false; g.homeWide = std::clamp(g.homeWide, 0, WIDTHS - 1); g.homeTall = std::clamp(g.homeTall, 0, TALLEST); g.bedsMade = std::clamp(g.bedsMade, 1, BEDS);
        for (int i = 0; i < n_beds; i++) { auto& b = g.beds[i]; f >> b.owner >> b.tint; std::getline(f, b.name); b.name = cleanName(b.name, NAME_MOST); b.tint = std::clamp(b.tint, 0, TINTS - 1); }
        for (int i = 0; i < n_store; i++) { auto& b = g.store[i]; int k = 0, sp = 0; size_t nb = 0; f >> k >> sp >> b.n >> nb; if (!f || nb > 9999 || b.n < 0 || k < 0 || k > K_LING || sp < 0 || sp >= (k == K_FOOD ? int(FOODS) : int(SPECIES))) return false; b.id = {Kind(k), int8_t(sp)}; b.builds.assign(nb, 1); for (float& u : b.builds) f >> u, u = clampf(u, .5f, 2); } if (!f) return false; }
    if (ver >= 7) { int nb = 0, nw = 0; if (!(f >> s >> nb >> nw) || s != "LOCKS" || nb != BIOMES || nw != WARDENS) return false; flags(g.bossDown + BIOMES, WARDENS); flags(g.relic, BOSSES); ints(g.gemDay, BIOMES); if (!f) return false; }
    if (ver >= 8) { int nb = 0; if (!(f >> s >> nb) || s != "WILDS" || nb != BIOMES) return false; flags(g.star, BIOMES); int out_ = 0; f >> g.boat.level >> out_ >> g.boat.p.x >> g.boat.p.z >> g.boat.yaw >> g.tideDay; for (int k = BOSSES; k < ALLBOSSES; k++) { int a_ = 0, b_ = 0; f >> a_ >> b_; g.bossDown[k] = a_; g.relic[k] = b_; } if (!f || !std::isfinite(g.boat.p.x + g.boat.p.z + g.boat.yaw)) return false; g.boat.level = std::clamp(g.boat.level, 0, BOATS); g.boat.out = out_ && g.boat.level > 0 && g.boatFits(g.boat.p, g.boat.yaw); g.boat.net.reset(g.boat.p, g.boat.yaw); }
    else for (int b = 0; b < BIOMES; b++) if (g.bossDown[b]) { g.relic[b] = true; if (const int w = wardenOf(b); w >= 0) g.bossDown[w] = true; } // a land whose boss was already beaten stays open
    if (const int b = W.biome(g.p.x, g.p.z); !g.roadOpen(b)) g.p = W.arena[wardenOf(b)] + vec3{0, .2f, 0} - W.way_in[b].along * 6.f; // whoever saved inside a land that is locked now wakes up in front of its keeper
    g.coinShow = float(g.coins); if (ver < 3 && g.sel == 4) g.sel = SLOTS; g.sel = std::clamp(g.sel, 0, SLOTS); if (g.sel < SLOTS && g.sel >= g.slots()) g.sel = 0; if (g.hp <= 0) g.hp = 50; g.p.y = std::max(g.p.y, W.height(g.p.x, g.p.z)); for (auto& l : g.lings) l.p.y = std::max(l.p.y, W.height(l.p.x, l.p.z)), l.goal = l.p;
    if (ver < 3) {
        if (ver == 1 && g.quest > 9) g.quest += 2; // two goals were added in the middle, then two more after the eleventh and three near the end
        if (g.quest >= 11) { int q = g.quest; g.questHad = q >= 15 ? q + 5 : q >= 14 ? q + 4 : q + 2; g.quest = 11; } g.won = false;
        CopyFileA(info.file.c_str(), "gloamherd_before_far_lands.save", TRUE); g.toast("New: four far lands, eleven more creatures, a workbench and machines"); g.toast("Your creatures now stay full much longer"); }
    if (ver == 3) CopyFileA(info.file.c_str(), "gloamherd_before_new_land.save", TRUE);
    if (ver == 4) CopyFileA(info.file.c_str(), ("gloamherd_before_outer_ring_" + info.file.substr(info.file.find_last_of("/\\") + 1)).c_str(), TRUE);
    if (ver == 5) CopyFileA(info.file.c_str(), ("gloamherd_before_houses_" + info.file.substr(info.file.find_last_of("/\\") + 1)).c_str(), TRUE);
    if (ver == 7) CopyFileA(info.file.c_str(), ("gloamherd_before_wilds_" + info.file.substr(info.file.find_last_of("/\\") + 1)).c_str(), TRUE);
    if (ver == 6) CopyFileA(info.file.c_str(), ("gloamherd_before_keepers_" + info.file.substr(info.file.find_last_of("/\\") + 1)).c_str(), TRUE);
    if (ver < 7) g.toast("New: keepers guard 18 lands. Beat one to get in"), g.toast("New: every boss drops something only it has");
    if (ver < 8) for (const char* t : {"New: dive into the sea, but mind your air", "New: sea creatures live in water pens", "New: caves under the sea, with bosses inside", "New: build a boat at the workbench", "New: change the keys in the settings"}) g.toast(t), g.toasts.back().t = 9;
    if (ver < 6) g.toast("New: walk into your house. There is storage inside, and plans to make it bigger"), g.toast("New: eight more fields to buy");
    if (ver < 5) g.toast("New: 14 more lands across the sea, 42 more creatures"), g.toast("Follow the stone roads over the water"), g.toast("New: a jetpack for everybody at the workshop");
    if (ver < 4) g.toast("New: buy land for 16 more plots. Look for the big signs at your fence");
    g.beds[0] = {0, g.tint, g.name}; *this = g; layHomes(); for (int i = 0; i < PLOTS; i++) refreshGarden(i); for (auto& n_ : W.nodes) n_.hp = MAT[n_.mat].hits, n_.back = n_.shake = 0; for (auto& q : W.plants) if (q.plot >= 0) { q.growth = 1; for (float& r : q.ripe) r = .5f; } return true;
}
bool Game::startWorld(const WorldInfo& w, bool fresh) {
    g_net.stop(); const Panel was = panel; info = w; playing = true; panel = PANEL_NONE; panelBack = PANEL_NONE;
    if (fresh) reset(), save(); else if (!load()) { playing = false; panel = was; return false; }
    if (info.shared && !g_net.host(*this)) toast(g_net.trouble); return true;
}
void Game::leaveWorld() {
    if (guest()) { g_net.stop(); reset(); hour = 18.2f; } else { for (auto& o : others) { if (o.craft.on) craftOver(o.craft.part, -1), o.craft = Craft(); away.push_back(o); } others.clear(); if (craft.on && craft.phase != CP_DONE) craftOver(craft.part, -1); craft = Craft(); g_ears = 1; save(); g_net.stop(); }
    playing = false; panel = PANEL_TITLE; panelBack = PANEL_NONE;
}
