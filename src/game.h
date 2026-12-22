#pragma once
#include "render.h"
#include "audio.h"
#include <string>
struct Input {
    float dyaw = 0, dpitch = 0, fwd = 0, side = 0;
    bool jump = false, sprint = false, suck = false, shoot = false, interact = false;
    int slot = -1, wheel = 0;
};
struct Slot { ItemId id; int n = 0; std::vector<float> builds; }; // builds: how big each carried creature is, so it comes out the size it went in
float randomBuild(); // small, big, and now and then a giant
constexpr float CHILDHOOD = 150; // seconds a hatched baby takes to grow up
struct Ling {
    int sp; float build = randomBuild(); vec3 p, v; float yaw = 0, sq = 1, sqv = 0, timer = 1, hunger = .7f, digest = -1, happy = 0, blink = 0, seed = 0, sucked = 0, startle = 0, noPull = 0;
    float order = 0, act = 0, grow = 1, flat = 1, fat = 0, born = 0, beat = 0, under = 0; int mixA = -1, mixB = -1; vec3 fromA, fromB; float buildA = 1, buildB = 1; bool first = false; bool bred = false; float mom = 0, dad = 0, young = 0; /* bred: hatches from an egg; mom and dad are the seeds of its parents; young: seconds until it is fully grown */ // behaviour: ability timer, size, height, belly, appearing, digging
    float size() const { return SP[sp].size * build * (1 - .52f * std::min(1.f, young / CHILDHOOD)); }
    bool tame = false, ground = false, dead = false, air = false, dig = false, fresh = true; int pen = -1;
};
constexpr float EGG_SECONDS = 8.2f, EGG_MEET = 1.7f, EGG_LAID = 3.4f, EGG_SHAKE = 6.9f; // stages of breeding
constexpr float MIX_SECONDS = 5.2f, MIX_MEET = 1.25f, MIX_SQUISH = 1.65f, MIX_SWELL = 4.35f; // stages of combining
struct Item { ItemId id; vec3 p, v; float age = 0, spin = 0; bool dead = false, thrown = false, lob = false; }; // lob: shot by the cannon, flies over everything until it lands
struct Foe { int biome; vec3 p, v; float yaw = 0, hp = 1, maxHp = 1, sq = 1, sqv = 0, timer = 1, shot = 2, flash = 0, seed = 0, fade = 0; bool ground = false, dead = false; };
struct Shot { vec3 p, v; float r, dmg, life; bool foe; vec3 col; };
struct Strike { vec3 p; float r, t, total, dmg; vec3 col; };
struct Ring { vec3 p; float r, speed, maxR, dmg; bool hit; vec3 col; };
enum BossState { B_IDLE, B_WARN, B_ACT };
struct Boss { bool on = false; int biome = 0; vec3 p, v; float yaw = 0, hp = 1, sq = 1, sqv = 0, t = 0, flash = 0; BossState st = B_IDLE; int attack = 0, step = 0; bool air = false; };
enum PlotType { P_EMPTY, P_PEN, P_GARDEN };
struct PlotState { PlotType type = P_EMPTY; bool up[PEN_UPGRADES] = {}; int crop = -1, feeder[FOODS] = {}, chest[SPECIES] = {}; float feedT = 0; };
struct Part { vec3 p, v; float life, max, s0, s1; vec4 col; int type; float grav, spin; bool add; };
struct Popup { vec3 p; std::string s; vec4 col; float t; };
struct Toast { std::string s; float t; };
struct Treasure { vec3 p; bool open; };
enum Panel { PANEL_NONE, PANEL_TITLE, PANEL_PAUSE, PANEL_PLOT, PANEL_MARKET, PANEL_SHOP, PANEL_MAP, PANEL_HOUSE, PANEL_DEAD, PANEL_WIN, PANEL_SETTINGS, PANEL_HELP, PANEL_BOOK, PANEL_COMBINE, PANEL_BENCH, PANEL_WORK, PANEL_MACHINE, PANEL_LAND, PANEL_BREED };
struct MachineState { int level = 0, nailed = 0, nails = 0; float t = 0, yaw = 0, kick = 0; }; // nailed: parts of the next level that are fixed, nails: hammer blows the last part still needs
enum CraftPhase { CP_READY, CP_RUN, CP_JOBDONE, CP_DONE };
struct Craft { bool on = false; int part = 0, job = 0, hits = 0, made = 0; CraftPhase phase = CP_READY; float t = 0, x = 0, y = 0, v = 0, zone = .5f, half = .1f, good = 0, sum = 0, dev = 0, last = 0, wait = 0, ang = 0, seed = 0; bool in = false; std::vector<vec2> cut; };
constexpr float WORK_Y = 560, SAW_LEN = 760; constexpr int HAMMER_HITS = 6, PANTRY = 600; // the hand games are played around the middle of the screen
inline float sawLine(const Craft& c, float u) { return 58 * sinf(u * 5.4f + c.seed) + 20 * sinf(u * 12.5f + c.seed * 2); }
struct Totals { int tamed = 0, sucked = 0, pens = 0, penned = 0, fedInPen = 0, rubies = 0, sold = 0, gardens = 0, planted = 0, harvested = 0, twins = 0, foes = 0, bosses = 0, deaths = 0, earned = 0, treasure = 0, combined = 0, trained = 0, mats = 0, crafted = 0, machines = 0; };
struct Quest { const char *title, *text; int goal; int (*have)(const struct Game&); };
extern const std::vector<Quest> QUESTS;
struct Game {
    // Saved state
    vec3 p{0, 4, 5}, v; float yaw = 0, pitch = -.03f, hp = 100, st = 100, spark = 40, hour = 8.f; int day = 1, coins = 250, quest = 0;
    Slot bag[SLOTS]; int sel = 0, shop[SHOP_UPGRADES] = {}; bool bossDown[BIOMES] = {}, seen[BIOMES] = {}, met[SPECIES] = {}; int level[SPECIES] = {};
    PlotState plot[PLOTS]; bool land[FIELDS] = {}; Totals tot; std::vector<Ling> lings; std::vector<uint8_t> fog; std::vector<Treasure> loot; bool won = false; int questHad = 0; // goals an older save had already finished
    int satchel[MATERIALS] = {}, shed[MATERIALS] = {}, parts_[PARTS] = {}, pantry[FOODS] = {}; MachineState mach[MACHINES];
    // Session state
    std::vector<Item> items; std::vector<Foe> foes; std::vector<Shot> shots; std::vector<Strike> strikes; std::vector<Ring> rings; Boss boss;
    std::vector<Part> parts; std::vector<Popup> popups; std::vector<Toast> toasts;
    Panel panel = PANEL_TITLE, panelBack = PANEL_NONE; int panelPlot = -1, machAt = 0, working = -1, spotNode = -1, benchTab = 0, bookAt = 0, mixA = -1, mixB = -1; bool mapDirty = true, hasSave = false;
    float time = 0, hurt = 0, black = 0, gloom = 0, iframes = 0, deadT = 0, fallV = 0, bob = 0, step = 0, recoil = 0, suckT = 0, shootT = 0, fruitT = 0, sway[2] = {}, fovKick = 0, shake = 0, burnT = 0, cold = 0, sink = 0, swingT = 0, trader = 0, petal = 0, tinker = 0; vec3 spot; Craft craft;
    float banner = 0, bannerIn = 0, questT = 9, spawnT = 0, foeT = 0, saveT = 0, hintT = 0, ambT = 0, strikeT = 6, coinShow = 250, coinPop = 0; std::string bannerA, bannerB, prompt, cause, lost, hint, questDone;
    bool ground = true, swim = false, sucking = false; int biome = MEADOW, interactKind = 0, interactIdx = -1, bagJolt = -1; float bagT = 0, rain = 0, lampNear = 0; int cap() const; int slots() const { return 4 + shop[SU_POCKET]; } int feederCap(int i) const { return plot[i].up[PU_SILO] ? 400 : 60; } int pantryCount() const { int n = 0; for (int f : pantry) n += f; return n; } int satchelCount() const { int n = 0; for (int f : satchel) n += f; return n; } float machineSpeed() const { return (1 + tinker) * (bossDown[DUNES] ? 1.5f : 1); } float reach() const;
    float maxHp() const { return 100 + 30.f * shop[SU_HEART]; } float maxSt() const { return 100 + 35.f * shop[SU_WIND]; } float sparkDmg() const { return 11 * powf(1.6f, float(shop[SU_SPARK])) * (bossDown[CINDER] ? 1.4f : 1); }
    vec3 eye() const { return p + vec3{0, 1.62f, 0}; } vec3 aim() const { return {sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)}; } vec3 right() const { return {-cosf(yaw), 0, sinf(yaw)}; } vec3 muzzle() const;
    int price(ItemId id) const; int plotCost(PlotType t) const; int penCount(int i) const; int penCap(int i) const { return plot[i].up[PU_HUGE] ? 20 : plot[i].up[PU_ROOM] ? 12 : 6; }
    int fieldsOwned() const { int n = 0; for (bool b : land) n += b; return n; } int fieldCost() const { return FIELD_COST[std::min(fieldsOwned(), FIELDS - 1)]; } bool buyField(int f);
    static int fieldOf(int plot_) { return plot_ < YARD_PLOTS ? -1 : (plot_ - YARD_PLOTS) / FIELD_PLOTS; } bool ownsPlot(int i) const { return fieldOf(i) < 0 || land[fieldOf(i)]; }
    bool atRanch(float x, float z, float pad = 0) const; // the yard and every field you own
    float gift(int sp) const; int owned(int sp) const; bool isNight() const; bool train(int sp); bool combine(int pen, int a, int b); int grownIn(int pen, int sp) const; bool breed(int pen, int sp); vec3 stageSpot(int pen) const;
    void reset(); bool load(); void save();
    void update(const Input& in, float dt); void scene(Scene& s);
    bool addToBag(ItemId id, int n = 1); void toast(const std::string& s); void say(const std::string& s); void popup(vec3 at, const std::string& s, vec4 c); void earn(int n, bool sale = false);
    bool build(int i, PlotType t); void clearPlot(int i); bool buyPlotUp(int i, int u); bool plantCrop(int i, int sp); bool buyShop(int u); void sellSlot(int s); void sellAllRubies(); void takeChest(int i); void sellChest(int i); void fillFeeder(int i); void fillPantry(); void hitNode(int i); void workPad(int m); bool canMake(int part) const; bool startCraft(int part);
    void sleep(); void travel(vec3 to); void burst(vec3 at, int type, int n, vec4 col, float speed, float size, float life, float grav = 0, bool add = true); void hitPlayer(float dmg, const char* why, vec3 from, bool dot = false); void startBoss(int b);
  private:
    void updatePlayer(const Input& in, float dt); void updateHorn(const Input& in, float dt); void updatePlants(float dt); void updateLings(float dt); void updateItems(float dt); void updateFoes(float dt); void updateBoss(float dt); void updateShots(float dt); void updateHazards(float dt); void updateAmbient(float dt); void updateNodes(float dt); void updateMachines(float dt); void updateCraft(float dt); void drawMachines(Scene& s); void updateQuests(float dt); void findInteract(); vec3 watchAt; float watch = 0; // turns the view to a creature being made, until the mouse moves
    void doInteract(); void updateMix(Ling& l, float dt); void updateEgg(Ling& l, float dt); void drawEgg(Scene& s, const Ling& l); void drawMix(Scene& s, const Ling& l); void die(); void respawn(); void hurtBoss(float d, vec3 at); void refreshGarden(int i);
};
