#include "util.h"
#include "net.h"
#include "ui.h"
// Hand work: knocking raw materials loose, the small hand games at the workbench, nailing machines together, and what the machines do.
static World& W = g_world;
static Rng R(90210);

// ---------------------------------------------------------------- gathering
void Game::hitNode(int i) {
    if (swingT > 0) return; auto& n = W.nodes[size_t(i)]; const MaterialDef& M = MAT[n.mat]; const int room = SATCHEL - satchelCount();
    if (room <= 0) { sfx(S_ERROR); say("Your satchel is full. Walk home to empty it"); return; }
    if (guest()) { swingT = .34f; g_net.ask(C_NODE, i, 0, 0, spot); spotNode = -1; return; }
    swingT = .34f; const bool sharp = dot(norm(spot - eye()), aim()) > .988f; int got = std::min(room, (1 + shop[SU_GLOVES] + relic[wardenOf(FEN)]) * (sharp ? 2 : 1) * (relic[FEN] ? 2 : 1)); n.hp -= 1; n.shake = 1; const bool last = n.hp <= .01f; if (last) got = std::min(room, got + 1);
    satchel[n.mat] += got; tot.mats += got; quake(.10f);
    const bool metal = n.mat == MT_ORE || n.mat == MT_SHARD, soft = n.mat == MT_FIBRE || n.mat == MT_SAND || n.mat == MT_CLAY; sfx(metal ? S_CLANG : S_CHOP, .8f, (soft ? 1.5f : n.mat == MT_STONE ? .75f : 1.f) * R.f(.93f, 1.07f)); if (sharp) sfx(S_RUBY, .6f, 1.3f);
    const vec3 at = spot; popup(at + vec3{0, .5f, 0}, "+" + std::to_string(got) + " " + M.name, sharp ? c4(GOLD) : vec4{1, 1, 1, 1}); burst(at, PT_PETAL, sharp ? 16 : 9, c4(M.col * 1.2f), 3.4f, .10f, .8f, 9, false); if (sharp || metal) burst(at, PT_SPARK, 9, c4(sharp ? GOLD : bright(M.col)), 3, .16f, .5f, 4);
    spotNode = -1; // the next glint shows somewhere else
    if (last) { n.back = 300; burst(n.p + vec3{0, .4f, 0}, PT_SMOKE, 9, c4(M.col, .5f), 2.4f, 1, .8f, 0, false); burst(n.p + vec3{0, .4f, 0}, PT_PETAL, 22, c4(M.col * 1.2f), 5, .14f, 1.1f, 9, false); }
}
void Game::updateNodes(float dt) {
    for (auto& n : W.nodes) { n.shake = std::max(0.f, n.shake - dt * 4); if (n.back > 0) { n.back -= dt; if (n.back <= 0) n.hp = MAT[n.mat].hits; } }
}
void Game::unload() { // raw materials go into the shed as soon as you are home
    if (working >= 0 && dist2d(p, W.pad[working]) > 9) working = -1;
    if (atRanch(p.x, p.z) && satchelCount() > 0) { std::string s; for (int m = 0; m < MATERIALS; m++) if (satchel[m]) { s += (s.empty() ? "" : ", ") + std::to_string(satchel[m]) + " " + MAT[m].name; shed[m] += satchel[m]; satchel[m] = 0; } toast("In your shed: " + s); sfx(S_BUILD, .5f); }
}

// ---------------------------------------------------------------- the workbench
bool Game::canMake(int part) const { for (auto& q : PART[part].need) if (shed[q.what] < q.n) return false; return true; }
static void beginJob(Craft& c) { c.phase = CP_READY; c.t = c.x = c.v = c.good = c.dev = c.wait = c.last = c.ang = 0; c.y = .3f; c.zone = .5f; c.hits = 0; c.in = false; c.cut.clear(); c.seed = R.f(0, TAU); }
bool Game::startCraft(int part) {
    if (!canMake(part)) { sfx(S_ERROR); say("You need more raw materials"); return false; }
    if (guest()) g_net.ask(C_CRAFT, part); else for (auto& q : PART[part].need) shed[q.what] -= q.n; craft = Craft(); craft.on = true; craft.part = part; beginJob(craft); panel = PANEL_WORK; sfx(S_CLICK); return true;
}
void Game::craftOver(int part, int made) { // how it went: 2, 1 or 0 parts, or -1 when put away unfinished
    if (guest()) { g_net.ask(C_CRAFTOVER, part, made); return; }
    if (made < 0) { for (auto& q : PART[part].need) shed[q.what] += q.n; return; } made = std::min(made, 2); parts_[part] += made; tot.crafted += made; if (!made) for (auto& n : PART[part].need) shed[n.what] += n.n / 2;
}
void Game::updateCraft(float dt) {
    Craft& c = craft; if (!c.on) return; const PartDef& P = PART[c.part];
    if (panel != PANEL_WORK) { if (c.phase != CP_DONE) { craftOver(c.part, -1); toast("You put the materials back"); } c = Craft(); return; }
    const vec2 m{g_mouse.x - UW / 2, g_mouse.y - WORK_Y}; const bool area = fabsf(m.x) < 500 && m.y > -200 && m.y < 250, down = g_mouse.down && area; bool click = false; if (g_mouse.pressed && area && c.phase != CP_DONE) click = true, g_mouse.pressed = false;
    if (c.phase == CP_READY) { if (click) c.phase = CP_RUN, sfx(S_CLICK); return; }
    if (c.phase == CP_JOBDONE) { c.wait -= dt; if (c.wait > 0) return; if (++c.job < int(P.jobs.size())) { beginJob(c); return; }
        const float q = c.sum / P.jobs.size(); c.last = q; c.made = q >= .85f ? 2 : q >= .45f ? 1 : 0; c.phase = CP_DONE; craftOver(c.part, c.made);
        sfx(c.made == 2 ? S_QUEST : c.made ? S_UPGRADE : S_ERROR); return; }
    if (c.phase != CP_RUN) return;
    auto done = [&](float q) { q = sat(q); c.last = q; c.sum += q; c.phase = CP_JOBDONE; c.wait = 1.1f; sfx(q >= .85f ? S_HAPPY : q >= .45f ? S_BUILD : S_ERROR, .8f); };
    // Jobs with a needle: the time it takes to collect enough seconds in the green decides how well it went.
    auto timed = [&](float need, float limit) { if (c.in) c.good += dt; if (c.good >= need) done(need / std::max(need, c.t - 1.3f)); else if (c.t > limit) done(c.good / limit); };
    c.t += dt; c.wait -= dt;
    switch (P.jobs[size_t(c.job)]) {
    case J_SAW: { // follow the pencil line, x runs 0..1 along the board
        const float tip = (c.x - .5f) * SAW_LEN; if (down && fabsf(m.x - tip) < 170 && m.x > tip) {
            const float step_ = std::min(m.x - tip, 250 * dt); if (c.cut.empty()) c.y = m.y; c.y = mix(c.y, m.y, damp(16, dt)); c.x += step_ / SAW_LEN; const float off = fabsf(c.y - sawLine(c, c.x)); c.dev += off * step_ / SAW_LEN; c.in = off < 14; if (c.cut.empty() || (c.x - .5f) * SAW_LEN - c.cut.back().x > 6) c.cut.push_back({(c.x - .5f) * SAW_LEN, c.y}); if (c.wait <= 0) c.wait = .15f, sfx(S_SAW, .5f, c.in ? R.f(.9f, 1.1f) : .6f); }
        if (c.x >= .999f) done(1 - (c.dev - 4) / 34); else if (c.t > 40) done(0); break; }
    case J_TWIST: { // hold to pull the strands tight, let go to loosen
        c.zone = .5f + .26f * sinf(c.t * .85f + c.seed) + .10f * sinf(c.t * 2.1f + c.seed * 2); c.half = .125f; c.v += (down ? 2.1f : -1.8f) * dt; c.v *= 1 - damp(1.7f, dt); c.y += c.v * dt; if (c.y < 0) c.y = 0, c.v = 0; if (c.y > 1) c.y = 1, c.v = -.25f; c.in = fabsf(c.y - c.zone) < c.half; if (c.in) c.ang += dt * 5; if (c.wait <= 0 && down) c.wait = .22f, sfx(S_SAW, .25f, .6f + c.y * .8f); timed(5.5f, 20); break; }
    case J_STIR: { // circles in the pot at the speed the pot asks for
        const float beat = fmodf(c.t + c.seed, 5.4f); c.zone = mix(c.zone < 2 ? 5.f : c.zone, beat < 2.7f ? 5.f : 8.6f, damp(2.5f, dt)); c.half = c.zone * .30f; const float r = hypotf(m.x, m.y), a = atan2f(m.y, m.x); float w = 0; if (down && r > 35 && r < 240) { if (c.x > 0) w = wrapAngle(a - c.ang) / dt; c.ang = a; c.x = 1; } else c.x = 0; c.v = mix(c.v, w, damp(4.5f, dt)); c.y = fabsf(c.v); c.in = fabsf(c.y - c.zone) < c.half; if (c.wait <= 0 && c.y > 2) c.wait = 2.4f / c.y, sfx(S_SPLASH, .16f, 1.2f + .05f * c.y); timed(6, 22); break; }
    case J_HEAT: // every click is one push on the bellows, and the fire keeps dying down
        c.zone = mix(.36f, .80f, sat(c.good / 5.5f)) + .05f * sinf(c.t * 1.7f + c.seed); c.half = .085f; if (click) c.v += .62f, sfx(S_SAW, .5f, .5f); c.v *= 1 - damp(5.5f, dt); c.y = clampf(c.y + (c.v - .13f - .17f * c.y) * dt, 0, 1); c.in = fabsf(c.y - c.zone) < c.half; timed(5.5f, 22); break;
    case J_HAMMER: { // strike when the marker crosses the glowing spot
        if (c.hits == 0 && c.good == 0) c.good = 1, c.zone = R.f(.25f, .75f); c.half = .10f; c.ang += dt * (2.5f + .42f * c.hits); c.x = .5f + .5f * sinf(c.ang); if (c.wait > 0 || !click) break;
        const float d = fabsf(c.x - c.zone) / c.half, q = d < .45f ? 1.f : d < 1 ? .75f : d < 1.8f ? .35f : 0; c.dev += q; c.last = q; c.wait = .30f; c.v = 1; sfx(q > .5f ? S_CLANG : S_HIT, .9f, q > .9f ? 1.2f : 1); if (++c.hits >= HAMMER_HITS) done(c.dev / HAMMER_HITS); else { float z = R.f(.12f, .88f); c.zone = fabsf(z - c.zone) < .2f ? 1 - z : z; } break; }
    }
}

// ---------------------------------------------------------------- machines
void Game::workPad(int m) {
    auto& q = mach[m]; const vec3 at = W.pad[m]; if (swingT > 0) return;
    auto open = [&] { panel = PANEL_MACHINE; machAt = m; sfx(S_CLICK); };
    if (guest()) { const int k = q.level < 3 ? partAt(m, q.level, q.nailed) : -1; if (q.nails == 0 && (k < 0 || parts_[k] < 1 || (q.level > 0 && working != m))) open(); else swingT = q.nails > 0 ? .34f : .2f, g_net.ask(C_PAD, m); return; }
    if (q.nails > 0) {
        swingT = .34f; q.nails--; q.kick = 1; quake(.10f); sfx(q.nails ? S_CHOP : S_CLANG, .9f, R.f(.9f, 1.1f)); burst(at + norm(p - at) * 1.2f + vec3{0, 1.1f, 0}, PT_SPARK, 8, c4(GOLD), 3, .18f, .5f, 5); if (q.nails) return;
        const int total = partsTotal(m, q.level); if (++q.nailed < total) { popup(at + vec3{0, 2.4f, 0}, std::to_string(q.nailed) + " / " + std::to_string(total), {1, 1, 1, 1}); return; }
        q.nailed = 0; q.level++; q.t = 1; working = -1; if (q.level == 1) tot.machines++; char t[96]; snprintf(t, sizeof t, MACH[m].effect, double(MACH[m].val[q.level - 1])); announce(5, std::string(MACH[m].name) + (q.level > 1 ? ", level " + std::to_string(q.level) : ""), t);
        sfx(S_QUEST); sfx(S_UPGRADE); quake(.5f); burst(at + vec3{0, 1.5f, 0}, PT_SPARK, 60, c4(GOLD), 8, .32f, 1.4f, 3); burst(at + vec3{0, .5f, 0}, PT_SMOKE, 20, {.5f, .45f, .35f, .6f}, 5, 1.5f, 1.2f, 0, false); if (q.level == 1 && (m == MA_FEED || m == MA_KETTLE)) toast("Press E at it and fill the pantry from your bag"); save(); return;
    }
    const int k = q.level < 3 ? partAt(m, q.level, q.nailed) : -1; if (k < 0 || parts_[k] < 1 || (q.level > 0 && working != m)) { open(); return; }
    parts_[k]--; q.nails = NAILS; swingT = .2f; working = m; sfx(S_POP, .8f, .7f); popup(at + vec3{0, 2.4f, 0}, PART[k].name, c4(bright(PART[k].col)));
}
void Game::startNailing(int m) { if (guest()) g_net.ask(C_NAIL, m); working = m; }
void Game::fillPantry() { if (guest()) { g_net.ask(C_PANTRY); return; } bool any = false; int n = pantryCount(); for (auto& b : bag) while (b.n > 0 && b.id.kind == K_FOOD && n < PANTRY) b.n--, pantry[b.id.sp]++, n++, any = true; if (any) sfx(S_POP); else sfx(S_ERROR), say(n >= PANTRY ? "The pantry is full" : "No food in your bag"); }
void Game::updateMachines(float dt) {
    const vec3 p = nearest({0, 0, 0}).p; const float speed = machineSpeed(); const float dp = dist2d(p, {0, 0, 0}); const float ear = sat(1 - dp / 70) * .5f;
    for (int m = 0; m < MACHINES; m++) {
        auto& q = mach[m]; q.kick = std::max(0.f, q.kick - dt * 3); if (!q.level) continue; const float every = MACH[m].val[q.level - 1]; const vec3 at = W.pad[m]; const bool near_ = dist2d(p, at) < 70;
        if (m == MA_RAIN) { q.yaw += dt * 1.6f; if (near_ && R.f() < dt * 22) { float a = q.yaw + R.i(4) * PI / 2; vec3 d{sinf(a), 0, cosf(a)}; emit({at + d * 1.2f + vec3{0, 4.6f, 0}, d * R.f(1.5f, 5) + vec3{0, R.f(.5f, 2), 0}, .9f, .9f, .10f, .06f, {.55f, .80f, 1, .8f}, PT_GLOW, 9, 0, true}); }
            for (int i = 0; i < PLOTS; i++) if (plot[i].type == P_GARDEN && dist2d(p, W.plot[i].c) < 45 && R.f() < dt * 6) emit({W.plot[i].c + vec3{R.f(-6, 6), R.f(3, 5), R.f(-6, 6)}, {0, -7, 0}, .5f, .5f, .22f, .22f, {.55f, .75f, 1, .45f}, PT_STREAK, 0, 0, true}); continue; }
        if (m == MA_DRILL) q.yaw += dt * 7; if (m == MA_KETTLE) q.yaw += dt * (pantryCount() ? 1.7f : .2f); if (m == MA_CART) q.yaw += dt * .55f;
        if (m == MA_KETTLE && near_ && R.f() < dt * 6) burst(at + vec3{R.f(-.6f, .6f), 1.8f, R.f(-.6f, .6f)}, PT_SMOKE, 1, {.8f, .75f, .7f, .35f}, .5f, .7f, 1.6f, -.8f, false); if (m == MA_DRILL && near_ && R.f() < dt * 9) burst(at + vec3{0, .4f, 0}, PT_PETAL, 1, {.42f, .33f, .22f, 1}, 3, .10f, .7f, 8, false);
        q.t -= dt * speed; if (q.t > 0) continue; q.t = every;
        if (m == MA_FEED) {
            Ling* who = nullptr; int food = -1; for (auto& l : lings) if (l.pen >= 0 && !l.dead && l.born <= 0 && l.order <= 0 && l.hunger > HUNGER_EAT + .02f && (!who || l.hunger > who->hunger)) { int f = -1; for (int k = 0; k < FOODS; k++) if (pantry[k] > 0 && eats(l.sp, k)) f = k; if (f >= 0) who = &l, food = f; }
            if (!who) { q.t = .5f; continue; }
            pantry[food]--; who->order = 5; const vec3 c = W.plot[who->pen].c; vec3 to = who->p; to.x = c.x + clampf(to.x - c.x, -5, 5); to.z = c.z + clampf(to.z - c.z, -5, 5); const vec3 from = at + vec3{0, 1.9f, 0}; const vec3 k = to - from; const float T = 1.1f + hypotf(k.x, k.z) / 42; Item it; it.id = {K_FOOD, int8_t(food)}; it.p = from; it.v = {k.x / T, k.y / T + 7 * T, k.z / T}; it.lob = true; items.push_back(it); q.yaw = atan2f(k.x, k.z); q.kick = 1; sfx(S_SHOOT, ear, .7f); if (near_) burst(from + norm(it.v) * 1.4f, PT_SMOKE, 7, {.7f, .7f, .7f, .5f}, 2, .7f, .7f, -.3f, false);
        } else if (m == MA_PICK) {
            if (pantryCount() >= PANTRY) continue; Plant* best = nullptr; int slot = 0, c = 0; for (auto& pl : W.plants) if (pl.plot >= 0 && pl.growth > .95f) for (int i = 0; i < pl.count; i++) if (pl.ripe[i] >= 1 && R.i(++c) == 0) best = &pl, slot = i;
            if (!best) { q.t = .5f; continue; } best->ripe[slot] = 0; pantry[best->sp]++; tot.harvested++; q.yaw = atan2f(best->p.x - at.x, best->p.z - at.z); q.kick = 1; sfx(S_POP, ear * .7f, .9f); burst(best->p + fruitOffset(best->sp, slot) * best->size, PT_SPARK, 7, c4(FD[best->sp].col), 2, .2f, .7f, 2); popup(at + vec3{0, 3.4f, 0}, std::string("+1 ") + FD[best->sp].name, {1, 1, 1, .9f});
        } else if (m == MA_CART) {
            int sp = -1; for (auto& it : items) if (!it.dead && it.id.kind == K_RUBY && it.age > 1.4f && !pulled(it.p)) { for (int i = 0; i < PLOTS && sp < 0; i++) if (plot[i].type == P_PEN && fabsf(it.p.x - W.plot[i].c.x) < PEN_HALF && fabsf(it.p.z - W.plot[i].c.z) < PEN_HALF) { sp = it.id.sp; it.dead = true; burst(it.p, PT_SPARK, 7, c4(bright(SP[sp].rubyCol)), 2, .2f, .6f, -2); } if (sp >= 0) break; }
            for (int i = 0; i < PLOTS && sp < 0; i++) for (int s = 0; s < SPECIES && sp < 0; s++) if (plot[i].chest[s] > 0) plot[i].chest[s]--, sp = s;
            if (sp < 0) { q.t = .5f; continue; } const int g = price({K_RUBY, int8_t(sp)}); earn(g, true); tot.sold++; q.kick = 1; if (near_) popup(at + vec3{0, 3.2f, 0}, "+" + std::to_string(g), c4(GOLD)); sfx(S_COIN, ear * .6f);
        } else if (m == MA_KETTLE) {
            int raw = 0; for (int k = 0; k < FOODS; k++) raw += k == STEW ? 0 : pantry[k]; if (raw < STEW_FOODS) { q.t = 1; continue; }
            for (int n = 0; n < STEW_FOODS; n++) { int k = 0; for (int j = 1; j < FOODS; j++) if (j != STEW && pantry[j] > pantry[k]) k = j; pantry[k]--; } pantry[STEW]++; q.kick = 1; sfx(S_SPLASH, ear * .5f, 1.4f); if (near_) popup(at + vec3{0, 3.2f, 0}, "+1 Hearty Stew", {1, .85f, .6f, 1});
        } else if (m == MA_DRILL) { const int k = R.i(MATERIALS); if (shed[k] < 999) shed[k]++; q.kick = 1; sfx(S_CHOP, ear * .7f, .7f); if (near_) popup(at + vec3{0, 3.8f, 0}, std::string("+1 ") + MAT[k].name, c4(bright(MAT[k].col))); }
    }
}
void Game::drawMachines(Scene& s) {
    auto near_ = [&](vec3 q, float d) { return dist2d(q, s.cam) < d; };
    static const int MESH[MATERIALS] = {ME_LOG, ME_ROCK_A, ME_FLAX, ME_CLAY, ME_ORE, ME_SAP, ME_CRYSTAL, ME_SANDPILE}; static const vec3 TINT[MATERIALS] = {{1, 1, 1}, {.46f, .44f, .43f}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {1, 1, 1}, {.42f, .74f, 1.f}, {1, 1, 1}};
    for (size_t i = 0; i < W.nodes.size(); i++) { auto& n = W.nodes[i]; if (n.back > 0 || !near_(n.p, 170)) continue; const float w = .10f * n.shake * sinf(time * 55), z = n.size * (n.mat == MT_STONE ? .85f : n.mat == MT_SHARD ? .8f : 1.f) * (1 - .05f * n.shake); s.add(MESH[n.mat], n.p + vec3{w, n.mat == MT_STONE ? .15f : 0, w}, n.yaw, {z, z * (1 + .04f * n.shake), z}, TINT[n.mat]);
        if (dist2d(n.p, p) < 14) { const vec3 o = int(i) == spotNode ? spot : n.p + vec3{0, .9f * n.size, 0}; const float b = .75f + .25f * sinf(time * 7 + n.yaw); s.glow.push_back({o, int(i) == spotNode ? .34f * b : .16f * b, {1.f, .86f, .50f, int(i) == spotNode ? 1.f : .6f}, PT_SPARK, time * 1.5f}); } }
    for (int m = 0; m < MACHINES; m++) {
        const auto& q = mach[m]; const vec3 at = W.pad[m]; if (!near_(at, 230)) continue; const int lv = q.level, total = lv < 3 ? partsTotal(m, lv) : 1, stage = lv ? 3 : std::min(2, q.nailed * 3 / total); const float z = 1 + .07f * std::max(0, lv - 1), j = 1 + .05f * q.kick * sinf(time * 45);
        if (!lv) s.add(ME_PAD, at, 0, {1, 1, 1}); if (lv || q.nailed || q.nails) s.add(ME_MACH0 + m * 4 + stage, at, 0, {z, z * j, z}, {1, 1, 1}, float(finishOf(lv, 3)));
        if (lv) { vec3 o = at; float yaw_ = q.yaw; if (m == MA_CART) o += vec3{sinf(q.yaw), 0, cosf(q.yaw)} * (1.75f * z), yaw_ = q.yaw + PI / 2; if (m == MA_FEED) o = o - vec3{sinf(q.yaw), 0, cosf(q.yaw)} * (.25f * q.kick); if (m == MA_DRILL) o.y += .25f * sinf(time * 1.3f) - .1f; s.add(ME_MTOP0 + m, o, yaw_, {z, z, z}, {1, 1, 1}, float(finishOf(lv, 3))); }
        for (int k = 1; k < lv; k++) s.add(ME_PART0 + PA_CORE, at + vec3{k == 1 ? -1.7f : 1.7f, .55f, -1.7f}, time, {1.7f, 1.7f, 1.7f}); // one glowing core on the ground for every level gained
        if (lv && near_(at, 60)) s.lights.push_back({at + vec3{0, 2, -1.5f}, 7, (m == MA_KETTLE ? vec3{1.2f, .55f, .15f} : vec3{.35f, .55f, .75f}) * (hour > 19 || hour < 6 ? 1.f : .25f)});
        if (lv < 3 && near_(at, 25) && (q.nails > 0 || !lv || working == m)) { const int k = partAt(m, lv, q.nailed); vec3 d = p - at; d.y = 0; d = norm(d); if (q.nails > 0) s.add(ME_PART0 + k, at + d * 1.35f + vec3{0, 1.05f, 0}, atan2f(d.x, d.z), vec3{1, 1, 1} * (1.6f - .15f * q.kick)); else if (parts_[k] > 0) { const float b = 1.5f + .08f * sinf(time * 4); s.add(ME_PART0 + k, at + vec3{0, (stage && !lv ? 3.4f : lv ? 4.8f : 1.9f) + .12f * sinf(time * 2.2f), 0}, time * 1.2f, {b, b, b}); } }
    }
}
