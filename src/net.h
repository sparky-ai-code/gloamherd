#pragma once
#include "game.h"
#include <memory>
// Playing one world together. The computer that opened the world runs it; the others send where they walk and what they do, and get back what they see.
enum Role { ALONE, HOST, GUEST };
enum Command : uint8_t { C_NODE, C_PAD, C_LOOT, C_BOSS, C_BUILD, C_CLEAR, C_PLOTUP, C_PLANT, C_SHOP, C_SELL, C_RUBIES, C_TAKE, C_SELLCHEST, C_FEEDER, C_PANTRY, C_TRAIN, C_COMBINE, C_BREED, C_FIELD, C_CRAFT, C_CRAFTOVER, C_NAIL, C_SLEEP, C_DIED, C_WAKE, C_STOREIN, C_STOREOUT, C_HOUSE, C_GEM, C_BOAT };
struct FoundWorld { std::string world, host, ip; int port = 0, players = 1; float age = 0; };
constexpr int MOST_PLAYERS = 8;
struct Net {
    Role role = ALONE; bool joining = false; std::string trouble; // trouble: why the last try or connection ended, in words for the player
    Net(); ~Net();
    bool sharing() const { return relay; }
    bool host(Game& g); bool join(const FoundWorld& w); void stop(); void drop(); // drop: for tests, the line goes dead without a goodbye
    void poll(Game& g, float dt); void flush(Game& g, const Input& in, float dt); // before and after the game moves on
    bool ask(Command c, int a = 0, int b = 0, int d = 0, vec3 at = {}); // a guest asks the host to do something; always true so menus carry on
    // What the players in g_ears notice, passed on to their computers
    void sound(Sfx s, float vol, float pitch); void burst(vec3 at, int type, int n, vec4 col, float speed, float size, float life, float grav, bool add); void part(const Part& q); void popup(vec3 at, const std::string& s, vec4 c);
    void toast(const std::string& s); void say(const std::string& s); void banner(float t, const std::string& a, const std::string& b); void quake(float k); void hit(float dmg, const char* why, vec3 from, bool dot); void morning(); void win(); void craftRefused();
    // The open worlds on this network right now. Call look every frame while the list is on screen.
    std::vector<FoundWorld> found; void look(float dt); int port() const;
    long long sent = 0, got = 0; int hiccup = 0; // bytes, for the tests; hiccup: updates skipped because a guest's connection was behind
    struct Impl;
  private:
    bool relay = false; std::unique_ptr<Impl> m;
};
extern Net g_net;
