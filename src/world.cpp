#include "lands.h"
#include <map>
#include <thread>
World g_world;
// Every field: its middle, and whether its neighbour already has the fence between them. The first four touch the yard.
struct Site { float x, z; bool shared; };
static const Site SITE[FIELDS] = {{-33, -59, true}, {33, -59, true}, {-33, 59, true}, {33, 59, true}, {-75, -59, true}, {-75, 59, true}, {75, 59, true}, {-117, 59, true}, {-117, -59, true}, {-159, -59, true}, {33, 105, false}, {75, 105, true}, {-40, 105, false}, {-33, -105, false}, {-159, 66, false}, {-201, -59, true}};
static vec2 warp(float x, float z) {
    return {x + (fbm(x * .008f, z * .008f, 3, 0, 11) - .5f) * 130, z + (fbm(x * .008f, z * .008f, 3, 0, 17) - .5f) * 130};
}
static void rawWeights(float x, float z, float w[BIOMES]) {
    vec2 p = warp(x, z);
    float t = 0, best = 1e9f, d[BIOMES];
    for (int i = 0; i < OUTER; i++) {
        d[i] = hypotf(p.x - BI[i].cx, p.y - BI[i].cz) - (i == MEADOW ? 40.f : 0.f);
        best = std::min(best, d[i]);
    }
    std::fill(w, w + BIOMES, 0.f); for (int i = 0; i < OUTER; i++) t += w[i] = expf(-(d[i] - best) / 15.f);
    for (int i = 0; i < OUTER; i++) w[i] /= t;
}
static float rawHeight(float x, float z, const float w[BIOMES]) {
    float s = 0;
    for (int i = 0; i < OUTER; i++) if (w[i] > .004f) s += w[i] * landShape(i, x, z);
    // Coastline: ellipse with noise, cut early in the south for the beach.
    float r = hypotf(x * 1.0f, (z + 40) * 1.03f) + (fbm(x * .01f, z * .01f, 3, 0, 61) - .5f) * 90;
    float edge = smooth(600, 690, r);
    float beach = smooth(455, 580, z + (fbm(x * .012f, 3.3f, 3, 0, 63) - .5f) * 70);
    float y = mix(mix(s, -13, edge), -9, beach), land = 0, wob = (fbm(x * .009f, z * .009f, 3, 0, 65) - .5f) * 110;
    for (int i = FROST; i < OUTER; i++) land = std::max(land, 1 - smooth(222, 312, hypotf(x - BI[i].cx, z - BI[i].cz) + wob)); // the far lands join on as big round capes
    return mix(y, s, land);
}
float World::height(float x, float z) const {
    float gx = clampf((x + half) / CELL, 0, grid - 1.001f), gz = clampf((z + half) / CELL, 0, grid - 1.001f);
    int i = int(gx), j = int(gz); float fx = gx - i, fz = gz - j;
    const float* p = &h[j * grid + i];
    return mix(mix(p[0], p[1], fx), mix(p[grid], p[grid + 1], fx), fz);
}
vec3 World::normal(float x, float z) const {
    return norm(vec3{height(x - 1.5f, z) - height(x + 1.5f, z), 3, height(x, z - 1.5f) - height(x, z + 1.5f)});
}
size_t World::spot(float x, float z) const {
    int i = int(clampf((x + half) / CELL + .5f, 0, float(grid - 1))), j = int(clampf((z + half) / CELL + .5f, 0, float(grid - 1)));
    return size_t(j * grid + i);
}
void World::setLand(size_t at, const float w[BIOMES]) {
    uint8_t *I = &landI[at * MIX], *V = &landW[at * MIX]; std::fill(V, V + MIX, uint8_t(0));
    for (int k = 0; k < BIOMES; k++) { uint8_t q = uint8_t(w[k] * 255 + .5f); if (q <= V[MIX - 1]) continue; int s = MIX - 1; while (s > 0 && V[s - 1] < q) V[s] = V[s - 1], I[s] = I[s - 1], s--; V[s] = q; I[s] = uint8_t(k); }
}
void World::weights(float x, float z, float w[BIOMES]) const {
    size_t t = spot(x, z) * MIX; std::fill(w, w + BIOMES, 0.f);
    for (int k = 0; k < MIX; k++) if (landW[t + k]) w[landI[t + k]] = landW[t + k] / 255.f;
}
Biome World::biome(float x, float z) const { return Biome(landI[spot(x, z) * MIX]); }
float World::path(float x, float z) const { return way[spot(x, z) * 2] / 255.f; }
void World::addCollider(float x, float z, float r, float top) {
    int cx = int((x + half) / 16), cz = int((z + half) / 16);
    if (cx < 0 || cz < 0 || cx >= nb || cz >= nb) return;
    buckets[cz * nb + cx].push_back(int(col.size()));
    col.push_back({x, z, r, top});
}

// Polylines, graded so they can always be walked. Over the sea they become causeways.
void World::roads(const std::vector<std::vector<vec2>>& lines) {
    for (auto& l : lines) {
        std::vector<vec3> pts;
        for (size_t s = 0; s + 1 < l.size(); s++) {
            auto at = [&](int k) { return l[size_t(std::clamp(k, 0, int(l.size()) - 1))]; };
            vec2 a = at(int(s) - 1), b = at(int(s)), c = at(int(s) + 1), d = at(int(s) + 2);
            int n = std::max(2, int(len(c - b) / 2));
            for (int k = 0; k < n; k++) {
                float t = float(k) / n, t2 = t * t, t3 = t2 * t;
                vec2 q = (b * 2 + (c - a) * t + (a * 2 - b * 5 + c * 4 - d) * t2 + (b * 3 - a - c * 3 + d) * t3) * .5f;
                pts.push_back({q.x, std::max(lands > OUTER ? 1.9f : 1.2f, height(q.x, q.y)), q.y});
            }
        }
        for (int pass = 0; pass < 260; pass++) for (size_t k = 1; k + 1 < pts.size(); k++) pts[k].y = (pts[k - 1].y + pts[k + 1].y) * .5f;
        std::map<int, vec2> best; // cell -> (distance, height)
        for (auto& p : pts) blend(p.x, p.z, 17, [&](float x, float z, float& y, uint8_t*) {
            float d = hypotf(x - p.x, z - p.z);
            int id = int(&y - h.data());
            auto it = best.find(id);
            if (it == best.end() || d < it->second.x) best[id] = {d, p.y};
        });
        for (auto& [id, b] : best) {
            float x = (id % grid) * CELL - half, z = (id / grid) * CELL - half;
            float d = b.x + (vnoise(x * .22f, z * .22f, 0, 3) - .5f) * 2.2f;
            h[id] = mix(b.y, h[id], smooth(4, 16, b.x));
            uint8_t* o = &way[size_t(id) * 2];
            o[0] = std::max(o[0], uint8_t(255 * smooth(4.6f, 2.2f, d)));
            o[1] = std::max(o[1], uint8_t(255 * smooth(4.2f, 2.4f, d)));
        }
    }
}
void World::level(int b) {
    blend(arena[b].x, arena[b].z, 44, [&](float x, float z, float& y, uint8_t* o) {
        float d = hypotf(x - arena[b].x, z - arena[b].z);
        y = mix(arena[b].y, y, smooth(27, 43, d));
        o[0] = std::max(o[0], uint8_t(200 * smooth(24, 15, d + vnoise(x * .3f, z * .3f) * 5)));
        o[1] = std::max(o[1], uint8_t(255 * smooth(27, 21, d)));
    });
}
// Lava and other pools: below a level surface with a raised rim.
void World::carve(Rng& r, PoolKind kind, Biome b, int want, float rmin, float rmax) {
        for (int tries = 0, made = 0; tries < 3000 && made < want; tries++) {
            float x = BI[b].cx + r.f(-190, 190), z = BI[b].cz + r.f(-190, 190), rad = r.f(rmin, rmax);
            float w[BIOMES]; weights(x, z, w); if (height(x, z) < 1.5f && b >= OUTER) continue;
            if (w[b] < .93f || inClimb(x, z, rad + 8) || dist2d(arena[b], {x, 0, z}) < rad + 34 || normal(x, z).y < .93f) continue;
            bool ok = true; if (b >= OUTER) for (int k = BIOMES; k < BOSSES; k++) ok = ok && dist2d(arena[k], {x, 0, z}) > rad + 24;
            for (float a = 0; a < TAU; a += .5f) for (float q = .5f; q <= 1.6f; q += .5f) ok = ok && path(x + cosf(a) * (rad * q + 4), z + sinf(a) * (rad * q + 4)) < .02f;
            for (auto& o : pools) ok = ok && hypotf(o.x - x, o.z - z) > o.r + rad + 14;
            if (!ok) continue;
            float lvl = height(x, z) - .2f; if (kind == ICE || kind == QUICKSAND || kind == SYRUP) { // a flat floor just under the surface
                blend(x, z, rad + 16, [&](float px_, float pz, float& y, uint8_t* o) { float d = hypotf(px_ - x, pz - z) + (vnoise(px_ * .17f, pz * .17f, 0, 5) - .5f) * 5; y = mix(lvl - (kind == ICE ? .05f : .25f), y, smooth(rad + 1, rad + 14, d)); o[1] = std::max(o[1], uint8_t(255 * smooth(rad + 3, rad, d))); });
                pools.push_back({x, z, rad + 1.5f, lvl, kind}); made++; continue; }
            blend(x, z, rad + 14, [&](float px_, float pz, float& y, uint8_t* o) {
                float d = hypotf(px_ - x, pz - z) + (vnoise(px_ * .17f, pz * .17f, 0, 5) - .5f) * 5;
                y = d < rad ? mix(lvl - 2.4f, lvl + .5f, smooth(rad - 6, rad, d)) : mix(std::max(lvl + .5f, std::min(y, lvl + 1.6f)), y, smooth(rad, rad + 12, d));
                o[1] = std::max(o[1], uint8_t(255 * smooth(rad + 3, rad, d)));
            });
            pools.push_back({x, z, rad + 2, lvl, kind}); made++;
            glows.push_back({{x, lvl + 1.4f, z}, kind == LAVA ? b == HEART ? vec3{1.9f, .10f, .42f} : vec3{1.9f, .52f, .10f} : vec3{.62f, .16f, 1.05f}, rad + 11, false});
        }
    }
void World::generate() {
    grid = INNER_GRID; half = INNER_HALF; nb = int(2 * half / 16); lands = OUTER; gates.clear(); islets.clear();
    h.assign(size_t(grid * grid), 0); landI.assign(size_t(grid * grid * MIX), 0); landW.assign(size_t(grid * grid * MIX), 0); way.assign(size_t(grid * grid * 2), 0); nodes.clear();
    buckets.assign(size_t(nb * nb), {}); col.clear(); pools.clear(); vents.clear(); spikes.clear(); plants.clear(); props.clear(); ranges.clear(); glows.clear(); ledges.clear(); perch.clear(); for (auto& c : climb) c = Climb();
    unsigned nt = std::max(2u, std::thread::hardware_concurrency());
    std::vector<std::thread> th;
    for (unsigned t = 0; t < nt; t++) th.emplace_back([&, t] {
        for (int j = int(t); j < grid; j += int(nt)) for (int i = 0; i < grid; i++) {
            float x = i * CELL - half, z = j * CELL - half, w[BIOMES];
            rawWeights(x, z, w);
            h[j * grid + i] = rawHeight(x, z, w);
            setLand(size_t(j * grid + i), w);
        }
    });
    for (auto& t : th) t.join();

    // Ponds sit at sea level.
    const vec3 ponds[] = {{-98, 33, -128}, {128, 27, 92}, {-150, 24, 120}, {70, 20, -118}};
    for (vec3 p : ponds) blend(p.x, p.z, p.y + 26, [&](float x, float z, float& y, uint8_t*) {
        float d = hypotf(x - p.x, z - p.z) + (vnoise(x * .06f, z * .06f, 0, 9) - .5f) * 12;
        y = mix(-2.6f, y, smooth(p.y - 12, p.y + 22, d));
    });
    // Boss arenas: flat discs at local height.
    for (int b = 0; b < OUTER; b++) {
        float y = std::max(2.f, height(BELL_AT[b].x, BELL_AT[b].y));
        arena[b] = {BELL_AT[b].x, y, BELL_AT[b].y};
    }
    // Paths: polylines from the ranch gates to each arena, graded so they can always be walked.
    const std::vector<std::vector<vec2>> lines = {
        {{0, 0}, {-70, -2}, {-160, -18}, {-250, 6}, {-340, -30}, {-430, -8}, {-505, -20}},
        {{0, 0}, {70, -2}, {160, 14}, {240, -14}, {330, 0}, {420, -46}, {505, -40}},
        {{0, 0}, {4, 60}, {-14, 140}, {24, 220}, {-4, 300}, {-44, 360}, {-60, 415}},
        {{70, -2}, {98, -46}, {62, -104}, {30, -160}, {46, -222}},
        {{46, -222}, {-40, -262}, {-130, -300}, {-210, -372}, {-290, -410}, {-360, -470}},
        {{46, -222}, {120, -270}, {190, -330}, {230, -400}, {290, -450}, {360, -480}},
        {{-160, -18}, {-190, 90}, {-140, 190}, {-14, 260}},
        {{-130, -300}, {-80, -400}, {-50, -510}, {16, -620}, {-24, -740}, {20, -860}},
        {{160, 14}, {196, 110}, {290, 190}, {400, 262}, {520, 336}, {650, 410}},
        {{-190, 90}, {-290, 150}, {-400, 236}, {-520, 330}, {-650, 430}},
        {{-430, -8}, {-530, -100}, {-640, -176}, {-745, -212}, {-870, -290}},
    };
    roads(lines); for (int b = 0; b < OUTER; b++) level(b);
    // Ranch: a flat shelf.
    blend(0, 0, 110, [&](float x, float z, float& y, uint8_t* o) {
        float d = std::max(fabsf(x) - 60, fabsf(z) - 36);
        y = mix(4.f, y, smooth(0, 38, d));
        if (hypotf(x, z * 1.1f) < 15) o[0] = std::max(o[0], uint8_t(235 * smooth(14, 9, hypotf(x, z * 1.1f) + vnoise(x * .4f, z * .4f) * 3)));
        if (d < 3) o[1] = std::max<uint8_t>(o[1], uint8_t(150 * smooth(3, -4, d)));
    });
    const float px[4] = {-43, -23, 23, 43};
    for (int i = 0; i < YARD_PLOTS; i++) {
        float z = i < 4 ? -17.f : 14.f;
        plot[i].c = {px[i % 4], 4, z};
        plot[i].plaque = {px[i % 4] + (px[i % 4] < 0 ? 5.f : -5.f), 4, z + (i < 4 ? 8.3f : -8.3f)};
        blend(px[i % 4], z, 10, [&](float x, float zz, float&, uint8_t* o) {
            if (fabsf(x - plot[i].c.x) < 8.2f && fabsf(zz - z) < 8.2f) o[1] = 255;
        });
    }
    for (int f = 0; f < FIELDS; f++) { // two rows of two plots with a lane between them
        const float X = SITE[f].x, Z = SITE[f].z, sx = X < 0 ? -1.f : 1.f, sz = Z < 0 ? -1.f : 1.f; field[f] = {{X, 4, Z}, {X, 4, Z - 22.4f * sz}};
        for (int k = 0; k < FIELD_PLOTS; k++) { bool far_ = k / 2; float x = X + (k % 2 ? 10 : -10) * sx, z = Z + (far_ ? 12.5f : -10.f) * sz, side = far_ ? -sz : sz; plot[YARD_PLOTS + f * FIELD_PLOTS + k] = {{x, 4, z}, {x + (k % 2 ? -5.f : 5.f) * sx, 4, z + side * 8.3f}}; }
    }
    bench = {-11.5f, 4, -9.5f}; { const float mx[MACHINES] = {-44, -30, -16, 16, 30, 44}; for (int i = 0; i < MACHINES; i++) { pad[i] = {mx[i], 4, 30}; blend(mx[i], 30, 6, [&](float x, float z, float&, uint8_t* o) { float d = hypotf(x - mx[i], z - 30.f); if (d < 4.4f) o[1] = 255; o[0] = std::max(o[0], uint8_t(215 * smooth(4.4f, 2.6f, d))); }); } }
    house = {0, 4, -24}; market = {-8.5f, 4, 15}; shop = {8.5f, 4, 15}; mill = {13.5f, 4, -33};

    // Lava and toxic pools: carve below a level surface with a raised rim.
    findClimbs(0, OUTER); Rng r(77);
    carve(r, LAVA, CINDER, 15, 7, 15);
    carve(r, TOXIC, VIOLET, 12, 6, 11);
    carve(r, ICE, FROST, 9, 11, 24); carve(r, QUICKSAND, DUNES, 11, 5, 9);
    placeProps(); placeNodes(); layFields();
    ring(); findSolids();
    landCells = 0; for (int j = 0; j < FOG_N; j++) for (int i = 0; i < FOG_N; i++) landCells += height((i + .5f) * FOG_CELL - half, (j + .5f) * FOG_CELL - half) > -4;
}

void World::placeProps() {
    std::map<std::pair<int, int>, std::vector<Instance>> cells; // (mesh, 96m cell) -> instances
    auto put = [&](int mesh, vec3 p, float yaw, float s, vec3 tint = {1, 1, 1}, float sy = 1) {
        int c = int((p.z + half) / 96) * int(2 * half / 96) + int((p.x + half) / 96);
        cells[{mesh, c}].push_back({p, yaw, {s, s * sy, s}, hashf(int(p.x * 7), int(p.z * 7)), tint, 0});
    };
    auto inPool = [&](float x, float z, float pad) { for (auto& p : pools) if (hypotf(p.x - x, p.z - z) < p.r + pad) return true; return false; };
    auto inArena = [&](float x, float z, float pad) { for (int b = 0; b < lands; b++) if (dist2d(arena[b], {x, 0, z}) < pad) return true; return false; };
    Rng r(4242);
    const float step = 4.f;
    for (float gz = -half + 8; gz < half - 8; gz += step) for (float gx = -half + 8; gx < half - 8; gx += step) {
        float x = gx + r.f(0, step), z = gz + r.f(0, step), roll = r.f(), yaw = r.f(0, TAU), v = r.f();
        float y = height(x, z);
        if (y < -4 || inYard(x, z, 4)) continue;
        Biome b = biome(x, z);
        vec3 n = normal(x, z);
        float cl = fbm(x * .02f, z * .02f, 2, 0, 91); // groves vs clearings
        bool open = path(x, z) < .02f && path(x + 3, z) < .1f && path(x - 3, z) < .1f && path(x, z + 3) < .1f && path(x, z - 3) < .1f && !inArena(x, z, 30) && !inPool(x, z, 2) && !inClimb(x, z, 2);
        if (!open) continue;
        vec3 p{x, y - .1f, z};
        auto pick = [&](float chance) { if (roll < chance) { roll = 9; return true; } roll -= chance; return false; };
        auto tree = [&](int mesh, float s, vec3 tint, float cr) { put(mesh, p + vec3{0, -.15f, 0}, yaw, s, tint); addCollider(x, z, cr * s, y + 9 * s); };
        auto rock = [&](int mesh, float s, float sy = 1) { put(mesh, p + vec3{0, -.2f * s, 0}, yaw, s, BI[b].rock * 2.6f, sy); if (s > .55f) addCollider(x, z, .85f * s, y + .9f * s * sy); };
        if (y < .6f) { // shallows and sea bed
            if (y > -1.6f && pick(.10f)) put(ME_REED, p, yaw, r.f(.8f, 1.4f));
            else if (b == SHORE && y < -.3f && pick(.02f)) rock(ME_ROCK_B, r.f(1, 3.4f));
            else if (y < -1 && pick(.02f)) put(ME_CORAL, p, yaw, r.f(1, 2), mix(vec3{.75f, .25f, .30f}, vec3{.5f, .25f, .6f}, v));
            else if (b == FEN && y > -2.4f && y < -.15f && pick(.16f)) put(ME_LILY, {x, .03f, z}, yaw, r.f(.8f, 2.1f), mix(vec3{.12f, .30f, .06f}, vec3{.24f, .36f, .08f}, v));
            else if (b == FEN && y > -1.3f && pick(.05f)) tree(ME_MANGROVE, r.f(.9f, 1.5f), mix(vec3{.12f, .20f, .05f}, vec3{.20f, .25f, .06f}, v), .7f);
            else if (b == SHORE && y < -.2f && pick(.018f)) { put(ME_URCHIN, p + vec3{0, .1f, 0}, yaw, 1); spikes.push_back({{x, y, z}, 1.0f, 12}); }
            continue;
        }
        bool flat = n.y > .86f;
        switch (b) {
        case MEADOW:
            if (flat && pick(.030f * smooth(.35f, .62f, cl))) tree(v < .5f ? ME_TREE_A : ME_TREE_B, r.f(.85f, 1.45f), v < .16f ? vec3{.62f, .27f, .36f} : mix(vec3{.17f, .29f, .08f}, vec3{.09f, .25f, .15f}, v), .5f);
            else if (pick(.012f)) put(ME_BUSH, p, yaw, r.f(.7f, 1.5f), v < .35f ? vec3{.50f, .20f, .34f} : v < .5f ? vec3{.36f, .22f, .46f} : vec3{.14f, .26f, .09f});
            else if (pick(.006f)) rock(v < .5f ? ME_ROCK_A : ME_ROCK_B, r.f(.4f, 1.7f));
            else if (pick(.17f)) put(ME_FLOWER, p, yaw, r.f(.7f, 1.3f), v < .33f ? vec3{.86f, .82f, .74f} : v < .66f ? vec3{.86f, .32f, .50f} : vec3{.92f, .60f, .14f});
            else if (flat && pick(.0035f)) put(ME_DANDELION, p, yaw, r.f(.8f, 1.3f));
            else if (flat && pick(.004f) && !inYard(x, z, 35)) { put(ME_BRAMBLE, p, yaw, r.f(.9f, 1.4f)); spikes.push_back({{x, y, z}, 1.35f, 9}); }
            else if (pick(.02f)) put(ME_FERN, p, yaw, r.f(.6f, 1.1f), {.13f, .27f, .10f});
            break;
        case SHORE:
            if (flat && y < 9 && pick(.010f)) tree(ME_PALM, r.f(.9f, 1.35f), {.17f, .33f, .10f}, .4f);
            else if (pick(.006f)) rock(v < .5f ? ME_ROCK_A : ME_ROCK_B, r.f(.5f, 2.4f));
            else if (pick(.012f)) put(ME_CORAL, p, yaw, r.f(.5f, 1.1f), v < .5f ? vec3{.36f, .18f, .36f} : vec3{.55f, .26f, .22f});
            else if (pick(.012f)) put(ME_BUSH, p, yaw, r.f(.5f, .9f), {.30f, .34f, .17f});
            break;
        case VIOLET:
            if (flat && pick(.0075f)) { const float s = r.f(.9f, 1.7f); const vec3 g = mix(vec3{.72f, .34f, 1.f}, vec3{1.f, .40f, .82f}, v); tree(ME_GEMWOOD, s, g, .4f); if (v < .4f) glows.push_back({p + vec3{0, 4 * s, 0}, g * .8f, 10, false}); }
            else if (flat && pick(.020f * smooth(.35f, .6f, cl))) tree(ME_VIOLET_TREE, r.f(.9f, 1.5f), mix(vec3{.36f, .13f, .50f}, vec3{.52f, .20f, .46f}, v), .55f);
            else if (pick(.012f)) { float s = r.f(.6f, 2.2f); put(ME_CRYSTAL, p, yaw, s, mix(vec3{.55f, .22f, .95f}, vec3{.95f, .30f, .75f}, v)); addCollider(x, z, .6f * s, y + 2 * s);
                if (s > 1.3f) glows.push_back({p + vec3{0, 1.6f * s, 0}, mix(vec3{.45f, .16f, .95f}, vec3{.85f, .22f, .7f}, v), 9, false}); }
            else if (pick(.010f)) rock(ME_ROCK_A, r.f(.5f, 2.f));
            else if (pick(.09f)) put(ME_FLOWER, p, yaw, r.f(.7f, 1.4f), v < .5f ? vec3{.62f, .42f, .85f} : vec3{.85f, .35f, .62f});
            else if (pick(.022f)) put(ME_FERN, p, yaw, r.f(.7f, 1.4f), {.25f, .11f, .36f});
            else if (flat && pick(.0035f)) { put(ME_VENT, p, yaw, 1.2f, BI[b].rock * 3); vents.push_back({{x, y, z}, r.f(0, 6), TOXIC}); }
            break;
        case CINDER:
            if (flat && pick(.0075f)) { const float s = r.f(.8f, 1.6f); tree(ME_EMBERTREE, s, {1, 1, 1}, .45f); if (v < .4f) glows.push_back({p + vec3{0, 4 * s, 0}, {1.2f, .36f, .06f}, 10, false}); }
            else if (pick(.0060f)) { const float s = r.f(.7f, 2.2f); put(ME_COLUMNS, p + vec3{0, -.3f, 0}, yaw, s, BI[b].rock * 3.0f); addCollider(x, z, 1.75f * s, y + 4 * s); }
            else if (flat && pick(.004f)) tree(ME_BURNT, r.f(.8f, 1.4f), {1, 1, 1}, .45f);
            else if (pick(.010f)) { float s = r.f(.6f, 1.9f); put(ME_SPIRE, p + vec3{0, -.3f, 0}, yaw, s, BI[b].rock * 3.2f); addCollider(x, z, .8f * s, y + 4 * s); }
            else if (pick(.013f)) rock(ME_ROCK_A, r.f(.4f, 1.8f));
            else if (pick(.003f)) { put(ME_CRYSTAL, p, yaw, r.f(.7f, 1.3f), {1.f, .52f, .08f}); addCollider(x, z, .6f, y + 2); }
            else if (flat && pick(.004f)) { put(ME_VENT, p, yaw, 1.3f, BI[b].rock * 2.4f); vents.push_back({{x, y, z}, r.f(0, 6), LAVA}); }
            break;
        case HOLLOW:
            if (flat && pick(.015f)) { float s = r.f(.8f, 1.7f); vec3 g = v < .7f ? vec3{.16f, .85f, .55f} : vec3{.25f, .45f, 1.f};
                tree(v < .5f ? ME_SHROOM_A : ME_SHROOM_B, s, g, .75f); glows.push_back({p + vec3{0, 6.4f * s, 0}, g * 1.25f, 17 * s, false}); }
            else if (pick(.030f)) put(ME_FERN, p, yaw, r.f(.9f, 1.9f), {.05f, .22f, .25f});
            else if (pick(.016f)) { put(ME_GLOWPLANT, p, yaw, r.f(.7f, 1.4f), v < .5f ? vec3{.2f, .9f, .75f} : vec3{.6f, .35f, 1.f}); }
            else if (pick(.006f)) { put(ME_CRYSTAL, p, yaw, r.f(.6f, 1.5f), {.16f, .62f, .72f}); addCollider(x, z, .6f, y + 2); }
            else if (pick(.012f)) rock(ME_ROCK_A, r.f(.5f, 2.2f));
            break;
        case FROST:
            if (flat && pick(.0045f)) tree(ME_ICEWILLOW, r.f(.9f, 1.6f), {1, 1, 1}, .4f);
            else if (flat && pick(.026f * smooth(.34f, .60f, cl))) tree(ME_PINE, r.f(.8f, 1.7f), mix(vec3{.09f, .19f, .17f}, vec3{.13f, .24f, .26f}, v), .45f);
            else if (pick(.010f)) rock(v < .5f ? ME_ROCK_A : ME_ROCK_B, r.f(.5f, 2.4f));
            else if (pick(.0055f)) { float s = r.f(.8f, 2.6f); put(ME_CRYSTAL, p, yaw, s, mix(vec3{.34f, .66f, .95f}, vec3{.62f, .86f, 1.f}, v)); addCollider(x, z, .6f * s, y + 2 * s); if (s > 1.7f) glows.push_back({p + vec3{0, 1.6f * s, 0}, {.22f, .50f, .85f}, 10, true}); }
            else if (pick(.010f)) put(ME_BUSH, p, yaw, r.f(.5f, 1.f), {.50f, .58f, .64f});
            else if (flat && pick(.0016f)) put(ME_SNOWMAN, p, yaw, r.f(.8f, 1.2f)), addCollider(x, z, .6f, y + 2);
            break;
        case DUNES:
            if (flat && pick(.0065f)) { tree(ME_CACTUS, r.f(.8f, 1.7f), mix(vec3{.17f, .33f, .12f}, vec3{.24f, .37f, .16f}, v), .55f); spikes.push_back({{x, y, z}, 1.15f, 8}); }
            else if (pick(.0085f)) put(ME_BARREL, p, yaw, r.f(.6f, 1.5f), v < .5f ? vec3{.24f, .38f, .14f} : vec3{.33f, .36f, .18f});
            else if (pick(.0045f)) rock(v < .5f ? ME_ROCK_A : ME_ROCK_B, r.f(.6f, 2.6f), r.f(.8f, 1.6f));
            else if (flat && pick(.0007f)) put(ME_RIBS, p, yaw, r.f(1.2f, 2.4f));
            else if (flat && y < 6 && pick(.0035f)) tree(ME_PALM, r.f(.8f, 1.2f), {.24f, .34f, .10f}, .4f);
            else if (pick(.010f)) put(ME_FERN, p, yaw, r.f(.4f, .8f), {.42f, .36f, .15f});
            break;
        case BLOSSOM:
            if (flat && pick(.0065f)) tree(ME_HONEYTREE, r.f(.9f, 1.5f), v < .5f ? vec3{.62f, .52f, .12f} : vec3{.92f, .58f, .30f}, .5f);
            else if (flat && pick(.0030f)) { const float s = r.f(.7f, 1.5f); put(ME_HONEYPOT, p, yaw, s); addCollider(x, z, .8f * s, y + 1.4f * s); }
            else if (pick(.0042f)) { const float s = r.f(.8f, 1.9f); put(ME_WAXCOMB, p, yaw, s); addCollider(x, z, 1.4f * s, y + 1.6f * s); if (v < .5f) glows.push_back({p + vec3{0, 2 * s, 0}, {1.1f, .62f, .12f}, 9, false}); }
            else if (flat && pick(.020f * smooth(.33f, .60f, cl))) tree(ME_BLOSSOM, r.f(.85f, 1.6f), v < .18f ? vec3{.86f, .80f, .74f} : mix(vec3{.88f, .40f, .52f}, vec3{.92f, .58f, .64f}, v), .55f);
            else if (flat && pick(.0045f)) put(ME_BIGFLOWER, p, yaw, r.f(.7f, 1.5f), v < .3f ? vec3{.95f, .42f, .50f} : v < .6f ? vec3{.98f, .72f, .22f} : vec3{.72f, .48f, .92f});
            else if (pick(.014f)) put(ME_BUSH, p, yaw, r.f(.6f, 1.3f), v < .6f ? vec3{.78f, .36f, .48f} : vec3{.22f, .36f, .13f});
            else if (pick(.20f)) put(ME_FLOWER, p, yaw, r.f(.8f, 1.5f), v < .4f ? vec3{.95f, .50f, .62f} : v < .7f ? vec3{.95f, .90f, .84f} : vec3{.98f, .72f, .30f});
            else if (pick(.005f)) rock(ME_ROCK_B, r.f(.4f, 1.5f));
            else if (flat && pick(.003f)) { put(ME_BRAMBLE, p, yaw, r.f(.9f, 1.4f)); spikes.push_back({{x, y, z}, 1.35f, 9}); }
            break;
        case FEN:
            if (flat && pick(.0095f)) tree(ME_WILLOW, r.f(.8f, 1.3f), mix(vec3{.24f, .32f, .08f}, vec3{.34f, .34f, .08f}, v), .7f);
            else if (flat && pick(.018f * smooth(.30f, .58f, cl))) tree(ME_MANGROVE, r.f(.8f, 1.4f), mix(vec3{.12f, .20f, .05f}, vec3{.20f, .25f, .06f}, v), .7f);
            else if (pick(.045f)) put(ME_REED, p, yaw, r.f(.7f, 1.3f));
            else if (pick(.030f)) put(ME_FERN, p, yaw, r.f(.7f, 1.5f), {.14f, .24f, .05f});
            else if (pick(.008f)) { put(ME_GLOWPLANT, p, yaw, r.f(.8f, 1.6f), v < .6f ? vec3{1.f, .72f, .22f} : vec3{.62f, .95f, .30f}); if (v < .25f) glows.push_back({p + vec3{0, 1.2f, 0}, {.85f, .55f, .16f}, 9, false}); }
            else if (pick(.006f)) rock(ME_ROCK_B, r.f(.5f, 1.6f));
            else if (flat && pick(.0035f)) { put(ME_VENT, p, yaw, 1.1f, BI[b].rock * 3); vents.push_back({{x, y, z}, r.f(0, 6), GAS}); }
            break;
        default:
            if (flat && pick(.0085f)) tree(ME_WINDPINE, r.f(.8f, 1.6f), mix(vec3{.12f, .26f, .16f}, vec3{.24f, .32f, .16f}, v), .35f);
            else if (flat && pick(.004f)) tree(ME_TREE_A, r.f(.8f, 1.2f), v < .75f ? vec3{.52f, .25f, .33f} : vec3{.18f, .27f, .13f}, .5f);
            else if (flat && pick(.013f)) put(ME_DANDELION, p, yaw, r.f(.9f, 1.8f));
            else if (pick(.012f)) rock(v < .5f ? ME_ROCK_A : ME_ROCK_B, r.f(.5f, 2.6f));
            else if (pick(.11f)) put(ME_FLOWER, p, yaw, r.f(.7f, 1.2f), v < .5f ? vec3{.68f, .70f, .80f} : vec3{.74f, .46f, .24f});
        }
    }
    // Landmark rock towers.
    const vec3 tw[] = {{70, 1.5f, -168}, {-60, 1.2f, -215}, {-215, 1.3f, 60}, {190, 1.2f, 120}, {80, 1.1f, 330}, {-150, 1.4f, 395}, {-390, 1.3f, 60}, {-540, 1.5f, -120},
                       {410, 1.3f, 60}, {560, 1.5f, -140}, {250, 1.2f, -500}, {420, 1.5f, -400}, {-260, 1.3f, -530}, {-430, 1.4f, -390}, {140, 1.6f, 520}, {-30, 1.3f, 545}, {-240, 1.4f, 520},
                       {120, 1.4f, -760}, {-150, 1.6f, -860}, {90, 1.2f, -960}, {-90, 1.3f, -660}, {720, 1.3f, 300}, {520, 1.2f, 500}, {740, 1.5f, 500}, {-520, 1.2f, 480}, {-740, 1.3f, 340}, {-900, 1.2f, -180}};
    for (vec3 t : tw) {
        if (path(t.x, t.z) > 0 || inClimb(t.x, t.z, 12)) continue;
        float y = height(t.x, t.z); Biome b = biome(t.x, t.z);
        const Giant& g = GIANT[b][hashf(int(t.x) * 3, int(t.z)) < .5f]; const float tall = g.tall * t.y * .72f, s = tall / std::max(.1f, g_mesh[g.mesh].top); put(g.mesh, {t.x, y - tall * .03f - .6f, t.z}, hashf(int(t.x), int(t.z)) * TAU, s, g.tint); if (g.thick > 0) addCollider(t.x, t.z, g.thick * tall, y + tall); if (g.glow.x + g.glow.z > 0) glows.push_back({{t.x, y + 4, t.z}, g.glow, 22, false});
    }
    // One great landmark for each far land, to walk towards.
    auto big = [&](int mesh, float x, float z, float s, vec3 tint, float cr, float dy = -.3f) { float y = height(x, z); put(mesh, {x, y + dy, z}, x, s, tint); if (cr > 0) addCollider(x, z, cr, y + 30); };
    big(ME_ICESPIRE, -70, -900, 9, {.42f, .74f, 1.f}, 4); big(ME_ICESPIRE, 92, -838, 7, {.55f, .82f, 1.f}, 3); glows.push_back({{-70, height(-70, -900) + 12, -900}, {.30f, .62f, 1.05f}, 34, false}); glows.push_back({{92, height(92, -838) + 10, -838}, {.30f, .62f, 1.05f}, 28, false});
    for (vec4 a : {vec4{560, 330, 2.6f, .4f}, vec4{690, 360, 3.4f, 1.9f}, vec4{620, 480, 2.2f, 2.7f}, vec4{480, 340, 1.8f, 1.1f}}) { float y = height(a.x, a.y); put(ME_ARCH, {a.x, y - 1.2f, a.y}, a.w, a.z, BI[DUNES].rock * 2.4f); for (float e : {-1.f, 1.f}) addCollider(a.x + cosf(a.w) * 4 * a.z * e, a.y - sinf(a.w) * 4 * a.z * e, 1.25f * a.z, y + 7 * a.z); }
    big(ME_BLOSSOM, -585, 392, 4.6f, {.95f, .50f, .60f}, 2.4f, -1.2f); big(ME_BLOSSOM, -700, 500, 3.4f, {.92f, .80f, .80f}, 1.8f, -1.f);
    big(ME_MANGROVE, -800, -250, 3.6f, {.18f, .26f, .07f}, 2.6f, -.8f); big(ME_MANGROVE, -930, -330, 3.0f, {.16f, .24f, .06f}, 2.2f, -.8f); glows.push_back({{-800, height(-800, -250) + 5, -250}, {.95f, .62f, .20f}, 26, false});
    // Fires in Frostmere: the only warm places there.
    { Rng q(909); auto fire = [&](float x, float z) { float y = height(x, z); if (y < 1) return; put(ME_BRAZIER, {x, y, z}, x, 1); addCollider(x, z, .55f, y + 1.3f); glows.push_back({{x, y + 1.7f, z}, {1.9f, .85f, .26f}, 17, false, true}); };
      for (vec2 a : {vec2{-46, -520}, vec2{6, -596}, vec2{20, -668}, vec2{-28, -716}, vec2{-14, -790}, vec2{26, -826}}) fire(a.x + 5, a.y);
      for (int t = 0, made = 0; t < 900 && made < 20; t++) { float x = q.f(-240, 240), z = -800 + q.f(-240, 240); if (biome(x, z) != FROST || height(x, z) < 1.5f || normal(x, z).y < .92f || path(x, z) > .02f || inArena(x, z, 32) || inPool(x, z, 3)) continue; bool ok = true; for (auto& g : glows) ok = ok && !(g.fire && hypotf(g.p.x - x, g.p.z - z) < 48); near(x, z, [&](const Collider& c) { ok = ok && hypotf(c.x - x, c.z - z) > c.r + 1.5f; }); if (ok) fire(x, z), made++; } }
    // Wild food plants near where their species lives.
    for (int s = 0; s < STEW; s++) {
        Biome b = FD[s].biome; int want = s > PUFFPEAR ? 36 : 26;
        for (int t = 0, made = 0; t < 6000 && made < want; t++) {
            float spread = b == MEADOW ? 210.f : s > PUFFPEAR ? 235.f : 175.f;
            float x = BI[b].cx + r.f(-spread, spread), z = BI[b].cz + r.f(-spread, spread), y = height(x, z);
            if (biome(x, z) != b || y < 1.f || normal(x, z).y < .88f || path(x, z) > .02f || inYard(x, z, 6) || inPool(x, z, 4) || inArena(x, z, 30)) continue;
            bool ok = true;
            near(x, z, [&](const Collider& c) { ok = ok && hypotf(c.x - x, c.z - z) > c.r + 2.6f; });
            for (auto& o : plants) ok = ok && dist2d(o.p, {x, 0, z}) > 9;
            if (!ok) continue;
            Plant p; p.sp = s; p.p = {x, y, z}; p.yaw = r.f(0, TAU); p.size = r.f(.9f, 1.15f); p.count = 3 + r.i(3);
            for (float& f : p.ripe) f = r.f(.4f, 1.6f);
            plants.push_back(p); made++;
            if (FD[s].form == TREE) addCollider(x, z, .35f, y + 5);
        }
    }
    // Guarantee food right outside the front gates for the first few minutes.
    const vec3 starter[] = {{-78, 0, -14}, {-84, 1, 12}, {84, 0, 16}, {88, 1, -20}, {18, 0, 62}, {-16, 1, 58}, {-92, 0, 2}};
    for (vec3 s : starter) {
        Plant p; p.sp = int(s.y); p.p = {s.x, height(s.x, s.z), s.z}; p.count = 5;
        for (float& f : p.ripe) f = 1.2f;
        plants.push_back(p);
        if (p.sp == 0) addCollider(s.x, s.z, .35f, p.p.y + 5);
    }
    // Arenas.
    for (int b = 0; b < OUTER; b++) for (int i = 0; i < 11; i++) {
        float a = i * TAU / 11 + .2f, x = arena[b].x + cosf(a) * 27, z = arena[b].z + sinf(a) * 27;
        if (path(x, z) > .5f) continue;
        put(ME_STONE, {x, height(x, z) - .3f, z}, a + r.f(-.3f, .3f), r.f(.9f, 1.3f), BI[b].rock * 2.6f, r.f(.8f, 1.5f));
        addCollider(x, z, 1.1f, height(x, z) + 4);
    }
    for (int b = 0; b < OUTER; b++) put(ME_ALTAR, arena[b], 0, 1, BI[b].rock * 2.6f), addCollider(arena[b].x, arena[b].z, 1.1f, arena[b].y + 1.5f);
    // Ranch.
    put(ME_MARKET, market, PI, 1); put(ME_WORKSHOP, shop, PI, 1); put(ME_MILL, mill, 0, 1); put(ME_BENCH, bench, 0, 1); for (float x = -1.6f; x <= 1.7f; x += .8f) addCollider(bench.x + x, bench.z, .75f, bench.y + 1.6f);
    for (float x = -1.8f; x <= 1.9f; x += 1.2f) addCollider(market.x + x, market.z, .9f, market.y + 3), addCollider(shop.x + x, shop.z, .9f, shop.y + 3);
    addCollider(mill.x, mill.z, 2.4f, mill.y + 12);
    for (int i = 0; i < YARD_PLOTS; i++) put(ME_PLAQUE, plot[i].plaque, i < 4 ? 0 : PI, 1), addCollider(plot[i].plaque.x, plot[i].plaque.z, .25f, 5.5f);
    auto lamp = [&](float x, float z) { float y = height(x, z); put(ME_LAMP, {x, y, z}, x < 0 ? PI / 2 : -PI / 2, 1); addCollider(x, z, .2f, y + 3); glows.push_back({{x, y + 2.7f, z}, {1.55f, .84f, .32f}, 13, true}); };
    lamp(-5, -8); lamp(5, -8); lamp(-5, 8); lamp(5, 8); lamp(-33, 4.2f); lamp(33, 4.2f); lamp(-33, -7.2f); lamp(33, -7.2f); lamp(-58, -5); lamp(58, -5); lamp(5, 36); lamp(-3, 24);
    lamp(-120, -16); lamp(-205, -12); lamp(115, 9); lamp(200, 5); lamp(-15, 105); lamp(8, 178); lamp(90, -78); lamp(38, -135); lamp(-37, 25); lamp(37, 25);
    for (vec2 a : {vec2{-300, 146}, vec2{-408, 230}, vec2{-524, 322}, vec2{204, 104}, vec2{296, 182}, vec2{408, 254}, vec2{524, 326}, vec2{-524, -106}, vec2{-634, -184}, vec2{-740, -220}, vec2{-90, -396}, vec2{-60, -470}}) lamp(a.x, a.y);
    for (float x = -60; x < 60; x += 3) { if (fabsf(fabsf(x + 1.5f) - 33) < 3) continue; if (fabsf(x + 1.5f) > 5) put(ME_FENCE, {x + 1.5f, 4, 38}, 0, 1); if (fabsf(x + 1.5f) > 3) put(ME_FENCE, {x + 1.5f, 4, -38}, 0, 1); } // the gaps are gates to the fields and to the houses in the north
    for (float z = -38; z < 38; z += 3) if (fabsf(z + 3.5f) > 6) put(ME_FENCE, {-60, 4, z + 1.5f}, PI / 2, 1), put(ME_FENCE, {60, 4, z + 1.5f}, PI / 2, 1);
    const vec2 yard[] = {{-52, -32}, {54, -31}, {-54, 31}, {53, 32}, {-9, -34}, {28, -33}};
    for (vec2 t : yard) { put(hashf(int(t.x), 1) < .5f ? ME_TREE_A : ME_TREE_B, {t.x, 3.9f, t.y}, t.x, 1.05f, hashf(int(t.x), 2) < .3f ? vec3{.62f, .27f, .36f} : vec3{.16f, .28f, .09f}); addCollider(t.x, t.y, .5f, 10); }

    for (auto& [key, list] : cells) addRange(key.first, list);
}
void World::addRange(int mesh, const std::vector<Instance>& list) {
        PropRange pr{mesh, 0, 0, 0, 0, uint32_t(props.size()), uint32_t(list.size())};
        float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f, ys = 0, sm = 0;
        for (auto& i : list) { x0 = std::min(x0, i.pos.x); x1 = std::max(x1, i.pos.x); z0 = std::min(z0, i.pos.z); z1 = std::max(z1, i.pos.z); ys += i.pos.y; sm = std::max({sm, i.scale.x, i.scale.y}); props.push_back(i); }
        pr.x = (x0 + x1) / 2; pr.z = (z0 + z1) / 2; pr.y = ys / list.size(); pr.r = hypotf(x1 - x0, z1 - z0) / 2 + g_mesh[mesh].radius * sm;
        ranges.push_back(pr);
}

bool World::fits(float x, float z, float gap) const { // room for a raw material
        if (height(x, z) < .8f || normal(x, z).y < .84f || path(x, z) > .02f || inYard(x, z, 5)) return false;
        for (int b = 0; b < lands; b++) if (dist2d(arena[b], {x, 0, z}) < 30) return false;
        for (auto& p : pools) if (hypotf(p.x - x, p.z - z) < p.r + 3) return false;
        for (auto& n : nodes) if (hypotf(n.p.x - x, n.p.z - z) < gap) return false;
        for (auto& p : plants) if (hypotf(p.p.x - x, p.p.z - z) < 3.5f) return false;
        bool ok = true; near(x, z, [&](const Collider& c) { ok = ok && hypotf(c.x - x, c.z - z) > c.r + 1.5f; }); return ok; }
// Raw materials: every land has its own three kinds, and the road never runs over them.
void World::placeNodes() {
    Rng r(3131);
    auto put = [&](int m, float x, float z) { nodes.push_back({{x, height(x, z), z}, m, r.f(0, TAU), r.f(.88f, 1.25f), MAT[m].hits}); };
    for (int b = 0; b < OUTER; b++) for (int m : FOUND_IN[b]) for (int t = 0, made = 0; t < 2500 && made < 13; t++) {
        float s = b == MEADOW ? 215.f : b >= FROST ? 240.f : 185.f, x = BI[b].cx + r.f(-s, s), z = BI[b].cz + r.f(-s, s);
        if (biome(x, z) == b && fits(x, z, 12)) put(m, x, z), made++; }
    // The first ones lie close to home.
    for (int m : {MT_WOOD, MT_WOOD, MT_WOOD, MT_FIBRE, MT_FIBRE, MT_FIBRE, MT_STONE, MT_STONE}) for (int t = 0; t < 400; t++) { float a = r.f(0, TAU), d = r.f(75, 125), x = cosf(a) * d, z = sinf(a) * d; if (fits(x, z, 7)) { put(m, x, z); break; } }
    // Whatever stood on the fields moves to just outside them.
    for (size_t i = 0; i < nodes.size(); i++) if (inField(nodes[i].p.x, nodes[i].p.z, 2)) for (int t = 0; t < 800; t++) { float a = r.f(0, TAU), d = r.f(75, 130), x = cosf(a) * d, z = sinf(a) * d; if (!inField(x, z, 4) && fits(x, z, 7)) { nodes[i].p = {x, height(x, z), z}; break; } }
}

void World::clearGround(const std::vector<vec3>& bare, const std::vector<vec4>& lanes) {
    const vec2 lo{-24, -112}, hi{24, 0}; const int i0 = int((lo.x + half) / CELL), i1 = int((hi.x + half) / CELL), j0 = int((lo.y + half) / CELL), j1 = int((hi.y + half) / CELL); const bool first = wayWas.empty(); size_t k = 0;
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++, k += 2) {
        uint8_t* o = &way[size_t(j * grid + i) * 2]; if (first) wayWas.push_back(o[0]), wayWas.push_back(o[1]); else o[0] = wayWas[k], o[1] = wayWas[k + 1]; const float x = i * CELL - half, z = j * CELL - half;
        for (vec3 q : bare) if (hypotf(x - q.x, z - q.y) < q.z) o[1] = 255;
        for (vec4 q : lanes) { const float dx = q.z - q.x, dz = q.w - q.y, t = sat(((x - q.x) * dx + (z - q.y) * dz) / std::max(.01f, dx * dx + dz * dz)), d = hypotf(x - q.x - dx * t, z - q.y - dz * t); o[0] = std::max(o[0], uint8_t(235 * smooth(2.6f, .9f, d))); o[1] = std::max(o[1], uint8_t(255 * smooth(2.8f, 1.2f, d))); }
    }
    wayDirty = true;
}

// The fields come last, on top of a finished world, so everything beyond them stays exactly where it was in older saves.
void World::layFields() {
    const std::vector<float> was = h; const float R = 24; auto old = [&](float x, float z) { std::swap(h, const_cast<std::vector<float>&>(was)); float y = height(x, z); std::swap(h, const_cast<std::vector<float>&>(was)); return y; };
    for (int j = 0; j < grid; j++) for (int i = 0; i < grid; i++) {
        float x = i * CELL - half, z = j * CELL - half, d = std::min(std::max(fabsf(x) - 56, fabsf(z) - 82), std::max(fabsf(x) - 12, fabsf(z + 70) - 33)); for (int f = 4; f < FIELDS; f++) d = std::min(d, std::max(fabsf(x - field[f].c.x), fabsf(z - field[f].c.z)) - 23); if (d > R) continue;
        size_t id = size_t(j * grid + i); h[id] = mix(4.f, h[id], smooth(0, R, d)); uint8_t* o = &way[size_t(id) * 2];
        for (auto& f : field) if (f.has(x, z)) {
            float sz = f.c.z > 0 ? 1.f : -1.f, lane = fabsf((z - f.c.z) * sz - 1.2f), gate = (z - f.c.z) * sz < 2 ? fabsf(x - f.c.x) : 99.f; if (fabsf(x - f.c.x) > 17) lane = 99;
            float w = std::min(lane, gate) + (vnoise(x * .3f, z * .3f, 0, 4) - .5f) * 1.6f; o[0] = std::max(o[0], uint8_t(235 * smooth(2.8f, 1.3f, w))); o[1] = std::max<uint8_t>(o[1], uint8_t(std::max(150.f, 255 * smooth(3.4f, 2.f, w))));
            for (int k = YARD_PLOTS; k < PLOTS; k++) if (fabsf(x - plot[k].c.x) < 8.2f && fabsf(z - plot[k].c.z) < 8.2f) o[1] = 255;
        }
    }
    auto lift = [&](float x, float z) { return fabsf(x) < 224 + R + 2 && fabsf(z) < 128 + R + 2 ? height(x, z) - old(x, z) : 0.f; };
    auto taken = [&](float x, float z, float pad) { return inField(x, z, pad) || (fabsf(x) < 11.5f && z < -40.5f && z > -101); }; // the strip in the north is kept clear for the houses of friends
    auto clear = [&](auto& list, auto at) { std::erase_if(list, [&](auto& q) { return taken(at(q).x, at(q).z, 1); }); for (auto& q : list) at(q).y += lift(at(q).x, at(q).z); };
    std::vector<Instance> all; std::swap(all, props); std::vector<PropRange> rs; std::swap(rs, ranges);
    for (auto& g : rs) { std::vector<Instance> keep; for (uint32_t i = g.first; i < g.first + g.count; i++) { Instance q = all[i]; if (taken(q.pos.x, q.pos.z, fabsf(q.pos.z) < 38.5f ? -1.f : 1.f)) continue; q.pos.y += lift(q.pos.x, q.pos.z); keep.push_back(q); } if (!keep.empty()) addRange(g.mesh, keep); }
    clear(plants, [](auto& q) -> vec3& { return q.p; }); clear(glows, [](auto& q) -> vec3& { return q.p; }); clear(spikes, [](auto& q) -> vec3& { return q.p; }); clear(vents, [](auto& q) -> vec3& { return q.p; });
    for (auto& q : nodes) q.p.y += lift(q.p.x, q.p.z);
    std::vector<Collider> cs; std::swap(cs, col); for (auto& b : buckets) b.clear(); for (auto& c : cs) if (!taken(c.x, c.z, c.z * c.z < 38 * 38 ? -1.f : 1.f)) addCollider(c.x, c.z, c.r, c.top + lift(c.x, c.z));
    for (vec3 s : {vec3{10.5f, 0, 62}, vec3{-9.5f, 1, 58}}) { Plant p; p.sp = int(s.y); p.p = {s.x, height(s.x, s.z), s.z}; p.count = 5; for (float& f : p.ripe) f = 1.2f; plants.push_back(p); if (p.sp == 0) addCollider(s.x, s.z, .35f, p.p.y + 5); } // the first food by the south gate, beside the road now
    std::map<int, std::vector<Instance>> add; auto put = [&](int mesh, vec3 p, float yaw, float s = 1) { add[mesh * 256 + int((p.x + 256) / 64) * 16 + int((p.z + 256) / 64)].push_back({p, yaw, {s, s, s}, hashf(int(p.x * 7), int(p.z * 7)), {1, 1, 1}, 0}); };
    for (int k = 0; k < FIELDS; k++) {
        const Field& f = field[k]; float sx = f.c.x > 0 ? 1.f : -1.f, sz = f.c.z > 0 ? 1.f : -1.f;
        for (float t = -19.5f; t < 21; t += 3) { const bool front = fabsf(f.c.z) > 60 || fabsf(f.c.x + t) > 60; put(ME_FENCE, {f.c.x + t, 4, f.c.z + FIELD_HALF * sz}, 0); if (!SITE[k].shared || k < 4) put(ME_FENCE, {f.c.x - FIELD_HALF * sx, 4, f.c.z + t}, PI / 2); put(ME_FENCE, {f.c.x + FIELD_HALF * sx, 4, f.c.z + t}, PI / 2); if (front && k > 3 && fabsf(t) > 2.9f) put(ME_FENCE, {f.c.x + t, 4, f.c.z - FIELD_HALF * sz}, 0); }
        for (vec2 a : {vec2{f.c.x, f.c.z + 9 * sz}, vec2{f.c.x + 19 * sx, f.c.z + 1.2f * sz}, vec2{f.c.x - 19 * sx, f.c.z + 1.2f * sz}}) { put(ME_LAMP, {a.x, 4, a.y}, a.x < 0 ? PI / 2 : -PI / 2); addCollider(a.x, a.y, .2f, 7); glows.push_back({{a.x, 6.7f, a.y}, {1.55f, .84f, .32f}, 13, true}); }
    }
    for (int i = YARD_PLOTS; i < PLOTS; i++) put(ME_PLAQUE, plot[i].plaque, plot[i].plaque.z > plot[i].c.z ? 0 : PI), addCollider(plot[i].plaque.x, plot[i].plaque.z, .25f, 5.5f);
    for (auto& [key, list] : add) addRange(key / 256, list);
}
