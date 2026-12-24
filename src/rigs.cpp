// Bodies with joints. Every monster and boss is a skeleton of separate parts that bend at the knee, the elbow, the neck and the jaw, and every land has its own build.
#include "util.h"
#include "builder.h"
#include "lands.h"
#include "rigs.h"
#include <algorithm>
#include <unordered_map>
namespace {
enum Plan { UPRIGHT, ROBE, BEAST, SERPENT }; enum Horns { H_NONE, H_BULL, H_BACK, H_ANTLERS, H_SPIKES };
struct Build { Plan plan; float bulk = 1, leg = .42f, arm = .62f, neck = .10f, head = .36f, snout = 1; bool beastHead = true; Horns horns = H_NONE; int arms = 1, tail = 0; float wings = 0, stoop = .1f; };
const Build BUILD[BIOMES] = {
    {UPRIGHT, 1.12f, .34f, .82f, .06f, .38f, 1, true, H_BULL, 1, 0, 0, .28f}, // Mossmere: a hunched brute
    {UPRIGHT, 1.30f, .32f, .66f, .02f, .42f, .8f, false, H_NONE, 1, 4, 0, .12f}, // the shore: broad and heavy
    {ROBE, .74f, .50f, .70f, .16f, .32f, .8f, false, H_SPIKES, 1, 0, 0, 0}, // the reach: a queen in a gown
    {UPRIGHT, 1.18f, .40f, .68f, .08f, .36f, 1.1f, true, H_BULL, 1, 6, 0, .16f}, // the steps: horns and a tail
    {ROBE, .80f, .52f, .92f, .18f, .34f, .9f, false, H_BACK, 2, 0, 0, .18f}, // the hollow: too many arms
    {ROBE, .82f, .54f, .62f, .16f, .32f, 1.2f, true, H_SPIKES, 1, 0, 1.0f, 0}, // Highfell: wings
    {BEAST, 1.10f, .46f, 0, .14f, .42f, 1.05f, true, H_NONE, 0, 4, 0, 0}, // Frostmere: a wolf of ice
    {SERPENT, 1.25f, 0, 0, 0, .54f, .9f, true, H_NONE, 0, 0, 0, 0}, // the dunes: a worm
    {ROBE, .72f, .48f, .72f, .16f, .32f, .8f, false, H_BACK, 1, 0, 0, 0}, // the vale: a duchess
    {UPRIGHT, 1.42f, .26f, .60f, .0f, .48f, .8f, false, H_NONE, 1, 0, 0, .10f}, // the fen: squat like a toad
    {ROBE, .86f, .48f, .78f, .14f, .34f, .8f, false, H_SPIKES, 3, 0, 0, .06f}, // the shallows: arms like an octopus
    {UPRIGHT, 1.48f, .24f, .54f, .02f, .44f, .7f, false, H_NONE, 1, 0, 0, 0}, // the hills: round as a sweet
    {BEAST, 1.05f, .50f, 0, .16f, .44f, 1, true, H_NONE, 0, 5, 0, 0}, // the savanna: a lion
    {UPRIGHT, 1.22f, .32f, .96f, .04f, .40f, .9f, true, H_NONE, 1, 0, 0, .34f}, // the jungle: an ape that walks on its knuckles
    {BEAST, .96f, .54f, 0, .18f, .52f, 1.3f, true, H_BACK, 0, 6, 0, 0}, // the boneyard: mostly jaw
    {BEAST, 1.02f, .50f, 0, .34f, .40f, 1.35f, true, H_BACK, 0, 8, 1.35f, 0}, // the maw: a dragon
    {ROBE, .78f, .56f, .80f, .18f, .34f, .8f, false, H_SPIKES, 2, 0, 0, 0}, // the crater
    {ROBE, .84f, .56f, .66f, .18f, .34f, 1, true, H_ANTLERS, 1, 0, .8f, 0}, // the wastes: antlers and wings of light
    {UPRIGHT, .72f, .56f, .92f, .12f, .44f, .7f, false, H_NONE, 1, 0, 0, .30f}, // Hollowgourd: thin and bent
    {UPRIGHT, 1.20f, .38f, .66f, .04f, .36f, .7f, false, H_SPIKES, 1, 0, 0, 0}, // the works
    {BEAST, .88f, .62f, 0, .30f, .36f, 1.1f, true, H_ANTLERS, 0, 2, 0, 0}, // the wood: a stag
    {SERPENT, .82f, 0, 0, 0, .44f, 1.35f, true, H_BACK, 0, 0, 0, 0}, // the bamboo: a long serpent
    {ROBE, .68f, .56f, .74f, .20f, .32f, .8f, false, H_SPIKES, 1, 0, 1.1f, 0}, // the flats
    {UPRIGHT, 1.10f, .46f, .80f, .10f, .38f, 1.1f, true, H_BULL, 2, 7, 1.2f, .12f}}; // the heart: something of everything

struct Frame { vec3 o, x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1};
    vec3 dir(vec3 l) const { return x * l.x + y * l.y + z * l.z; } vec3 at(vec3 l) const { return o + dir(l); }
    Frame turn(float yaw, float pitch = 0, float roll = 0) const { const mat4 m = rotY(yaw) * rotX(pitch) * rotZ(roll); return {o, dir({m.m[0], m.m[1], m.m[2]}), dir({m.m[4], m.m[5], m.m[6]}), dir({m.m[8], m.m[9], m.m[10]})}; }
    Frame to(vec3 l) const { Frame f = *this; f.o = at(l); return f; } };
struct Pen { Scene& s; vec3 tint; float extra;
    void part(int mesh, const Frame& f, vec3 size, vec3 c, float ex) const { float yaw, roll; const float sp = clampf(-f.z.y, -1, 1), pitch = asinf(sp); if (fabsf(sp) > .9995f) yaw = atan2f(-f.x.z, f.x.x), roll = 0; else yaw = atan2f(f.z.x, f.z.z), roll = atan2f(f.x.y, f.y.y);
        const float a = floorf(clampf((pitch / PI + .5f) * 4095 + .5f, 0, 4095)), b = clampf(roll / TAU + .5f, 0, .999f); s.add(mesh, f.o, yaw, size, c, ex, -(1 + a + b)); }
    void part(int mesh, const Frame& f, vec3 size) const { part(mesh, f, size, tint, extra); }
    void bone(int mesh, vec3 a, vec3 b, float w, vec3 front, vec3 c) const { Frame f; f.o = a; f.y = b - a; const float l = std::max(.001f, len(f.y)); f.y *= 1 / l; f.x = cross(f.y, front); if (len(f.x) < .05f) f.x = cross(f.y, vec3{.3f, 1, .2f}); f.x = norm(f.x); f.z = cross(f.x, f.y); part(mesh, f, {w, l, w}, c, extra); }
    // An arm or a leg: from a to b, bending towards pole. Gives back where it really ends and the way its end points.
    vec3 limb(vec3 a, vec3 b, float l1, float l2, vec3 pole, float w, vec3 front, vec3 c, vec3& along) const { vec3 d = b - a; float l = std::max(.001f, len(d)); d *= 1 / l; l = clampf(l, fabsf(l1 - l2) + .01f, (l1 + l2) * .995f); b = a + d * l; const float x = (l1 * l1 - l2 * l2 + l * l) / (2 * l), h = sqrtf(std::max(0.f, l1 * l1 - x * x)); vec3 u = pole - d * dot(pole, d); u = len(u) > .01f ? norm(u) : vec3{0, 0, 1}; const vec3 mid = a + d * x + u * h; bone(ME_RG_LIMB, a, mid, w, front, c); bone(ME_RG_LIMB, mid, b, w * .80f, front, c); along = norm(b - mid); return b; } };
Frame facing(vec3 o, float yaw) { Frame f; f.o = o; return f.turn(yaw); }
Frame along(vec3 o, vec3 y, vec3 front) { Frame f; f.o = o; f.y = norm(y); f.x = cross(f.y, front); if (len(f.x) < .05f) f.x = cross(f.y, vec3{.3f, 1, .2f}); f.x = norm(f.x); f.z = cross(f.x, f.y); return f; }

// What the body is doing right now. Each value follows its goal softly, so nothing ever snaps into place.
struct Pose { vec3 last; float seen = -9, walk = 0, speed = 0, phase = 0, lookYaw = 0, lookPitch = 0, jaw = 0, rear = 0, crouch = 0, up = 0, front = 0, wide = 0, lean = 0, flinch = 0, wake = 0, air = 0, side = 0, born = 0, blink = 0; };
struct Goal { float jaw = 0, rear = 0, crouch = 0, up = 0, front = 0, wide = 0, lean = 0, speed = 9, wake = 1; };
std::unordered_map<uint32_t, Pose> poses; float swept = 0;
Pose& follow(uint32_t id, vec3 p, float yaw, float time, const Goal& G, vec3 look, float size, bool hurt, bool air) {
    if (time - swept > 20 || time < swept) { swept = time; std::erase_if(poses, [&](const auto& q) { return time - q.second.seen > 5 || q.second.seen > time; }); }
    Pose& P = poses[id]; if (P.seen < 0 || time - P.seen > 1 || time < P.seen) { P = Pose(); P.last = p; P.seen = time; P.wake = G.wake; P.born = time; } const float dt = clampf(time - P.seen, 0, .1f); P.seen = time; if (dt <= 0) return P;
    const vec3 go = p - P.last; P.last = p; const float flat = hypotf(go.x, go.z); const vec3 f = yawDir(yaw), r{f.z, 0, -f.x}; const float v = std::min(40.f, flat / dt); P.speed = mix(P.speed, v, damp(9, dt)); const float ahead = dot(go, f); if (!air && flat < 3) P.phase += (ahead < -.001f ? -1 : 1) * flat / (size * 1.15f); P.side = mix(P.side, clampf(dot(go, r) / std::max(dt, .001f) / 6, -1, 1), damp(6, dt)); P.walk = mix(P.walk, air ? 0.f : sat(P.speed / (size * .8f)), damp(10, dt)); P.air = mix(P.air, air ? 1.f : 0.f, damp(14, dt));
    const float k = damp(G.speed, dt); P.jaw = mix(P.jaw, G.jaw, damp(16, dt)); P.rear = mix(P.rear, G.rear, k); P.crouch = mix(P.crouch, G.crouch, k); P.up = mix(P.up, G.up, k); P.front = mix(P.front, G.front, damp(G.speed * 1.5f, dt)); P.wide = mix(P.wide, G.wide, k); P.lean = mix(P.lean, G.lean, k); P.wake = mix(P.wake, G.wake, damp(1.6f, dt)); P.flinch = mix(P.flinch, hurt ? 1.f : 0.f, damp(hurt ? 30.f : 7.f, dt));
    const vec3 q = look - (p + vec3{0, size * 1.2f, 0}); const float turn_ = clampf(wrapAngle(atan2f(q.x, q.z) - yaw), -1.15f, 1.15f); P.lookYaw = mix(P.lookYaw, turn_ * P.wake, damp(7, dt)); P.lookPitch = mix(P.lookPitch, clampf(-atan2f(q.y, hypotf(q.x, q.z)), -.95f, .75f) * P.wake, damp(7, dt)); return P;
}
float soil(float x, float z, float y, float reach) { const float h = g_world.height(x, z); return fabsf(h - y) < reach ? h : y; }

void drawHead(const Pen& K, const Build& B, const Pose& P, vec3 at, float yaw, float u, float time, vec3 limbs, vec3 eyes, const Ornament& O, bool crown, float extraPitch) { // skull, jaw, eyes, teeth, horns and whatever its land put on it
    const float h = B.head * u; Frame f = facing(at, yaw + P.lookYaw + .07f * sinf(time * .9f + yaw)).turn(0, P.lookPitch * .8f + extraPitch - .30f * P.jaw * .6f + .10f * P.flinch + .03f * sinf(time * 1.7f), .06f * sinf(time * .7f) + .25f * P.flinch); const float z = B.beastHead ? B.snout : 1.f; const int mesh = B.beastHead ? ME_RG_BEASTHEAD : ME_RG_ROUNDHEAD; K.part(mesh, f, {h, h, h * z});
    const Frame j = f.to({0, h * (B.beastHead ? .22f : .20f), h * .10f * z}).turn(0, .06f + .62f * P.jaw); K.part(ME_RG_JAW, j, {h * (B.beastHead ? .92f : 1.10f), h, h * z * (B.beastHead ? 1.f : .54f)}, limbs, K.extra); const float mouth = B.beastHead ? 1.f : .54f; const vec3 bone_{.92f, .86f, .70f};
    K.part(ME_RG_TEETH, j.to({0, h * .055f, 0}), {h * (B.beastHead ? .86f : 1.02f), h * .9f, h * z * mouth}, bone_, 0); K.part(ME_RG_TEETH, f.to({0, h * (B.beastHead ? .335f : .315f), h * .13f * z}).turn(0, 0, PI), {h * (B.beastHead ? .86f : 1.02f), h, h * z * mouth}, bone_, 0);
    const float blink = fmodf(time + yaw * 0 + B.head * 9, 4.3f) < .12f ? .12f : 1.f; K.part(ME_RG_EYES, f.to(B.beastHead ? vec3{0, h * .66f, h * .47f * z} : vec3{0, h * .62f, h * .50f}), {h, h * blink * (1 + .25f * P.jaw), h}, eyes, 0);
    if (B.horns == H_BULL || B.horns == H_BACK) for (float e : {-1.f, 1.f}) K.part(ME_RG_HORN, f.to({e * h * .40f, h * .84f, 0}).turn(e * (B.horns == H_BULL ? 1.35f : 2.75f), B.horns == H_BULL ? .55f : .85f, 0), {h * .8f, h * (B.horns == H_BULL ? .95f : 1.25f), h * .8f}, bone_ * .8f, 0);
    if (B.horns == H_ANTLERS) for (float e : {-1.f, 1.f}) K.part(ME_RG_ANTLER, f.to({e * h * .26f, h * .92f, -h * .05f}).turn(e < 0 ? PI : 0.f), {h * 1.35f, h * 1.35f, h * 1.35f}, bone_ * .75f, 0);
    if (B.horns == H_SPIKES) for (int i = -2; i <= 2; i++) K.part(ME_RG_HORN, f.to({i * h * .20f, h * (1.02f - .05f * i * i), -h * .05f}).turn(0, -.15f, -i * .24f), {h * .42f, h * (.72f - .10f * abs(i)), h * .42f}, bright(O.col) * .8f, 0);
    const float os = O.size * h * (crown ? 2.0f : 1.7f); K.part(O.mesh, f.to({0, h * 1.02f, -h * .08f}), {os, os, os}, O.col, 0); if (crown) K.part(ME_BOSS_CROWN, f.to({0, h * 1.02f, -h * .06f}).turn(time * .3f), {h * 1.35f, h * 1.35f, h * 1.35f}, {1, 1, 1}, 0);
}
void drawWings(const Pen& K, const Build& B, const Pose& P, const Frame& back, float u, float time, vec3 c) { if (B.wings <= 0) return; const float flap = sinf(time * (P.air > .4f ? 9.f : 2.2f)) * mix(.10f, .75f, P.air), open = std::max({.25f, P.air, P.wide, P.up, P.rear}), L = B.wings * u * .62f;
    for (float e : {-1.f, 1.f}) { const Frame in = back.turn(e * mix(1.0f, .15f, open), 0, e * (mix(.95f, .35f, open) + flap)); K.part(ME_RG_WING, in.turn(e < 0 ? PI : 0.f), {L, L, L}, c, K.extra); const Frame out = in.to({e * L, 0, 0}).turn(e * mix(.9f, .1f, open), 0, e * (mix(-1.5f, -.25f, open) + flap * .8f)); K.part(ME_RG_WINGTIP, out.turn(e < 0 ? PI : 0.f), {L * 1.15f, L, L}, c, K.extra); } }
void drawTail(const Pen& K, int n, vec3 at, vec3 back, float u, float w, float time, float swing, vec3 c, float floor_) { vec3 q = at; const vec3 side{back.z, 0, -back.x}; for (int i = 0; i < n; i++) { const float t = float(i + 1) / n; const vec3 d = norm(back * (1 - .1f * t) + side * (sinf(time * 2.1f - i * .75f) * (.25f + swing) * (.4f + t)) + vec3{0, -.45f + .85f * t, 0}); vec3 e = q + d * (u * .20f); e.y = std::max(e.y, floor_ + u * .05f); K.bone(ME_RG_LIMB, q, e, w * (1 - .72f * t) * 1.1f, {0, 1, .1f}, c); q = e; } K.bone(ME_RG_HORN, q, q + norm(back + vec3{0, .5f, 0}) * (u * .2f), w * .55f, {0, 1, 0}, vec3{.8f, .74f, .6f}); }

void drawBody(Scene& s, const Build& B, const Ornament& O, const Pose& P, vec3 p, float yaw, float u, float sq, float time, vec3 col, vec3 dark, vec3 eyes, float extra, bool big) {
    const Pen K{s, col, extra}; const vec3 limbs = mix(col, dark, .40f); Frame R = facing(p, yaw); const float breath = .5f + .5f * sinf(time * 1.9f + yaw), wide = u / sqrtf(sq), tall = u * sq; const float cyc = P.phase; const vec3 down = R.z * -1.f;
    auto step = [&](float ph, float x, float z, float stride, float lift) { // where a foot is: on the ground while the body passes over it, then quickly forward again
        float t = ph - floorf(ph), a, l = 0; if (t < .6f) a = 1 - 2 * t / .6f; else { a = -1 + 2 * (t - .6f) / .4f; l = sinf((t - .6f) / .4f * PI); } vec3 q = R.at({x + P.side * a * stride * .5f * P.walk, 0, z + a * stride * P.walk}); q.y = soil(q.x, q.z, p.y, u * .5f) * (1 - P.air) + (p.y - u * .04f) * P.air + l * lift * P.walk; return q; };
    auto foot = [&](vec3 q, float w) { K.part(ME_RG_FOOT, facing(q, yaw).turn(0, .5f * P.air), {w, w, w}, limbs, extra); };
    if (B.plan == SERPENT) {
        const int n = big ? 13 : 9; const float w = .40f * B.bulk * wide, H = tall * (.78f + .42f * P.rear + .22f * P.up - .30f * P.crouch), F = u * (.18f + .75f * P.front + .30f * P.lean - .25f * P.rear); std::vector<vec3> q; const int neck = 4; const float sway = sinf(time * 1.3f) * .10f;
        for (int i = 0; i <= n; i++) { if (i <= neck) { const float t = 1 - float(i) / neck, c = t * t * (3 - 2 * t); q.push_back(R.at({sway * u * t + .10f * u * sinf(t * 5 + time * 1.6f), H * c + w * .42f, F * t * t - .16f * u * sinf(t * PI) - .05f * u})); } else { const float k = float(i - neck); const float a = k * .75f - time * 2.4f * (.25f + P.walk) - P.phase * 2; vec3 e = R.at({sinf(a) * u * .22f * std::min(1.f, k * .5f), 0, -.05f * u - k * u * .235f}); e.y = soil(e.x, e.z, p.y, u * .6f) + w * .36f; q.push_back(e); } }
        for (int i = 0; i < n; i++) { const float t = float(i) / n, r = w * (i <= neck ? .92f + .08f * sinf(i * 2.f + time * 3) : 1.05f - .80f * powf((float(i) - neck) / (n - neck), 1.6f)); K.bone(ME_RG_SEG, q[size_t(i)], q[size_t(i + 1)], r, i <= neck ? R.z * -1.f : vec3{0, 1, 0}, mix(col, dark, .15f + .35f * (i % 2))); if (big && i % 2 == 0 && i) { const vec3 d = i <= neck ? R.z * -1.f : vec3{0, 1, 0}; const float os = u * O.size * (.55f - .3f * t); K.part(O.mesh, along(q[size_t(i)] + d * (r * .42f), d, R.x), {os, os, os}, O.col, 0); } }
        drawHead(K, B, P, q[0] + vec3{0, -w * .2f, 0}, yaw, u * 1.05f, time, limbs, eyes, O, big, .10f - .35f * P.rear); return; }
    if (B.plan == BEAST) {
        const float L = u * .92f, leg = B.leg * tall, hipH = leg * (.96f - .34f * P.crouch) + .02f * u * breath + .03f * u * P.walk * sinf(cyc * TAU * 2), tilt = -.98f * P.rear + .20f * P.lean + .22f * P.crouch * (1 - P.rear); Frame hip = R.to({0, hipH, -L * .44f}).turn(P.side * .1f, tilt, .05f * P.walk * sinf(cyc * TAU)); const vec3 chest = hip.at({0, 0, L * .88f}); const float w = .52f * B.bulk * wide;
        K.bone(ME_RG_TORSO, hip.at({0, -.02f * u, -.10f * u}), chest + hip.dir({0, 0, .06f * u}), w * 1.55f, hip.y, col); const float lw = .20f * u * sqrtf(B.bulk); vec3 a;
        for (float e : {-1.f, 1.f}) { const float g = P.speed > u * 3 ? (e > 0 ? .08f : 0) : (e > 0 ? .5f : 0); vec3 q = step(cyc + g, e * w * .46f, -L * .42f, u * .30f, u * .16f); q = K.limb(hip.at({e * w * .40f, 0, 0}), q + vec3{0, u * .05f, 0}, leg * .56f, leg * .58f, R.z * -1.f + R.x * (e * .2f), lw * 1.12f, R.z, limbs, a); foot(q - vec3{0, u * .05f, 0}, lw * 1.15f); // hind legs carry it when it rears
            vec3 f = step(cyc + g + .5f, e * w * .50f, L * .42f, u * .30f, u * .16f); const float paw = sat(P.rear * 1.6f + P.air * .8f); const vec3 air_ = chest + R.dir({e * w * (.50f + .35f * P.wide), -leg * .42f + leg * .30f * sinf(time * 7 + e), leg * (.55f + .45f * P.front)}); f = mix(f, air_, paw); f = K.limb(hip.at({e * w * .44f, -.02f * u, L * .84f}), f + vec3{0, u * .05f, 0}, leg * .56f, leg * .58f, R.z * .7f + R.x * (e * .4f) * paw - R.z * (1.4f * paw), lw, R.z, limbs, a); foot(f - vec3{0, u * .05f, 0}, lw * 1.05f); }
        const float low = P.crouch * .16f + .20f * P.lean; const vec3 nk = chest + hip.dir({0, w * .30f, .04f * u}), hd = nk + R.dir({0, u * (B.neck * 1.0f + .10f - low * (1 - P.rear)), u * (B.neck * .75f + .10f + .22f * P.front)}); K.bone(ME_RG_LIMB, nk - hip.dir({0, w * .15f, .06f * u}), hd + vec3{0, u * .06f, 0}, w * .78f, R.z, mix(col, dark, .15f)); drawHead(K, B, P, hd - R.dir({0, B.head * u * .30f, 0}), yaw, u, time, limbs, eyes, O, big, .08f - .25f * P.rear);
        drawWings(K, B, P, along(hip.at({0, w * .55f, L * .62f}), hip.y, hip.z).turn(0), u, time, mix(col, dark, .3f)); drawTail(K, B.tail, hip.at({0, w * .10f, -.10f * u}), R.dir({0, 0, -1}), u, lw * 1.2f, time, P.walk * .2f + P.wide * .3f, limbs, p.y);
        if (big) for (int i = 0; i < 4; i++) { const float os = u * O.size * (.62f - .08f * i); K.part(O.mesh, along(hip.at({0, w * .62f, L * (.78f - .24f * i)}), hip.y - hip.z * .3f, hip.x), {os, os, os}, O.col, 0); }
        if (&B == &BUILD[SAVANNA]) for (int i = 0; i < 9; i++) { const float an = (i - 4) * .52f; const vec3 d = R.dir({sinf(an), cosf(an), -.55f}); K.bone(ME_RG_HORN, hd + d * (u * .10f), hd + d * (u * (.42f + .03f * sinf(time * 3 + i))), u * .20f, R.z, vec3{.62f, .30f, .06f}); } return; } // a mane
    // On two legs, or gliding in a gown
    const bool robe = B.plan == ROBE; const float leg = B.leg * tall, hover = robe ? u * (.05f + .04f * sinf(time * 1.6f + yaw)) : 0; const float hipH = leg * (robe ? 1.f : .95f - .42f * P.crouch * (1 - P.air)) + hover + .035f * u * P.walk * fabsf(sinf(cyc * TAU)) + .10f * u * P.rear, bend_ = B.stoop + .42f * P.lean + .26f * P.crouch - (.34f + B.stoop) * P.rear - .10f * P.up + .10f * P.flinch;
    Frame hip = R.to({0, hipH, 0}).turn(.12f * P.walk * sinf(cyc * TAU), bend_ * .55f, .06f * P.walk * sinf(cyc * TAU) - .10f * P.side); const float T = .56f * tall * (1 + .025f * breath + .08f * P.rear); const vec3 chest = hip.at({0, T, .06f * u * bend_}); const float w = .46f * B.bulk * wide; K.bone(ME_RG_TORSO, hip.at({0, -.06f * u, 0}), chest + hip.y * (.02f * u), w * 1.75f, R.z, col); vec3 a; const Frame top = Frame{chest, hip.x, hip.y, hip.z}.turn(-.10f * P.walk * sinf(cyc * TAU), bend_ * .45f);
    if (robe) { const Frame k = facing(hip.at({0, .10f * u, 0}), yaw).turn(0, PI + clampf(-.10f * P.speed / u, -.45f, 0.f) * -1.f, .08f * sinf(time * 1.4f) - .2f * P.side); K.part(ME_RG_SKIRT, k, {w * 2.35f, hipH + .08f * u - hover * .5f, w * 2.35f}, limbs, extra); }
    else for (float e : {-1.f, 1.f}) { const float x = e * w * .50f, lw = .235f * u * sqrtf(B.bulk); vec3 q = step(cyc + (e > 0 ? .5f : 0), x * 1.15f, .02f * u, u * .27f, u * .17f); if (P.air > .05f) q += R.dir({0, -leg * .02f, -.12f * u * P.air * e}); q = K.limb(hip.at({x, 0, 0}), q + vec3{0, u * .07f, 0}, leg * .54f, leg * .56f, R.z + R.x * (e * .25f), lw, R.z, limbs, a); foot(q - vec3{0, u * .07f, 0}, lw * 1.25f); }
    const float A = B.arm * u, aw = .185f * u * sqrtf(std::max(.55f, B.bulk)); for (int i = 0; i < B.arms; i++) for (float e : {-1.f, 1.f}) { // hanging, thrown up, reaching out or spread wide
        const float lag = i * .55f + (e > 0 ? .3f : 0), k = 1 - .18f * i; const vec3 sh = top.at({e * w * (.80f - .10f * i), -.09f * u - .15f * u * i, 0}); const float swing = P.walk * sinf(cyc * TAU + (e > 0 ? 0 : PI)); auto at = [&](float x, float y, float z) { return R.dir({e * x * A * k, y * A * k, z * A * k}); };
        const float thr = P.front * (e > 0 ? 1.f : .55f), up = P.up * (1 - .4f * P.front), sum = std::max(1.f, up + thr + P.wide); vec3 d = at(.30f + .05f * sinf(time * 1.3f + lag), -.84f, .16f + .42f * swing + .05f * sinf(time * 1.7f + lag)) * std::max(0.f, 1 - up - thr - P.wide) + (at(.34f, .84f, .20f + .08f * sinf(time * 5 + lag)) * up + at(.02f, -.04f, .97f) * thr + at(.90f, .16f + .12f * sinf(time * 4 + lag), .20f) * P.wide) * (1 / sum);
        d += at(0, .10f * P.air, 0); const vec3 end = K.limb(sh, sh + d, A * k * .52f, A * k * .52f, R.x * (e * .8f) - R.z * .7f + vec3{0, -.3f, 0}, aw * k, R.z, limbs, a); K.part(ME_RG_HAND, along(end - a * (.03f * u), a, R.x * -e), {aw * k * 1.35f, aw * k * 1.35f, aw * k * 1.35f}, limbs, extra); }
    drawWings(K, B, P, along(top.at({0, -.12f * u, -w * .45f}), hip.y, hip.z), u, time, mix(col, dark, .3f)); if (B.tail) drawTail(K, B.tail, hip.at({0, 0, -w * .5f}), down, u, .20f * u, time, P.walk * .2f, limbs, p.y);
    const vec3 nk = top.at({0, -.06f * u, .02f * u}), hd = chest + top.dir({0, B.neck * u, .05f * u}) + R.dir({0, 0, .10f * u * P.lean}); K.bone(ME_RG_LIMB, nk, hd + vec3{0, .10f * u, 0}, w * .62f, R.z, limbs); drawHead(K, B, P, hd - vec3{0, .02f * u, 0}, yaw, u, time, limbs, eyes, O, big, -.12f * P.rear - .15f * P.up);
    if (big) for (float e : {-1.f, 1.f}) { const float os = u * O.size * .62f; K.part(O.mesh, along(top.at({e * w * .82f, 0, -.02f * u}), norm(top.y + top.x * (e * .8f)), R.z), {os, os, os}, O.col, 0); }
}
} // namespace

// ---- What the fight looks like from outside
void drawShade(Scene& s, const Foe& f, vec3 look) { Goal G; const float k = f.fade * (f.small ? 1.f : 1.f); const Build& B = BUILD[f.biome]; const float u = 1.02f * (B.plan == SERPENT ? 1.05f : 1.f);
    switch (f.mood) { case F_ROAM: G.lean = .1f; break; case F_NOTICE: G.rear = .8f; G.jaw = .7f; G.up = .4f; break; case F_CHASE: G.lean = .35f; G.jaw = .15f; break;
    case F_WINDUP: G.crouch = .9f; G.jaw = .55f; if (f.biome == CINDER || f.biome == BONES || f.biome == HIGHFELL || f.biome == STARFALL || f.biome == AURORA) G.up = 1, G.crouch = .3f; else G.wide = .8f; G.speed = 12; break;
    case F_ACT: G.jaw = 1; G.lean = .7f; G.front = 1; G.speed = 18; if (f.biome == BLOSSOM || f.biome == AUTUMN) G.wide = 1, G.front = 0; if (f.biome == FROST || f.biome == HIGHFELL || f.biome == STARFALL) G.up = 1, G.front = 0, G.rear = .6f, G.lean = 0; break;
    case F_REST: G.crouch = .55f; G.lean = .3f; G.jaw = .35f + .3f * sinf(s.time * 9); break; }
    const float gy = std::max(g_world.height(f.p.x, f.p.z), -.2f); const Pose& P = follow(f.id * 2 + 1, f.p, f.yaw, s.time, G, look, u, f.flash > 0, f.p.y > gy + .12f); const vec3 col = BI[f.biome].foe; const vec3 eye_ = f.mood == F_WINDUP || f.mood == F_ACT ? vec3{1.f, .16f, .05f} : vec3{1.f, .55f, .16f};
    drawBody(s, B, ORNAMENT[f.biome], P, f.p, f.yaw, u * k, f.sq, s.time + f.seed * 20, col, col * .45f, eye_, f.flash > 0 ? -1.f : 0.f, false); }
static Goal bossGoal(const Boss& b, float time) { Goal G; const bool warn = b.st == B_WARN; if (b.guard > 0) { G.rear = 1; G.jaw = 1; G.wide = 1; G.up = .3f; return G; } // the roar when it gets angry
    if (b.st == B_IDLE) { G.lean = .12f; G.jaw = b.t > .2f ? .12f + .12f * sinf(time * 5) : 0; G.crouch = b.t > 1 ? .22f : 0; return G; }
    switch (b.attack) {
    case A_SLAM: if (warn) G.crouch = 1, G.wide = .3f, G.jaw = .3f; else G.up = 1, G.jaw = .9f, G.lean = .3f; break;
    case A_CHARGE: if (warn) G.crouch = .7f, G.lean = .8f, G.jaw = .5f; else G.lean = 1, G.front = .5f, G.jaw = .8f; break;
    case A_VOLLEY: case A_SKY: if (warn) G.up = .7f, G.jaw = .4f; else G.front = b.step % 2 ? 1.f : .25f, G.up = b.step % 2 ? 0.f : .6f, G.jaw = .8f, G.rear = b.attack == A_SKY ? .6f : .1f; G.speed = 16; break;
    case A_RING: case A_SPIRAL: if (warn) G.crouch = .6f, G.front = .4f; else G.wide = 1, G.rear = .35f, G.jaw = .7f; break;
    case A_SUMMON: case A_RAIN: case A_STRIKE: G.up = 1; G.rear = warn ? .5f : .9f; G.jaw = warn ? .4f : 1.f; break;
    case A_OWN: if (warn) { G.rear = 1; G.up = .7f; G.wide = .4f; G.jaw = 1; break; } G.jaw = .9f; switch (b.style) {
        case FROST: case SAVANNA: case AUTUMN: case HOLLOW: G.lean = 1; G.front = .7f; break; case FEN: case CORAL: case STARFALL: G.wide = 1; G.crouch = .3f; break; case DRAGON: G.front = .6f; G.lean = .3f; G.wide = 1; break;
        case SUGAR: case JUNGLE: case DUNES: G.up = 1; break; case BRASSWORKS: case AURORA: G.wide = 1; G.rear = .2f; break; default: G.up = .5f + .5f * sinf(time * 6); G.front = .5f - .5f * sinf(time * 6); G.speed = 14; } break; }
    return G; }
void drawBoss(Scene& s, const Boss& b, vec3 look) { const BossDef& D = BOSS[b.biome]; const Ornament& O = ORNAMENT[b.biome]; const float u = D.size * .92f; const Pose& P = follow(2 + uint32_t(b.biome) * 128, b.p, b.yaw, s.time, bossGoal(b, s.time), look, u, b.flash > 0, b.p.y > g_world.height(b.p.x, b.p.z) + .3f); const vec3 eye_ = b.guard > 0 || b.phase > 1 ? vec3{1.f, .10f, .04f} : b.st == B_IDLE ? vec3{1.f, .60f, .18f} : vec3{1.f, .28f, .07f}; drawBody(s, BUILD[b.biome], O, P, b.p, b.yaw, u, b.sq, s.time, D.col, mix(D.dark, D.col, .25f), eye_, b.flash > 0 ? -.01f : 2.f, true); }

// ---- The keepers: the same stone figures as always, cut apart at the joints. Asleep they stand exactly as they did.
void drawKeeperBody(Scene& s, int w, int b, vec3 at, float yaw, vec3 z, bool hurt, const Boss* fight, vec3 look) {
    const Ornament& O = ORNAMENT[b]; const int k = (w - BIOMES) % 3; const vec3 tint = mix(BI[b].rock * 2.3f, vec3{.55f, .55f, .55f}, .25f) * (hurt ? 2.6f : 1.f); const float ex = float(1 + (w * 5) % 8), t = s.time, u = z.x; Goal G; if (fight) G = bossGoal(*fight, t); else G.wake = 0;
    const bool air = fight && at.y > g_world.height(at.x, at.z) + .3f; const Pose& P = follow(uint32_t(4 + w * 2), at, yaw, t, G, look, u, hurt, air); const Pen K{s, tint, ex}; const Frame R = facing(at, yaw); auto P_ = [&](vec3 q) { return q * z; }; auto put = [&](int mesh, const Frame& f) { K.part(mesh, f, z); }; const float go = P.walk * sinf(P.phase * TAU), wk = P.wake; auto orn = [&](const Frame& f, vec3 q, float turn_, float size) { K.part(O.mesh, f.to(P_(q)).turn(turn_), {size, size, size}, O.col, 0); }; const float os = u * O.size * .72f;
    if (k == 0) { const float drop = .07f * P.crouch * wk; for (float e : {-1.f, 1.f}) put(e < 0 ? ME_KP_LEG0 : ME_KP_LEG1, R.to(P_({e * .23f, .30f - drop * .5f, 0})).turn(0, .55f * go * e - .35f * P.air * e, 0)); // the knight: two legs, two arms, a head
        const Frame body = R.to(P_({0, .34f - drop + .012f * sinf(t * 1.7f) * wk, 0})).turn(.10f * go, (.30f * P.lean + .20f * P.crouch - .30f * P.rear) * wk, .05f * go); put(ME_KP_CHEST, body); const Frame head = body.to(P_({0, .48f, .02f})).turn(P.lookYaw, P.lookPitch * .7f - .25f * P.rear + .2f * P.flinch); put(ME_KP_HEAD0, head); orn(head, {0, .28f, .02f}, 0, os);
        for (float e : {-1.f, 1.f}) { const Frame arm = body.to(P_({e * .43f, .36f, 0})).turn(0, -(2.5f * P.up + 1.25f * P.front * (e > 0 ? 1 : .4f) + .5f * go * -e) * wk, e * (1.15f * P.wide + .15f * P.up) * wk); put(e < 0 ? ME_KP_ARM0 : ME_KP_ARM1, arm); orn(arm, {e * .01f, .12f, 0}, e, os * .62f); } }
    else if (k == 1) { const Frame hip = R.to(P_({0, .34f - .06f * P.crouch * wk, -.26f})).turn(0, (-.85f * P.rear + .15f * P.lean + .16f * P.crouch) * wk, .04f * go); const Frame body = hip; put(ME_KP_BEAST, body); // the beast: four legs and a tail, and it can rear up
        for (float e : {-1.f, 1.f}) { put(ME_KP_PAW, R.to(P_({e * .30f, .30f - .05f * P.crouch, -.26f})).turn(0, .5f * go * e)); put(ME_KP_PAW, body.to(P_({e * .30f, -.04f, .50f})).turn(0, -.5f * go * e + (.85f * P.rear - 1.0f * P.rear * (.7f + .3f * sinf(t * 7 + e)) - .7f * P.front) * wk)); }
        const Frame head = body.to(P_({0, .22f, .56f})).turn(P.lookYaw * .8f, (P.lookPitch * .6f + .5f * P.rear - .3f * P.jaw + .2f * P.flinch) * wk); put(ME_KP_HEAD1, head); put(ME_KP_CHIN, head.to(P_({0, .01f, .08f})).turn(0, .55f * P.jaw * wk)); orn(head, {0, .26f, .12f}, 0, os); put(ME_KP_TAIL, body.to(P_({0, .08f, -.24f})).turn(.35f * sinf(t * 1.8f) * wk, 0, .2f * sinf(t * 1.3f) * wk)); }
    else { const float hop = .03f * fabsf(sinf(P.phase * TAU)) * P.walk; put(ME_KP_BASE, R.to(P_({0, hop, 0}))); const Frame mid = R.to(P_({0, .55f + hop - .04f * P.crouch * wk + .05f * P.rear * wk, 0})).turn((.5f * sinf(t * .8f) + 1.2f * P.wide * sinf(t * 5)) * wk, .12f * P.lean, .06f * sinf(t * 1.6f) * wk + .1f * go); put(ME_KP_MID, mid); // the totem: faces that turn on their own, and wings
        const Frame top = facing(mid.at(P_({0, .29f + .10f * P.rear * wk, 0})), yaw).turn(P.lookYaw * 1.2f, P.lookPitch * .5f - .2f * P.rear, .15f * P.flinch); put(ME_KP_HEAD2, top); orn(top, {0, .26f, 0}, 0, os); for (float e : {-1.f, 1.f}) { const float flap = (.55f * P.up + .35f * P.wide + (P.air > .3f ? .5f * sinf(t * 11) : .10f * sinf(t * 2.2f))) * wk; const Frame w_ = Frame(facing(mid.at(P_({0, 0, 0})), yaw)).to(P_({e * .24f, .13f, -.04f})).turn(-e * .7f * P.front * wk, 0, e * flap); put(e < 0 ? ME_KP_WING0 : ME_KP_WING1, w_); orn(w_, {e * .03f, .08f, 0}, e, os * .62f); } }
}
