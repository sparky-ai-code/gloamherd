#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include "util.h"
#include "net.h"
#include <cstring>
#include <unordered_map>
static World& W = g_world;
Net g_net;
namespace {
constexpr uint32_t MAGIC = 0x484d4c47; constexpr uint16_t VERSION = 5; constexpr int PORTS = 6; constexpr float TICK = .05f, PATIENCE = 20;
enum Message : uint8_t { M_HELLO, M_WELCOME, M_REFUSE, M_BODY, M_COMMAND, M_EVENTS, M_TICK };
enum Event : uint8_t { E_SOUND, E_BURST, E_PART, E_POPUP, E_TOAST, E_SAY, E_BANNER, E_QUAKE, E_HIT, E_NUDGE, E_MORNING, E_WIN, E_WATCH, E_CRAFTREFUSED };
enum Blob { FAST, MINE, SHARED, LAND_, BLOBS };
enum Table { T_LING, T_ITEM, T_FOE, T_SHOT, T_STRIKE, T_RING, T_PLAYER, TABLES };
enum BodyFlag { BF_GROUND = 1, BF_SWIM = 2, BF_SUCK = 4, BF_SHOOT = 8, BF_BUSY = 16, BF_FLY = 32 };
using Bytes = std::vector<uint8_t>;

// ---------------------------------------------------------------- bytes
struct Out {
    Bytes b; void raw(const void* p, size_t n) { auto q = static_cast<const uint8_t*>(p); b.insert(b.end(), q, q + n); }
    void u8(int x) { b.push_back(uint8_t(x)); } void u16(int x) { uint16_t v = uint16_t(x); raw(&v, 2); } void u32(uint32_t x) { raw(&x, 4); } void u64(uint64_t x) { raw(&x, 8); } void f(float x) { raw(&x, 4); }
    void i(int x) { uint32_t z = (uint32_t(x) << 1) ^ uint32_t(x >> 31); while (z > 127) u8(int(z & 127) | 128), z >>= 7; u8(int(z)); } // small numbers take one byte
    void v3(vec3 q) { f(q.x); f(q.y); f(q.z); } void unit(float x, float k) { u8(int(clampf(x * k + .5f, 0, 255))); } void turn(float a) { u8(int(lroundf(a / TAU * 256)) & 255); } void col(vec4 c) { for (float x : {c.x, c.y, c.z, c.w}) unit(x, 128); }
    void i24(int x) { u8(x); u8(x >> 8); u8(x >> 16); } void at(vec3 q) { i24(int(lroundf(clampf(q.x, -8000, 8000) * 128))); u16(int(lroundf(clampf(q.y * 64, -32767, 32767)))); i24(int(lroundf(clampf(q.z, -8000, 8000) * 128))); } // a place in the world to within a centimetre
    void str(const std::string& s) { size_t n = std::min<size_t>(s.size(), 255); u8(int(n)); raw(s.data(), n); }
};
struct In { // reads never leave the message; after a bad one everything is zero and ok is false
    const uint8_t *p, *e; bool ok = true; In(const uint8_t* a, size_t n) : p(a), e(a + n) {} size_t left() const { return size_t(e - p); }
    bool raw(void* to, size_t n) { if (!ok || left() < n) { ok = false; memset(to, 0, n); return false; } memcpy(to, p, n); p += n; return true; }
    int u8() { uint8_t v; raw(&v, 1); return v; } int i8() { return int8_t(u8()); } int u16() { uint16_t v; raw(&v, 2); return v; } int i16() { return int16_t(u16()); } uint32_t u32() { uint32_t v; raw(&v, 4); return v; } uint64_t u64() { uint64_t v; raw(&v, 8); return v; }
    float f() { float v; raw(&v, 4); if (!std::isfinite(v)) ok = false, v = 0; return v; } int i() { uint32_t z = 0; for (int s = 0; s < 35; s += 7) { int c = u8(); z |= uint32_t(c & 127) << s; if (!(c & 128)) break; } return int(z >> 1) ^ -int(z & 1); }
    vec3 v3() { float x = f(), y = f(), z = f(); return {x, y, z}; } float unit(float k) { return u8() / k; } float turn() { return wrapAngle(u8() * TAU / 256); } vec4 col() { float a = unit(128), b = unit(128), c = unit(128), d = unit(128); return {a, b, c, d}; } int i24() { int a = u8(), b = u8(), c = i8(); return a | b << 8 | c * 65536; } vec3 at() { float x = i24() / 128.f, y = i16() / 64.f, z = i24() / 128.f; return {x, y, z}; }
    vec3 place() { vec3 q = v3(); const float H = HALF_WORLD - 3; return {clampf(q.x, -H, H), clampf(q.y, -100, 900), clampf(q.z, -H, H)}; }
    std::string str() { size_t n = size_t(u8()); if (!ok || left() < n) { ok = false; return ""; } std::string s(reinterpret_cast<const char*>(p), n); p += n; for (char& c : s) if (c < 32 || c > 126) c = '?'; return s; }
};
// A block of state is sent as the runs that changed since the last time.
void putChange(Out& o, Bytes& last, const Bytes& now) {
    if (last.size() != now.size()) { o.u8(1); o.u32(uint32_t(now.size())); o.raw(now.data(), now.size()); last = now; return; }
    o.u8(0); size_t i = 0, from = 0, n = now.size(); while (i < n) { if (last[i] == now[i]) { i++; continue; } size_t j = i, same = 0; while (j < n && same < 4 && j - i < 60000) same = last[j] == now[j] ? same + 1 : 0, j++; j -= same; o.i(int(i - from) + 1); o.i(int(j - i)); o.raw(&now[i], j - i); from = i = j; } o.i(0); last = now;
}
bool getChange(In& r, Bytes& b) {
    if (r.u8()) { size_t n = r.u32(); if (!r.ok || n > r.left() || n > 4000000) return r.ok = false; b.assign(r.p, r.p + n); r.p += n; return true; }
    size_t at = 0; bool any = false; while (int s = r.i()) { if (s < 0) return r.ok = false; at += size_t(s - 1); int n = r.i(); if (!r.ok || n < 0 || size_t(n) > r.left() || at + size_t(n) > b.size()) return r.ok = false; if (n) memcpy(&b[at], r.p, size_t(n)); r.p += n; at += size_t(n); any = true; } return any;
}

// ---------------------------------------------------------------- what one thing looks like in bytes, and back
void put(Out& o, const Ling& l) {
    o.u8(l.sp); o.u8(l.pen); o.u8(l.tame | l.bred << 1 | l.first << 2 | (l.happy > 0) << 3 | (l.born > 0) << 4); o.at(l.p); o.turn(l.yaw); o.unit(l.sq, 64); o.unit(l.flat, 64); o.unit(l.grow, 64); o.unit(l.hunger, 50); o.unit(l.build, 100); o.unit(l.seed, 255); o.unit(l.young / CHILDHOOD, 60);
    if (l.born > 0) { o.u16(int(l.born * 1000)); o.u8(l.mixA); o.u8(l.mixB); o.at(l.fromA); o.at(l.fromB); o.unit(l.buildA, 100); o.unit(l.buildB, 100); }
}
void aim(Mirror& m, vec3& p, vec3 to, bool fresh) { if (fresh || len(to - p) > 7) p = to, m.v = {}; else m.v = m.age > .02f && m.age < .4f ? (to - m.to) * (1 / std::max(m.age, TICK * .8f)) : vec3{}; m.to = to; m.age = 0; }
bool get(In& r, Ling& l, bool fresh) {
    l.sp = r.u8(); l.pen = r.i8(); int f = r.u8(); l.tame = f & 1; l.bred = f & 2; l.first = f & 4; l.happy = f & 8 ? 1.f : 0.f; vec3 to = r.at(); aim(l.net, l.p, to, fresh); l.net.yaw = r.turn(); if (fresh) l.yaw = l.net.yaw; l.sq = r.unit(64); l.flat = r.unit(64); l.grow = r.unit(64); l.hunger = r.unit(50); l.build = r.unit(100); l.seed = r.unit(255); l.young = r.unit(60) * CHILDHOOD; l.born = 0;
    if (f & 16) { l.born = std::max(.001f, r.u16() / 1000.f); l.mixA = r.u8(); l.mixB = r.u8(); l.fromA = r.at(); l.fromB = r.at(); l.buildA = r.unit(100); l.buildB = r.unit(100); if (l.mixA >= SPECIES || l.mixB >= SPECIES) return false; } l.sq = std::max(l.sq, .3f); return r.ok && l.sp < SPECIES && l.pen < PLOTS && l.pen >= -1;
}
void put(Out& o, const Item& i) { o.u8(i.id.kind); o.u8(i.id.sp); o.at(i.p); }
bool get(In& r, Item& i, bool fresh) { int k = r.u8(), s = r.u8(); i.id = {Kind(k), int8_t(s)}; aim(i.net, i.p, r.at(), fresh); i.age = 9; return r.ok && (k == K_FOOD ? s < FOODS : k == K_RUBY && s < SPECIES); }
void put(Out& o, const Foe& f) { o.u8(f.biome); o.at(f.p); o.turn(f.yaw); o.unit(f.sq, 64); o.unit(f.under > 0 ? 0.f : f.fade, 255); o.u8((f.flash > 0) | int(f.mood) << 1 | int(f.small) << 4); o.unit(f.seed, 255); }
bool get(In& r, Foe& f, bool fresh) { f.biome = r.u8(); aim(f.net, f.p, r.at(), fresh); f.net.yaw = r.turn(); if (fresh) f.yaw = f.net.yaw; f.sq = std::max(.3f, r.unit(64)); f.fade = r.unit(255); const int how = r.u8(), mood = how >> 1 & 7; if (mood > F_ACT) return false; f.mood = FoeMood(mood); f.flash = how & 1 ? .1f : 0.f; f.small = how >> 4 & 1; f.seed = r.unit(255); return r.ok && f.biome < BIOMES; }
void put(Out& o, const Shot& s) { o.v3(s.p); o.v3(s.v); o.f(s.r); o.f(s.life); o.u8(s.foe); o.v3(s.col); o.unit(s.grav, 12); }
bool get(In& r, Shot& s, bool) { s.p = r.place(); s.v = r.v3(); if (len(s.v) > 200) return false; s.r = r.f(); s.life = r.f(); s.foe = r.u8(); s.col = r.v3(); s.grav = r.unit(12); s.dmg = 1; return r.ok; }
void put(Out& o, const Strike& s) { o.v3(s.p); o.f(s.r); o.f(s.t); o.f(s.total); o.v3(s.col); }
bool get(In& r, Strike& s, bool) { s.p = r.place(); s.r = r.f(); s.t = r.f(); s.total = r.f(); s.col = r.v3(); s.dmg = 0; return r.ok && s.total > 0; }
void put(Out& o, const Ring& q) { o.v3(q.p); o.f(q.r); o.f(q.speed); o.f(q.maxR); o.u8(q.dmg > 0); o.v3(q.col); }
bool get(In& r, Ring& q, bool) { q.p = r.place(); q.r = r.f(); q.speed = r.f(); q.maxR = r.f(); q.dmg = r.u8(); q.col = r.v3(); q.hit = 0; return r.ok && q.maxR > 0; }
void put(Out& o, const Player& q) { const auto& s = q.bag[std::min(q.sel, SLOTS - 1)]; const bool has = q.sel < SLOTS && s.n > 0; o.str(q.name); o.u8(q.tint); o.v3(q.p); o.turn(q.yaw); o.u8(int(q.pitch * 80)); o.u8(q.ground | q.swim << 1 | q.sucking << 2 | (q.panel == PANEL_DEAD) << 3 | (q.nap > 0) << 4 | (q.panel != PANEL_NONE) << 5 | q.flying << 6); o.u8(q.sel == SLOTS ? 9 : has ? s.id.kind : 0); o.u8(has ? s.id.sp : 0); o.unit(q.hp, .5f); }
bool get(In& r, Player& q, bool) { q.name = cleanName(r.str(), NAME_MOST); q.tint = std::min(r.u8(), TINTS - 1); q.p = r.place(); q.yaw = r.turn(); q.pitch = r.i8() / 80.f; int f = r.u8(); q.ground = f & 1; q.swim = f & 2; q.sucking = f & 4; q.panel = f & 8 ? PANEL_DEAD : f & 32 ? PANEL_PAUSE : PANEL_NONE; q.nap = f & 16 ? 1.f : 0.f; q.flying = f & 64; int k = r.u8(), s = r.u8(); q.hp = r.unit(.5f); q.sel = k == 9 ? SLOTS : 0; q.bag[0] = {}; if (k >= K_FOOD && k <= K_LING && s < (k == K_FOOD ? int(FOODS) : int(SPECIES))) q.bag[0].id = {Kind(k), int8_t(s)}, q.bag[0].n = 1; return r.ok; }
uint32_t idOf(const Item& i) { return i.id_; } uint32_t idOf(const Player& q) { return uint32_t(q.who); } template <class T> uint32_t idOf(const T& t) { return t.id; }
void setId(Item& i, uint32_t n) { i.id_ = n; } void setId(Player& q, uint32_t n) { q.who = int(n); } template <class T> void setId(T& t, uint32_t n) { t.id = n; }

// ---------------------------------------------------------------- sockets
struct Line { // one connection, with whatever has not been sent or understood yet
    SOCKET s = INVALID_SOCKET; Out out; size_t gone = 0; Bytes in; float idle = 0; bool broken = false;
    void open(SOCKET q) { close(); s = q; u_long on = 1; ioctlsocket(s, FIONBIO, &on); BOOL t = TRUE; setsockopt(s, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<char*>(&t), sizeof t); out.b.clear(); gone = 0; in.clear(); idle = 0; broken = false; }
    void close() { if (s != INVALID_SOCKET) closesocket(s); s = INVALID_SOCKET; }
    void message(Message t, const Bytes& body) { out.u32(uint32_t(body.size() + 1)); out.u8(t); out.raw(body.data(), body.size()); }
    size_t waiting() const { return out.b.size() - gone; }
    void push(long long& count) { while (!broken && waiting()) { int n = send(s, reinterpret_cast<const char*>(&out.b[gone]), int(std::min<size_t>(waiting(), 65536)), 0); if (n > 0) gone += size_t(n), count += n; else { if (WSAGetLastError() != WSAEWOULDBLOCK) broken = true; break; } } if (gone == out.b.size()) out.b.clear(), gone = 0; else if (gone > 1 << 20) out.b.erase(out.b.begin(), out.b.begin() + long(gone)), gone = 0; }
    template <class F> void pull(size_t most, long long& count, F f) {
        char buf[65536]; for (int k = 0; k < 64 && !broken; k++) { int n = recv(s, buf, sizeof buf, 0); if (n > 0) in.insert(in.end(), buf, buf + n), idle = 0, count += n; else { if (n == 0 || WSAGetLastError() != WSAEWOULDBLOCK) broken = true; break; } }
        size_t at = 0; while (in.size() - at >= 4) { uint32_t n; memcpy(&n, &in[at], 4); if (n < 1 || n > most) { broken = true; break; } if (in.size() - at - 4 < n) break; In r(&in[at + 5], n - 1); if (!f(Message(in[at + 4]), r)) { broken = true; break; } at += 4 + n; } in.erase(in.begin(), in.begin() + long(at));
    }
};
bool homeAddress(uint32_t a) { a = ntohl(a); uint32_t x = a >> 24, y = (a >> 16) & 255; return x == 127 || x == 10 || (x == 172 && y >= 16 && y < 32) || (x == 192 && y == 168) || (x == 169 && y == 254) || (x == 100 && y >= 64 && y < 128);  } // the last one is what private network apps use
std::string ipText(uint32_t a) { char t[32]; a = ntohl(a); snprintf(t, sizeof t, "%u.%u.%u.%u", a >> 24, (a >> 16) & 255, (a >> 8) & 255, a & 255); return t; }
sockaddr_in where(uint32_t ip, int port) { sockaddr_in a{}; a.sin_family = AF_INET; a.sin_addr.s_addr = ip; a.sin_port = htons(u_short(port)); return a; }
bool onlyHere() { static const bool b = getenv("GLOAM_LOCAL") != nullptr; return b; } // tests stay inside this computer, each on ports of its own
const int PORT = 47830 + (onlyHere() ? 10 * atoi(getenv("GLOAM_LOCAL")) : 0);

struct Peer { // a guest, seen from the host
    Line line; uint32_t ip = 0; int who = 0; float age = 0; Input input; bool shoot = false, suck = false; Player base; // base: the body as its own computer last knew it
    std::unordered_map<uint32_t, Bytes> known[TABLES]; Bytes last[BLOBS]; Out events; float slow = 1, land = 1, all = 1;
};
} // namespace

struct Net::Impl {
    Game* g = nullptr; SOCKET door = INVALID_SOCKET, yell = INVALID_SOCKET; int port = 0; std::vector<std::unique_ptr<Peer>> peers; float tick = 0; // yell: answers "is anybody playing?"
    Line up; bool greeted = false, connected = false; float waited = 0; bool shoot = false, suck = false; Bytes last[BLOBS]; float beat = 0; // the guest's side
    SOCKET ask = INVALID_SOCKET; float askT = 0; bool started = false;
    Impl() { WSADATA d; started = WSAStartup(MAKEWORD(2, 2), &d) == 0; }
    ~Impl() { if (started) WSACleanup(); }
    Peer* peer(int who) { if (who) for (auto& q : peers) if (q->who == who) return q.get(); return nullptr; }
    template <class F> void hearing(F f) { for (auto& q : peers) if (q->who && (g_ears >> q->who & 1)) f(*q); } // the guests a message is for
    template <class F> void around(vec3 at, float r, F f) { for (auto& o : g->others) if (dist2d(o.p, at) < r) if (Peer* q = peer(o.who)) f(*q); if (g->who && dist2d(g->p, at) < r) if (Peer* q = peer(g->who)) f(*q); } // whoever is close enough to see it, also the one whose turn it is
    void answer(); void hello(Peer& q, In& r); void body(Peer& q, Player& o, In& r); void command(Player& o, In& r); void tickFor(Peer& q, Player& o, float dt); bool events(Game& g, In& r); bool update(Game& g, In& r); bool blob(Game& g, int k); void applyLand(Game& g);
    template <class T, class F> void table(Out& o, Peer& q, int t, const std::vector<T>& v, bool once, F want);
    template <class T> bool readTable(In& r, std::vector<T>& v, bool once);
};
Net::Net() : m(new Impl) {}
Net::~Net() { stop(); }
int Net::port() const { return m->port; }

// ---------------------------------------------------------------- the host
bool Net::host(Game& g) {
    stop(); trouble.clear(); const uint32_t at = onlyHere() ? htonl(INADDR_LOOPBACK) : INADDR_ANY; m->door = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); BOOL t = TRUE; setsockopt(m->door, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<char*>(&t), sizeof t); int k = 0;
    for (; k < PORTS; k++) { auto a = where(at, PORT + k); if (bind(m->door, reinterpret_cast<sockaddr*>(&a), sizeof a) == 0) break; }
    if (m->door == INVALID_SOCKET || k == PORTS || listen(m->door, 8) != 0) { trouble = "This computer would not let friends connect"; if (m->door != INVALID_SOCKET) closesocket(m->door); m->door = INVALID_SOCKET; return false; }
    u_long on = 1; ioctlsocket(m->door, FIONBIO, &on); m->port = PORT + k; m->yell = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); auto a = where(at, m->port); if (bind(m->yell, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) closesocket(m->yell), m->yell = INVALID_SOCKET; else ioctlsocket(m->yell, FIONBIO, &on);
    m->g = &g; role = HOST; return true;
}
void Net::stop() {
    if (m->door != INVALID_SOCKET) closesocket(m->door); if (m->yell != INVALID_SOCKET) closesocket(m->yell); m->door = m->yell = INVALID_SOCKET; for (auto& q : m->peers) q->line.push(sent), q->line.close(); m->peers.clear(); m->up.close(); m->up.in.clear(); m->up.out.b.clear(); m->greeted = m->connected = false; for (auto& b : m->last) b.clear(); role = ALONE; joining = relay = false; m->port = 0;
}
void Net::drop() { m->up.s = INVALID_SOCKET; stop(); }
void Net::Impl::answer() { // somebody on this network asks who is playing
    char b[64]; sockaddr_in from{}; int fl = sizeof from; for (int k = 0; k < 8; k++) { fl = sizeof from; int n = recvfrom(yell, b, sizeof b, 0, reinterpret_cast<sockaddr*>(&from), &fl); if (n < 0) break; uint32_t magic = 0; if (n < 4 || !homeAddress(from.sin_addr.s_addr)) continue; memcpy(&magic, b, 4); if (magic != MAGIC) continue; Out o; o.u32(MAGIC); o.u16(VERSION); o.u16(port); o.u8(int(g->others.size()) + 1); o.str(g->info.name); o.str(g->name); sendto(yell, reinterpret_cast<const char*>(o.b.data()), int(o.b.size()), 0, reinterpret_cast<sockaddr*>(&from), fl); }
}
void Net::Impl::hello(Peer& q, In& r) {
    uint32_t magic = r.u32(); int ver = r.u16(); uint64_t id = r.u64(); std::string name = cleanName(r.str(), NAME_MOST); int tint = std::min(r.u8(), TINTS - 1); auto refuse = [&](const char* why) { Out o; o.str(why); q.line.message(M_REFUSE, o.b); long long n = 0; q.line.push(n); q.line.broken = true; };
    if (!r.ok || magic != MAGIC) { q.line.broken = true; return; } if (ver != VERSION) return refuse("You need the same version of the game as your friend");
    if (id == g->id) return refuse("This world is already open on this computer"); for (auto& old : peers) if (old->who) for (auto& o : g->others) if (o.who == old->who && o.id == id) { const int who = old->who; old->who = 0; old->line.broken = true; g->partPlayer(who); break; } // back after a dropped connection: the old one makes room
    if (int(g->others.size()) + 1 >= MOST_PLAYERS) return refuse("This world is full");
    Player o; o.who = 1; while (peer(o.who)) o.who++; o.id = id; o.name = name.empty() ? "Rancher" : name; o.tint = tint; g->joinPlayer(o); q.who = o.who; q.base = o; g_net.relay = true;
    Out w; w.u8(o.who); w.str(g->info.name); w.v3(o.p); w.f(o.yaw); w.f(o.hp); w.u8(o.sel); q.line.message(M_WELCOME, w.b);
}
void Net::Impl::body(Peer& q, Player& o, In& r) {
    vec3 p = r.v3(), v = r.v3(); float yaw = r.f(), pitch = r.f(), hp = r.f(); int f = r.u8(), sel = r.u8(), panel = r.u8(), seat = r.u8(); vec3 bp; float by = 0, bv = 0, bl = 0; if (seat == 1) bp = r.v3(), by = r.f(), bv = r.f(), bl = r.f(); if (!r.ok) return; const float H = HALF_WORLD - 5;
    o.p = {clampf(p.x, -H, H), clampf(p.y, -60, 400), clampf(p.z, -H, H)}; o.v = {clampf(v.x, -60, 60), clampf(v.y, -60, 60), clampf(v.z, -60, 60)}; o.yaw = wrapAngle(clampf(yaw, -10, 10)); o.pitch = clampf(pitch, -1.5f, 1.5f); o.hp = clampf(hp, 0, g->maxHp()); o.ground = f & BF_GROUND; o.swim = f & BF_SWIM; o.flying = f & BF_FLY; q.suck = f & BF_SUCK; q.shoot = f & BF_SHOOT; if (sel == SLOTS || sel < g->slots()) o.sel = sel; o.panel = Panel(std::min(panel, int(PANEL_RELICS))); q.base = o;
    if (Boat& b = g->boat; seat == 1 && b.out && b.crew[0] == o.who && dist2d(b.p, bp) < 15 && std::isfinite(by + bv + bl) && W.height(bp.x, bp.z) < -.3f) b.p = {clampf(bp.x, -H, H), 0, clampf(bp.z, -H, H)}, b.yaw = wrapAngle(clampf(by, -10, 10)), b.v = clampf(bv, -30, 30), b.lean = clampf(bl, -2, 2); // whoever steers says where the boat goes
}
void Net::Impl::command(Player& o, In& r) {
    const int c = r.u8(), a = r.i(), b = r.i(), d = r.i(); vec3 at = r.v3(); if (!r.ok) return; auto in = [](int x, int n) { return x >= 0 && x < n; }; Game& G = *g; const bool plot = in(a, PLOTS), pen = plot && isPen(G.plot[a].type), garden = plot && G.plot[a].type == P_GARDEN;
    G.as(o, [&] {
        if (c == C_DIED) { G.die(); return; } if (G.dead()) return;
        switch (c) {
        case C_NODE: if (in(a, int(W.nodes.size())) && W.nodes[size_t(a)].back <= 0 && dist2d(W.nodes[size_t(a)].p, G.p) < 9) G.spot = at, G.swingT = 0, G.hitNode(a); break; case C_PAD: if (in(a, MACHINES)) G.swingT = 0, G.workPad(a); break; case C_LOOT: if (in(a, int(G.loot.size()))) G.openLoot(a); break; case C_BOSS: if (in(a, ALLBOSSES) && !G.bossDown[a]) G.startBoss(a); break; case C_GEM: if (in(a, BIOMES)) G.pickGems(a); break; case C_BOAT: if (in(a, 4)) G.boatCommand(a); break;
        case C_BUILD: if (plot && (b == P_PEN || b == P_GARDEN || b == P_TANK)) G.build(a, PlotType(b)); break; case C_CLEAR: if (plot) G.clearPlot(a); break; case C_PLOTUP: if ((pen && in(b, PEN_UPGRADES)) || (garden && in(b, int(std::size(GARDEN_UP))))) G.buyPlotUp(a, b); break; case C_PLANT: if (garden && in(b, FOODS)) G.plantCrop(a, b); break; case C_SHOP: if (in(a, SHOP_UPGRADES)) G.buyShop(a); break;
        case C_SELL: if (in(a, SLOTS)) G.sellSlot(a); break; case C_RUBIES: G.sellAllRubies(); break; case C_TAKE: if (pen) G.takeChest(a); break; case C_SELLCHEST: if (pen) G.sellChest(a); break; case C_FEEDER: if (pen) G.fillFeeder(a); break; case C_PANTRY: G.fillPantry(); break; case C_TRAIN: if (in(a, SPECIES)) G.train(a); break;
        case C_COMBINE: if (pen && in(b, SPECIES) && in(d, SPECIES)) G.combine(a, b, d); break; case C_BREED: if (pen && in(b, SPECIES)) G.breed(a, b); break; case C_FIELD: if (in(a, FIELDS)) G.buyField(a); break;
        case C_CRAFT: if (in(a, PARTS) && !G.craft.on) { if (G.startCraft(a)) G.panel = PANEL_NONE; else g_net.craftRefused(); } break; case C_CRAFTOVER: if (G.craft.on) G.craftOver(G.craft.part, b), G.craft = Craft(); break; case C_NAIL: if (in(a, MACHINES)) G.startNailing(a); break; case C_SLEEP: G.sleep(); break; case C_WAKE: G.nap = 0; break; case C_STOREIN: if (in(a, SLOTS)) G.storeIn(a, b); break; case C_STOREOUT: if (in(a, STORE_MOST)) G.storeOut(a, b); break; case C_HOUSE: if (in(a, 2)) G.buyHouse(a); break;
        default: break;
        }
    });
}
template <class T, class F> void Net::Impl::table(Out& o, Peer& q, int t, const std::vector<T>& v, bool once, F want) {
    auto& known = q.known[t]; Out body; int n = 0; static std::vector<uint32_t> alive; alive.clear(); static Out one;
    for (auto& e : v) { const int w = want(e); if (w == 0) continue; const uint32_t id = idOf(e); alive.push_back(id); if (w == 1 && known.count(id)) continue; auto it = known.find(id); if (once && w != 3 && it != known.end()) continue; one.b.clear(); put(one, e); if (it != known.end() && it->second == one.b) continue; known[id] = once ? Bytes() : one.b; body.u32(id); body.raw(one.b.data(), one.b.size()); n++; }
    std::sort(alive.begin(), alive.end()); Out lost; int k = 0; for (auto it = known.begin(); it != known.end();) if (!std::binary_search(alive.begin(), alive.end(), it->first)) lost.u32(it->first), k++, it = known.erase(it); else ++it;
    o.i(n); o.raw(body.b.data(), body.b.size()); o.i(k); o.raw(lost.b.data(), lost.b.size());
}
void Net::Impl::tickFor(Peer& q, Player& o, float dt) {
    Game& G = *g; Out t; q.slow += dt; q.land += dt; q.all += dt; const bool all = q.all >= 1; if (all) q.all = 0; auto far_ = [&](vec3 p, float r) { return dist2d(p, o.p) < r ? 2 : all ? 2 : 1; }; // 2: send changes, 1: it exists but can wait, 0: this guest need not know about it
    table(t, q, T_LING, G.lings, false, [&](const Ling& l) { return l.dead ? 0 : l.tame ? far_(l.p, 140) : dist2d(l.p, o.p) < 150 ? 2 : 0; }); table(t, q, T_ITEM, G.items, false, [&](const Item& i) { return i.dead ? 0 : far_(i.p, 95); }); table(t, q, T_FOE, G.foes, false, [&](const Foe& f) { return dist2d(f.p, o.p) < 140 ? 2 : 0; });
    table(t, q, T_SHOT, G.shots, true, [&](const Shot& s) { return dist2d(s.p, o.p) < 140 ? s.winding() ? 3 : 2 : 0; }); table(t, q, T_STRIKE, G.strikes, true, [&](const Strike& s) { return dist2d(s.p, o.p) < 140 ? 2 : 0; }); table(t, q, T_RING, G.rings, true, [&](const Ring& r) { return dist2d(r.p, o.p) < 140 ? 2 : 0; });
    static std::vector<Player> seen; seen.clear(); G.each([&](Player& k) { if (k.who != o.who) seen.push_back(k); }); table(t, q, T_PLAYER, seen, false, [](const Player&) { return 2; });
    auto blob = [&](int k, const Out& b) { t.u8(k); putChange(t, q.last[k], b.b); };
    { Out b; b.f(G.time); b.f(G.hour); for (auto& c : G.mach) b.turn(c.yaw), b.unit(c.kick, 200); const Boss& s = G.boss; b.u8(s.on); b.u8(s.biome); b.at(s.p); b.turn(s.yaw); b.unit(s.sq, 64); b.f(s.hp); b.f(s.maxHp); b.u8((s.flash > 0) | (s.under > 0) << 1 | int(s.st) << 2 | (s.guard > 0) << 4 | s.phase << 5); int kind = 0; while (s.attack >> kind > 1) kind++; b.u8(kind); b.u8(s.style); b.u8(s.step & 255); b.unit(std::max(0.f, s.t), 60); const Boat& q_ = G.boat; b.u8(q_.level | int(q_.out) << 2); b.at(q_.p); b.turn(q_.yaw); b.f(q_.v); b.f(q_.lean); for (int c : q_.crew) b.u8(c + 1); blob(FAST, b); }
    { Out b; for (auto& s : o.bag) b.u8(s.n > 0 ? s.id.kind : 0), b.u8(s.n > 0 ? s.id.sp : 0), b.u16(s.n); for (int c : o.satchel) b.u16(c); b.unit(o.spark, 5); b.u8(o.working); b.unit(o.nap, 4); b.u8(o.bed); blob(MINE, b); }
    if (q.slow >= .1f) { q.slow = 0; Out b; for (int x : {G.day, G.coins, G.quest, G.questHad, int(G.won)}) b.u32(uint32_t(x)); for (int x : G.shop) b.u8(x); for (bool x : G.bossDown) b.u8(x); for (bool x : G.relic) b.u8(x); for (int x : G.gemDay) b.u32(uint32_t(x)); for (bool x : G.star) b.u8(x); for (bool x : G.seen) b.u8(x); for (bool x : G.met) b.u8(x); for (int x : G.level) b.u8(x); for (bool x : G.land) b.u8(x); for (auto& x : G.bell) b.u16(x[0]), b.u16(x[1]);
        for (auto& p : G.plot) { b.u8(p.type); b.u8(p.crop); int up = 0; for (int k = 0; k < PEN_UPGRADES; k++) up |= p.up[k] << k; b.u16(up); for (int x : p.feeder) b.u16(x); for (int x : p.chest) b.u32(uint32_t(x)); }
        const int* tt = &G.tot.tamed; for (size_t i = 0; i < sizeof(Totals) / sizeof(int); i++) b.u32(uint32_t(tt[i])); for (int x : G.shed) b.u32(uint32_t(x)); for (int x : G.parts_) b.u32(uint32_t(x)); for (int x : G.pantry) b.u16(x); for (auto& c : G.mach) b.u8(c.level), b.u16(c.nailed), b.u8(c.nails); b.f(G.trader); b.f(G.tinker); b.u8(G.homeWide); b.u8(G.homeTall); b.u8(G.bedsMade); for (int i = 0; i < BEDS; i++) b.u8(i ? G.beds[i].tint : G.tint), b.str(i ? G.beds[i].name : G.name); for (int i = 0; i < G.storeSlots(); i++) { const Slot& s = G.store[i]; b.u8(s.n > 0 ? s.id.kind : 0); b.u8(s.n > 0 ? s.id.sp : 0); b.u16(s.n); } for (auto& l : G.loot) b.u8(l.open); blob(SHARED, b); }
    if (q.land >= .25f) { q.land = 0; Out b; auto ripe = [&](const Plant& p) { for (int i = 0; i < p.count; i++) b.u8(p.ripe[i] >= 1 ? 15 : int(p.ripe[i] * 15)); }; size_t wild = 0; while (wild < W.plants.size() && W.plants[wild].plot < 0) ripe(W.plants[wild++]); for (size_t i = wild; i < W.plants.size(); i++) b.unit(W.plants[i].growth, 250), ripe(W.plants[i]); for (auto& n : W.nodes) b.unit(n.back > 0 ? 0.f : std::max(.1f, n.hp), 20); for (size_t i = 0; i < G.fog.size(); i += 8) { int x = 0; for (size_t k = 0; k < 8 && i + k < G.fog.size(); k++) x |= (G.fog[i + k] != 0) << k; b.u8(x); }
        blob(LAND_, b); }
    t.u8(255); q.line.message(M_TICK, t.b);
}

// ---------------------------------------------------------------- the guest
bool Net::join(const FoundWorld& w) {
    stop(); trouble.clear(); in_addr spot; if (inet_pton(AF_INET, w.ip.c_str(), &spot) != 1 || !homeAddress(spot.s_addr)) { trouble = "Could not reach that world"; return false; } const uint32_t ip = spot.s_addr; const int port = w.port;
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); if (s == INVALID_SOCKET) { trouble = "This computer has no network"; return false; } m->up.open(s); auto a = where(ip, port); if (connect(s, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 && WSAGetLastError() != WSAEWOULDBLOCK) { trouble = "Could not reach that world"; m->up.close(); return false; } m->waited = 0; joining = true; return true;
}
template <class T> bool Net::Impl::readTable(In& r, std::vector<T>& v, bool once) {
    int n = r.i(); if (n < 0 || n > 20000) return false; static std::unordered_map<uint32_t, size_t> at; at.clear(); if (n) for (size_t i = 0; i < v.size(); i++) at[idOf(v[i])] = i;
    for (int k = 0; k < n; k++) { uint32_t id = r.u32(); if (!r.ok) return false; auto it = at.find(id); bool fresh = it == at.end(); if (fresh) { T t{}; setId(t, id); at[id] = v.size(); v.push_back(t); } T& e = v[fresh ? v.size() - 1 : it->second]; if (!get(r, e, fresh)) return false; }
    int gone = r.i(); if (gone < 0 || gone > 200000) return false; if (gone) { std::vector<uint32_t> ids; for (int k = 0; k < gone && r.ok; k++) ids.push_back(r.u32()); std::sort(ids.begin(), ids.end()); std::erase_if(v, [&](const T& e) { return std::binary_search(ids.begin(), ids.end(), idOf(e)); }); } (void)once; return r.ok;
}
void Net::Impl::applyLand(Game& G) {
    const Bytes& d = last[LAND_]; if (d.empty()) return; In b(d.data(), d.size()); auto ripe = [&](Plant& p) { for (int i = 0; i < p.count; i++) { int x = b.u8(); p.ripe[i] = x >= 15 ? 1.f : x / 15.f; } }; size_t wild = 0; while (wild < W.plants.size() && W.plants[wild].plot < 0) ripe(W.plants[wild++]); size_t need = W.nodes.size() + (G.fog.size() + 7) / 8, beds = 0; for (size_t i = wild; i < W.plants.size(); i++) beds += size_t(1 + W.plants[i].count);
    if (b.left() != beds + need) return; // the gardens were changed a moment ago and the news about the plots is still on its way
    for (size_t i = wild; i < W.plants.size(); i++) W.plants[i].growth = b.unit(250), ripe(W.plants[i]); for (auto& n : W.nodes) { float x = b.unit(20); if (x <= 0) n.back = 1; else { if (n.back <= 0 && x < n.hp - .5f) n.shake = 1; n.back = 0; n.hp = x; } } for (size_t i = 0; i < G.fog.size(); i += 8) { int x = b.u8(); for (size_t k = 0; k < 8 && i + k < G.fog.size(); k++) if ((x >> k & 1) && !G.fog[i + k]) G.fog[i + k] = 1, G.mapDirty = true; }
}
bool Net::Impl::blob(Game& G, int k) {
    In b(last[k].data(), last[k].size());
    if (k == FAST) { float t = b.f(); if (fabsf(t - G.time) > .2f) G.time = t; float h = b.f(); if (fabsf(wrapAngle((h - G.hour) / 24 * TAU)) > .01f) G.hour = h; for (auto& c : G.mach) { float y = b.turn(); c.yaw += wrapAngle(y - c.yaw) * .5f; c.kick = b.unit(200); } Boss& s = G.boss; bool was = s.on; s.on = b.u8(); int bio = b.u8(); if (bio >= ALLBOSSES) return false; s.biome = bio; aim(s.net, s.p, b.at(), !was); s.net.yaw = b.turn(); s.sq = std::max(.3f, b.unit(64)); s.hp = b.f(); s.maxHp = std::max(1.f, b.f()); const int how = b.u8(); s.flash = how & 1 ? .1f : 0.f; s.under = how & 2 ? 1.f : 0.f; const int st = how >> 2 & 3, kind = b.u8(), style = b.u8(); if (st > B_ACT || kind > 9 || style >= BIOMES) return false; s.st = BossState(st); s.guard = how & 16 ? .1f : 0.f; s.phase = how >> 5 & 3; s.attack = 1 << kind; s.style = style; s.step = b.u8(); s.t = b.unit(60); Boat& q_ = G.boat; const int bl = b.u8(); if ((bl & 3) > BOATS || bl > 7) return false; const bool was_ = q_.out; q_.level = bl & 3; q_.out = bl >> 2 & 1 && q_.level; const vec3 bp = b.at(); const float by = b.turn(), bv = clampf(b.f(), -40, 40), le = clampf(b.f(), -2, 2); if (!b.ok || !std::isfinite(bv + le)) return false; for (int& c : q_.crew) { c = b.u8() - 1; if (c >= MOST_PLAYERS) return false; } if (G.riding != 0 || !was_) { aim(q_.net, q_.p, bp, !was_); q_.net.yaw = by; if (!was_) q_.yaw = by; q_.v = bv; q_.lean = le; } }
    else if (k == MINE) { for (int i = 0; i < SLOTS; i++) { auto& s = G.bag[i]; int kind = b.u8(), sp = b.u8(), n = b.u16(); if (kind > K_LING || sp >= (kind == K_FOOD ? int(FOODS) : int(SPECIES))) return false; if (n > s.n) G.bagJolt = i, G.bagT = 1; else if (n < s.n) G.bagJolt = i, G.bagT = .6f; s.id = n ? ItemId{Kind(kind), int8_t(sp)} : ItemId{}; s.n = n; } for (int& c : G.satchel) c = b.u16(); G.spark = b.unit(5); G.working = b.i8(); if (G.working >= MACHINES) return false; G.nap = b.unit(4); G.bed = b.u8(); if (G.bed >= BEDS) return false; }
    else if (k == SHARED) { auto num_ = [&] { return int(b.u32()); }; G.day = num_(); int c = num_(); if (c > G.coins) G.coinPop = 1; G.coins = c; int q = num_(); if (q != G.quest) G.questT = 0; G.quest = std::max(0, q); G.questHad = num_(); G.won = num_(); auto small = [&](auto& a, int most) { bool ok = true; for (auto& x : a) { int y = b.u8(); if (y > most) ok = false; x = std::remove_reference_t<decltype(x)>(y); } return ok; };
        for (int i = 0; i < SHOP_UPGRADES; i++) { int y = b.u8(); if (y > SHOP[i].max) return false; G.shop[i] = y; } if (!small(G.bossDown, 1) || !small(G.relic, 1)) return false; for (int& x : G.gemDay) x = num_(); if (!small(G.star, 1) || !small(G.seen, 1) || !small(G.met, 1) || !small(G.level, 3) || !small(G.land, 1)) return false; for (auto& x : G.bell) x[0] = b.u16(), x[1] = b.u16();
        for (int i = 0; i < PLOTS; i++) { auto& p = G.plot[i]; int type = b.u8(), crop = b.i8(), up = b.u16(); if (type > P_TANK || crop >= FOODS) return false; bool now = type != p.type || crop != p.crop; p.type = PlotType(type); p.crop = crop; for (int j = 0; j < PEN_UPGRADES; j++) { bool u = up >> j & 1; if (u != p.up[j] && type == P_GARDEN) now = true; p.up[j] = u; } for (int& x : p.feeder) x = b.u16(); for (int& x : p.chest) x = num_(); if (now) G.refreshGarden(i); }
        int* tt = &G.tot.tamed; for (size_t i = 0; i < sizeof(Totals) / sizeof(int); i++) tt[i] = num_(); for (int& x : G.shed) x = num_(); for (int& x : G.parts_) x = num_(); for (int& x : G.pantry) x = b.u16(); for (int i = 0; i < MACHINES; i++) { auto& x = G.mach[i]; x.level = std::min(b.u8(), 3); x.nailed = b.u16(); x.nails = b.u8(); if (x.level < 3 && x.nailed >= partsTotal(i, x.level)) return false; } G.trader = b.f(); G.tinker = b.f(); { const int w = b.u8(), t = b.u8(), n = b.u8(); if (w >= WIDTHS || t > TALLEST || n < 1 || n > BEDS) return false; const bool now = w != G.homeWide || t != G.homeTall || n != G.bedsMade; G.homeWide = w; G.homeTall = t; G.bedsMade = n; if (now) G.layHomes(); for (auto& q : G.beds) q.tint = std::min(b.u8(), TINTS - 1), q.name = cleanName(b.str(), NAME_MOST); for (int i = 0; i < G.storeSlots(); i++) { Slot& s = G.store[i]; const int kind = b.u8(), sp = b.u8(), n_ = b.u16(); if (kind > K_LING || sp >= (kind == K_FOOD ? int(FOODS) : int(SPECIES))) return false; s.id = n_ ? ItemId{Kind(kind), int8_t(sp)} : ItemId{}; s.n = n_; } }
        for (auto& l : G.loot) l.open = b.u8(); applyLand(G); }
    else applyLand(G);
    return k == LAND_ || b.ok;
}
bool Net::Impl::update(Game& G, In& r) {
    if (!readTable(r, G.lings, false) || !readTable(r, G.items, false) || !readTable(r, G.foes, false) || !readTable(r, G.shots, true) || !readTable(r, G.strikes, true) || !readTable(r, G.rings, true) || !readTable(r, G.others, false)) return false;
    for (int k = r.u8(); k != 255; k = r.u8()) { if (!r.ok || k >= BLOBS) return false; if (getChange(r, last[k]) && !blob(G, k)) return false; if (!r.ok) return false; } return r.ok;
}
bool Net::Impl::events(Game& G, In& r) {
    while (r.left()) switch (r.u8()) {
        case E_SOUND: { int s = r.u8(); float v = r.unit(200), p = r.unit(60); if (s > S_SAW) return false; if (r.ok) sfx(Sfx(s), v, p); break; }
        case E_BURST: { vec3 at = r.v3(); int t = r.u8(), n = r.u8(); vec4 c = r.col(); float sp = r.f(), sz = r.f(), l = r.f(), gr = r.f(); bool add = r.u8(); if (r.ok) G.burst(at, t, n, c, sp, sz, l, gr, add); break; }
        case E_PART: { Part q; q.p = r.v3(); q.v = r.v3(); q.life = r.f(); q.max = std::max(.05f, r.f()); q.s0 = r.f(); q.s1 = r.f(); q.col = r.col(); q.type = r.u8(); q.grav = r.f(); q.spin = r.f(); q.add = r.u8(); if (r.ok) G.emit(q); break; }
        case E_POPUP: { vec3 at = r.v3(); vec4 c = r.col(); std::string s = r.str(); if (r.ok) G.popup(at, s, c); break; } case E_TOAST: { std::string s = r.str(); if (r.ok) G.toast(s); break; } case E_SAY: { std::string s = r.str(); if (r.ok) G.say(s); break; }
        case E_BANNER: { float t = r.f(); std::string a = r.str(), b = r.str(); if (r.ok) G.announce(t, a, b); break; } case E_QUAKE: { float k = r.f(); if (r.ok) G.quake(k); break; }
        case E_HIT: { float d = r.f(); std::string why = r.str(); vec3 from = r.v3(); bool dot = r.u8(); if (r.ok) G.iframes = 0, G.hitPlayer(d, why.c_str(), from, dot); break; }
        case E_NUDGE: { vec3 dp = r.v3(), dv = r.v3(); float dh = r.f(); if (!r.ok) return false; if (G.dead()) break; G.p += dp; G.v += dv; if (dv.y > .5f) G.ground = false, G.fallV = 0; G.hp = clampf(G.hp + dh, 1, G.maxHp()); if (dh < -1) G.hurt = std::max(G.hurt, .5f); break; }
        case E_MORNING: G.getUp(false); G.hp = G.maxHp(); G.st = G.maxSt(); G.black = 1; if (G.panel != PANEL_DEAD) G.panel = PANEL_NONE; break; case E_WIN: if (G.panel != PANEL_DEAD) G.panel = PANEL_WIN; break; case E_WATCH: G.watchAt = r.v3(); G.watch = 1.4f; break; case E_CRAFTREFUSED: if (G.panel == PANEL_WORK) G.craft = Craft(), G.panel = PANEL_BENCH; break;
        default: return false;
    }
    return r.ok;
}
bool Net::ask(Command c, int a, int b, int d, vec3 at) { Out o; o.u8(c); o.i(a); o.i(b); o.i(d); o.v3(at); m->up.message(M_COMMAND, o.b); return true; }

// ---------------------------------------------------------------- once per frame
void Net::poll(Game& g, float dt) {
    if (role == HOST) {
        m->g = &g; if (m->yell != INVALID_SOCKET) m->answer();
        for (int k = 0; k < 4; k++) { sockaddr_in from{}; int n = sizeof from; SOCKET s = accept(m->door, reinterpret_cast<sockaddr*>(&from), &n); if (s == INVALID_SOCKET) break; if (m->peers.size() >= MOST_PLAYERS + 4 || !homeAddress(from.sin_addr.s_addr)) { // only from your own network
                closesocket(s); continue; } auto q = std::make_unique<Peer>(); q->line.open(s); q->ip = from.sin_addr.s_addr; m->peers.push_back(std::move(q)); }
        for (auto& qq : m->peers) { Peer& q = *qq; q.age += dt; q.line.idle += dt; q.line.pull(q.who ? 65536 : 512, got, [&](Message t, In& r) { if (!q.who) { if (t != M_HELLO) return false; m->hello(q, r); return !q.line.broken; } for (auto& o : g.others) if (o.who == q.who) { if (t == M_BODY) m->body(q, o, r); else if (t == M_COMMAND) m->command(o, r); else return false; return r.ok; } return false; }); if (q.line.idle > PATIENCE || (!q.who && q.age > 8)) q.line.broken = true; }
        for (size_t i = 0; i < m->peers.size();) if (m->peers[i]->line.broken) { int who = m->peers[i]->who; m->peers[i]->line.close(); m->peers.erase(m->peers.begin() + long(i)); if (who) { relay = std::any_of(m->peers.begin(), m->peers.end(), [](auto& q) { return q->who; }); g.partPlayer(who); } } else i++;
        for (auto& q : m->peers) if (q->who) for (auto& o : g.others) if (o.who == q->who) { Input in; in.suck = q->suck && o.panel == PANEL_NONE; in.shoot = q->shoot && o.panel == PANEL_NONE; q->input = in; g.serveGuest(o, in, dt); break; }
    } else if (joining || role == GUEST) {
        auto lost = [&](const std::string& why) { const bool in = role == GUEST; stop(); trouble = why; if (in) { g.reset(); g.playing = false; g.panel = PANEL_JOIN; g.hour = 18.2f; } }; m->waited += dt; m->up.idle += dt;
        if (!m->connected) { fd_set w, x; FD_ZERO(&w); FD_ZERO(&x); FD_SET(m->up.s, &w); FD_SET(m->up.s, &x); timeval z{0, 0}; select(0, nullptr, &w, &x, &z); if (FD_ISSET(m->up.s, &x) || m->waited > 9) return lost("Could not reach that world. Is your friend playing right now?"); if (!FD_ISSET(m->up.s, &w)) return; m->connected = true; Out o; o.u32(MAGIC); o.u16(VERSION); o.u64(g_me.id); o.str(g_me.name); o.u8(g_me.tint); m->up.message(M_HELLO, o.b); m->up.push(sent); }
        std::string why; bool bad = false; m->up.pull(8000000, got, [&](Message t, In& r) {
            if (t == M_REFUSE) { why = r.str(); return false; }
            if (t == M_WELCOME && !m->greeted) { m->greeted = true; joining = false; role = GUEST; g.reset(); g.lings.clear(); g.who = r.u8(); g.info = WorldInfo(); g.info.name = cleanName(r.str(), WORLD_MOST); g.info.shared = true; g.p = r.v3(); g.yaw = r.f(); g.hp = r.f(); g.sel = std::min(r.u8(), SLOTS); g.playing = true; g.panel = PANEL_NONE; g.panelBack = PANEL_NONE; g.black = 1; g.toast("You joined " + g.info.name); return r.ok; }
            if (role != GUEST) return false; const bool ok = t == M_TICK ? m->update(g, r) : t == M_EVENTS && m->events(g, r); bad = !ok; return ok; });
        if (m->up.broken || m->up.idle > PATIENCE) lost(!why.empty() ? why : bad ? "The connection got mixed up. Try joining again" : role == GUEST ? "The world was closed by its owner, or the connection was lost" : "Could not join that world");
    }
}
void Net::flush(Game& g, const Input& in, float dt) {
    if (role == HOST) {
        m->tick += dt; const bool tick = m->tick >= TICK; if (tick) m->tick = std::min(m->tick - TICK, TICK);
        for (auto& qq : m->peers) { Peer& q = *qq; if (!q.who) { q.line.push(sent); continue; } for (auto& o : g.others) if (o.who == q.who) {
            vec3 dp = o.p - q.base.p, dv = o.v - q.base.v; float dh = o.hp - q.base.hp; if (len(dp) > .002f || len(dv) > .05f || fabsf(dh) > .4f) { q.events.u8(E_NUDGE); q.events.v3(dp); q.events.v3(dv); q.events.f(dh); q.base.p = o.p; q.base.v = o.v; q.base.hp = o.hp; } // something in the world pushed, hurt or healed this guest
            if (o.watch > 0) q.events.u8(E_WATCH), q.events.v3(o.watchAt), o.watch = 0;
            if (q.line.waiting() < 200000) { if (tick) m->tickFor(q, o, TICK); if (!q.events.b.empty()) q.line.message(M_EVENTS, q.events.b); } else hiccup++; q.events.b.clear(); break; }
            q.line.push(sent); }
    } else if (role == GUEST) {
        m->shoot |= in.shoot && g.panel == PANEL_NONE; m->suck |= in.suck && g.panel == PANEL_NONE; m->beat += dt; if (m->beat >= .03f) { m->beat = 0; Out o; o.v3(g.p); o.v3(g.v); o.f(g.yaw); o.f(g.pitch); o.f(g.hp); o.u8((g.ground ? BF_GROUND : 0) | (g.swim ? BF_SWIM : 0) | (m->suck ? BF_SUCK : 0) | (m->shoot ? BF_SHOOT : 0) | (g.flying ? BF_FLY : 0)); o.u8(g.sel); o.u8(g.panel); o.u8(g.riding + 1); if (g.riding == 0) o.v3(g.boat.p), o.f(g.boat.yaw), o.f(g.boat.v), o.f(g.boat.lean); m->up.message(M_BODY, o.b); m->shoot = in.shoot && g.panel == PANEL_NONE; m->suck = in.suck && g.panel == PANEL_NONE; } m->up.push(sent);
    }
}

// ---------------------------------------------------------------- what the players notice
void Net::sound(Sfx s, float vol, float pitch) {
    auto to = [&](Peer& q, float v) { if (v >= .02f) q.events.u8(E_SOUND), q.events.u8(s), q.events.unit(v, 200), q.events.unit(pitch, 60); }; m->hearing([&](Peer& q) { to(q, vol); }); if (g_ears & (g_ears - 1) || s == S_CLICK || s == S_ERROR || s == S_STEP) return;
    // A sound one player makes is also heard, softer, by the others close by.
    const Player* src = nullptr; m->g->each([&](Player& o) { if (g_ears >> o.who & 1) src = &o; }); if (!src) return; m->g->each([&](Player& o) { if (o.who == src->who) return; float v = vol * .6f * sat(1 - dist2d(o.p, src->p) / 34); if (Peer* q = m->peer(o.who)) to(*q, v); else if (!o.who && v >= .02f) { const uint32_t was = g_ears; relay = false; g_ears = 1; sfx(s, v, pitch); g_ears = was; relay = true; } });
}
void Net::burst(vec3 at, int type, int n, vec4 col, float speed, float size, float life, float grav, bool add) { m->around(at, 80, [&](Peer& q) { Out& o = q.events; o.u8(E_BURST); o.v3(at); o.u8(type); o.u8(std::min(n, 255)); o.col(col); o.f(speed); o.f(size); o.f(life); o.f(grav); o.u8(add); }); }
void Net::part(const Part& p) { m->around(p.p, 60, [&](Peer& q) { Out& o = q.events; o.u8(E_PART); o.v3(p.p); o.v3(p.v); o.f(p.life); o.f(p.max); o.f(p.s0); o.f(p.s1); o.col(p.col); o.u8(p.type); o.f(p.grav); o.f(p.spin); o.u8(p.add); }); }
void Net::popup(vec3 at, const std::string& s, vec4 c) { m->around(at, 70, [&](Peer& q) { q.events.u8(E_POPUP); q.events.v3(at); q.events.col(c); q.events.str(s); }); }
void Net::toast(const std::string& s) { m->hearing([&](Peer& q) { q.events.u8(E_TOAST); q.events.str(s); }); }
void Net::say(const std::string& s) { m->hearing([&](Peer& q) { q.events.u8(E_SAY); q.events.str(s); }); }
void Net::banner(float t, const std::string& a, const std::string& b) { m->hearing([&](Peer& q) { q.events.u8(E_BANNER); q.events.f(t); q.events.str(a); q.events.str(b); }); }
void Net::quake(float k) { m->hearing([&](Peer& q) { q.events.u8(E_QUAKE); q.events.f(k); }); }
void Net::hit(float dmg, const char* why, vec3 from, bool dot) { m->hearing([&](Peer& q) { q.events.u8(E_HIT); q.events.f(dmg); q.events.str(why); q.events.v3(from); q.events.u8(dot); }); }
void Net::morning() { m->hearing([&](Peer& q) { q.events.u8(E_MORNING); }); }
void Net::win() { m->hearing([&](Peer& q) { q.events.u8(E_WIN); }); }
void Net::craftRefused() { m->hearing([&](Peer& q) { q.events.u8(E_CRAFTREFUSED); }); }

// ---------------------------------------------------------------- looking for worlds on the same network
void Net::look(float dt) {
    if (m->ask == INVALID_SOCKET) { m->ask = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP); if (m->ask == INVALID_SOCKET) return; u_long on = 1; ioctlsocket(m->ask, FIONBIO, &on); BOOL t = TRUE; setsockopt(m->ask, SOL_SOCKET, SO_BROADCAST, reinterpret_cast<char*>(&t), sizeof t); auto a = where(onlyHere() ? htonl(INADDR_LOOPBACK) : INADDR_ANY, 0); bind(m->ask, reinterpret_cast<sockaddr*>(&a), sizeof a); m->askT = 0; }
    for (auto& f : found) f.age += dt; std::erase_if(found, [](const FoundWorld& f) { return f.age > 5; }); m->askT -= dt;
    if (m->askT <= 0) { m->askT = 1.5f; std::vector<uint32_t> to{htonl(INADDR_LOOPBACK)}; if (!onlyHere()) { ULONG n = 0; GetIpAddrTable(nullptr, &n, FALSE); std::vector<uint8_t> b(n + 64); n = ULONG(b.size()); auto t = reinterpret_cast<MIB_IPADDRTABLE*>(b.data()); if (GetIpAddrTable(t, &n, FALSE) == NO_ERROR) for (DWORD i = 0; i < t->dwNumEntries; i++) { uint32_t ip = t->table[i].dwAddr, mask = t->table[i].dwMask; if (ip && mask && (ntohl(ip) >> 24) != 127) to.push_back(ip | ~mask); } } Out o; o.u32(MAGIC); for (uint32_t ip : to) for (int k = 0; k < PORTS; k++) { auto a = where(ip, PORT + k); sendto(m->ask, reinterpret_cast<const char*>(o.b.data()), int(o.b.size()), 0, reinterpret_cast<sockaddr*>(&a), sizeof a); } }
    for (int k = 0; k < 32; k++) { char b[600]; sockaddr_in from{}; int fl = sizeof from, n = recvfrom(m->ask, b, sizeof b, 0, reinterpret_cast<sockaddr*>(&from), &fl); if (n < 0) { if (WSAGetLastError() == WSAECONNRESET) continue; break; } In r(reinterpret_cast<uint8_t*>(b), size_t(n)); if (r.u32() != MAGIC) continue; r.u16(); FoundWorld f; f.port = r.u16(); f.players = r.u8(); f.world = cleanName(r.str(), WORLD_MOST); f.host = cleanName(r.str(), NAME_MOST); f.ip = ipText(from.sin_addr.s_addr); if (!r.ok) continue;
        bool known = false; for (auto& q : found) if (q.port == f.port && q.world == f.world && q.host == f.host) { if (q.ip != f.ip && f.ip.compare(0, 4, "127.")) q.ip = f.ip; q.players = f.players; q.age = 0; known = true; } if (!known && found.size() < 30) found.push_back(f); }
}
