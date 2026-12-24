#include "util.h"
#include "net.h"
// Everything the creatures do: moods, one behaviour per species, combining and training.
static World& W = g_world;
static Rng R(4417);
static const vec4 DUST{.42f, .33f, .22f, .75f};
struct PenMood { float cheer = 0, warm = 0, race = 0, chill = 0; int best = -1, rubies = 0; }; // what the creatures in a pen do for each other

float randomBuild() { static Rng r(uint32_t(GetTickCount64()) | 1); float t = r.f(); return t < .04f ? r.f(1.6f, 1.85f) : t < .30f ? r.f(.62f, .82f) : t < .80f ? r.f(.85f, 1.12f) : r.f(1.15f, 1.4f); }
float Game::gift(int sp) const { return GIFT[sp].val[level[sp]]; }
int Game::owned(int sp) const { int n = 0; for (auto& l : lings) n += l.tame && !l.dead && l.born <= 0 && l.pen >= 0 && l.sp == sp; for (auto& b : bag) if (b.id == ItemId{K_LING, int8_t(sp)}) n += b.n; return n; }
bool Game::isNight() const { return hour > 19.2f || hour < 5.6f; }
bool Game::train(int sp) {
    if (guest()) return g_net.ask(C_TRAIN, sp);
    if (level[sp] >= 3 || !met[sp]) return false; int c = trainPrice(sp); if (coins < c) { sfx(S_ERROR); say("Not enough coins"); return false; }
    coins -= c; level[sp]++; tot.trained++; sfx(S_UPGRADE); sfx(S_HAPPY, .6f); toast(std::string(SP[sp].name) + " learned " + GIFT[sp].lesson + " " + std::to_string(level[sp]));
    for (auto& l : lings) if (l.sp == sp && l.tame) l.happy = 4, l.sqv = 5, burst(l.p + vec3{0, .8f, 0}, PT_SPARK, 14, c4(GOLD), 4, .22f, 1, 3);
    return true;
}
// A spot in the pen a few steps from the player that the pen's own sign does not hide.
vec3 Game::stageSpot(int i) const {
    vec3 c0 = W.plot[i].c, at = c0, sign = W.plot[i].plaque - p; sign.y = 0; float best = 1e9f;
    for (int gx = -3; gx <= 3; gx++) for (int gz = -3; gz <= 3; gz++) { vec3 q = c0 + vec3{gx * 1.3f, 0, gz * 1.3f}, k = q - p; k.y = 0; float d = std::max(.1f, len(k)); vec3 n = k * (1 / d); float along = dot(sign, n), off = len(sign - n * along), score = fabsf(d - 7.5f) + .15f * dist2d(q, c0) + (along > 0 && along < d ? 9 * sat((2.4f - off) / 2.4f) * std::min(1.f, 3 / std::max(1.f, along)) : 0); if (score < best) best = score, at = q; }
    at.y = W.height(at.x, at.z); return at;
}
bool Game::combine(int i, int a, int b) {
    if (guest()) return g_net.ask(C_COMBINE, i, a, b);
    int out = mixOf(a, b); if (out < 0 || owned(a) < 1 || owned(b) < 1) { sfx(S_ERROR); return false; } int c = mixPrice(out);
    if (coins < c) { sfx(S_ERROR); say("Not enough coins"); return false; }
    // Take them from this pen first, then the bag, then any other pen.
    auto find = [&](int sp) -> Ling* { Ling* far_ = nullptr; for (auto& l : lings) if (l.tame && !l.dead && l.born <= 0 && l.sp == sp && l.pen >= 0) { if (l.pen == i) return &l; far_ = &l; } for (auto& s : bag) if (s.n > 0 && s.id == ItemId{K_LING, int8_t(sp)}) return nullptr; return far_; };
    Ling* la = find(a); Ling* lb = find(b); int room = penCap(i) - penCount(i) + (la && la->pen == i) + (lb && lb->pen == i); if (room < 1) { sfx(S_ERROR); say("This pen is full"); return false; }
    // The new creature exists from now on, so a save in the middle cannot lose it. Until born runs out it is shown as its parents, then as goo.
    vec3 at = stageSpot(i); vec3 side = p - at; side.y = 0; vec3 across = norm(vec3{side.z, 0, -side.x}); watchAt = at; watch = 1.4f;
    auto take = [&](Ling* l, int sp, vec3& from, float& build) {
        if (l && l->pen == i) from = l->p; else from = at + across * (sp == a ? -4.5f : 4.5f) + vec3{0, 3, 0}; build = 1;
        if (l) { l->dead = true; build = l->build; } else for (auto& s : bag) if (s.n > 0 && s.id == ItemId{K_LING, int8_t(sp)}) { s.n--; if (!s.builds.empty()) build = s.builds.back(), s.builds.pop_back(); break; } };
    Ling l; l.sp = out; l.mixA = a; l.mixB = b; take(la, a, l.fromA, l.buildA); take(lb, b, l.fromB, l.buildB); coins -= c; tot.combined++;
    l.build = clampf((l.buildA + l.buildB) / 2 * R.f(.9f, 1.15f), .6f, 1.9f); l.tame = true; l.pen = i; l.p = at; l.born = MIX_SECONDS; l.seed = R.f(); l.hunger = .6f; l.yaw = atan2f(p.x - at.x, p.z - at.z); l.first = !met[out]; met[out] = true; lings.push_back(l);
    sfx(S_CHIRP, .8f, 1.1f); sfx(S_CHIRP, .7f, .8f); save(); return true;
}
// ---- Breeding: two grown creatures of one kind in the same pen. They stay, and an egg hatches between them.
int Game::grownIn(int i, int sp) const { int n = 0; for (auto& l : lings) n += l.tame && !l.dead && l.born <= 0 && l.young <= 0 && l.pen == i && l.sp == sp; return n; }
bool Game::breed(int i, int sp) {
    if (guest()) return g_net.ask(C_BREED, i, sp);
    if (!isPen(plot[i].type) || grownIn(i, sp) < 2) { sfx(S_ERROR); say("It takes two grown ones in this pen"); return false; }
    for (auto& l : lings) if (l.pen == i && l.born > 0) { sfx(S_ERROR); say("One at a time"); return false; }
    if (penCount(i) >= penCap(i)) { sfx(S_ERROR); say("This pen is full"); return false; }
    int c = breedPrice(sp); if (coins < c) { sfx(S_ERROR); say("Not enough coins"); return false; }
    const Ling *a = nullptr, *b = nullptr; for (auto& l : lings) if (l.tame && !l.dead && l.born <= 0 && l.young <= 0 && l.pen == i && l.sp == sp) { if (!a || l.build > a->build) b = a, a = &l; else if (!b || l.build > b->build) b = &l; } // the two biggest
    // Like a combined creature it exists from the first moment, so a save in the middle cannot lose it.
    Ling l; l.bred = true; l.sp = l.mixA = l.mixB = sp; l.mom = a->seed; l.dad = b->seed; l.buildA = a->build; l.buildB = b->build; l.build = clampf((a->build + b->build) / 2 * R.f(.9f, 1.15f), .6f, 1.9f);
    coins -= c; l.tame = true; l.pen = i; l.p = stageSpot(i); l.born = EGG_SECONDS; l.seed = R.f(); l.hunger = .6f; l.yaw = atan2f(p.x - l.p.x, p.z - l.p.z); watchAt = l.p; watch = 1.4f; lings.push_back(l);
    sfx(S_CHIRP, .8f, 1.15f); sfx(S_CHIRP, .7f, .85f); save(); return true;
}
void Game::updateEgg(Ling& l, float dt) {
    const SpeciesDef& S = SP[l.sp]; float was = EGG_SECONDS - l.born; l.born -= dt; float e = EGG_SECONDS - l.born, near_ = sat(1 - dist2d(l.p, nearest(l.p).p) / 45), z = S.size * (l.buildA + l.buildB) * .5f; auto passed = [&](float t) { return was < t && e >= t; };
    const vec4 HEART{.95f, .28f, .36f, .95f}; vec3 toYou{sinf(l.yaw), 0, cosf(l.yaw)}, across{toYou.z, 0, -toYou.x};
    for (auto& o : lings) if (&o != &l && o.pen == l.pen && o.born <= 0 && !o.dead) {
        float k = o.sp != l.sp ? 0.f : o.seed == l.mom ? -1.f : o.seed == l.dad ? 1.f : 0.f;
        if (k == 0) { vec3 d = o.p - l.p; d.y = 0; float n = len(d), keep = z * 2.1f + 1.2f + o.size(); if (n < keep) o.p += (n > .05f ? d * (1 / n) : toYou * -1) * (std::min(keep - n, 1.f) * 5 * dt); continue; }
        // The parents walk up, nuzzle, then make room and look at the egg.
        float gap = e < EGG_LAID ? z * .56f : z * .62f + .62f, lean = e > EGG_MEET && e < EGG_LAID ? sinf((e - EGG_MEET) * 9) * .07f * z : 0; vec3 to = l.p + across * (k * gap + lean) - toYou * (e < EGG_LAID ? 0 : .25f); vec3 d = to - o.p; d.y = 0; float n = len(d), stepLen = std::min(n, (2.2f + n * 1.4f) * dt); if (n > 1e-3f) o.p += d * (stepLen / n);
        o.v.x = o.v.z = 0; o.noPull = std::max(o.noPull, .2f); o.act = std::max(o.act, .6f); o.order = 0; o.under = 0; o.dig = false; o.happy = std::max(o.happy, 1.f); vec3 look = n > .5f ? d : across * -k + toYou * .35f; o.yaw += wrapAngle(atan2f(look.x, look.z) - o.yaw) * damp(9, dt); if (n > .4f && o.ground && !S.floats) o.v.y = 3.f, o.ground = false;
    }
    if (e > EGG_MEET && e < EGG_LAID) { l.beat -= dt; if (l.beat <= 0) { l.beat = .34f; burst(l.p + vec3{0, z * 1.1f, 0}, PT_HEART, 3, HEART, 1.5f, .24f, 1.4f, -1.3f, false); sfx(S_CHIRP, .5f * near_, R.f(.9f, 1.3f)); } }
    if (passed(EGG_LAID)) { l.sq = .6f; l.sqv = 6; sfx(S_POP, near_, .8f); sfx(S_HAPPY, .8f * near_); burst(l.p + vec3{0, .4f, 0}, PT_HEART, 9, HEART, 2.4f, .26f, 1.5f, -1.2f, false); burst(l.p + vec3{0, .3f, 0}, PT_SMOKE, 8, {.8f, .75f, .65f, .5f}, 2, .7f, .7f, 0, false); }
    if (e > EGG_LAID + .7f) { float t = sat((e - EGG_LAID - .7f) / (EGG_SHAKE - EGG_LAID - .7f)); l.beat -= dt; if (l.beat <= 0) { l.beat = e > EGG_SHAKE ? .11f : mix(.75f, .26f, t); l.sqv += R.f() < .5f ? -5 - 3 * t : 5 + 3 * t; l.flat = R.f() < .5f ? -1.f : 1.f; sfx(S_POP, (.25f + .3f * t) * near_, 1.25f + .5f * t); if (t > .5f) burst(l.p + vec3{0, .5f, 0}, PT_SPARK, 3, c4(bright(S.rubyCol)), 2.4f, .16f, .6f, 5); } }
    l.sqv += (1 - l.sq) * 260 * dt; l.sqv -= l.sqv * damp(6, dt); l.sq = clampf(l.sq + l.sqv * dt, .55f, 1.5f); l.grow = .3f;
    if (l.born > 0) return;
    l.born = 0; l.young = CHILDHOOD; l.act = 3; l.happy = 8; l.timer = .8f; l.sq = 1.4f; l.sqv = 0; l.flat = 1; l.v = {0, 5.5f, 0}; l.ground = false; l.grow = .5f;
    burst(l.p + vec3{0, .4f, 0}, PT_GLOW, 26, c4(mix(S.color, {1, 1, 1}, .55f)), 5, .15f, .9f, 9, false); burst(l.p + vec3{0, .5f, 0}, PT_SPARK, 34, c4(bright(S.rubyCol)), 6, .28f, 1.2f, 3); burst(l.p + vec3{0, .8f, 0}, PT_HEART, 10, HEART, 2.6f, .26f, 1.7f, -1.2f, false);
    announce(5, std::string("A baby ") + S.name + "!", l.build > 1.3f ? "It will grow up big" : "It grows up in a few minutes"); sfx(S_POP, 1, 1.1f); sfx(S_QUEST, .8f); sfx(S_HAPPY); sfx(S_CHIRP, 1, 1.5f);
}
void Game::drawEgg(Scene& s, const Ling& l) {
    float e = EGG_SECONDS - l.born; if (e < EGG_LAID) return; const SpeciesDef& S = SP[l.sp]; float t = sat((e - EGG_LAID - .7f) / (EGG_SHAKE - EGG_LAID - .7f)), sw = sat((e - EGG_SHAKE) / (EGG_SECONDS - EGG_SHAKE)), z = (.26f + .78f * S.size * l.build) * smooth(EGG_LAID - .1f, EGG_LAID + .25f, e), h = z * l.sq, w = z / sqrtf(l.sq);
    vec3 across{cosf(l.yaw), 0, -sinf(l.yaw)}, o = l.p + across * ((l.sq - 1) * l.flat * .22f + sinf(time * 70) * .035f * sw); o.y += std::max(0.f, l.sq - 1) * .35f;
    s.add(ME_EGG, o, l.yaw + .5f * (l.sq - 1) * l.flat, {w, h, w}, mix(S.color, {1, 1, 1}, .10f)); s.discs.push_back({l.p, w * .62f, 4, {0, 0, 0, .5f}, 0});
    s.lights.push_back({l.p + vec3{sinf(l.yaw) * z, z, cosf(l.yaw) * z}, 5, bright(S.rubyCol) * (.12f + .35f * t + 1.8f * sw * sw)}); if (sw > 0) s.glow.push_back({o + vec3{0, h * .5f, 0}, w * (.9f + 1.2f * sw), c4(bright(S.rubyCol), .5f * sw), PT_GLOW, 0});
}
// ---- Combining, stage by stage: run together, squish, blob about, swell, pop.
void Game::updateMix(Ling& l, float dt) {
    const SpeciesDef &S = SP[l.sp], &A = SP[l.mixA], &B = SP[l.mixB]; float was = MIX_SECONDS - l.born; l.born -= dt; float e = MIX_SECONDS - l.born, near_ = sat(1 - dist2d(l.p, nearest(l.p).p) / 45); auto passed = [&](float t) { return was < t && e >= t; };
    float R0 = (l.buildA * A.size + l.buildB * B.size) * .8f; vec4 ca = c4(A.color * 1.4f), cb = c4(B.color * 1.4f); auto splat = [&](int n, float sp, float up) { burst(l.p + vec3{0, up, 0}, PT_GLOW, n, ca, sp, .16f, .8f, 9, false); burst(l.p + vec3{0, up, 0}, PT_GLOW, n, cb, sp, .16f, .8f, 9, false); };
    // The others shuffle back and watch.
    for (auto& o : lings) if (o.pen == l.pen && o.born <= 0 && !o.dead && o.sp != PEBBLING) { vec3 k = o.p - l.p; k.y = 0; float d = len(k), keep = R0 + 1.4f + o.size(); if (d < keep) o.p += (d > .05f ? k * (1 / d) : vec3{1, 0, 0}) * (std::min(keep - d, 1.f) * 5 * dt); o.yaw += wrapAngle(atan2f(-k.x, -k.z) - o.yaw) * damp(6, dt); if (o.ground && !SP[o.sp].floats && R.f() < dt * .8f) o.v.y = 3.4f, o.ground = false; }
    if (passed(MIX_MEET)) { sfx(S_HAPPY, .7f * near_); sfx(S_EAT, .7f * near_, .7f); burst(l.p + vec3{0, 1, 0}, PT_HEART, 7, {.95f, .28f, .36f, .95f}, 2, .24f, 1.4f, -1.2f, false); }
    if (passed(MIX_SQUISH)) { sfx(S_EAT, near_, .5f); sfx(S_SPLASH, .5f * near_, 1.4f); splat(14, 4.5f, R0 * .6f); l.beat = .35f; l.sqv = -9; }
    if (e > MIX_SQUISH && e < MIX_SWELL) { // blob, bloop, gloop, faster and faster
        l.beat -= dt; float t = (e - MIX_SQUISH) / (MIX_SWELL - MIX_SQUISH);
        if (l.beat <= 0) { l.beat = mix(.46f, .17f, t); l.sqv += R.f() < .5f ? -10.f : 9.f; static const char* say_[] = {"blob", "bloop", "gloop", "blub", "blorp", "glub", "bloob", "plop"}; static int word = 0; word = (word + 1 + R.i(6)) % 8; float an = R.f(0, TAU); popup(l.p + vec3{cosf(an) * R0 * 1.2f, R0 * R.f(1.1f, 1.8f), sinf(an) * R0 * 1.2f}, say_[word], R.f() < .5f ? c4(mix(bright(A.color), {1, 1, 1}, .25f)) : c4(mix(bright(B.color), {1, 1, 1}, .25f))); sfx(S_POP, .75f * near_, R.f(.42f, .62f) + t * .5f); if (R.f() < .5f) sfx(S_EAT, .35f * near_, R.f(.5f, .8f)); splat(4, 3.2f, R0 * .8f); }
        if (R.f() < dt * 12) burst(l.p + vec3{R.f(-.5f, .5f) * R0, R0 * R.f(.6f, 1.2f), R.f(-.5f, .5f) * R0}, PT_RING, 1, c4(mix(A.color, B.color, R.f()) * 1.5f, .8f), .5f, .13f, .9f, -1.6f, false);
    }
    if (e >= MIX_SWELL) { if (passed(MIX_SWELL)) sfx(S_WARN, .5f * near_, .8f); l.beat -= dt; if (l.beat <= 0) l.beat = .09f, sfx(S_POP, .4f * near_, .7f + (e - MIX_SWELL) * 1.3f); for (int k = 0; k < 2; k++) if (R.f() < dt * 45) { float an = R.f(0, TAU), q = R0 * 2.6f; vec3 o{cosf(an) * q, R.f(.2f, 2.2f) * R0, sinf(an) * q}; vec3 to = vec3{0, R0 * .7f, 0} - o; emit({l.p + o, to * 2.4f, .4f, .4f, .26f, .05f, c4(bright(S.rubyCol)), PT_SPARK, 0, 0, true}); } }
    l.sqv += (1 - l.sq) * 260 * dt; l.sqv -= l.sqv * damp(5, dt); l.sq = clampf(l.sq + l.sqv * dt, .55f, 1.6f); l.grow = .3f;
    if (l.born > 0) return;
    l.born = 0; l.act = 4; l.happy = 6; l.timer = .8f; l.sq = 1.5f; l.sqv = 0; l.v = {0, 7, 0}; l.ground = false; l.grow = .6f; quake(.35f * near_); splat(26, 7, R0 * .7f);
    burst(l.p + vec3{0, .7f, 0}, PT_SPARK, 55, c4(bright(S.rubyCol)), 8, .34f, 1.4f, 3); burst(l.p + vec3{0, .7f, 0}, PT_RING, 3, c4(bright(S.rubyCol), .8f), 1, 1.6f, .6f); burst(l.p + vec3{0, .9f, 0}, PT_HEART, 9, {.95f, .28f, .36f, .95f}, 2.6f, .26f, 1.6f, -1.2f, false);
    announce(5, (l.first ? "New! " : "") + std::string(S.name), GIFT[l.sp].nick); sfx(S_POP, 1, .8f); sfx(S_BELL, .8f, 1.2f); sfx(S_QUEST, .8f); sfx(S_HAPPY); if (l.first) toast("Press B to read about " + std::string(S.name) + "s");
}
void Game::drawMix(Scene& s, const Ling& l) {
    const SpeciesDef &S = SP[l.sp], &A = SP[l.mixA], &B = SP[l.mixB]; float e = MIX_SECONDS - l.born; float za = A.size * l.buildA, zb = B.size * l.buildB, R0 = (za + zb) * .8f; vec3 toYou{sinf(l.yaw), 0, cosf(l.yaw)}, across{toYou.z, 0, -toYou.x};
    if (e < MIX_SQUISH) {
        float t = smooth(0, MIX_MEET, e), q = smooth(MIX_MEET, MIX_SQUISH, e), hopH = fabsf(sinf(e / MIX_MEET * PI * 3)) * .75f * (e < MIX_MEET ? 1 : 0);
        for (int k = 0; k < 2; k++) { int sp = k ? l.mixB : l.mixA; float z = k ? zb : za, sg = k ? 1.f : -1.f; vec3 end = l.p + across * (sg * mix(z * .72f + .1f, z * .18f, q)), from = k ? l.fromB : l.fromA, o = mix(from, end, t); o.y = std::max(mix(from.y, end.y, t), W.height(o.x, o.z)) + hopH; vec3 look = e < MIX_MEET * .8f ? end - from : across * -sg + toYou * .5f; float sqx = 1 - .30f * sinf(q * PI) - .25f * q; s.add(ME_LING0 + sp, o, atan2f(look.x, look.z), {z * mix(1.f, sqx, q), z * (1 + .25f * sinf(q * PI)), z * mix(1.f, sqx, q)}, {1, 1, 1}, e > MIX_MEET * .75f ? 2.f : 0, .3f); s.discs.push_back({o, z * .95f, 4, {0, 0, 0, .42f}, 0}); }
    }
    if (e < MIX_MEET + .15f) return;
    // The goo. It starts as both parents' colours and drifts towards the new creature's.
    float in = smooth(MIX_MEET + .15f, MIX_SQUISH + .12f, e), t = sat((e - MIX_SQUISH) / (MIX_SWELL - MIX_SQUISH)), sw = sat((e - MIX_SWELL) / (MIX_SECONDS - MIX_SWELL)); vec3 c1 = mix(A.color, S.color, t * t * .8f + sw * .2f), c2 = mix(B.color, mix(S.color, {1, 1, 1}, .25f), t * t * .7f + sw * .3f);
    auto pack = [](vec3 c) { auto f = [](float x) { return floorf(sat(x) * 63 + .5f); }; return f(c.x) * 4096 + f(c.y) * 64 + f(c.z); };
    float grow = in * (1 + .10f * t + .42f * sw * sw), jit = sw * .07f, wob = .055f + .045f * t + .05f * sw, h = R0 * 1.35f * grow * l.sq * (1 + .08f * sinf(time * 9)), w = R0 * 1.35f * grow / sqrtf(l.sq);
    vec3 o = l.p + across * (sinf(time * 5.2f) * .16f * t * (1 - sw) + sinf(time * 71) * jit) + toYou * (sinf(time * 4.1f) * .10f * t + cosf(time * 63) * jit); o.y += std::max(0.f, sinf(time * 6.5f)) * .22f * t * (1 - sw);
    s.add(ME_GOO, o, l.yaw + .35f * sinf(time * 3.1f) * (1 - sw), {w, h, w}, c1, wob, pack(c2)); s.discs.push_back({l.p, w * .95f, 4, {0, 0, 0, .5f}, 0});
    for (int k = 0; k < 7; k++) { // lumps bulge out and sink back in
        float ph = time * (2.2f + .23f * k) + k * 2.4f, out_ = std::max(0.f, sinf(ph)), an = k * 2.399f + time * .7f, el = .25f + .55f * hashf(k, 5); if (cosf(an) > .72f && el > .4f) continue; vec3 d = across * sinf(an) + toYou * cosf(an); float z = R0 * (.42f + .25f * hashf(k, 9)) * grow * (.75f + .35f * out_);
        s.add(ME_GOO_DROP, o + d * (w * (.42f + .34f * out_) * (1 - sw * .7f)) + vec3{0, h * el, 0}, an, {z, z, z}, k % 2 ? c1 : c2, wob * .8f, pack(k % 2 ? c2 : c1)); }
    s.lights.push_back({l.p + vec3{0, R0 * 1.4f, 0} + toYou * R0, 6 + 5 * sw, bright(S.rubyCol) * (.25f + .5f * t + 2.2f * sw * sw)}); if (sw > 0) s.glow.push_back({o + vec3{0, h * .5f, 0}, w * (1.2f + 1.6f * sw), c4(bright(S.rubyCol), .55f * sw), PT_GLOW, 0});
}
static void dropRuby(Game& g, int sp, vec3 at) { Item it; it.id = {K_RUBY, int8_t(sp)}; it.p = at; float an = R.f(0, TAU); it.v = {cosf(an) * 1.6f, 4.5f, sinf(an) * 1.6f}; for (int i = 0; i < PLOTS; i++) if (isPen(g.plot[i].type) && fabsf(at.x - g_world.plot[i].c.x) < PEN_HALF && fabsf(at.z - g_world.plot[i].c.z) < PEN_HALF) it.pen = int8_t(i); it.deep = at.y < -.5f; g.items.push_back(it); }

void Game::updateLings(float dt) {
    const bool night = isNight(); const float hungry = 1 / HUNGER_SECONDS / (relic[FROST] ? 1.5f : 1.f) / (relic[wardenOf(MIRROR)] ? 1.3f : 1.f) / (relic[SUGAR] ? 1.25f : 1.f), quick = (relic[VIOLET] ? 1.3f : 1.f) * (relic[DRAGON] ? 1.25f : 1.f);
    PenMood mood[PLOTS]; bool kinds[SPECIES] = {}; rain = 0; trader = petal = tinker = 0; each([](Player& q) { q.lampNear = q.heal = 0; });
    for (auto& l : lings) if (l.pen >= 0 && !l.dead) {
        PenMood& m = mood[l.pen]; const int G = gives(l.sp); const float g = gift(l.sp) / 100; if (G == ROSLING) m.cheer += g; if (G == EMBLING) m.warm += g; if (G == ZOOMLING) m.race += g; if (G == SNOWLING) m.chill += g; if (G == NIMBLING) rain += g;
        if (!kinds[l.sp]) { kinds[l.sp] = true; if (G == SCARABLING) trader += g; if (G == PETALING) petal += g; if (G == COGLING) tinker += g; } // one of each kind is enough, but different kinds add up
         if (m.best < 0 || SP[l.sp].rubyValue > SP[m.best].rubyValue) m.best = l.sp;
    }
    rain = std::min(rain, 1.5f); petal = std::min(petal, .8f);
    for (int i = 0; i < PLOTS; i++) if (isPen(plot[i].type)) { PenMood& m = mood[i]; m.cheer = std::min(m.cheer, .6f); m.warm = std::min(m.warm, .8f); m.race = std::min(m.race, 1.f); m.chill = std::min(m.chill, 1.2f); vec3 c = W.plot[i].c; for (auto& it : items) m.rubies += it.id.kind == K_RUBY && fabsf(it.p.x - c.x) < PEN_HALF && fabsf(it.p.z - c.z) < PEN_HALF; }

    for (size_t a = 0; a < lings.size(); a++) {
        Ling& l = lings[a]; const SpeciesDef& S = SP[l.sp]; if (l.dead) continue; const float sz = l.size();
        // Each creature minds the player closest to it.
        Player& N = nearest(l.p); listen(l.p); const vec3& p = N.p; vec3& v = N.v; bool& ground = N.ground; float &hp = N.hp, &hurt = N.hurt, &iframes = N.iframes, &fallV = N.fallV, &hintT = N.hintT; const Panel panel = N.panel; const vec3 pf = norm(vec3{v.x, 0, v.z}); const float ps = hypotf(v.x, v.z);
        float dp = dist2d(l.p, p); if (!l.tame && dp > 175) { l.dead = true; continue; }
        if (l.tame && l.pen < 0 && dp > 260) continue; // resting far away
        const bool penned = l.pen >= 0; const PenMood pm = penned ? mood[l.pen] : PenMood(); const int lv = l.tame ? level[l.sp] : 0; const float power = GIFT[l.sp].val[lv]; const int G = gives(l.sp); // whose gift it has
        float& gt = l.sp > DRAKELING ? l.work : l.act; bool& gf = l.sp > DRAKELING ? l.idle : l.fresh; l.work -= dt; // the outer ring keeps gifts and tricks apart
        if (l.born > 0) { if (l.bred) updateEgg(l, dt); else updateMix(l, dt); if (l.born > 0) continue; } l.young = std::max(0.f, l.young - dt);
        l.happy -= dt; l.sucked -= dt; l.startle -= dt; l.noPull -= dt; l.timer -= dt; l.act -= dt; l.order -= dt; l.blink -= dt; if (l.blink < -R.f(2, 6)) l.blink = .16f;
        l.fat = std::max(0.f, l.fat - dt * .02f);
        const bool music = penned && plot[l.pen].up[PU_MUSIC]; const float appetite = G == MUNCHLING ? 3.f : G == SNOOZLING && l.tame ? 1 / power : 1.f;
        l.hunger = std::min(1.f, l.hunger + dt * hungry * appetite / (1 + pm.chill) / (penned && plot[l.pen].up[PU_PUMP] ? 1.5f : 1.f));

        // ---- Digesting and rubies
        // A meal keeps rubies coming until the creature is hungry again. In a pen full of rubies it waits until somebody picks them up.
        if (penned && l.digest < 0 && l.hunger < HUNGER_EAT) l.digest = RUBY_SECONDS;
        if (l.digest >= 0 && !(penned && pm.rubies >= PEN_FLOOR)) {
            l.digest -= dt * quick * (1 + pm.warm) * (1 + pm.race) * (music ? 1.4f : 1) * (penned && plot[l.pen].type == P_TANK && relic[SB_EEL] ? 1.6f : 1) * (G == MUNCHLING ? 2.f : 1);
            if (l.digest < 0) {
                l.digest = -1; int n = G == COMETLING && l.tame ? int(power) : 1; float extra = pm.cheer, own = 0; int out = l.sp;
                if (G == AMETHLING || G == MUNCHLING) own = power / 100; if (G == CONCHLING && dp > 9) own = power / 100; if ((G == MOTHLING && night) || (G == CACTLING && !night)) own = power / 100;
                if (G == MIMLING && pm.best >= 0 && R.f() < power / 100) out = pm.best;
                if (penned) n += int(own) + (R.f() < own - int(own)) + (R.f() < extra);
                if (penned && plot[l.pen].up[PU_LAMP]) n += R.f() < .30f; if (penned && plot[l.pen].up[PU_TWIN]) n *= 2; if (penned && relic[MIRROR]) for (int i = 0, m = n; i < m; i++) n += R.f() < .125f;
                for (int i = 0; i < n; i++) dropRuby(*this, out, l.p + vec3{0, sz * .7f, 0});
                l.sq = .65f; burst(l.p + vec3{0, .5f, 0}, PT_SPARK, 10, c4(bright(SP[out].rubyCol)), 3, .18f, .8f, 3); if (dp < 40) sfx(S_RUBY, .4f * (1 - dp / 40), .8f);
            }
        }
        // ---- Food
        const bool asleep = l.sp == MOTHLING && l.tame && !night; const float hungerAt = HUNGER_EAT;
        bool wants = !l.tame ? l.digest < 0 : l.hunger > hungerAt; int food = -1; float fd = penned ? 15.f : 11.f;
        if (wants) for (size_t i = 0; i < items.size(); i++) { auto& it = items[i]; if (it.dead || it.id.kind != K_FOOD || !eats(l.sp, it.id.sp)) continue; float d = len(it.p - l.p - vec3{0, .3f, 0}); if (d < fd) fd = d, food = int(i); }
        if (l.sp == PEBBLING && food >= 0) { if (fd > 4) food = -1; else { auto& it = items[size_t(food)]; it.v = mix(it.v, norm(l.p + vec3{0, .4f, 0} - it.p) * 5, damp(8, dt)); } } // the food has to come to the rock
        if (food >= 0 && fd < sz * l.grow + .55f) {
            auto& it = items[size_t(food)]; it.dead = true; bool wasWild = !l.tame; l.tame = true; l.hunger = it.id.sp == STEW ? STEW_FULL : 0; l.happy = 4.5f; l.digest = 5; l.order = 0; l.sq = .6f; l.v = {0, 0, 0}; sfx(S_EAT, .8f, R.f(.9f, 1.15f) * (l.sp == MUNCHLING ? .7f : 1)); if (penned) tot.fedInPen++;
            if (G == PENGLING && penned && R.f() < power / 100) { Ling* f = nullptr; for (auto& o : lings) if (&o != &l && o.pen == l.pen && !o.dead && o.born <= 0 && o.hunger > .15f && (!f || o.hunger > f->hunger)) f = &o; if (f) f->hunger = 0, f->happy = 4, burst(f->p + vec3{0, 1, 0}, PT_HEART, 5, {.95f, .28f, .36f, .95f}, 1.6f, .2f, 1.3f, -1.2f, false), popup(f->p + vec3{0, 1.5f, 0}, "Shared!", {.7f, .88f, 1, 1}); }
            if (l.sp == MUNCHLING) l.fat = std::min(.7f, l.fat + .14f);
            burst(l.p + vec3{0, sz, 0}, PT_HEART, wasWild ? 9 : 4, {.95f, .28f, .36f, .95f}, 2.2f, .24f, 1.5f, -1.2f, false); burst(it.p, PT_GLOW, 6, c4(FD[it.id.sp].col, .8f), 2.5f, .12f, .5f, 4); food = -1;
            if (wasWild) { tot.tamed++; sfx(S_HAPPY, .9f); popup(l.p + vec3{0, 1.4f, 0}, "Tamed!", {1, .75f, .8f, 1}); if (!met[l.sp]) { met[l.sp] = true; toast(std::string("New friend: ") + S.name + ", " + GIFT[l.sp].nick); } }
        }

        // ---- Gifts that work all the time
        const float gx = sz * l.grow; float wantGrow = 1 + l.fat, wantFlat = 1; const vec3 home = penned ? W.plot[l.pen].c : p;
        if (l.tame) switch (G) {
        case DEWLING: if (dp < 5) N.heal += power; break;
        case DIGLING: if (l.sp != DIGLING && penned && gt <= 0) { if (gf) gf = false, gt = R.f(4, 24); else { gt = R.f(20, 28); earn(int(power)); popup(l.p + vec3{0, 1.6f, 0}, "+" + std::to_string(int(power)), c4(GOLD)); l.sqv = 5; if (dp < 40) sfx(S_COIN, .4f * (1 - dp / 40)); } } break;
        case NIMBLING: if (l.sp == NIMBLING && penned && dp < 45 && R.f() < dt * 9) emit({l.p + vec3{R.f(-.4f, .4f), .1f, R.f(-.4f, .4f)}, {0, -5, 0}, .32f, .32f, .22f, .22f, {.55f, .75f, 1.f, .55f}, PT_STREAK, 0, 0, true}); break;
        case PEBBLING: if (penned && gt <= 0) { gt = power; if (pm.rubies < 14) { dropRuby(*this, l.sp, l.p + vec3{0, sz * .8f, 0}); l.sq = .8f; if (dp < 40) sfx(S_RUBY, .3f * (1 - dp / 40), .6f); burst(l.p + vec3{0, .7f, 0}, PT_PETAL, 8, {.35f, .6f, .2f, 1}, 2, .1f, .9f, 4, false); } } break;
        case MAGLING: if (!(penned && plot[l.pen].up[PU_COLLECT])) for (auto& it : items) if (!it.dead && it.id.kind == K_RUBY && it.age > .8f && !pulled(it.p)) { vec3 k = l.p - it.p; k.y = 0; float d = len(k); if (d > gx + .5f && d < power) { it.v.x = mix(it.v.x, k.x / d * 5, damp(5, dt)); it.v.z = mix(it.v.z, k.z / d * 5, damp(5, dt)); if (R.f() < dt * 3) burst(it.p, PT_GLOW, 1, {.7f, .8f, 1, .6f}, .5f, .12f, .4f); } } break;
        case LUMLING: if (dp < power) N.lampNear = 1; break;
        case BUZZLING: if (penned && gt <= 0) { gt = power; Plant* q = nullptr; int k = 0, c = 0; for (auto& pl : W.plants) if (pl.plot >= 0 && pl.growth >= 1) for (int i = 0; i < pl.count; i++) if (pl.ripe[i] < 1 && R.i(++c) == 0) q = &pl, k = i; if (q) { q->ripe[k] = 1; burst(q->p + vec3{0, 1.6f, 0}, PT_SPARK, 9, {1, .82f, .3f, 1}, 2, .2f, .9f, 2); } } break;
        case CROAKLING: if (l.act <= 0) { if (l.fresh) l.fresh = false, l.act = R.f(20, 60); else if (l.hunger > .2f) { l.act = power; l.hunger = 0; l.happy = 3; l.v.y = 8; l.ground = false; popup(l.p + vec3{0, 1.5f, 0}, "Slurp!", {.7f, 1, .4f, 1}); if (dp < 40) sfx(S_EAT, .6f * (1 - dp / 40), 1.2f); } } break;
        case BOGLING: if (penned && gt <= 0) { if (gf) gf = false, gt = R.f(10, power); else { gt = power; int m = R.i(MATERIALS); if (shed[m] < 999) shed[m]++; l.sq = 1.5f; popup(l.p + vec3{0, 1.6f, 0}, std::string("+1 ") + MAT[m].name, c4(bright(MAT[m].col))); burst(l.p + vec3{0, .4f, 0}, PT_PETAL, 12, {.30f, .20f, .10f, 1}, 3, .14f, .8f, 7, false); if (dp < 40) sfx(S_POP, .5f * (1 - dp / 40), .55f); } } break;
        case DRAKELING: if (l.sp == DRAKELING && dp < 45 && R.f() < dt * 5) burst(l.p + vec3{sinf(l.yaw) * -1.1f * gx, .8f * gx, cosf(l.yaw) * -1.1f * gx}, PT_GLOW, 1, {1, .48f, .10f, .8f}, .5f, .12f, .6f, -1.5f); break;
        case ZAPLING: case GRUMPLING: break;
        default: break;
        }
        // ---- Fighters look for trouble
        Foe* foe = nullptr; bool atBoss = false; vec3 target{};
        if (l.tame && (G == GRUMPLING || G == ZAPLING || G == DRAKELING) && l.sucked <= 0 && !penned) {
            float bd = G == GRUMPLING ? 15.f : 20.f; for (auto& f : foes) { float d = len(f.p - l.p); if (!f.dead && f.hp > 0 && f.fade >= 1 && f.under <= 0 && d < bd) bd = d, foe = &f; }
            if (foe) target = foe->p + vec3{0, .7f, 0}; else if (boss.on && boss.hp > 0 && dist2d(boss.p, l.p) < 34) atBoss = true, target = boss.p + vec3{0, BOSS[boss.biome].size * .5f, 0};
            const float blow = power * std::max(1.f, foe ? foe->maxHp / BI[foe->biome].foeHp : atBoss ? bossHp(boss.biome) / BOSS[boss.biome].hp : 1.f); // they stay useful when the monsters get tougher
            if ((foe || atBoss) && G == ZAPLING && gt <= 0) { gt = 1.5f; vec3 o = l.p + vec3{0, sz, 0}; const bool snow = l.sp == YETILING, star = l.sp == NINJALING; shots.push_back({o, norm(target - o) * 34, snow ? .42f : .22f, blow, 1.4f, false, snow ? vec3{.75f, .90f, 1.f} : star ? vec3{.95f, .30f, .34f} : vec3{1.f, .92f, .35f}}); l.sq = .7f; l.yaw = atan2f(target.x - l.p.x, target.z - l.p.z); sfx(S_ZAP, .4f * sat(1 - dp / 45), 1.5f); }
            if ((foe || atBoss) && G == DRAKELING && gt <= 0) { gt = 1.9f; vec3 o = l.p + vec3{sinf(l.yaw) * gx * .7f, gx * .5f, cosf(l.yaw) * gx * .7f}, d = norm(target - o); for (int k = -1; k <= 1; k++) { float a = atan2f(d.x, d.z) + k * .12f, h = hypotf(d.x, d.z); shots.push_back({o, vec3{sinf(a) * h, d.y, cosf(a) * h} * 26, .26f, blow / 2, 1.1f, false, {1.f, .45f, .08f}}); } l.sq = .7f; l.yaw = atan2f(target.x - l.p.x, target.z - l.p.z); sfx(S_ROAR, .25f * sat(1 - dp / 45), 2.4f); burst(o, PT_GLOW, 8, {1, .5f, .1f, .9f}, 3, .2f, .4f); }
            if ((foe || atBoss) && G == GRUMPLING) { float reach_ = gx + (atBoss ? BOSS[boss.biome].size * .75f : .75f); if (dist2d(l.p, target) < reach_ && gt <= 0) { gt = .9f; vec3 k = norm(vec3{target.x - l.p.x, 0, target.z - l.p.z}); if (atBoss) hurtBoss(blow, target - k * (BOSS[boss.biome].size * .5f)); else { foe->hp -= blow; foe->flash = .14f; foe->v = k * 8 + vec3{0, 4, 0}; foe->ground = false; popup(foe->p + vec3{0, 1.7f, 0}, std::to_string(int(blow)), {1, .5f, .4f, 1}); } l.v = k * -5 + vec3{0, 4, 0}; l.ground = false; l.timer = .5f; sfx(S_HIT, .8f, .7f); burst(target, PT_SPARK, 10, {1, .4f, .3f, 1}, 5, .22f, .5f, 4); } }
        }

        if (isSea(l.sp)) { swimLing(l, N, food, dt); continue; }
        // ---- Moving about
        bool look = true, flies = S.floats; float hover_ = .75f;
        auto hop = [&](vec3 to, float pw, float up = 0) { to.y = 0; to = norm(to); l.yaw += wrapAngle(atan2f(to.x, to.z) - l.yaw) * .9f; float sp = 3.1f * pw; if (flies) { l.v.x = to.x * sp * .8f; l.v.z = to.z * sp * .8f; } else { l.v = {to.x * sp, up > 0 ? up : 3.4f * std::min(pw, 1.3f) + 1, to.z * sp}; l.ground = false; l.sqv = 5; } };
        auto glide = [&](vec3 to, float sp, float k) { l.v.x = mix(l.v.x, to.x * sp, damp(k, dt)); l.v.z = mix(l.v.z, to.z * sp, damp(k, dt)); if (hypotf(l.v.x, l.v.z) > .5f) l.yaw += wrapAngle(atan2f(l.v.x, l.v.z) - l.yaw) * damp(9, dt); };
        auto wander = [&] { float an = R.f(0, TAU); vec3 to{cosf(an), 0, sinf(an)}; if (penned) to = mix(to * 4.f, W.plot[l.pen].c - l.p, .25f); if (dp < 14 && R.f() < .3f) sfx(S_CHIRP, .30f * (1 - dp / 14), R.f(.85f, 1.4f) / sz * .65f); return to; };
        // The everyday order of things: food, fright, following you, wandering.
        auto daily = [&](float lo, float hi, float pep) {
            if (l.timer > 0 || !(l.ground || flies)) return;
            if (food >= 0) hop(items[size_t(food)].p - l.p, 1.1f * pep), l.timer = .35f;
            else if (l.startle > 0) hop(l.p - p, 1.2f), l.timer = R.f(.3f, .5f);
            else if (foe || atBoss) hop(target - l.p, G == GRUMPLING ? 2.6f : dist2d(target, l.p) > 11 ? 1.6f : .4f), l.timer = .3f;
            else if (l.tame && !penned && dp > 3.5f && dp < 42 && panel != PANEL_DEAD) hop(p - l.p, 1.15f + clampf((dp - 5) * .16f, 0, 2.1f)), l.timer = R.f(.3f, .5f); // keeps up on trips
            else hop(wander(), R.f(.5f, 1) * pep), l.timer = R.f(lo, hi);
        };
        // Helpers for the outer ring: a path through the air around home, a puff of colour, and a clock of its own that says when it is time for a trick.
        auto fly_ = [&](vec3 at, float high, float k) { vec3 d = at - l.p; d.y = 0; look = false; hover_ = high; glide(d, k, 6); };
        auto trail = [&](float rate, vec4 c, float size, float life, float grav, int type = PT_GLOW) { if (dp < 70 && R.f() < dt * rate) emit({l.p + vec3{R.f(-.25f, .25f) * gx, R.f(.2f, .9f) * gx, R.f(-.25f, .25f) * gx}, vec3{R.f(-.4f, .4f), R.f(0, .5f), R.f(-.4f, .4f)}, life, life, size, size * .3f, c, type, grav, R.f(-1, 1), type != PT_PETAL && type != PT_HEART}); };
        const float clock_ = time + l.seed * 40; const bool calm = food < 0 && l.startle <= 0 && !foe && !atBoss, near_you = penned || dp < 6; // near_you: no need to catch up
        auto trick = [&](float every, float lasts) { const float t = fmodf(clock_, every); return calm && near_you && t < lasts ? t / lasts : -1.f; };
        static const vec4 RAINBOW[6] = {{1, .30f, .34f, .9f}, {1, .62f, .20f, .9f}, {1, .92f, .34f, .9f}, {.36f, .95f, .46f, .9f}, {.34f, .66f, 1, .9f}, {.76f, .42f, 1, .9f}};
        auto ears = [&](Sfx s, float vol, float pitch) { if (dp < 40) sfx(s, vol * (1 - dp / 40), pitch); };
        if (l.sucked <= 0) switch (l.sp) {
        case STARFLING: daily(1.2f, 3.2f, 1); if (float t = trick(9, 2.4f); t >= 0) { look = false; l.yaw += dt * (6 + 16 * sinf(t * PI)); wantFlat = 1.15f; if (l.ground && R.f() < dt * 3) l.v.y = 2.4f, l.ground = false; trail(5, {1, .72f, .40f, 1}, .16f, .8f, 1, PT_SPARK); } else if (t = trick(9, 3.6f); t >= 0) { look = false; l.yaw += dt * 2.5f * sinf(time * 9); } break; // and dizzy afterwards
        case JELLYLING: { const float beat = sinf(clock_ * 2.1f); hover_ = 1.2f + .45f * beat; daily(1.4f, 3.4f, .8f); l.sqv += beat * 22 * dt; if (night) trail(3, {.70f, .56f, 1, .7f}, .12f, 1.4f, .2f); break; }
        case GUMLING: daily(1, 2.6f, 1.1f); if (l.ground && calm && R.f() < dt * .7f) l.sqv = -7; if (trick(8, 1) >= 0) l.sq += .24f * sinf(time * 26) * dt * 8; break;
        case CUPLING: daily(1.8f, 4.2f, .8f); if (trick(10, 1.5f) >= 0) { look = false; l.yaw += dt * 5; trail(16, RAINBOW[R.i(6)], .10f, 1.1f, 4, PT_PETAL); } break;
        case MANELING: daily(1.4f, 3.6f, 1.1f); if (l.act <= 0 && calm && l.ground && near_you) { l.act = R.f(10, 18); if (l.fresh) { l.fresh = false; break; } l.sq = 1.5f; l.timer = 1.4f; ears(S_ROAR, .30f, 2.f); burst(l.p + vec3{0, gx * .8f, 0}, PT_RING, 2, {1, .74f, .28f, .7f}, 2, 1.1f, .6f); if (penned) for (auto& o : lings) if (&o != &l && o.pen == l.pen && o.born <= 0 && o.ground && !SP[o.sp].floats && o.sp != PEBBLING) o.v.y = R.f(3, 5), o.ground = false, o.timer = std::max(o.timer, .5f); } break;
        case STRETCHLING: daily(1.8f, 4.4f, .9f); if (float t = trick(9, 3); t >= 0) { wantFlat = 1 + 1.15f * smooth(0, .25f, t) * smooth(1, .8f, t); l.v.x = l.v.z = 0; } break;
        case MONKLING: if (l.ground && l.timer <= 0) { const bool go = !penned && l.tame && dp > 5; hop(food >= 0 ? items[size_t(food)].p - l.p : go ? p - l.p : wander(), food >= 0 ? 1.1f : go ? 1.9f : .8f, food >= 0 ? 0 : 8.2f + lv + R.f(0, 1.2f)); l.timer = food >= 0 ? .3f : R.f(.7f, 1.8f); l.air = food < 0; ears(S_JUMP, .25f, 1.7f); } if (!l.ground && l.air) l.yaw += dt * 13, look = false; break;
        case SQUAWKLING: if (l.tame && calm) { const float t = clock_ * 1.3f; fly_(home + vec3{cosf(t) * 4.6f, 0, sinf(t) * 4.6f}, 2.1f + .5f * sinf(t * 2.3f), 3.2f); trail(1.2f, {1, .24f, .20f, 1}, .13f, 1.6f, .8f, PT_PETAL); if (R.f() < dt * .25f) ears(S_CHIRP, .35f, R.f(1.5f, 2.f)); } else daily(.8f, 2.2f, 1.2f), hover_ = 1.5f; break;
        case REXLING: if (l.ground && l.timer <= 0) { daily(1.1f, 2.6f, .9f); if (!l.ground) l.v.y = std::max(l.v.y, 4.6f), l.air = true; } break;
        case BONELING: if (float t = trick(13, 2.2f); t >= 0) { look = false; wantFlat = .20f; l.v.x = l.v.z = 0; l.blink = .16f; if (l.fresh) l.fresh = false, ears(S_CLANG, .16f, 2.2f), burst(l.p + vec3{0, .2f, 0}, PT_PETAL, 9, {.95f, .92f, .82f, 1}, 2.6f, .12f, .8f, 8, false); if (t > .92f) l.sqv = 6; } else l.fresh = true, daily(1, 2.8f, 1.1f); break;
        case MAGMALING: daily(2.2f, 5, .7f); wantGrow *= 1 + .035f * sinf(clock_ * 1.8f); trail(3, {1, .40f, .06f, .9f}, .12f, 1, -1.4f); if (trick(11, .9f) >= 0) trail(40, {1, .50f, .10f, .95f}, .16f, 1.1f, 3); break;
        case PHOENLING: if (l.tame && calm) { const float t = clock_ * 1.05f; fly_(home + vec3{sinf(t) * 4.8f, 0, sinf(t * 2) * 2.8f}, 2.7f + .9f * cosf(t * 1.6f), 3); } else daily(1, 2.4f, 1.3f), hover_ = 1.3f; trail(18, R.f() < .5f ? vec4{1, .58f, .12f, .9f} : vec4{1, .30f, .08f, .9f}, .18f, .8f, -.6f); break;
        case MOONLING: if (l.tame && calm) { const float t = clock_ * .42f; fly_(home + vec3{cosf(t) * 4.2f, 0, sinf(t) * 4.2f}, 2.4f, 2); } else daily(1.6f, 3.8f, .8f), hover_ = 1.4f; trail(1.5f, {.90f, .92f, 1, .8f}, .10f, 1.8f, 0, PT_SPARK); break;
        case MARTLING: case PRISMLING: case VOIDLING: {
            const vec4 c = l.sp == MARTLING ? vec4{.40f, 1, .46f, .9f} : l.sp == PRISMLING ? RAINBOW[R.i(6)] : vec4{.42f, .10f, .80f, .9f}; if (l.sp == VOIDLING) hover_ = .9f, trail(6, {.36f, .08f, .62f, .8f}, .2f, 1, -.3f); if (l.sp == PRISMLING && !night) trail(2, c, .10f, .9f, .4f, PT_SPARK);
            if (l.timer <= 0 && (l.ground || flies) && calm && R.f() < .45f) { vec3 q = l.sp == MARTLING && dp < 7 ? p * 2.f - l.p : l.p + norm(wander()) * R.f(2.5f, 5); if (!penned && l.tame && dp > 5) q = p + norm(l.p - p) * 2.6f; if (penned) { float h = PEN_HALF - 1; q.x = home.x + clampf(q.x - home.x, -h, h); q.z = home.z + clampf(q.z - home.z, -h, h); } q.y = W.height(q.x, q.z) + (flies ? hover_ : 0);
                if (q.y > -.3f) { burst(l.p + vec3{0, .5f, 0}, PT_GLOW, 12, c, 3, .2f, .5f); l.p = q; l.v = {0, 1.5f, 0}; l.ground = false; l.sq = 1.5f; burst(q + vec3{0, .5f, 0}, PT_SPARK, 10, c, 3, .22f, .7f); ears(S_ZAP, .14f, l.sp == VOIDLING ? .9f : 2.3f); } l.timer = R.f(1.6f, 3.6f); } else daily(1.4f, 3.4f, 1); break; }
        case YETILING: if (l.ground && l.timer <= 0) { daily(2, 4.6f, .8f); if (!l.ground) l.air = true; } if (dp < 40) trail(2, {.86f, .95f, 1, .8f}, .07f, 1.4f, .5f); break;
        case AUROLING: { const float t = clock_ * .8f; if (l.tame && calm) fly_(home + vec3{sinf(t) * 4.6f, 0, sinf(t * 2) * 2.4f}, 2.f + .5f * sinf(t * 3), 2.6f); else daily(1.2f, 3, 1), hover_ = 1.4f; trail(20, fmodf(clock_, 5.f) < 2.5f ? vec4{.24f, 1, .62f, .55f} : vec4{.66f, .38f, 1, .55f}, .26f, 1.5f, -.1f); break; }
        case BOOLING: { hover_ = .9f; const float t = trick(10, 2); if (t >= 0) { look = false; wantGrow = .02f; l.v.x = l.v.z = 0; l.dig = true; } else { daily(1.3f, 3.2f, .9f); if (l.dig) { l.dig = false; vec3 q = penned ? home + vec3{R.f(-5, 5), 0, R.f(-5, 5)} : l.p + vec3{R.f(-3, 3), 0, R.f(-3, 3)}; if (dp < 9 && penned == (fabsf(p.x - home.x) < PEN_HALF && fabsf(p.z - home.z) < PEN_HALF)) q = p + N.aim() * 1.7f; q.y = std::max(W.height(q.x, q.z), 0.f) + .9f; l.p = q; l.sq = 1.5f; burst(q, PT_SMOKE, 8, {.86f, .88f, 1, .5f}, 2, .7f, .7f, -.3f, false); if (dp < 12) popup(q + vec3{0, .9f, 0}, "Boo!", {.88f, .88f, 1, 1}), ears(S_CHIRP, .5f, .55f); } } break; }
        case PUMPLING: daily(1.4f, 3.8f, .9f); if (trick(7, 1.4f) >= 0) l.yaw += sinf(time * 15) * dt * 7, look = false; if (night || l.happy > 0) trail(4, {1, .62f, .14f, .8f}, .12f, .8f, -1); break;
        case BOLTLING: if (calm && near_you) { look = false; const float t = fmodf(clock_, 3.2f), to = floorf(clock_ / 3.2f) * 1.5708f * (l.seed < .5f ? 1 : -1); if (t < .7f) { l.yaw += clampf(wrapAngle(to - l.yaw), -4 * dt, 4 * dt); l.v.x = l.v.z = 0; if (t < dt) ears(S_CLICK, .5f, .7f); } else if (t < 2.4f) l.v.x = sinf(l.yaw) * 1.9f, l.v.z = cosf(l.yaw) * 1.9f; if (R.f() < dt * .12f) popup(l.p + vec3{0, 1.4f, 0}, R.f() < .5f ? "Beep" : "Boop", {.7f, .92f, 1, 1}), ears(S_SPARK, .22f, 2.f); } else daily(.5f, 1.2f, 1.1f); break;
        case TICKLING: daily(2, 4, .8f); if (calm && l.ground && near_you) { look = false; const bool tick = fmodf(clock_, 1.f) < .5f; const float to = l.act + (tick ? .35f : -.35f); if (l.fresh) l.fresh = false, l.act = l.yaw; l.act += dt; l.yaw += wrapAngle(to - l.yaw) * damp(16, dt); if (fmodf(clock_, .5f) < dt) l.sqv += 2.5f, ears(S_CLICK, .16f, tick ? 1.6f : 1.2f); if (!l.ground || l.timer <= .1f) l.fresh = true; } break;
        case FOXLING: { const vec3 k = l.p - p; const bool seen_ = dp > .1f && dot(norm(vec3{k.x, 0, k.z}), yawDir(N.yaw)) > .72f; if (calm && dp < 11 && l.tame) { if (seen_ && dp < 8) { wantFlat = .55f; look = false; l.v.x = l.v.z = 0; } else if (dp > 2.2f && l.ground && l.timer <= 0) hop(p - l.p, .75f, 2.2f), l.timer = R.f(.3f, .6f); } else daily(1, 2.6f, 1.3f); break; }
        case HEDGELING: if (dp < 4.2f && calm && ps > .5f) { look = false; wantFlat = .74f; wantGrow = .92f; l.blink = .16f; glide(norm(vec3{l.p.x - p.x, 0, l.p.z - p.z}), 4.4f, 5); if (R.f() < dt * 9) burst(l.p + vec3{0, .1f, 0}, PT_SMOKE, 1, DUST, .8f, .3f, .5f, -.3f, false); } else daily(1.1f, 3, 1); break;
        case PANDALING: if (float t = trick(12, 2); t >= 0) { look = false; wantFlat = .88f; l.yaw += dt * 7; const float a = floorf(clock_ / 12) * 2.4f; glide({sinf(a), 0, cosf(a)}, 2.6f, 5); l.yaw += dt * 5; } else if (trick(12, 5.5f) >= 0) l.v.x = l.v.z = 0, wantFlat = .92f; else daily(1.8f, 4.4f, .8f); break;
        case KOILING: { const float t = clock_ * .55f; if (l.tame && calm) { fly_(home + vec3{sinf(t) * 4.7f, 0, sinf(t * 2) * 2.6f}, 1.2f + .4f * sinf(t * 2.6f), 2.2f); l.yaw += sinf(time * 7 + l.seed * 9) * dt * 3.2f; } else daily(1.2f, 3, 1), hover_ = 1; trail(2.2f, {.62f, .92f, .96f, .7f}, .13f, 1.3f, -.8f, PT_RING); break; }
        case FLAMLING: daily(4, 9, .8f); if (calm && l.ground && near_you) wantFlat = 1.10f; break;
        case KINGLING: daily(2.4f, 5.5f, .7f); if (l.act <= 0) { l.act = R.f(9, 15); if (l.fresh) l.fresh = false; else if (penned && calm) { l.timer = 1.6f; l.sq = 1.3f; ears(S_BELL, .16f, 1.9f); burst(l.p + vec3{0, 1.3f * gx, 0}, PT_SPARK, 8, c4(GOLD), 2, .2f, .9f, 2); for (auto& o : lings) if (&o != &l && o.pen == l.pen && o.born <= 0 && !o.dead) o.sqv = -8, o.sq = .72f, o.timer = std::max(o.timer, 1.2f), o.yaw = atan2f(l.p.x - o.p.x, l.p.z - o.p.z); } } break; // everybody bows
        case PIRATELING: { look = false; if (trick(8, 1.6f) >= 0) { l.v.x = l.v.z = 0; l.sqv += sinf(time * 14) * 20 * dt; if (dp < 45 && R.f() < dt * 12) burst(l.p + vec3{0, .1f, 0}, PT_PETAL, 1, DUST, 2.4f, .12f, .7f, 7, false); break; } if (food >= 0) { glide(norm(items[size_t(food)].p - l.p), 6, 9); break; } vec3 d = l.p - home; d.y = 0; const float r0 = penned ? PEN_HALF - 2.f : 4, r_ = len(d); if (!penned && r_ > 9) glide(norm(home - l.p), 9.5f, 6); else { d = r_ > .1f ? d * (1 / r_) : vec3{1, 0, 0}; glide(norm(vec3{d.z, 0, -d.x} + d * clampf((r0 - r_) * .8f, -1, 1)), 4.6f, 6); } if (l.ground && fmodf(time * 2.4f + l.seed, 1.f) < dt * 2.4f) l.v.y = 2.4f, l.ground = false; break; }
        case WIZLING: hover_ = 1.05f; daily(1.6f, 3.8f, .8f); if (float t = trick(6, 1.3f); t >= 0) { look = false; l.yaw += dt * 9 * t; trail(26, {.72f, .50f, 1, .95f}, .16f, .9f, -1, PT_SPARK); } break;
        case KNIGHTLING: daily(1.2f, 2.8f, 1.2f); if (l.ground && R.f() < dt * .3f) trail(60, {1, 1, 1, 1}, .22f, .4f, 0, PT_SPARK); break;
        case NINJALING: if (calm && near_you && l.ground && l.timer <= 0) { const vec3 to = norm(wander()); l.yaw = atan2f(to.x, to.z); l.v = {to.x * 17, 2.2f, to.z * 17}; l.ground = false; l.timer = R.f(2.2f, 4.6f); burst(l.p + vec3{0, .4f, 0}, PT_SMOKE, 9, {.10f, .10f, .15f, .75f}, 2, .8f, .7f, -.2f, false); ears(S_JUMP, .2f, 2.2f); } else if (!calm || !near_you) daily(.5f, 1.2f, 1.6f); else if (l.ground) look = false; break;
        case CHEFLING: daily(1.4f, 3.2f, .9f); if (trick(5, 2) >= 0) { look = false; l.yaw += sinf(time * 8) * dt * 5; trail(5, {.95f, .92f, .88f, .5f}, .30f, 1.4f, -1.2f, PT_SMOKE); } break;
        case ASTROLING: hover_ = 1.5f + .7f * sinf(clock_ * .7f); daily(2, 4.4f, .9f); trail(9, {1, .62f, .18f, .85f}, .13f, .35f, 5); break;
        case ANGELING: hover_ = 1.5f; daily(1.6f, 3.6f, .9f); trail(3, {1, .96f, .70f, .9f}, .12f, 1.6f, .2f, PT_SPARK); break;
        case IMPLING: daily(.3f, 1, 1.2f); trail(4, {1, .32f, .08f, .9f}, .11f, .8f, -1.4f); if (l.act <= 0 && penned && calm) { l.act = R.f(6, 11); Ling* o_ = nullptr; float bd = 5; for (auto& o : lings) if (&o != &l && o.pen == l.pen && !o.dead && o.born <= 0 && o.sp != PEBBLING && dist2d(o.p, l.p) < bd) bd = dist2d(o.p, l.p), o_ = &o; if (o_ && !l.fresh) { hop(o_->p - l.p, 1.6f); if (!SP[o_->sp].floats) o_->v.y = 6, o_->ground = false; o_->sq = .7f; ears(S_CHIRP, .4f, 1.9f); burst(o_->p + vec3{0, .5f, 0}, PT_GLOW, 6, {1, .42f, .10f, .9f}, 2.4f, .14f, .5f, 3); } l.fresh = false; } break;
        case VIKLING: if (trick(26, 7) >= 0) { look = false; l.blink = .16f; wantFlat = .86f; l.v.x = l.v.z = 0; trail(.8f, {.80f, .80f, 1, .6f}, .15f, 1.8f, -.5f, PT_RING); } else daily(1.3f, 3.2f, 1); break;
        case BARDLING: daily(2, 4, .9f); if (calm && near_you) { look = false; const float b_ = fmodf(clock_ * 1.8f, 1.f); if (l.ground && b_ < dt * 1.8f) { l.v.y = 2.4f; l.ground = false; l.yaw += R.f(-.6f, .6f); } trail(2.4f, RAINBOW[R.i(6)], .15f, 1.5f, -1, PT_HEART); } break;
        case UNILING: daily(.9f, 2.2f, 1.2f); if (hypotf(l.v.x, l.v.z) > .8f) trail(24, RAINBOW[int(clock_ * 9) % 6], .17f, 1.1f, .2f); break;
        case CAKELING: daily(1.8f, 4, .8f); trail(3, {1, .72f, .24f, .9f}, .10f, .6f, -1.2f); if (trick(12, .25f) >= 0) { if (l.fresh) { l.fresh = false; l.sq = 1.5f; for (int c = 0; c < 6; c++) burst(l.p + vec3{0, gx, 0}, PT_PETAL, 4, RAINBOW[c], 5, .11f, 1.7f, 4, false); ears(S_HAPPY, .4f, 1.3f); } } else l.fresh = true; break;
        case DISCOLING: { look = false; hover_ = 1.9f + .25f * sinf(clock_ * 3.6f); if (calm && near_you) { glide(norm(home - l.p) * std::min(1.f, dist2d(home, l.p) * .4f), 1.6f, 3); l.yaw += dt * 2.6f; } else daily(.7f, 1.8f, 1.2f); trail(7, RAINBOW[int(clock_ * 2) % 6], .15f, .9f, 0, PT_SPARK); if (penned && fmodf(clock_ * 1.8f, 1.f) < dt * 1.8f) for (auto& o : lings) if (&o != &l && o.pen == l.pen && o.born <= 0 && o.ground && !SP[o.sp].floats && o.sp != PEBBLING && R.f() < .35f) o.v.y = 2.6f, o.ground = false, o.yaw += .5f; break; }
        case RAINBLING: { const float t = clock_ * .8f; if (food >= 0) daily(.4f, 1, 1.4f), hover_ = .8f; else fly_(home + vec3{cosf(t) * 5.2f, 0, sinf(t) * 5.2f}, 2.9f + .9f * sinf(t * 1.9f), 3); for (int c = 0; c < 6; c++) if (dp < 80 && R.f() < dt * 16) emit({l.p + vec3{0, (.25f + .13f * c) * gx, 0}, {0, 0, 0}, 1.5f, 1.5f, .15f, .05f, RAINBOW[5 - c], PT_GLOW, 0, 0, true}); break; }
        case ROSLING: daily(1.2f, 3.6f, 1); if (penned && l.startle <= 0 && food < 0 && fmodf(time + l.seed * 9, 9.f) < 1.6f) { l.yaw += dt * 9; look = false; if (l.ground) l.v.y = 2.6f, l.ground = false; if (R.f() < dt * 2.5f) burst(l.p + vec3{0, .9f, 0}, PT_HEART, 1, {.95f, .35f, .5f, .9f}, 1, .16f, 1.1f, -1, false); } break;
        case CONCHLING: if (dp < 4.5f && food < 0 && l.startle <= 0) { wantFlat = .52f; l.blink = .16f; look = false; } else daily(1.4f, 3.8f, 1); break;
        case AMETHLING:
            if (l.timer <= 0 && (l.ground || food >= 0) && (food >= 0 ? fd > 2 : l.startle > 0 || R.f() < .5f)) {
                vec3 q = food >= 0 ? items[size_t(food)].p : l.startle > 0 ? l.p + norm(vec3{l.p.x - p.x, 0, l.p.z - p.z}) * 5 : !penned && l.tame && dp > 5 ? p + norm(l.p - p) * 2.5f : l.p + norm(wander()) * R.f(2.5f, 4.5f + lv); if (penned) { float h = PEN_HALF - 1; q.x = home.x + clampf(q.x - home.x, -h, h); q.z = home.z + clampf(q.z - home.z, -h, h); } q.y = W.height(q.x, q.z);
                if (q.y > -.3f) { burst(l.p + vec3{0, .5f, 0}, PT_GLOW, 14, {.70f, .28f, 1, .9f}, 3, .22f, .5f); l.p = q; l.v = {0, 2, 0}; l.ground = false; l.sq = 1.5f; burst(q + vec3{0, .5f, 0}, PT_SPARK, 12, {.80f, .45f, 1, 1}, 3, .24f, .7f); if (dp < 30) sfx(S_ZAP, .16f * (1 - dp / 30), 2.f); } l.timer = R.f(1.5f, 3.6f);
            } else daily(1.4f, 3.2f, 1);
            break;
        case EMBLING: daily(.25f, .9f, .8f); if (dp < 45 && R.f() < dt * 3) burst(l.p + vec3{0, .8f, 0}, PT_GLOW, 1, {1, .42f, .08f, .9f}, .8f, .10f, .9f, -1.4f); break;
        case MOTHLING: if (asleep && food < 0 && l.startle <= 0) { hover_ = .08f; l.blink = .16f; look = false; if (dp < 30 && R.f() < dt * .6f) burst(l.p + vec3{.2f, .9f, 0}, PT_RING, 1, {.7f, .75f, 1, .5f}, .5f, .12f, 1.6f, -.5f); } else daily(1, 3, 1.1f); break;
        case NIMBLING: hover_ = l.tame && penned && food < 0 ? 2.1f : .8f; daily(1.6f, 3.6f, .8f); break;
        case BOINGLING:
            if (l.ground && l.timer <= 0) { if (food >= 0) hop(items[size_t(food)].p - l.p, 1.2f), l.timer = .3f; else { hop(!penned && dp > 5 ? p - l.p : wander(), !penned && dp > 5 ? 1.6f : .6f, 11.5f + 1.6f * lv + R.f(0, 1.5f)); l.timer = R.f(1.f, 2.2f); if (dp < 40) sfx(S_JUMP, .35f * (1 - dp / 40), 1.5f); } l.air = true; }
            break;
        case PEBBLING: look = false; l.v.x = l.v.z = 0; break;
        case GRUMPLING: {
            if (foe || atBoss || food >= 0 || l.startle > 0) { daily(.6f, 1.6f, 1.3f); break; }
            // Nobody to fight, so the neighbours will do. You will do too.
            if (l.act <= 0 && penned) { Ling* v_ = nullptr; float bd = 6; for (auto& o : lings) if (&o != &l && o.pen == l.pen && !o.dead && o.born <= 0) { float d = dist2d(o.p, l.p); if (d < bd) bd = d, v_ = &o; } bool you = dp < bd && dp < 5 && panel == PANEL_NONE; vec3 q = you ? p : v_ ? v_->p : l.p; float m = gx + (you ? .55f : v_ ? v_->size() * .75f : 0) + .25f;
                if (you || v_) { vec3 k = q - l.p; k.y = 0; float d = len(k); k = norm(k); if (d > m) { if (l.ground && l.timer <= 0) hop(k, 2.3f), l.timer = .25f; } else {
                    l.act = R.f(4, 9); l.v = k * -4 + vec3{0, 3.5f, 0}; l.ground = false; burst(q + vec3{0, .5f, 0}, PT_SPARK, 9, {1, .45f, .3f, 1}, 4, .2f, .5f, 4); sfx(S_HIT, .5f * sat(1 - dp / 35), .8f);
                    if (you) { v += k * 9 + vec3{0, 4.5f, 0}; ground = false; quake(.3f); if (hp > 20) hp -= 4, hurt = std::max(hurt, .5f); say("The Grumpling is in a mood"); } else if (v_->sp != PEBBLING) { v_->v = k * 7 + vec3{0, 4, 0}; v_->ground = false; v_->sq = .7f; v_->timer = .6f; } } break; } }
            daily(.5f, 1.4f, 1.3f); break; }
        case ZOOMLING: {
            look = false; float sp = 7.5f + 1.6f * lv; if (food >= 0) glide(norm(items[size_t(food)].p - l.p), sp, 9); else { vec3 c = home, d = l.p - c; d.y = 0; float r0 = penned ? PEN_HALF - 1.7f : 4.f, r_ = len(d); if (!penned && r_ > 9) glide(norm(c - l.p), 9.5f, 6); else { d = r_ > .1f ? d * (1 / r_) : vec3{1, 0, 0}; glide(norm(vec3{-d.z, 0, d.x} + d * clampf((r0 - r_) * .8f, -1, 1)), sp, 7); } }
            if (l.ground && fmodf(time * 3 + l.seed, 1.f) < dt * 3) l.v.y = 1.6f, l.ground = false; if (dp < 45 && l.ground && R.f() < dt * 14) burst(l.p + vec3{0, .1f, 0}, PT_SMOKE, 1, DUST, .8f, .45f, .6f, -.3f, false); break; }
        case ZAPLING: hover_ = 1.2f; daily(.7f, 2, 1.2f); if (dp < 45 && R.f() < dt * 2.2f) burst(l.p + vec3{0, .7f, 0}, PT_STREAK, 1, {1, .92f, .35f, .9f}, 1.5f, .32f, .16f); break;
        case LUMLING: hover_ = 1.15f; daily(1.4f, 3.4f, .8f); break;
        case COMETLING: {
            look = false; if (food >= 0) { hover_ = std::max(.2f, items[size_t(food)].p.y - W.height(l.p.x, l.p.z)); glide(norm(vec3{items[size_t(food)].p.x - l.p.x, 0, items[size_t(food)].p.z - l.p.z}), 7, 7); }
            else { float t = time * .9f + l.seed * 20; vec3 q = home + vec3{cosf(t) * (penned ? 5.f : 4.f), 0, sinf(t * 2) * 2.6f}; vec3 k = q - l.p; k.y = 0; hover_ = 3.f + .9f * sinf(t * 1.7f); glide(k, 2.6f, 6); }
            if (dp < 80 && R.f() < dt * 26) { vec4 c = R.f() < .5f ? vec4{1, .62f, .95f, .8f} : vec4{.6f, .75f, 1, .8f}; emit({l.p + vec3{R.f(-.2f, .2f), .4f + R.f(-.2f, .2f), R.f(-.2f, .2f)}, l.v * -.1f, .9f, .9f, .24f, .02f, c, R.f() < .3f ? PT_SPARK : PT_GLOW, 0, 0, true}); } break; }
        case PUFFLING: {
            bool near_ = dp < 4 && food < 0; if (near_) wantGrow = 1.75f + .12f * lv, l.v.x *= 1 - damp(6, dt), l.v.z *= 1 - damp(6, dt); else daily(1.3f, 3.4f, 1);
            float top = l.p.y + gx * .85f; if (l.tame && dp < gx * .8f + .35f && p.y > l.p.y + gx * .35f && p.y < top + .5f && v.y < 0) { v.y = power; ground = false; fallV = 0; l.sq = .5f; sfx(S_JUMP, .8f, .7f); sfx(S_POP, .6f, .6f); burst(l.p + vec3{0, gx, 0}, PT_RING, 3, {.7f, .95f, 1, .7f}, 2, .7f, .6f); } break; }
        case MIMLING:
            if (food >= 0 || l.startle > 0 || dp > 18) daily(1.4f, 3.4f, 1); else { look = ps < .6f; if (ps > .6f) { glide(pf, std::min(ps, 7.f), 9); if (l.ground && l.timer <= 0) l.v.y = 2.2f, l.ground = false, l.timer = .3f; } if (!ground && v.y > 5 && l.ground) l.v.y = 7, l.ground = false, l.sqv = 5; } break;
        case DIGLING:
            if (l.under > 0) { l.under -= dt; wantFlat = .04f; look = false; l.v.x = l.v.z = 0; if (R.f() < dt * 14) burst(l.p + vec3{0, .1f, 0}, PT_PETAL, 2, DUST, 2.2f, .12f, .7f, 7, false);
                if (l.under <= 0) { if (l.dig) { l.dig = false; l.under = .8f; vec3 q = penned ? home + vec3{R.f(-5, 5), 0, R.f(-5, 5)} : l.p + vec3{R.f(-4, 4), 0, R.f(-4, 4)}; q.y = W.height(q.x, q.z); if (q.y > -.2f) l.p = q; } else { l.v.y = 5.5f; l.ground = false; l.flat = .3f; burst(l.p + vec3{0, .2f, 0}, PT_PETAL, 18, DUST, 4, .15f, .9f, 8, false); if (dp < 40) sfx(S_POP, .5f * (1 - dp / 40), .7f); if (l.tame && penned) { earn(int(power)); popup(l.p + vec3{0, 1.5f, 0}, "+" + std::to_string(int(power)), c4(GOLD)); if (dp < 40) sfx(S_COIN, .4f * (1 - dp / 40)); } } } }
            else if (l.act <= 0 && l.ground && food < 0) { if (l.fresh) l.fresh = false, l.act = R.f(4, 16); else l.under = .7f, l.dig = true, l.act = R.f(20, 30); } else daily(1.2f, 3, 1); break;
        case SNOWLING: daily(1.6f, 4, 1); if (l.ground && hypotf(l.v.x, l.v.z) < .4f && fmodf(time + l.seed * 13, 11.f) < 1.2f && food < 0) { l.yaw += dt * 6; look = false; } if (dp < 40 && R.f() < dt * 4) burst(l.p + vec3{0, 1.1f * gx, 0}, PT_GLOW, 1, {.85f, .94f, 1, .8f}, .7f, .06f, 1.3f, .6f, false); break;
        case PENGLING: { bool slide = l.ground && l.fresh == false && l.act > 0 && l.act < 1.1f; if (slide) { look = false; wantFlat = .55f; glide(vec3{sinf(l.yaw), 0, cosf(l.yaw)}, 6.5f, 8); if (dp < 45 && R.f() < dt * 20) burst(l.p + vec3{0, .1f, 0}, PT_GLOW, 1, {.8f, .92f, 1, .8f}, 1, .09f, .5f, 3, false); } else { daily(1, 2.6f, 1); if (l.act <= 0) l.fresh = false, l.act = R.f(3, 7); } break; }
        case CACTLING: if (!night && food < 0 && l.startle <= 0 && (penned || dp < 5)) { look = false; l.yaw += .25f * dt * sinf(time * .7f + l.seed * 9); if (l.timer <= 0) l.timer = R.f(3, 6), l.sqv = 3; } else daily(1.4f, 4, .8f); if (dp < gx * .72f + .45f && fabsf(p.y - l.p.y) < 1 && l.sucked <= 0 && iframes <= 0 && hp > 12) { iframes = .6f; hp -= 3; hurt = std::max(hurt, .4f); vec3 k = p - l.p; k.y = 0; v += norm(k) * 5; say("Ouch. Cactlings do not like hugs"); sfx(S_HIT, .5f, 1.4f); } break;
        case SCARABLING: daily(.9f, 2.6f, 1.1f); if (dp < 40 && R.f() < dt * 1.2f) burst(l.p + vec3{0, 1.1f * gx, 0}, PT_SPARK, 1, {1, .82f, .30f, 1}, .4f, .2f, .6f); break;
        case PETALING: daily(1.2f, 3.2f, 1); if (l.startle <= 0 && food < 0 && fmodf(time + l.seed * 11, 7.f) < 2) { l.yaw += dt * 11; look = false; if (l.ground) l.v.y = 1.8f, l.ground = false; if (dp < 45 && R.f() < dt * 7) burst(l.p + vec3{0, .9f * gx, 0}, PT_PETAL, 1, {1, .62f, .74f, 1}, 1.6f, .11f, 1.5f, 1, false); } break;
        case BUZZLING: hover_ = 1.1f + .35f * sinf(time * 3 + l.seed * 9); if (food >= 0 || l.startle > 0 || (!penned && dp > 6)) daily(.4f, 1, 1.3f); else { look = false; if (l.timer <= 0) { vec3 to = norm(wander()); l.v.x = to.x * 6; l.v.z = to.z * 6; l.timer = R.f(.35f, .9f); } if (hypotf(l.v.x, l.v.z) > .5f) l.yaw += wrapAngle(atan2f(l.v.x, l.v.z) - l.yaw) * damp(12, dt); } break;
        case CROAKLING: if (l.ground && l.timer <= 0) { vec3 to = food >= 0 ? items[size_t(food)].p - l.p : l.startle > 0 ? l.p - p : !penned && l.tame && dp > 4 ? p - l.p : wander(); hop(to, food >= 0 && fd < 3 ? .9f : 2.f, food >= 0 && fd < 3 ? 3.4f : 7.f); l.timer = food >= 0 || dp > 8 ? R.f(.8f, 1.3f) : R.f(2, 4.5f); if (dp < 30 && R.f() < .5f) sfx(S_CHIRP, .3f * (1 - dp / 30), .45f); } break;
        case BOGLING: { float t = fmodf(time * .5f + l.seed * 6, 6.f); if (t < 1.6f && food < 0 && l.startle <= 0 && l.ground) { wantFlat = .38f; wantGrow *= 1.15f; look = false; l.v.x = l.v.z = 0; if (dp < 30 && R.f() < dt * 2) burst(l.p + vec3{R.f(-.3f, .3f), .25f, R.f(-.3f, .3f)}, PT_RING, 1, {.55f, .42f, .22f, .8f}, .3f, .14f, .7f); } else daily(1.6f, 4, .75f); break; }
        case SNOOZLING: if (food >= 0 || l.startle > 0 || (!penned && dp > 5)) daily(.5f, 1.2f, .8f); else { look = false; l.blink = .16f; l.sq += .10f * sinf(time * 1.5f + l.seed * 9) * dt * 6; if (dp < 35 && R.f() < dt * .8f) burst(l.p + vec3{.3f, 1.1f * gx, 0}, PT_RING, 1, {.80f, .80f, 1, .6f}, .4f, .15f, 1.8f, -.5f, false); } break;
        case COGLING: daily(.7f, 1.5f, .9f); if (l.ground && food < 0) { look = false; if (fmodf(time * 2 + l.seed * 5, 1.f) < dt * 2) l.yaw += (hashf(int(time * 2), int(l.seed * 99)) - .5f) * 1.4f, l.sqv += 2; } break;
        case DRAKELING: daily(1, 2.8f, 1.2f); break;
        default: daily(1.2f, 3.6f, 1); break;
        }
        if (look && l.ground && !flies && dp < 9 && food < 0 && l.startle <= 0 && l.timer > 0) l.yaw += wrapAngle(atan2f(p.x - l.p.x, p.z - l.p.z) - l.yaw) * damp(3, dt);
        l.grow = mix(l.grow, wantGrow, damp(7, dt)); l.flat = mix(l.flat, wantFlat, damp(9, dt));

        // ---- Physics
        const bool slides = l.sp == PIRATELING || l.sp == NINJALING || l.sp == HEDGELING || l.sp == PANDALING || l.sp == BOLTLING || l.sp == ZOOMLING || l.sp == MIMLING || (l.sp == PENGLING && l.flat < .8f); float gy = std::max(W.height(l.p.x, l.p.z), -.35f);
        if (flies && l.sucked <= 0) { float t = gy + hover_ + (asleep ? .02f : .25f) * sinf(time * 1.6f + l.seed * 20); l.v.y = mix(l.v.y, clampf((t - l.p.y) * 2.5f, -5, 4), damp(3, dt)); float k = damp(.9f, dt); l.v.x -= l.v.x * k; l.v.z -= l.v.z * k; }
        else if (l.sucked <= 0) l.v.y -= 15 * dt;
        l.p += l.v * dt; collide(l.p, sz * .6f, l.p.y); gy = std::max(W.height(l.p.x, l.p.z), -.35f);
        if (l.p.y <= gy) {
            if (l.v.y < -2) l.sqv = std::max(l.v.y * .9f, -9.f); l.p.y = gy; l.v.y = 0; l.ground = true; if (!flies) { float k = damp(slides ? 2.f : 9.f, dt); l.v.x -= l.v.x * k; l.v.z -= l.v.z * k; }
            if (l.air) { l.air = false; burst(l.p + vec3{0, .1f, 0}, PT_SMOKE, 5, DUST, 2, .5f, .6f, 0, false); if ((l.sp == REXLING || l.sp == YETILING) && dp < 14) quake(.10f * (1 - dp / 14)), ears(S_LAND, .4f, .7f); if (G == BOINGLING && penned && l.hunger < .95f && pm.rubies < 14 && R.f() < power / 100) { dropRuby(*this, l.sp, l.p + vec3{0, .7f, 0}); popup(l.p + vec3{0, 1.6f, 0}, "Lucky!", {.7f, 1, .4f, 1}); } }
        } else if (l.p.y > gy + .08f) l.ground = false;
        l.sqv += (1 - l.sq) * 210 * dt; l.sqv -= l.sqv * damp(11, dt); l.sq = clampf(l.sq + l.sqv * dt, .5f, 1.6f);
        // ---- Pen walls
        if (l.sucked <= 0) {
            if (!penned) { for (int i = 0; i < PLOTS; i++) if (isPen(plot[i].type)) { vec3 c = W.plot[i].c; float dx = l.p.x - c.x, dz = l.p.z - c.z; if (fabsf(dx) < PEN_HALF && fabsf(dz) < PEN_HALF) { if (l.tame && plot[i].type != P_TANK && penCount(i) < penCap(i)) { l.pen = i; tot.penned++; sfx(S_HAPPY, .5f); } else { if (fabsf(dx) > fabsf(dz)) l.p.x = c.x + (dx < 0 ? -1 : 1) * (PEN_HALF + .3f); else l.p.z = c.z + (dz < 0 ? -1 : 1) * (PEN_HALF + .3f); if (l.tame && hintT <= 0 && dp < 25) say(plot[i].type == P_TANK ? std::string("A ") + S.name + " cannot swim. It needs a normal pen" : "This pen is full"); } } } }
            else { vec3 c = home; float h = PEN_HALF - gx * .75f; if (fabsf(l.p.x - c.x) > h) l.p.x = c.x + clampf(l.p.x - c.x, -h, h), l.v.x *= -.5f; if (fabsf(l.p.z - c.z) > h) l.p.z = c.z + clampf(l.p.z - c.z, -h, h), l.v.z *= -.5f; if (!flies && l.sp != BOINGLING && l.sp != MONKLING && l.p.y > c.y + 3) l.p.y = c.y + 3, l.v.y = 0; }
        } else if (penned) { vec3 c = home; if (fabsf(l.p.x - c.x) > PEN_HALF || fabsf(l.p.z - c.z) > PEN_HALF) l.pen = -1; }
        for (size_t b = a + 1; b < lings.size(); b++) { Ling& o = lings[b]; float dx = o.p.x - l.p.x, dz = o.p.z - l.p.z, m = (gx + o.size() * o.grow) * .58f; if (o.dead || fabsf(dx) > m || fabsf(dz) > m || fabsf(o.p.y - l.p.y) > .9f) continue; float d = hypotf(dx, dz); if (d < m && d > 1e-3f) { float k = (m - d) / d * damp(14, dt), wa = l.sp == PEBBLING ? 0.f : o.sp == PEBBLING ? 1.f : .5f; l.p.x -= dx * k * wa; l.p.z -= dz * k * wa; o.p.x += dx * k * (1 - wa); o.p.z += dz * k * (1 - wa); } }
    }
    std::erase_if(lings, [](const Ling& l) { return l.dead; });
    each([&](Player& who_) {
    if (who_.heal > 0 && !who_.dead()) who_.hp = std::min(maxHp(), who_.hp + std::min(who_.heal, 18.f) * dt);
    // Keep the area around every player populated with wild creatures.
    const vec3 p = who_.p; who_.spawnT -= dt;
    if (who_.spawnT <= 0) {
        who_.spawnT = .4f; if (W.height(p.x, p.z) < -4) settleSea(who_); int wild = 0; for (auto& l : lings) wild += !l.tame && dist2d(l.p, p) < 120;
        for (int t = 0; t < 6 && wild < 13; t++) {
            float an = R.f(0, TAU), d = R.f(time < 2 ? 14.f : 38.f, 100); vec3 q{p.x + cosf(an) * d, 0, p.z + sinf(an) * d}; if (fabsf(q.x) > HALF_WORLD - 28 || fabsf(q.z) > HALF_WORLD - 28 || atRanch(q.x, q.z, 10)) continue;
            q.y = W.height(q.x, q.z); if (q.y < .8f) continue; int b = W.biome(q.x, q.z), s = -1, c = 0; for (int i = 0; i < SPECIES; i++) if (SP[i].wild && !isSea(i) && SP[i].biome == b && R.i(++c) == 0) s = i; if (s < 0) continue;
            bool bad = dist2d(q, W.arena[b]) < 30; for (auto& k : W.pools) bad = bad || hypotf(k.x - q.x, k.z - q.z) < k.r + 2; if (bad) continue;
            int grp = 1 + R.i(3); for (int g = 0; g < grp; g++) { Ling l; l.sp = s; l.p = q + vec3{R.f(-2.5f, 2.5f), 0, R.f(-2.5f, 2.5f)}; l.p.y = W.height(l.p.x, l.p.z); l.yaw = R.f(0, TAU); l.seed = R.f(); l.timer = R.f(0, 2); lings.push_back(l); wild++; }
        }
    } });
}
