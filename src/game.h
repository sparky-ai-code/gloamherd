#pragma once
#include "render.h"
#include "audio.h"
#include "worlds.h"
#include "house.h"
#include <string>
struct Input {
    float dyaw = 0, dpitch = 0, fwd = 0, side = 0;
    bool jump = false, rise = false, dive = false, sprint = false, suck = false, shoot = false, interact = false;
    int slot = -1, wheel = 0;
};
struct Slot { ItemId id; int n = 0; std::vector<float> builds; }; // builds: how big each carried creature is, so it comes out the size it went in
inline uint32_t g_ids = 0; // every moving thing has a number of its own, so other computers know which one is meant
float randomBuild(); // small, big, and now and then a giant
constexpr float CHILDHOOD = 150; // seconds a hatched baby takes to grow up
inline const vec3 COAT[TINTS] = {{.10f, .46f, .44f}, {.46f, .20f, .60f}, {.80f, .46f, .10f}, {.30f, .46f, .14f}, {.74f, .20f, .16f}, {.16f, .34f, .74f}, {.82f, .36f, .52f}, {.62f, .56f, .44f}}; // what the other ranchers wear
struct Mirror { vec3 to, v; float yaw = 0, age = 0; void reset(vec3 q, float y) { to = q; v = {}; yaw = y; age = 0; } }; // on a guest: where the host says it is, and how fast it goes there
struct Ling {
    int sp; float build = randomBuild(); vec3 p, v; float yaw = 0, sq = 1, sqv = 0, timer = 1, hunger = .7f, digest = -1, happy = 0, blink = 0, seed = 0, sucked = 0, startle = 0, noPull = 0;
    vec3 goal; float work = 0; bool idle = true; /* the clock of its gift, and whether that has not started yet */ float order = 0, act = 0, grow = 1, flat = 1, fat = 0, born = 0, beat = 0, under = 0; int mixA = -1, mixB = -1; vec3 fromA, fromB; float buildA = 1, buildB = 1; bool first = false; bool bred = false; float mom = 0, dad = 0, young = 0; /* bred: hatches from an egg; mom and dad are the seeds of its parents; young: seconds until it is fully grown */ // behaviour: ability timer, size, height, belly, appearing, digging
    float size() const { return SP[sp].size * build * (1 - .52f * std::min(1.f, young / CHILDHOOD)); }
    bool tame = false, ground = false, dead = false, air = false, dig = false, fresh = true; int pen = -1; uint32_t id = ++g_ids; Mirror net;
};
constexpr float EGG_SECONDS = 8.2f, EGG_MEET = 1.7f, EGG_LAID = 3.4f, EGG_SHAKE = 6.9f; // stages of breeding
constexpr float MIX_SECONDS = 5.2f, MIX_MEET = 1.25f, MIX_SQUISH = 1.65f, MIX_SWELL = 4.35f; // stages of combining
struct Item { ItemId id; vec3 p, v; float age = 0, spin = 0; bool dead = false, thrown = false, lob = false, deep = false; /* deep: it sinks */ int8_t pen = -1; uint32_t id_ = ++g_ids; Mirror net; }; // lob: shot by the cannon, flies over everything until it lands
enum FoeMood { F_ROAM, F_NOTICE, F_CHASE, F_WINDUP, F_REST, F_ACT }; // it wanders, sees you, comes closer, crouches, jumps or shoots, and catches its breath
struct Foe { FoeMood mood = F_ROAM; float moodT = 0, bored = 55, blind = 0; vec3 aim; /* bored: seconds until it gives up */ int biome; vec3 p, v; float yaw = 0, hp = 1, maxHp = 1, sq = 1, sqv = 0, timer = 1, shot = 2, flash = 0, seed = 0, fade = 0; bool ground = false, dead = false; uint32_t id = ++g_ids; Mirror net;
    int style = -1, step = 0; float act = 0, under = 0, hot = 0, dodge = 0; vec3 from; bool small = false, fake = false, split = false; }; // the move it is making: which, how far along. under: out of sight and out of reach, hot: touching it hurts, fake: a reflection
struct FoeStyle { float reach, stay; }; extern const FoeStyle FOE_STYLE[BIOMES + 1]; // fights.cpp
struct Shot { vec3 p, v; float r, dmg, life; bool foe; vec3 col; uint32_t id = ++g_ids; float grav = 0, home = 0, back = 0, sway = 0, age = 0; vec3 side; bool winding() const { return home > 0 || back > 0 || sway != 0; } }; // it may fall, follow somebody, come back, or swing from side to side
struct Strike { vec3 p; float r, t, total, dmg; vec3 col; bool tall = false; uint32_t id = ++g_ids; }; // tall: reaches the sky
struct Ring { vec3 p; float r, speed, maxR, dmg; uint32_t hit; vec3 col; uint32_t id = ++g_ids; }; // hit: a bit for every player it has already reached
enum BossState { B_IDLE, B_WARN, B_ACT };
struct Boss { bool on = false; int biome = 0; vec3 p, v; float yaw = 0, hp = 1, maxHp = 1, sq = 1, sqv = 0, t = 0, flash = 0; BossState st = B_IDLE; int attack = 0, step = 0; bool air = false, seed_ = false; Mirror net; float under = 0, act = 0, fly = 0, guard = 0; int phase = 0, style = 0, turn = 0, used = 0; /* used: the moves of this round, a bit for each */ vec3 mark; bool quiet = false; }; // guard: nothing hurts it for a moment. turn: how many attacks so far
enum PlotType { P_EMPTY, P_PEN, P_GARDEN, P_TANK }; constexpr bool isPen(int t) { return t == P_PEN || t == P_TANK; } // a tank is a pen full of water
struct PlotState { PlotType type = P_EMPTY; bool up[PEN_UPGRADES] = {}; int crop = -1, feeder[FOODS] = {}, chest[SPECIES] = {}; float feedT = 0; };
struct Part { vec3 p, v; float life, max, s0, s1; vec4 col; int type; float grav, spin; bool add; };
struct Popup { vec3 p; std::string s; vec4 col; float t; };
struct Toast { std::string s; float t; };
enum { T_PLAIN, T_CLIMB, T_PERCH, T_SUNKEN, T_CLAM };
struct Treasure { vec3 p; bool open; bool royal = false; int kind = T_PLAIN; }; // royal: one of the three in a treasure grove
enum Panel { PANEL_NONE, PANEL_TITLE, PANEL_PAUSE, PANEL_PLOT, PANEL_MARKET, PANEL_SHOP, PANEL_MAP, PANEL_HOUSE, PANEL_DEAD, PANEL_WIN, PANEL_SETTINGS, PANEL_HELP, PANEL_BOOK, PANEL_COMBINE, PANEL_BENCH, PANEL_WORK, PANEL_MACHINE, PANEL_LAND, PANEL_BREED, PANEL_WORLDS, PANEL_CREATE, PANEL_JOIN, PANEL_STORE, PANEL_RELICS, PANEL_KEYS };
enum { I_NONE, I_PLOT, I_LAND, I_MARKET, I_SHOP, I_HOUSE, I_ALTAR, I_LOOT, I_NODE, I_BENCH, I_PAD, I_STORE, I_PLANS, I_BED, I_KEEPER, I_GEM, I_BOAT, I_LAUNCH }; // what E does
struct Ornament { int mesh; float size; vec3 col; }; extern const Ornament ORNAMENT[BIOMES]; // what the boss of each land wears on its head
struct BedOwner { uint64_t owner = 0; int tint = 0; std::string name; };
constexpr float BED_FALL = 1.7f; // seconds until you fall asleep
struct MachineState { int level = 0, nailed = 0, nails = 0; float t = 0, yaw = 0, kick = 0; }; // nailed: parts of the next level that are fixed, nails: hammer blows the last part still needs
enum CraftPhase { CP_READY, CP_RUN, CP_JOBDONE, CP_DONE };
struct Craft { bool on = false; int part = 0, job = 0, hits = 0, made = 0; CraftPhase phase = CP_READY; float t = 0, x = 0, y = 0, v = 0, zone = .5f, half = .1f, good = 0, sum = 0, dev = 0, last = 0, wait = 0, ang = 0, seed = 0; bool in = false; std::vector<vec2> cut; };
constexpr float WORK_Y = 560, SAW_LEN = 760; constexpr int HAMMER_HITS = 6, PANTRY = 600; // the hand games are played around the middle of the screen
inline float sawLine(const Craft& c, float u) { return 58 * sinf(u * 5.4f + c.seed) + 20 * sinf(u * 12.5f + c.seed * 2); }
struct Totals { int tamed = 0, sucked = 0, pens = 0, penned = 0, fedInPen = 0, rubies = 0, sold = 0, gardens = 0, planted = 0, harvested = 0, twins = 0, foes = 0, bosses = 0, deaths = 0, earned = 0, treasure = 0, combined = 0, trained = 0, mats = 0, crafted = 0, machines = 0; };
struct Quest { const char *title, *text; int goal; int (*have)(const struct Game&); };
extern const std::vector<Quest> QUESTS;
// Everything that belongs to one player. The game itself is a player too: the one whose turn it is right now.
struct Boat { int level = 0; bool out = false; vec3 p; float yaw = 0, v = 0, lean = 0, foam = 0; int crew[SEATS] = {-1, -1, -1}; Mirror net; // level: how far it is built. out: it lies in the water
    vec3 seat(int k) const; int seatOf(int who) const { for (int k = 0; k < SEATS; k++) if (crew[k] == who) return k; return -1; } float heave(float t) const { return .05f * sinf(t * 1.3f) + .03f * sinf(t * 2.1f + 1); } };
struct Player {
    int who = 0; uint64_t id = 0; std::string name; int tint = 0; // who: 0 runs the world, the others joined it
    vec3 p{0, 4, 5}, v; float yaw = 0, pitch = -.03f, hp = 100, st = 100, spark = 40; Slot bag[SLOTS]; int sel = 0, satchel[MATERIALS] = {};
    Panel panel = PANEL_TITLE, panelBack = PANEL_NONE; int panelPlot = -1, machAt = 0, working = -1, spotNode = -1, benchTab = 0, bookAt = 0, mixA = -1, mixB = -1;
    float hurt = 0, black = 0, gloom = 0, iframes = 0, deadT = 0, fallV = 0, bob = 0, step = 0, recoil = 0, suckT = 0, shootT = 0, fruitT = 0, sway[2] = {}, fovKick = 0, shake = 0, burnT = 0, cold = 0, sink = 0, swingT = 0; vec3 spot; Craft craft;
    float banner = 0, bannerIn = 0, spawnT = 0, foeT = 40, foeTurn = 0, hintT = 0, ambT = 0, strikeT = 6, bagT = 0, lampNear = 0, heal = 0, nap = 0; int bed = 0; bool inBed = false; float bedT = 0, indoorBest = 9; std::string bannerA, bannerB, prompt, cause, lost, hint; // nap: asleep, waiting for the others to go to bed
    float fuel = 1, jet = 0, burnOut = 0; int riding = -1; float offT = 0; /* the seat in the boat */ float climbT = 0, climbed = 0, eyeLag = 0; /* on a rock face, how far since the last grip, and a step up that the eyes still have to make */ float air = 1, airWarn = 0; bool diving = false; /* the breath left under water */ bool flying = false, jetReady = false; /* the jetpack: what is left in it, how hard it burns right now, and a short break when it ran dry */ bool ground = true, swim = false, sucking = false; int standOn = 0; LedgeKind standKind = L_FIRM; /* what is under the feet */ int biome = MEADOW, interactKind = 0, interactIdx = -1, bagJolt = -1; vec3 watchAt; float watch = 0; // turns the view to a creature being made, until the mouse moves
    vec3 shown, walkFrom; float shownYaw = 0, stride = 0, pace = 0; bool placed = false; // how the others see you: smoothed position and the walking legs
    vec3 eye() const { return p + vec3{0, 1.62f - eyeLag, 0}; } vec3 aim() const { return {sinf(yaw) * cosf(pitch), sinf(pitch), cosf(yaw) * cosf(pitch)}; } vec3 right() const { return {-cosf(yaw), 0, sinf(yaw)}; } vec3 muzzle() const;
    int satchelCount() const { int n = 0; for (int f : satchel) n += f; return n; } bool dead() const { return panel == PANEL_DEAD || hp <= 0; }
};
struct Game : Player {
    // Saved state, shared by everybody in the world
    WorldInfo info; bool playing = false; // playing: a world is open, not just the scenery behind the title
    float hour = 8.f; int day = 1, coins = 250, quest = 0;
    int shop[SHOP_UPGRADES] = {}; bool bossDown[ALLBOSSES] = {}, relic[ALLBOSSES] = {}; int gemDay[BIOMES] = {}; bool star[BIOMES] = {}; /* the one on top of each great climb */ /* relic: its drop was picked up. gemDay: the day a gem tree was last picked */ bool seen[BIOMES] = {}, met[SPECIES] = {}; int level[SPECIES] = {}; int bell[BIOMES][2] = {}; /* rubies brought to each bell of the outer ring */
    PlotState plot[PLOTS]; bool land[FIELDS] = {}; Totals tot; std::vector<Ling> lings; std::vector<uint8_t> fog; std::vector<Treasure> loot; bool won = false; int questHad = 0; // goals an older save had already finished
    int shed[MATERIALS] = {}, parts_[PARTS] = {}, pantry[FOODS] = {}; MachineState mach[MACHINES];
    int homeWide = 0, homeTall = 0, bedsMade = 1; BedOwner beds[BEDS]; Slot store[STORE_MOST]; float doorT[HOMES] = {}, doorTo[HOMES] = {}; // the houses, who sleeps where, and what is in the storage
    std::vector<Player> others, away; // the other players in the world, and those who will come back for their bags
    // Session state
    std::vector<Item> items; std::vector<Foe> foes; std::vector<Shot> shots; std::vector<Strike> strikes; std::vector<Ring> rings; Boss boss;
    std::vector<Part> parts; std::vector<Popup> popups; std::vector<Toast> toasts;
    bool mapDirty = true;
    float time = 0, trader = 0, petal = 0, tinker = 0, questT = 9, saveT = 0, coinShow = 250, coinPop = 0, rain = 0;
    int cap() const; int slots() const { return 4 + shop[SU_POCKET]; } int feederCap(int i) const { return plot[i].up[PU_SILO] ? 400 : 60; } int pantryCount() const { int n = 0; for (int f : pantry) n += f; return n; } float machineSpeed() const { return (1 + tinker) * (relic[wardenOf(BRASSWORKS)] ? 1.25f : 1) * (relic[DUNES] ? 1.5f : 1) * (relic[BRASSWORKS] ? 1.5f : 1); } float reach() const;
    float maxHp() const { return 100 + 30.f * shop[SU_HEART] + (relic[wardenOf(FROST)] ? 50 : 0) + (relic[SB_CRAB] ? 60 : 0) + 5.f * stars(); } float maxSt() const { return 100 + 35.f * shop[SU_WIND] + 5.f * stars(); } float sparkDmg() const { return 11 * powf(1.6f, float(shop[SU_SPARK])) * (relic[CINDER] ? 1.4f : 1) * (relic[wardenOf(DRAGON)] ? 1.3f : 1) * (relic[wardenOf(HEART)] ? 1.5f : 1) * (relic[BONES] ? 1.4f : 1); }
    float jetSeconds() const { static const float t[4] = {0, 14, 26, 60}; return t[std::clamp(shop[SU_JETPACK], 0, 3)] * (relic[wardenOf(STARFALL)] ? 1.5f : 1); }
    void swimLing(Ling& l, Player& N, int food, float dt); void settleSea(Player& who_); bool inTank(vec3 q) const; void drawTank(Scene& s, int i) const; int zone = -1; float zoneT = 0; void greetZone(float dt); // tide.cpp
    std::vector<vec3> tail; void updateDeep(float dt); void followTail(float dt); void caveWalls(vec3 old); bool breatheSpring() const; float caveDark(vec3 q) const; void drawDeep(Scene& s) const; void deepBody(Scene& s, int who_, bool awake) const; // depths.cpp
    Boat boat; bool boatFits(vec3 q, float yaw_) const; bool canBuildBoat() const; void boatCommand(int what); void leaveBoat(bool jump); bool rideBoat(const Input& in, float dt); void updateBoat(float dt); void drawBoat(Scene& s) const; // boat.cpp
    void seaLife(Scene& s) const; bool stung() const; float airSeconds() const { static const float t[4] = {30, 50, 80, 140}; return t[std::clamp(shop[SU_HELMET], 0, 3)] * (relic[wardenOf(CORAL)] ? 2 : 1); } int tideDay = 0; // sea.cpp: what lives under water. tideDay: when the pearls last grew back
    vec3 eyesNear(vec3 q) const; float foeHp(int b) const; float foeDmg(int b) const; float bossHp(int b) const; float bossDmg(int b) const; // they grow with the players
    int kinds() const { int n = 0; for (bool b : met) n += b; return n; } int bossesDown(int from, int to) const { int n = 0; for (int b = from; b < to; b++) n += bossDown[b]; return n; }
    bool roadOpen(int b) const; std::string roadShut(int b) const; bool payBell(int b); std::string bellAsks(int b) const; // locked lands, and what the bells of the outer ring want
    int trainPrice(int sp) const { return trainCost(sp, level[sp]) * (relic[BAMBOO] ? 3 : 4) / 4; } int mixPrice(int out) const { return mixCost(out) * (relic[BAMBOO] ? 3 : 4) / 4; }
    int breedPrice(int sp) const { return breedCost(sp) * (relic[wardenOf(BAMBOO)] ? 3 : 4) / 4; } int relics() const { int n = 0; for (bool b : relic) n += b; return n; }
    bool groveOpen(int b) const; bool keepOut(vec3 old, float dt); static vec3 relicSpot(int i); void updateRelics(); int stars() const; void updateStars(); void drawWilds(Scene& s); int carried(ItemId id) const; int atHome(ItemId id) const; void pickGems(int b); int royalCoins(int b) const; void drawLocks(Scene& s); void drawKeeper(Scene& s, int w, vec3 at, float yaw_, vec3 z, bool hurt_); static vec3 around_(float a, float r, float y = 0) { return {sinf(a) * r, y, cosf(a) * r}; } // locks.cpp
    int price(ItemId id) const; int plotCost(PlotType t) const; int penCount(int i) const; int penCap(int i) const { return plot[i].up[PU_HUGE] ? 20 : plot[i].up[PU_ROOM] ? 12 : 6; }
    int fieldsOwned() const { int n = 0; for (bool b : land) n += b; return n; } int fieldCost() const { return FIELD_COST[std::min(fieldsOwned(), FIELDS - 1)]; } bool buyField(int f);
    static int fieldOf(int plot_) { return plot_ < YARD_PLOTS ? -1 : (plot_ - YARD_PLOTS) / FIELD_PLOTS; } bool ownsPlot(int i) const { return fieldOf(i) < 0 || land[fieldOf(i)]; }
    bool atRanch(float x, float z, float pad = 0) const; // the yard and every field you own
    float gift(int sp) const; int owned(int sp) const; bool isNight() const; bool train(int sp); bool combine(int pen, int a, int b); int grownIn(int pen, int sp) const; bool breed(int pen, int sp); vec3 stageSpot(int pen) const;
    void reset(); bool load(); void save(); bool startWorld(const WorldInfo& w, bool fresh); void leaveWorld(); // leaveWorld saves and goes back to the title
    bool atTitle() const { return panel == PANEL_TITLE || panel == PANEL_WORLDS || panel == PANEL_CREATE || panel == PANEL_JOIN || (panelBack == PANEL_TITLE && (panel == PANEL_SETTINGS || panel == PANEL_KEYS || panel == PANEL_HELP)); }
    void update(const Input& in, float dt); void scene(Scene& s);
    bool addToBag(ItemId id, int n = 1); void toast(const std::string& s); void say(const std::string& s); void popup(vec3 at, const std::string& s, vec4 c); void earn(int n, bool sale = false);
    bool build(int i, PlotType t); void clearPlot(int i); bool buyPlotUp(int i, int u); bool plantCrop(int i, int sp); bool buyShop(int u); void sellSlot(int s); void sellAllRubies(); void takeChest(int i); void sellChest(int i); void fillFeeder(int i); void fillPantry(); void hitNode(int i); void workPad(int m); void startNailing(int m); bool canMake(int part) const; bool startCraft(int part); void craftOver(int part, int made);
    void layHomes(); int assignBed(const Player& o); void goToBed(); float getUp(bool wake); static float standUp(Player& q); bool everybodyInBed(); int storeSlots() const; bool storeIn(int s, int n); bool storeOut(int i, int n); void storeAll(); bool buyHouse(int kind); bool bedOf(const Player& o, vec3& at, float& turn_) const;
    void sleep(); void travel(vec3 to); void burst(vec3 at, int type, int n, vec4 col, float speed, float size, float life, float grav = 0, bool add = true); void emit(const Part& q); void hitPlayer(float dmg, const char* why, vec3 from, bool dot = false); void hurtBoss(float d, vec3 at); void startBoss(int b); void openLoot(int i); void refreshGarden(int i);
    // ---- Playing together. With nobody else in the world all of this comes down to the one player.
    template <class F> void each(F f) { f(static_cast<Player&>(*this)); for (auto& o : others) f(o); }
    template <class F> void as(Player& o, F f) { const uint32_t was = g_ears; g_ears = 1u << o.who; std::swap(static_cast<Player&>(*this), o); f(); std::swap(static_cast<Player&>(*this), o); g_ears = was; } // do something in another player's shoes
    Player& nearest(vec3 q); int awake() const; bool pulled(vec3 q) const; void listen(vec3 q); void announce(float t, const std::string& a, const std::string& b); void quake(float k); void hit(Player& q, float dmg, const char* why, vec3 from); // listen: the next sounds and messages are for the players near q
    bool remote() const; bool guest() const; void joinPlayer(Player& o); void partPlayer(int who); void serveGuest(Player& o, const Input& in, float dt); void watchOthers(float dt); void morning();
  private:
    friend struct Net;
    void updatePlayer(const Input& in, float dt); void explore(); void updateHorn(const Input& in, float dt); void beam(const Player& q, float dt); void unload(); void updateStorm(float dt); void updatePlants(float dt); void updateLings(float dt); void updateItems(float dt); void updateFoes(float dt); void updateBoss(float dt); void updateShots(float dt); void updateHazards(float dt); void updateAmbient(float dt); void updateNodes(float dt); void updateMachines(float dt); void updateCraft(float dt); void updateQuests(float dt); void updateMirror(float dt); void findInteract();
    bool foeFight(Foe& f, Player& N, float dt); bool foeGuards(const Foe& f, const Shot& s) const; bool bossFight(Player& N, float dt); void bossPhase(); // fights.cpp
    void lieInBed(const Input& in, float dt); bool findIndoors(); void updateDoors(float dt); void drawHomes(Scene& s);
    void doInteract(); void updateMix(Ling& l, float dt); void updateEgg(Ling& l, float dt); void drawEgg(Scene& s, const Ling& l); void drawMix(Scene& s, const Ling& l); void drawMachines(Scene& s); void holdHorn(Scene& s); void drawPlayers(Scene& s); void die(); void respawn(); 
};
