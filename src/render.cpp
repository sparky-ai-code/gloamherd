#include "render.h"
#include "shaders.h"
#include "textures.h"
#include <cstring>
#include <map>
Settings g_set; Stats g_stats; mat4 g_viewProj;
namespace {
struct FrameData {
    mat4 vp, shadow[2];
    vec4 cam, sun, sunCol, ambSky, ambGnd, zenith, horizon, fog, misc, sunReal, moon, player;
    vec4 lp[16], lc[16], grassA[BIOMES], grassB[BIOMES], ground[BIOMES], rock[BIOMES], look[BIOMES], fx[BIOMES], glow[BIOMES], lit[BIOMES], cap[BIOMES], wall[BIOMES], band[BIOMES];
} F;
GLuint ubo, vboMesh, iboMesh, vboProps, vboDyn, vaoProps, vaoDyn, vaoEmpty, vaoTerrain, vaoGrass, vaoWater, vaoDisc, vaoPart, vboPart;
GLuint texHeight, texLandI, texWay, texLandW, texNoise, texGround, texLeaf, texShadow, fboShadow[2], texIcons;
GLuint fboHdr, texHdr, rbDepth, fboBloom[5], texBloom[5]; int hdrW, hdrH, bw[5], bh[5];
GLuint qWater, fboHdrC, fboCopy, texCopy, texCopyZ, fboAO, texAO, fboRay[2], texRay[2]; int rw, rh;
Program pAO, pAOBlur, pRayMask, pRayBlur;
Program pTerrain, pGrass, pObj, pShadow, pWhole, pPlain, pLeafZ, pSolidZ, pWaterSeen, pSky, pWater, pDisc, pWall, pPart, pDown, pUp, pPost;
struct Lod { uint32_t first, count; } terrainLod[5];
constexpr int BLADES = 1500; constexpr float TILE = 8;
uint32_t discCount;

struct Key { float h; vec3 sun, sky, gnd, zen, hor, fog; float stars; };
const Key KEYS[] = {
    {0, {.24f, .33f, .58f}, {.054f, .076f, .155f}, {.014f, .019f, .034f}, {.007f, .012f, .042f}, {.024f, .042f, .092f}, {.020f, .032f, .068f}, 1},
    {4.6f, {.22f, .30f, .54f}, {.054f, .076f, .155f}, {.014f, .019f, .034f}, {.009f, .014f, .046f}, {.030f, .044f, .092f}, {.024f, .034f, .070f}, 1},
    {5.5f, {.05f, .05f, .09f}, {.090f, .088f, .160f}, {.035f, .030f, .040f}, {.035f, .050f, .150f}, {.300f, .170f, .180f}, {.130f, .105f, .150f}, .35f},
    {6.5f, {1.90f, .90f, .46f}, {.270f, .260f, .340f}, {.105f, .082f, .070f}, {.090f, .135f, .290f}, {.740f, .400f, .250f}, {.390f, .285f, .270f}, 0},
    {8.8f, {2.15f, 1.62f, 1.05f}, {.350f, .435f, .530f}, {.150f, .138f, .094f}, {.072f, .195f, .440f}, {.420f, .490f, .530f}, {.320f, .385f, .430f}, 0},
    {12.5f, {2.40f, 2.08f, 1.62f}, {.390f, .490f, .600f}, {.170f, .165f, .110f}, {.060f, .185f, .460f}, {.330f, .480f, .600f}, {.295f, .385f, .455f}, 0},
    {16.4f, {2.25f, 1.66f, 1.00f}, {.310f, .365f, .450f}, {.135f, .115f, .075f}, {.078f, .175f, .400f}, {.500f, .450f, .410f}, {.350f, .355f, .375f}, 0},
    {18.3f, {2.15f, .86f, .34f}, {.290f, .250f, .350f}, {.115f, .078f, .066f}, {.105f, .105f, .270f}, {.860f, .360f, .200f}, {.430f, .260f, .260f}, 0},
    {19.3f, {.10f, .07f, .10f}, {.110f, .100f, .190f}, {.042f, .034f, .048f}, {.045f, .045f, .160f}, {.360f, .170f, .200f}, {.170f, .115f, .175f}, .25f},
    {20.6f, {.21f, .28f, .50f}, {.062f, .078f, .160f}, {.017f, .021f, .038f}, {.012f, .017f, .062f}, {.050f, .055f, .115f}, {.036f, .042f, .088f}, .9f},
    {24, {.24f, .33f, .58f}, {.054f, .076f, .155f}, {.014f, .019f, .034f}, {.007f, .012f, .042f}, {.024f, .042f, .092f}, {.020f, .032f, .068f}, 1}};

struct Frustum {
    vec4 p[6];
    explicit Frustum(const mat4& m) {
        auto row = [&](int i) { return vec4{m.m[i], m.m[4 + i], m.m[8 + i], m.m[12 + i]}; };
        vec4 r3 = row(3);
        for (int i = 0; i < 6; i++) {
            vec4 r = row(i / 2); float s = i % 2 ? -1.f : 1.f;
            p[i] = {r3.x + s * r.x, r3.y + s * r.y, r3.z + s * r.z, r3.w + s * r.w};
            float l = sqrtf(p[i].x * p[i].x + p[i].y * p[i].y + p[i].z * p[i].z);
            p[i] = {p[i].x / l, p[i].y / l, p[i].z / l, p[i].w / l};
        }
    }
    bool sphere(vec3 c, float r) const { for (auto& q : p) if (q.x * c.x + q.y * c.y + q.z * c.z + q.w < -r) return false; return true; }
};
// How far each prop is worth drawing.
float propRange(int m) {
    switch (m) {
    case ME_FLOWER: return 62; case ME_FERN: case ME_REED: return 95; case ME_CORAL: case ME_GLOWPLANT: case ME_URCHIN: case ME_BRAMBLE: case ME_LILY: return 130;
    case ME_BUSH: case ME_FENCE: case ME_BARREL: return 180; case ME_ROCK_A: case ME_ROCK_B: case ME_DANDELION: case ME_VENT: return 230; case ME_LAMP: case ME_SNOWMAN: case ME_BIGFLOWER: case ME_RIBS: return 260; case ME_CRYSTAL: return 270; case ME_CAVEROOF0: case ME_CAVEROOF1: case ME_ARCH: case ME_ICESPIRE: return 900;
    case ME_BIGFERN: return 130; case ME_FANCORAL: case ME_GUMDROP: case ME_TOMB: case ME_SHELL: return 190; case ME_PUMPKIN: case ME_TERMITE: case ME_COGSTONE: case ME_DRAGONEGG: case ME_TORO: case ME_METEOR: return 270; case ME_CANE: case ME_LOLLIPOP: case ME_PIPES: case ME_SKULL: case ME_OBELISK: return 340; case ME_BAMBOO: return 330; case ME_GATE: return 700;
    case ME_HONEYPOT: case ME_WAXCOMB: case ME_COLUMNS: return 260; case ME_KELP: case ME_SEAGRASS: case ME_TUBES: case ME_ANEMONE: case ME_STARFISH: case ME_BRAINCORAL: return 95; case ME_TABLECORAL: case ME_JUGS: case ME_PILLAR: return 130; case ME_SEARUIN: return 220; case ME_BLOCK: return 700;
    case ME_TREE_FAR: return 520; default: return m >= ME_PD0 && m < ME_BLOCK ? 260 : m > ME_BLOCK && m <= ME_GEARWHEEL ? 480 : 480;
    }
}
void instAttribs(GLuint buf) {
    glBindBuffer(GL_ARRAY_BUFFER, vboMesh);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, p));
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, n));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), (void*)offsetof(Vertex, col));
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), (void*)offsetof(Vertex, mat));
    glBindBuffer(GL_ARRAY_BUFFER, buf);
    for (GLuint k = 0; k < 3; k++) { glEnableVertexAttribArray(5 + k); glVertexAttribPointer(5 + k, 4, GL_FLOAT, GL_FALSE, sizeof(Instance), (void*)(size_t(k) * 16)); glVertexAttribDivisor(5 + k, 1); }
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, iboMesh);
}
GLuint simpleVao(const std::vector<float>& v, int comps, const std::vector<uint32_t>& idx) {
    GLuint a, b, e; glGenVertexArrays(1, &a); glBindVertexArray(a); glGenBuffers(1, &b); glBindBuffer(GL_ARRAY_BUFFER, b);
    glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(v.size() * 4), v.data(), GL_STATIC_DRAW);
    int st = comps * 4; for (int k = 0; k * 4 < comps; k++) { int n = std::min(4, comps - k * 4); glEnableVertexAttribArray(GLuint(k)); glVertexAttribPointer(GLuint(k), n, GL_FLOAT, GL_FALSE, st, (void*)(size_t(k) * 16)); }
    glGenBuffers(1, &e); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, e); glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(idx.size() * 4), idx.data(), GL_STATIC_DRAW);
    return a;
}
// What grows in the sea stands close together, so far away it is drawn with a lighter list of triangles: points that lie in one small cell and face the same way become one point.
static std::vector<uint32_t> lighter(const Mesh& m) {
    vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; for (auto& v : m.v) { const vec3 p = v.p; lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)}; hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)}; }
    const float size = std::max({hi.x - lo.x, hi.y - lo.y, hi.z - lo.z}); std::vector<uint32_t> out, to(m.v.size());
    for (float cell = size * .03f; cell < size * .16f; cell *= 1.25f) {
        std::map<uint64_t, uint32_t> at; out.clear();
        for (size_t k = 0; k < m.v.size(); k++) { const vec3 q = (vec3(m.v[k].p) - lo) * (1 / cell), n = m.v[k].n; const uint64_t side = uint64_t(n.x > 0) | uint64_t(n.y > 0) << 1 | uint64_t(n.z > 0) << 2; to[k] = at.try_emplace(uint64_t(q.x) << 40 | uint64_t(q.y) << 22 | uint64_t(q.z) << 4 | side, uint32_t(k)).first->second; }
        for (size_t k = 0; k + 2 < m.i.size(); k += 3) { const uint32_t a = to[m.i[k]], b = to[m.i[k + 1]], c = to[m.i[k + 2]]; if (a != b && b != c && a != c) out.insert(out.end(), {a, b, c}); }
        if (out.size() * 4 < m.i.size()) break;
    }
    return out;
}
enum Part { WHOLE, SOLID, LEAVES, SPARSE };
void drawMesh(int m, uint32_t first, uint32_t count, Part part = WHOLE) {
    const Mesh& me = g_mesh[m]; if (part == SPARSE) {
        glDrawElementsInstancedBaseInstance(GL_TRIANGLES, GLsizei(me.farCount), GL_UNSIGNED_INT, (void*)(size_t(me.farIndex) * 4), GLsizei(count), first); g_stats.draws++; g_stats.tris += int(me.farCount / 3 * count); g_stats.by[m] += int(me.farCount / 3 * count); return;
    }
    const uint32_t from = part == LEAVES ? me.solidCount : 0, n = (part == SOLID ? me.solidCount : me.indexCount) - from; if (!n) return;
    glDrawElementsInstancedBaseInstance(GL_TRIANGLES, GLsizei(n), GL_UNSIGNED_INT, (void*)(size_t(me.firstIndex + from) * 4), GLsizei(count), first);
    g_stats.draws++; g_stats.tris += int(n / 3 * count); g_stats.by[m] += int(n / 3 * count);
}
void renderIcons() {
    const int C = ICON_PX, K = ICON_COLS; texIcons = makeTex(C * K, C * K, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, nullptr, GL_LINEAR, GL_CLAMP_TO_EDGE);
    GLuint fb, z; glGenFramebuffers(1, &fb); glBindFramebuffer(GL_FRAMEBUFFER, fb); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texIcons, 0);
    z = makeTex(C * K, C * K, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, GL_NEAREST, GL_CLAMP_TO_EDGE); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, z, 0);
    glViewport(0, 0, C * K, C * K); glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); glEnable(GL_DEPTH_TEST);
    pObj.use(); pObj.set("uIcon", 1.f); pObj.set("uUseModel", 1.f); pObj.set("uDepth", 0.f); pObj.set("uFade", 1e6f);
    auto one = [&](int cell, int mesh, vec3 tint, float s, float y, float yaw, float pitch) {
        glViewport((cell % K) * C, (cell / K) * C, C, C);
        Instance in{{0, 0, 0}, 0, {1, 1, 1}, .3f, tint, 0}; glBindBuffer(GL_ARRAY_BUFFER, vboDyn); glBufferData(GL_ARRAY_BUFFER, sizeof in, &in, GL_STREAM_DRAW);
        pObj.set("uModel", rotX(pitch) * rotY(yaw) * scale({s, s, s}) * translate({0, y, 0})); pObj.set("uProj", ortho(-1, 1, -1, 1, -4, 4)); drawMesh(mesh, 0, 1);
    };
    glBindVertexArray(vaoDyn);
    for (int s = 0; s < FOODS; s++) one(IC_FOOD0 + s, ME_FOOD0 + s, {1, 1, 1}, 3.3f, 0, .5f, .25f);
    for (int s = 0; s < SPECIES; s++) {
        one(IC_RUBY0 + s, ME_RUBY, SP[s].rubyCol, 4.1f, .02f, .35f, .45f);
        float top = g_mesh[ME_LING0 + s].top, wide = g_mesh[ME_LING0 + s].wide;
        one(IC_LING0 + s, ME_LING0 + s, {1, 1, 1}, std::min(1.86f / (top + .08f), .96f / wide), -top / 2, .28f, .12f);
    }
    for (int s = 0; s < MATERIALS; s++) one(IC_MAT0 + s, ME_MAT0 + s, {1, 1, 1}, 3.0f, 0, .5f, .35f);
    for (int s = 0; s < PARTS; s++) one(IC_PART0 + s, ME_PART0 + s, {1, 1, 1}, 3.1f, 0, .45f, .40f);
    glEnable(GL_BLEND); glBlendFuncSeparate(GL_ONE, GL_ZERO, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    for (int c = IC_MACH0; c < ICONS; c++) { const Picture P = pictureOf(c); glViewport((c % K) * C, (c / K) * C, C, C); const float z = .95f / P.size; for (auto& q : P.look) { Instance in{q.at, q.yaw, q.scale, .3f, q.tint, q.finish}; glBufferData(GL_ARRAY_BUFFER, sizeof in, &in, GL_STREAM_DRAW); mat4 M = rotX(P.pitch) * rotY(P.yaw) * scale({z, z, z}) * translate(q.at - P.mid) * rotY(q.yaw) * scale(q.scale); in.yaw = 0; in.scale = {1, 1, 1}; glBufferData(GL_ARRAY_BUFFER, sizeof in, &in, GL_STREAM_DRAW); pObj.set("uModel", M); pObj.set("uProj", ortho(-1, 1, -1, 1, -9, 9)); const bool glass = q.mesh == ME_JAR; if (glass) glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ZERO, GL_ONE), glDepthMask(GL_FALSE); drawMesh(q.mesh, 0, 1); if (glass) glBlendFuncSeparate(GL_ONE, GL_ZERO, GL_ONE, GL_ONE_MINUS_SRC_ALPHA), glDepthMask(GL_TRUE); } }
    glDisable(GL_BLEND);
    one(IC_COIN, ME_COIN, {1, 1, 1}, 5.6f, 0, .45f, .1f); one(IC_SPARK, ME_SPARK, {1.f, .72f, .25f}, 4.f, 0, 0, 0);
    pObj.set("uIcon", 0.f); glBindFramebuffer(GL_FRAMEBUFFER, 0); glDeleteFramebuffers(1, &fb); glDeleteTextures(1, &z);
    glActiveTexture(GL_TEXTURE15); glBindTexture(GL_TEXTURE_2D, texIcons); glGenerateMipmap(GL_TEXTURE_2D); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
}
} // namespace
int iconOf(ItemId i) { return (i.kind == K_FOOD ? IC_FOOD0 : i.kind == K_RUBY ? IC_RUBY0 : i.kind == K_MAT ? IC_MAT0 : i.kind == K_PART ? IC_PART0 : IC_LING0) + i.sp; }

Profiler g_prof;
static double nowMs() { LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return double(t.QuadPart) * 1000 / double(f.QuadPart); }
void Profiler::begin() { n = 0; at.clear(); mark(""); }
void Profiler::mark(const char* name) { if (!on) return; if (q.size() <= n) { q.push_back(0); glGenQueries(1, &q.back()); } glQueryCounter(q[n], GL_TIMESTAMP); at.push_back(nowMs()); if (n) { if (laps.size() < n) laps.push_back({name}); } n++; }
void Profiler::end() { if (!on) return; GLuint64 last = 0; for (size_t i = 0; i < n; i++) { GLuint64 t; glGetQueryObjectui64v(q[i], GL_QUERY_RESULT, &t); if (i) laps[i - 1].gpu += double(t - last) / 1e6, laps[i - 1].cpu += at[i] - at[i - 1]; last = t; } }
void renderInit() {
    pTerrain.build("terrain", VS_TERRAIN, FS_TERRAIN); pGrass.build("grass", VS_GRASS, FS_GRASS); pObj.build("object", VS_OBJ, FS_OBJ); pShadow.build("shadow", VS_OBJ_SHADOW, FS_OBJ_SHADOW); pWhole.build("object whole", VS_OBJ, FS_OBJ_WHOLE); pPlain.build("object plain", VS_OBJ, FS_OBJ_PLAIN); pWaterSeen.build("water seen", VS_WATER, FS_WATER_SEEN); glGenQueries(1, &qWater); pLeafZ.build("leaf depth", VS_OBJ, FS_LEAF_DEPTH); pSolidZ.build("solid depth", VS_OBJ, GLSL_COMMON + "void main(){}");
    pSky.build("sky", VS_SCREEN, FS_SKY); pWater.build("water", VS_WATER, FS_WATER); pDisc.build("disc", VS_DISC, FS_DISC); pWall.build("wall", VS_WALL, FS_WALL); pPart.build("particle", VS_PART, FS_PART);
    pDown.build("down", VS_SCREEN, FS_DOWN); pUp.build("up", VS_SCREEN, FS_UP); pPost.build("post", VS_SCREEN, FS_POST);
    pAO.build("ao", VS_SCREEN, FS_AO); pAOBlur.build("ao blur", VS_SCREEN, FS_AOBLUR); pRayMask.build("ray mask", VS_SCREEN, FS_RAYMASK); pRayBlur.build("ray blur", VS_SCREEN, FS_RAYBLUR);
    glGenBuffers(1, &ubo); glBindBuffer(GL_UNIFORM_BUFFER, ubo); glBufferData(GL_UNIFORM_BUFFER, sizeof F, nullptr, GL_STREAM_DRAW); glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
    texHeight = makeTex(GRID, GRID, GL_R32F, GL_RED, GL_FLOAT, g_world.h.data(), GL_LINEAR, GL_CLAMP_TO_EDGE);
    texLandI = makeTex(GRID, GRID, GL_RGBA8UI, GL_RGBA_INTEGER, GL_UNSIGNED_BYTE, g_world.landI.data(), GL_NEAREST, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); texWay = makeTex(GRID, GRID, GL_RG8, GL_RG, GL_UNSIGNED_BYTE, g_world.way.data(), GL_LINEAR, GL_CLAMP_TO_EDGE); glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    texLandW = makeTex(GRID, GRID, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, g_world.landW.data(), GL_NEAREST, GL_CLAMP_TO_EDGE); bindTex(16, GL_TEXTURE_2D, texLandW);
    Textures t = bakeTextures();
    texNoise = makeTex(256, 256, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, t.noise.data(), GL_LINEAR, GL_REPEAT, true);
    texLeaf = makeTex(256, 256, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, t.leaf.data(), GL_LINEAR, GL_CLAMP_TO_EDGE, true); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 4);
    glGenTextures(1, &texGround); glActiveTexture(GL_TEXTURE15); glBindTexture(GL_TEXTURE_2D_ARRAY, texGround);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, TEX, TEX, TEX_LAYERS, 0, GL_RGBA, GL_UNSIGNED_BYTE, t.ground.data()); glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D_ARRAY, 0x84FE, 4.f); // anisotropy
    glGenTextures(1, &texShadow); glBindTexture(GL_TEXTURE_2D_ARRAY, texShadow); glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT24, 2048, 2048, 2, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(2, fboShadow); for (int c = 0; c < 2; c++) { glBindFramebuffer(GL_FRAMEBUFFER, fboShadow[c]); glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, texShadow, 0, c); glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE); }
    // One vertex and index buffer holds every mesh.
    std::vector<Vertex> av; std::vector<uint32_t> ai;
    for (Mesh& m : g_mesh) { m.firstIndex = uint32_t(ai.size()); m.indexCount = uint32_t(m.i.size()); uint32_t o = uint32_t(av.size()); for (int leaf = 0; leaf < 2; leaf++) { for (size_t k = 0; k + 2 < m.i.size(); k += 3) if ((m.v[m.i[k]].mat == M_LEAF) == bool(leaf)) for (size_t e = 0; e < 3; e++) ai.push_back(m.i[k + e] + o); if (!leaf) m.solidCount = uint32_t(ai.size()) - m.firstIndex; } const int id = int(&m - g_mesh); if (id == ME_FANCORAL || id == ME_CORAL || id == ME_SHELL || (id >= ME_KELP && id <= ME_TABLECORAL)) { m.farIndex = uint32_t(ai.size()); for (uint32_t k : lighter(m)) ai.push_back(k + o); m.farCount = uint32_t(ai.size()) - m.farIndex; } av.insert(av.end(), m.v.begin(), m.v.end()); m.v = {}; m.i = {}; }
    glGenBuffers(1, &vboMesh); glBindBuffer(GL_ARRAY_BUFFER, vboMesh); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(av.size() * sizeof(Vertex)), av.data(), GL_STATIC_DRAW);
    glGenBuffers(1, &vboProps); glBindBuffer(GL_ARRAY_BUFFER, vboProps); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(g_world.props.size() * sizeof(Instance)), g_world.props.data(), GL_STATIC_DRAW);
    glGenBuffers(1, &vboDyn); glGenBuffers(1, &iboMesh);
    glGenVertexArrays(1, &vaoProps); glBindVertexArray(vaoProps); instAttribs(vboProps); glBufferData(GL_ELEMENT_ARRAY_BUFFER, GLsizeiptr(ai.size() * 4), ai.data(), GL_STATIC_DRAW);
    glGenVertexArrays(1, &vaoDyn); glBindVertexArray(vaoDyn); instAttribs(vboDyn); glGenVertexArrays(1, &vaoEmpty);
    { // Terrain chunk grids with skirts
        std::vector<float> v; std::vector<uint32_t> ix;
        for (int l = 0; l < 5; l++) {
            int n = 64 >> l; uint32_t o = uint32_t(v.size() / 3), w = uint32_t(n + 3), first = uint32_t(ix.size());
            for (int j = -1; j <= n + 1; j++) for (int i = -1; i <= n + 1; i++) { bool sk = i < 0 || j < 0 || i > n || j > n; v.insert(v.end(), {float(std::clamp(i, 0, n)) / n, sk ? 1.5f + 2.f * l : 0.f, float(std::clamp(j, 0, n)) / n}); }
            for (uint32_t j = 0; j + 1 < w; j++) for (uint32_t i = 0; i + 1 < w; i++) { uint32_t a = o + j * w + i; ix.insert(ix.end(), {a, a + w, a + 1, a + 1, a + w, a + w + 1}); }
            terrainLod[l] = {first, uint32_t(ix.size()) - first};
        }
        vaoTerrain = simpleVao(v, 3, ix);
    }
    { // Grass tile
        std::vector<float> v; std::vector<uint32_t> ix; Rng r(99);
        for (int b = 0; b < BLADES; b++) {
            float x = r.f(0, TILE), z = r.f(0, TILE), a = r.f(), c = r.f(), d = r.f(), e = r.f(); uint32_t o = uint32_t(v.size() / 8);
            const float sd[5] = {-1, 1, -1, 1, 0}, tt[5] = {0, 0, .5f, .5f, 1};
            for (int k = 0; k < 5; k++) v.insert(v.end(), {x, z, sd[k], tt[k], a, c, d, e});
            ix.insert(ix.end(), {o, o + 1, o + 2, o + 2, o + 1, o + 3, o + 2, o + 3, o + 4});
        }
        vaoGrass = simpleVao(v, 8, ix);
    }
    { // Water: rings of quads so far vertices stay cheap
        const float R = 2600; vaoWater = simpleVao({-R, 0, -R, R, 0, -R, -R, 0, R, R, 0, R}, 3, {0, 2, 1, 1, 2, 3});
        std::vector<float> v{0, 0, 0}; std::vector<uint32_t> ix; const int S = 48, K = 8;
        for (int k = 1; k <= K; k++) for (int s = 0; s < S; s++) v.insert(v.end(), {cosf(s * TAU / S) * k / K * 1.01f, 0, sinf(s * TAU / S) * k / K * 1.01f});
        for (uint32_t s = 0; s < uint32_t(S); s++) { uint32_t t = (s + 1) % S; ix.insert(ix.end(), {0, 1 + t, 1 + s}); for (uint32_t k = 0; k + 1 < uint32_t(K); k++) ix.insert(ix.end(), {1 + k * S + s, 1 + k * S + t, 1 + (k + 1) * S + s, 1 + k * S + t, 1 + (k + 1) * S + t, 1 + (k + 1) * S + s}); }
        discCount = uint32_t(ix.size()); vaoDisc = simpleVao(v, 3, ix);
    }
    glGenVertexArrays(1, &vaoPart); glBindVertexArray(vaoPart); glGenBuffers(1, &vboPart); glBindBuffer(GL_ARRAY_BUFFER, vboPart);
    for (GLuint k = 0; k < 3; k++) { glEnableVertexAttribArray(k); glVertexAttribPointer(k, 4, GL_FLOAT, GL_FALSE, sizeof(Particle), (void*)(size_t(k) * 16)); glVertexAttribDivisor(k, 1); }
    auto v4 = [](vec3 c, float w) { return vec4{c.x, c.y, c.z, w}; };
    for (int i = 0; i < BIOMES; i++) { F.grassA[i] = v4(BI[i].grassA, BI[i].grass); F.grassB[i] = v4(BI[i].grassB, 0); F.ground[i] = v4(BI[i].ground, 0); F.rock[i] = v4(BI[i].rock, 0); const LandLook& L = LOOK[i]; F.look[i] = {L.layer, L.scale, L.blade, L.bump}; F.fx[i] = {L.crack, L.petals, L.snow, L.sand}; F.glow[i] = v4(L.glow, L.bare); F.lit[i] = v4(L.lit, 0); F.wall[i] = {CLIFF[i].layer, CLIFF[i].scale, CLIFF[i].width, 0}; F.band[i] = v4(CLIFF[i].band, CLIFF[i].bands); F.cap[i] = v4(L.snow > 0 ? BI[i].ground * 1.5f : L.sand > 0 || L.crack > 0 ? BI[i].ground : BI[i].grassB, 0); }
    bindTex(0, GL_TEXTURE_2D, texHeight); bindTex(1, GL_TEXTURE_2D, texLandI); bindTex(2, GL_TEXTURE_2D, texWay); bindTex(3, GL_TEXTURE_2D, texNoise); bindTex(4, GL_TEXTURE_2D_ARRAY, texGround); bindTex(5, GL_TEXTURE_2D, texLeaf); bindTex(6, GL_TEXTURE_2D_ARRAY, texShadow);
    glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof F, &F);
    renderIcons(); bindTex(10, GL_TEXTURE_2D, texIcons);
}
void renderResize() { hdrW = 0; }
static void ensureTargets(int w, int h) {
    if (hdrW == w && hdrH == h) return;
    if (fboHdr) { glDeleteFramebuffers(1, &fboHdr); glDeleteFramebuffers(1, &fboHdrC); glDeleteTextures(1, &texHdr); glDeleteTextures(1, &rbDepth); glDeleteFramebuffers(5, fboBloom); glDeleteTextures(5, texBloom); glDeleteFramebuffers(1, &fboCopy); glDeleteFramebuffers(1, &fboAO); glDeleteFramebuffers(2, fboRay); glDeleteTextures(1, &texCopy); glDeleteTextures(1, &texCopyZ); glDeleteTextures(1, &texAO); glDeleteTextures(2, texRay); }
    hdrW = w; hdrH = h;
    texHdr = makeTex(w, h, GL_R11F_G11F_B10F, GL_RGB, GL_FLOAT, nullptr, GL_LINEAR, GL_CLAMP_TO_EDGE); rbDepth = makeTex(w, h, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, GL_NEAREST, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &fboHdr); glBindFramebuffer(GL_FRAMEBUFFER, fboHdr); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texHdr, 0); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, rbDepth, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) fatal("render target incomplete");
    auto fb = [](GLuint& f, GLuint col, GLuint z) { glGenFramebuffers(1, &f); glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, col, 0); if (z) glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, z, 0); };
    texCopy = makeTex(w, h, GL_R11F_G11F_B10F, GL_RGB, GL_FLOAT, nullptr, GL_LINEAR, GL_CLAMP_TO_EDGE); texCopyZ = makeTex(w, h, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, GL_NEAREST, GL_CLAMP_TO_EDGE); fb(fboCopy, texCopy, texCopyZ);
    glGenFramebuffers(1, &fboHdrC); glBindFramebuffer(GL_FRAMEBUFFER, fboHdrC); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texHdr, 0); // colour alone, for passes that read the depth
    texAO = makeTex(w / 2, h / 2, GL_RG16F, GL_RG, GL_FLOAT, nullptr, GL_NEAREST, GL_CLAMP_TO_EDGE); fb(fboAO, texAO, 0); rw = w / 4; rh = h / 4;
    for (int i = 0; i < 2; i++) { texRay[i] = makeTex(rw, rh, GL_R16F, GL_RED, GL_FLOAT, nullptr, GL_LINEAR, GL_CLAMP_TO_EDGE); fb(fboRay[i], texRay[i], 0); }
    glGenFramebuffers(5, fboBloom);
    for (int i = 0; i < 5; i++) { bw[i] = std::max(2, w >> (i + 1)); bh[i] = std::max(2, h >> (i + 1)); texBloom[i] = makeTex(bw[i], bh[i], GL_R11F_G11F_B10F, GL_RGB, GL_FLOAT, nullptr, GL_LINEAR, GL_CLAMP_TO_EDGE); glBindFramebuffer(GL_FRAMEBUFFER, fboBloom[i]); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texBloom[i], 0); }
}
bool worldToScreen(vec3 p, int w, int h, vec2& out) {
    vec4 c = xform4(g_viewProj, p); if (c.w < .1f) return false;
    out = {(c.x / c.w * .5f + .5f) * w, (.5f - c.y / c.w * .5f) * h}; return true;
}
static void setAtmosphere(const Scene& s) {
    int k = 0; while (KEYS[k + 1].h < s.hour) k++;
    const Key &a = KEYS[k], &b = KEYS[k + 1]; float t = sat((s.hour - a.h) / (b.h - a.h));
    static float smoothW[BIOMES] = {1}; float w[BIOMES]; g_world.weights(s.cam.x, s.cam.z, w);
    static float last = -99; float r = s.time - last; r = (r < 0 || r > 1) ? 1 : damp(1.4f, r); last = s.time;
    vec3 sky{0, 0, 0}, fog{0, 0, 0}; float light = 0, dens = 0;
    for (int i = 0; i < BIOMES; i++) { smoothW[i] = mix(smoothW[i], w[i], r); sky += BI[i].skyTint * smoothW[i]; fog += BI[i].fogTint * smoothW[i]; light += BI[i].light * smoothW[i]; dens += BI[i].fog * smoothW[i]; }
    auto v4 = [](vec3 c, float x) { return vec4{c.x, c.y, c.z, x}; };
    float br = g_set.bright, L = light * br, amb = mix(light, 1, .22f) * br;
    // In the Hollow the night is no darker than its day, which is already almost night.
    float dayA = (s.hour - 5.5f) / 13.4f, sa = dayA >= 0 && dayA <= 1 ? dayA * PI : PI + fmodf(s.hour - 18.9f + 24, 24) / 10.6f * PI;
    vec3 sun = norm({cosf(sa) * .92f, sinf(sa), .42f}), moon = norm({-cosf(sa) * .85f, -sinf(sa) * .9f, .5f}); bool day = sun.y > 0;
    vec3 d = day ? sun : moon; d.y = std::max(d.y, .16f); d = norm(d);
    float night = 1 - smooth(-.06f, .14f, sun.y);
    vec3 sc = mix(a.sun, b.sun, t) * L * (sky * .5f + vec3{.5f, .5f, .5f});
    sc *= smooth(0, .07f, fabsf(sun.y));
    F.sun = v4(d, 1 - night); F.sunCol = v4(sc, night);
    F.ambSky = v4(mix(a.sky, b.sky, t) * sky * amb, .0030f * dens); F.ambGnd = v4(mix(a.gnd, b.gnd, t) * amb, 1.f + smoothW[HIGHFELL] * .9f);
    F.zenith = v4(mix(a.zen, b.zen, t) * sky * br, .45f + .4f * (vnoise(s.time * .004f, 3.f)) + smoothW[HIGHFELL] * .2f);
    F.horizon = v4(mix(a.hor, b.hor, t) * fog * br, std::max(mix(a.stars, b.stars, t), smoothW[HOLLOW] * .85f + smoothW[STARFALL] + smoothW[HEART] * .9f + smoothW[HAUNT] * .5f)); F.fog = v4(mix(a.fog, b.fog, t) * fog * br, smoothW[HOLLOW] + smoothW[AURORA] * 4.f);
    if (s.dark > 0) { const float k = 1 - .925f * s.dark; for (vec4* q : {&F.sunCol, &F.ambSky, &F.ambGnd, &F.zenith, &F.horizon}) q->x *= k, q->y *= k, q->z *= k; } /* no daylight in a cave */ F.sunReal = v4(sun, 0); F.moon = v4(moon, 0); F.player = v4(s.feet, 0);
}
static bool diver = false; // the camera is under water
static void drawProps(Program& p, const Frustum& fr, vec3 cam, float maxD, bool shadow, Part part = WHOLE) {
    glBindVertexArray(vaoProps); int lastFade = -1; using Range = std::remove_reference_t<decltype(g_world.ranges[0])>; static std::vector<std::pair<float, const Range*>> seen; seen.clear();
    const Cave* in_ = diver ? g_world.caveAt(cam.x, cam.z) : nullptr; if (in_ && cam.y > in_->under()) in_ = nullptr;
    static std::vector<PropRange> close; static vec3 at{1e9f, 0, 0}; static size_t had = 0; // the patches of the sea around here, picked anew after a few metres
    if (diver) { maxD = std::min(maxD, 62.f); if (hypotf(cam.x - at.x, cam.z - at.z) > 8 || had != g_world.sea.size()) { at = cam; had = g_world.sea.size(); close.clear(); for (auto& r : g_world.sea) if (hypotf(r.x - cam.x, r.z - cam.z) - r.r < 72) close.push_back(r); } }
    for (auto* list : {&g_world.ranges, &close}) if (list == &g_world.ranges || diver) for (auto& r : *list) {
        float far_ = propRange(r.mesh) * r.big, d = hypotf(r.x - cam.x, r.z - cam.z) - r.r;
        if (in_ && r.mesh != ME_CAVEROOF0 && r.mesh != ME_CAVEROOF1 && hypotf(r.x - in_->c.x, r.z - in_->c.z) > in_->R + r.r) continue; // rock hides everything outside this cave
        if (d > std::min(far_, maxD) || !fr.sphere({r.x, r.y, r.z}, r.r + 4)) continue;
        if (shadow && (r.mesh == ME_FLOWER || r.mesh == ME_REED || r.mesh == ME_GLOWPLANT)) continue;
        seen.push_back({d, &r});
    }
    if (!shadow) std::sort(seen.begin(), seen.end(), [](auto& a, auto& b) { return a.first < b.first; }); // near things first, so what they hide is never shaded
    for (auto& [d, q] : seen) {
        const auto& r = *q; const float far_ = propRange(r.mesh) * r.big;
        int m = r.mesh; if ((m == ME_TREE_A || m == ME_TREE_B) && d > (shadow ? 40 : 110)) m = ME_TREE_FAR;
        if (int(far_) != lastFade) { p.set("uFade", far_); lastFade = int(far_); }
        drawMesh(m, r.first, r.count, g_mesh[m].farCount && part != LEAVES && (shadow || d > 14) ? SPARSE : part);
    }
}
void renderScene(Scene& s, int W, int H, GLuint target) {
    g_stats = Stats();
    int w = std::max(64, int(W * g_set.scale)), h = std::max(64, int(H * g_set.scale)); ensureTargets(w, h);
    setAtmosphere(s);
    vec3 fwd{sinf(s.yaw) * cosf(s.pitch), sinf(s.pitch), cosf(s.yaw) * cosf(s.pitch)};
    if (g_world.wayDirty) { g_world.wayDirty = false; GLint was = 0; glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &was); glBindTexture(GL_TEXTURE_2D, texWay); glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 840, GRID, 200, GL_RG, GL_UNSIGNED_BYTE, &g_world.way[size_t(840 * GRID) * 2]); glPixelStorei(GL_UNPACK_ALIGNMENT, 4); glBindTexture(GL_TEXTURE_2D, GLuint(was)); } // the ground around the houses changed
    mat4 view = rotZ(s.roll) * lookAt(s.cam, s.cam + fwd, {0, 1, 0}), proj = perspective(s.fov, float(W) / H, .08f, 1500);
    F.vp = proj * view; g_viewProj = F.vp; F.cam = {s.cam.x, s.cam.y, s.cam.z, s.time};
    // Closest lights win.
    float night = F.sunCol.w; std::vector<LightSrc>& L = s.lights;
    for (auto& g : g_world.glows) { float d = len(g.p - s.cam); if (d > 95) continue; float k = g.night ? sat(night * 1.3f) : 1; if (k > .02f) L.push_back({g.p, g.r, g.col * (k * smooth(95, 70, d))}); }
    std::sort(L.begin(), L.end(), [&](auto& a, auto& b) { return len(a.p - s.cam) - a.r < len(b.p - s.cam) - b.r; });
    int nl = std::min<int>(16, int(L.size())); for (int i = 0; i < nl; i++) { F.lp[i] = {L[size_t(i)].p.x, L[size_t(i)].p.y, L[size_t(i)].p.z, L[size_t(i)].r}; F.lc[i] = {L[size_t(i)].c.x, L[size_t(i)].c.y, L[size_t(i)].c.z, 0}; }
    F.misc = {float(nl), float(w), float(h), s.underwater ? 1.f : 0.f}; diver = s.underwater;
    // Dynamic instances, packed by mesh.
    static std::vector<Instance> dyn; dyn.clear(); uint32_t off[MESHES];
    s.add(ME_MILL_BLADES, g_world.mill + vec3{0, 8.6f, 2.5f}, 0, {1, 1, 1});
    for (int m = 0; m < MESHES; m++) { off[m] = uint32_t(dyn.size()); dyn.insert(dyn.end(), s.inst[m].begin(), s.inst[m].end()); }
    uint32_t vmAt = uint32_t(dyn.size()); dyn.push_back({{0, 0, 0}, 0, {1, 1, 1}, .3f, {1, 1, 1}, 0}); dyn.push_back({{0, 0, 0}, 0, {1, 1, 1}, .3f, s.vm.fill, 0}); for (auto& q : s.vm.parts) dyn.push_back({{0, 0, 0}, 0, {1, 1, 1}, .3f, q.tint, q.finish}); const uint32_t ownAt = uint32_t(dyn.size()); for (auto& q : s.own) dyn.push_back(q.second);
    glBindBuffer(GL_ARRAY_BUFFER, vboDyn); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(dyn.size() * sizeof(Instance)), dyn.data(), GL_STREAM_DRAW);
    vec3 sun{F.sun.x, F.sun.y, F.sun.z};
    // Mill blades turn around z, which plain instances cannot express, so they use the model path.
    auto drawDyn = [&](Program& p, bool farShadowPass, Part part) {
        glBindVertexArray(vaoDyn); p.set("uFade", 400.f);
        for (int m = 0; m < MESHES; m++) if (!s.inst[m].empty() && m != ME_MILL_BLADES && !(farShadowPass && m >= ME_LING0 && m < ME_FOOD0)) drawMesh(m, off[m], uint32_t(s.inst[m].size()), part);
    };
    static int frame = 0; frame++;
    static mat4 farShadow;
    glEnable(GL_DEPTH_TEST); glDepthMask(GL_TRUE); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glDepthFunc(GL_LEQUAL);
    bool doFar = frame % 3 == 1 || frame < 4 || len(vec3{farShadow.m[12], 0, 0}) == 0;
    for (int c = 0; c < 2; c++) {
        float R = c ? 95.f : 21.f; vec3 ctr = s.cam + norm({fwd.x, 0, fwd.z}) * (c ? 62.f : 14.f);
        mat4 lv = lookAt(sun * 200, {0, 0, 0}, {0, 1, 0}); vec3 lc = xform(lv, ctr); float tx = 2 * R / 2048; lc.x = floorf(lc.x / tx) * tx; lc.y = floorf(lc.y / tx) * tx;
        mat4 lp = ortho(lc.x - R, lc.x + R, lc.y - R, lc.y + R, -lc.z - 160, -lc.z + 160) * lv;
        if (c && !doFar) { F.shadow[1] = farShadow; continue; }
        F.shadow[c] = lp; if (c) farShadow = lp;
    }
    glBindBuffer(GL_UNIFORM_BUFFER, ubo); glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof F, &F);
    g_prof.mark("setup");
    glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.6f, 3.f); glViewport(0, 0, 2048, 2048);
    for (int c = 0; c < 2; c++) {
        if (c && !doFar) continue;
        glBindFramebuffer(GL_FRAMEBUFFER, fboShadow[c]); glClear(GL_DEPTH_BUFFER_BIT); if (!g_set.shadows) continue;
        pShadow.use(); pShadow.set("uUseModel", 0.f); pShadow.set("uProj", F.shadow[c]); drawProps(pShadow, Frustum(F.shadow[c]), s.cam, c ? 170.f : 60.f, true); drawDyn(pShadow, c == 1, WHOLE); // far creatures keep only their soft ground shadow
    }
    g_prof.mark("shadows");
    glDisable(GL_POLYGON_OFFSET_FILL);
    Frustum fr(F.vp);
    glBindFramebuffer(GL_FRAMEBUFFER, fboHdr); glViewport(0, 0, w, h); glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    auto blades = rotZ(s.mill);
    auto objPass = [&] {
        auto ready = [](Program& p) { p.use(); p.set("uUseModel", 0.f); p.set("uIcon", 0.f); p.set("uDepth", 1.f); }; auto all = [&](Program& still, Program& p, Part part) { ready(still); drawProps(still, fr, s.cam, 1e6f, false, part); if (&p != &still) ready(p); drawDyn(p, false, part); };
        // Indoors the walls hide nearly everything. With their depth known first, nothing behind them is shaded.
        if (s.indoors) { glColorMask(0, 0, 0, 0); pSolidZ.use(); pSolidZ.set("uUseModel", 0.f); pSolidZ.set("uDepth", 1.f); drawDyn(pSolidZ, false, SOLID); glColorMask(1, 1, 1, 1); }
        all(pPlain, pWhole, SOLID); for (size_t k = 0; k < s.own.size(); k++) glBindVertexArray(vaoDyn), drawMesh(s.own[k].first, ownAt + uint32_t(k), 1, SOLID);
        // Leaves overlap a lot. Find the front one first, then shade only that.
        glColorMask(0, 0, 0, 0); all(pLeafZ, pLeafZ, LEAVES); glColorMask(1, 1, 1, 1); glDepthFunc(GL_EQUAL); glDepthMask(GL_FALSE); all(pPlain, pPlain, LEAVES); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); pObj.use();
    };
    // The horn covers a fifth of the screen. Drawn first into the front sliver of the depth range, it stops the world behind it from being shaded.
    auto horn = [&](bool glass) {
        const mat4 lens = perspective(.95f, float(W) / H, .02f, 10); auto hold = [&](Program& p) { p.use(); p.set("uUseModel", 1.f); p.set("uDepth", 0.f); p.set("uIcon", 0.f); p.set("uModel", s.vm.m); p.set("uProj", lens); };
        auto parts = [&](Program& p) { hold(p); for (size_t k = 0; k < s.vm.parts.size(); k++) drawMesh(s.vm.parts[k].mesh, vmAt + 2 + uint32_t(k), 1); if (s.vm.hasFill && !s.vm.hand) drawMesh(ME_JARFILL, vmAt + 1, 1); };
        glDepthRange(0, .01); glBindVertexArray(vaoDyn);
        // Its parts lie over each other, and the worked metal is dear to shade. So depth first, then only what is in front.
        if (!glass) { glColorMask(0, 0, 0, 0); parts(pSolidZ); glColorMask(1, 1, 1, 1); glDepthFunc(GL_EQUAL); glDepthMask(GL_FALSE); parts(pWhole); glDepthFunc(GL_LEQUAL); glDepthMask(GL_TRUE); pWhole.set("uUseModel", 0.f); pObj.use(); }
        else if (hold(pObj); !s.vm.hand) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); pObj.set("uAlpha", 1.f); glDepthMask(GL_FALSE); glColorMask(1, 1, 1, 0); drawMesh(ME_JAR, vmAt, 1); glColorMask(1, 1, 1, 1); glDepthMask(GL_TRUE); glDisable(GL_BLEND); pObj.set("uAlpha", 0.f); }
        pObj.set("uUseModel", 0.f); glDepthRange(0, 1);
    };
    if (s.vm.show) horn(false);
    objPass();
    { // Mill blades: baked quad rotation through instanced copies is not possible, so rotate on the model path but light as world.
        mat4 M = translate(g_world.mill + vec3{0, 8.6f, 2.5f}) * blades; if (len(g_world.mill - s.cam) < 420) { glBindVertexArray(vaoDyn); pObj.set("uUseModel", 1.f); pObj.set("uModel", M); pObj.set("uDepth", 1.f); drawMesh(ME_MILL_BLADES, vmAt, 1); pObj.set("uUseModel", 0.f); }
    }
    g_prof.mark("objects");
    if (g_set.grass > 0) {
        float R = g_set.grass == 1 ? 38.f : g_set.grass == 2 ? 60.f : 84.f; pGrass.use(); glBindVertexArray(vaoGrass); GLint ut = pGrass.loc("uTile"); int n = int(R / TILE) + 1, cx = int(floorf(s.cam.x / TILE)), cz = int(floorf(s.cam.z / TILE));
        for (int j = -n; j <= n; j++) for (int i = -n; i <= n; i++) {
            float x = (cx + i) * TILE, z = (cz + j) * TILE, mx = x + TILE / 2, mz = z + TILE / 2, d = hypotf(mx - s.cam.x, mz - s.cam.z); if (d > R + 4) continue;
            float gw[BIOMES]; g_world.weights(mx, mz, gw); float den = 0; for (int b = 0; b < BIOMES; b++) den += gw[b] * BI[b].grass; if (den < .03f) continue;
            float y = g_world.height(mx, mz); if (y < -1 || !fr.sphere({mx, y, mz}, 7.5f)) continue;
            float q = d < 12 ? 1.f : clampf(powf(12 / d, 1.05f), .16f, 1); int cnt = int(BLADES * q * (g_set.grass == 1 ? .6f : 1.f)) * 9;
            glUniform4f(ut, x, z, R, 0); glDrawElements(GL_TRIANGLES, cnt, GL_UNSIGNED_INT, nullptr); g_stats.draws++; g_stats.tris += cnt / 3;
        }
    }
    g_prof.mark("grass");
    pTerrain.use(); glBindVertexArray(vaoTerrain); GLint uc = pTerrain.loc("uChunk"); struct Chunk { float d, x, z; }; static std::vector<Chunk> chunks; chunks.clear();
    constexpr int SIDE = int(2 * HALF_WORLD / 64); static const std::vector<float> top = [] { std::vector<float> t(size_t(SIDE) * SIDE, -99.f); for (int j = 0; j < SIDE; j++) for (int i = 0; i < SIDE; i++) for (int b = 0; b <= 64; b += 4) for (int a = 0; a <= 64; a += 4) { float& q = t[size_t(j * SIDE + i)]; q = std::max(q, g_world.height(i * 64 - HALF_WORLD + a, j * 64 - HALF_WORLD + b)); } return t; }(); // the highest spot of every piece
    for (int j = 0; j < SIDE; j++) for (int i = 0; i < SIDE; i++) {
        const float x = i * 64 - HALF_WORLD, z = j * 64 - HALF_WORLD, high = top[size_t(j * SIDE + i)]; if (const float away = hypotf(x + 32 - s.cam.x, z + 32 - s.cam.z); diver ? away > 135 : high < -9 || (high < -3 && away > 260)) continue; const float cy = g_world.height(x + 32, z + 32); // the deep sea floor cannot be seen from afar
        if (!fr.sphere({x + 32, cy, z + 32}, 64)) continue; chunks.push_back({hypotf(x + 32 - s.cam.x, z + 32 - s.cam.z), x, z});
    }
    std::sort(chunks.begin(), chunks.end(), [](auto& a, auto& b) { return a.d < b.d; });
    for (auto& [far_, x, z] : chunks) {
        const float d = std::max(0.f, far_ - 45); const int l = d < 45 ? 0 : d < 130 ? 1 : d < 300 ? 2 : d < 900 ? 3 : 4;
        glUniform3f(uc, x, z, 64); glDrawElements(GL_TRIANGLES, GLsizei(terrainLod[l].count), GL_UNSIGNED_INT, (void*)(size_t(terrainLod[l].first) * 4)); g_stats.draws++; g_stats.tris += int(terrainLod[l].count / 3);
    }
    g_prof.mark("terrain");
    mat4 inv = inverse(F.vp);
    // The way from the camera to a pixel, for one metre of depth, is linear across the screen. That turns depth into a position without a matrix.
    auto through = [&](float x, float y) { vec4 q = xform4(inv, {x, y, 1}); vec3 k = vec3{q.x / q.w, q.y / q.w, q.z / q.w} - s.cam; return k * (1 / dot(k, fwd)); };
    const vec3 ray0 = through(-1, -1), rayX = through(1, -1) - ray0, rayY = through(-1, 1) - ray0;
    if (g_set.effects) { // contact shadows go on before anything transparent
        glDisable(GL_DEPTH_TEST); glDepthMask(GL_FALSE); glBindVertexArray(vaoEmpty); bindTex(12, GL_TEXTURE_2D, rbDepth);
        glBindFramebuffer(GL_FRAMEBUFFER, fboAO); glViewport(0, 0, w / 2, h / 2); pAO.use(); pAO.set("uRay0", ray0); pAO.set("uRayX", rayX); pAO.set("uRayY", rayY); pAO.set("uAspect", float(W) / H); glDrawArrays(GL_TRIANGLES, 0, 3);
        bindTex(14, GL_TEXTURE_2D, texAO); glBindFramebuffer(GL_FRAMEBUFFER, fboHdrC); glViewport(0, 0, w, h); glEnable(GL_BLEND); glBlendFunc(GL_DST_COLOR, GL_ZERO);
        pAOBlur.use(); pAOBlur.set("uTexel", vec2{2.f / w, 2.f / h}); glDrawArrays(GL_TRIANGLES, 0, 3); glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glBindFramebuffer(GL_FRAMEBUFFER, fboHdr);
    }
    g_prof.mark("contact");
    pSky.use(); pSky.set("uInv", inv); glBindVertexArray(vaoEmpty); glDepthMask(GL_FALSE); glDrawArrays(GL_TRIANGLES, 0, 3);
    g_prof.mark("sky");
    vec4 sc = xform4(F.vp, s.cam + vec3{F.sunReal.x, F.sunReal.y, F.sunReal.z} * 500); vec2 sunUV{sc.x / sc.w * .5f + .5f, sc.y / sc.w * .5f + .5f}; float ray = 0;
    if (g_set.effects) {
        // Water bends the picture behind it, which takes a copy. The graphics chip itself checks whether any water shows and skips the copy when none does.
        glBindVertexArray(vaoWater); pWaterSeen.use(); glColorMask(0, 0, 0, 0); glBeginQuery(GL_ANY_SAMPLES_PASSED, qWater); glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr); glEndQuery(GL_ANY_SAMPLES_PASSED); glColorMask(1, 1, 1, 1);
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fboHdr); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, fboCopy); glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
        glBeginConditionalRender(qWater, GL_QUERY_WAIT); glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST); glEndConditionalRender();
        bindTex(13, GL_TEXTURE_2D, texCopy); bindTex(12, GL_TEXTURE_2D, texCopyZ);
        if (sc.w > 0) ray = smooth(1.05f, .45f, std::max(fabsf(sunUV.x - .5f), fabsf(sunUV.y - .5f))) * (1 - night) * smooth(-.05f, .08f, F.sunReal.y);
        if (ray > .01f) { glDisable(GL_DEPTH_TEST); glBindVertexArray(vaoEmpty); glViewport(0, 0, rw, rh); bindTex(7, GL_TEXTURE_2D, texHdr); glBindFramebuffer(GL_FRAMEBUFFER, fboRay[0]); pRayMask.use(); pRayMask.set("uSunUV", sunUV); pRayMask.set("uAspect", float(W) / H); glDrawArrays(GL_TRIANGLES, 0, 3);
            pRayBlur.use(); pRayBlur.set("uSunUV", sunUV); pRayBlur.set("uLen", .35f); glBindFramebuffer(GL_FRAMEBUFFER, fboRay[1]); bindTex(14, GL_TEXTURE_2D, texRay[0]); glDrawArrays(GL_TRIANGLES, 0, 3); pRayBlur.set("uLen", .85f); glBindFramebuffer(GL_FRAMEBUFFER, fboRay[0]); bindTex(14, GL_TEXTURE_2D, texRay[1]); glDrawArrays(GL_TRIANGLES, 0, 3); glEnable(GL_DEPTH_TEST); }
        glBindFramebuffer(GL_FRAMEBUFFER, fboHdr); glViewport(0, 0, w, h);
    }
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    g_prof.mark("rays");
    pWater.use(); pWater.set("uSSR", g_set.effects ? 1.f : 0.f); glBindVertexArray(vaoWater); glDepthMask(GL_TRUE); glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, nullptr);
    g_prof.mark("water");
    pDisc.use(); glBindVertexArray(vaoDisc); GLint ud = pDisc.loc("uDisc"), um = pDisc.loc("uMode"), ucol = pDisc.loc("uCol"), uk = pDisc.loc("uK");
    auto disc = [&](vec3 p, float r, int mode, vec4 c, float k) { if (!fr.sphere(p, r + 1)) return; glUniform4f(ud, p.x, p.y, p.z, r); glUniform1i(um, mode); glUniform4f(ucol, c.x, c.y, c.z, c.w); glUniform1f(uk, k); glDrawElements(GL_TRIANGLES, GLsizei(discCount), GL_UNSIGNED_INT, nullptr); g_stats.draws++; };
    for (auto& p : g_world.pools) if (hypotf(p.x - s.cam.x, p.z - s.cam.z) < 460) disc({p.x, p.y, p.z}, p.r, p.kind == LAVA ? 0 : p.kind == TOXIC ? 1 : p.kind == ICE ? 5 : p.kind == SYRUP ? 7 : 6, {}, 0);
    glDepthMask(GL_FALSE); for (auto& d : s.discs) disc(d.p, d.r, d.mode, d.col, d.k);
    if (!s.walls.empty()) { pWall.use(); glBindVertexArray(vaoEmpty); for (auto& q : s.walls) { pWall.set("uA", vec4{q.a.x, q.a.y, q.a.z, q.h}); pWall.set("uB", vec4{q.b.x, q.b.y, q.b.z, len(q.b - q.a)}); pWall.set("uCol", q.col); pWall.set("uLay", q.lay); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); g_stats.draws++; } }
    if (!s.glow.empty() || !s.soft.empty()) {
        pPart.use(); pPart.set("uSoft", g_set.effects ? 1.f : 0.f); glBindVertexArray(vaoPart); pPart.set("uRight", vec3{view.m[0], view.m[4], view.m[8]}); pPart.set("uUp", vec3{view.m[1], view.m[5], view.m[9]}); glBindBuffer(GL_ARRAY_BUFFER, vboPart);
        auto go = [&](std::vector<Particle>& v, GLenum dst) { if (v.empty()) return; glBlendFunc(GL_SRC_ALPHA, dst); glBufferData(GL_ARRAY_BUFFER, GLsizeiptr(v.size() * sizeof(Particle)), v.data(), GL_STREAM_DRAW); glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, GLsizei(v.size())); };
        go(s.soft, GL_ONE_MINUS_SRC_ALPHA); go(s.glow, GL_ONE);
    }
    glDepthMask(GL_TRUE); glDisable(GL_BLEND);
    g_prof.mark("effects");
    if (s.vm.show) horn(true);
    g_prof.mark("horn");
    glDisable(GL_DEPTH_TEST); glBindVertexArray(vaoEmpty);
    pDown.use(); for (int i = 0; i < 5; i++) { glBindFramebuffer(GL_FRAMEBUFFER, fboBloom[i]); glViewport(0, 0, bw[i], bh[i]); bindTex(7, GL_TEXTURE_2D, i ? texBloom[i - 1] : texHdr); pDown.set("uTexel", i ? vec2{.5f / bw[i - 1], .5f / bh[i - 1]} : vec2{1.f / w, 1.f / h}); pDown.set("uFirst", i ? 0.f : 1.f); glDrawArrays(GL_TRIANGLES, 0, 3); }
    glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE); pUp.use(); for (int i = 3; i >= 0; i--) { glBindFramebuffer(GL_FRAMEBUFFER, fboBloom[i]); glViewport(0, 0, bw[i], bh[i]); bindTex(7, GL_TEXTURE_2D, texBloom[i + 1]); pUp.set("uTexel", vec2{1.f / bw[i + 1], 1.f / bh[i + 1]}); glDrawArrays(GL_TRIANGLES, 0, 3); }
    g_prof.mark("bloom");
    glDisable(GL_BLEND); glBindFramebuffer(GL_FRAMEBUFFER, target); glViewport(0, 0, W, H); pPost.use(); bindTex(7, GL_TEXTURE_2D, texHdr); bindTex(8, GL_TEXTURE_2D, texBloom[0]);
    pPost.set("uTexel", vec2{1.f / w, 1.f / h}); pPost.set("uExposure", .80f); pPost.set("uHurt", s.hurt); pPost.set("uBlack", s.black); pPost.set("uUnder", s.underwater ? 1.f : 0.f); pPost.set("uTime", fmodf(s.time, 100)); pPost.set("uGloom", s.gloom); pPost.set("uCold", s.cold); bindTex(14, GL_TEXTURE_2D, texRay[0]); pPost.set("uRay", diver ? 0.f : ray * .30f); pPost.set("uRayCol", vec3{F.sunCol.x, F.sunCol.y, F.sunCol.z}); { float bw_[BIOMES]; g_world.weights(s.cam.x, s.cam.z, bw_); float heat = 0; for (int b = 0; b < BIOMES; b++) heat += bw_[b] * RULE[b].heat; pPost.set("uHeat", g_set.effects ? heat : 0.f); } glDrawArrays(GL_TRIANGLES, 0, 3);
    g_prof.mark("final");
}
static GLuint fboRef() { static GLuint f = 0; if (!f) { GLuint t = makeTex(1280, 720, GL_R11F_G11F_B10F, GL_RGB, GL_FLOAT, nullptr, GL_LINEAR, GL_CLAMP_TO_EDGE); glGenFramebuffers(1, &f); glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0); } return f; }
void renderReference() {
    glBindFramebuffer(GL_FRAMEBUFFER, fboRef()); glViewport(0, 0, 1280, 720); glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glBindVertexArray(vaoEmpty); pSky.use(); pSky.set("uInv", inverse(F.vp)); for (int i = 0; i < 4; i++) glDrawArrays(GL_TRIANGLES, 0, 3); glEnable(GL_DEPTH_TEST);
}
