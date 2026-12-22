#pragma once
#include <cstdint>
#include <string>
#include <vector>
// The list of saved worlds, and who you are when you play with others.
struct WorldInfo { std::string file = "gloamherd.save", name = "My ranch"; bool shared = false; int64_t played = 0; int day = 1, coins = 250; }; // shared: friends can join while you play it
std::string worldHeader(const WorldInfo& w);            // the first line of a world file
bool readHeader(const std::string& line, WorldInfo& w); // false for saves made before there were worlds
std::vector<WorldInfo> listWorlds();                    // the last played first
std::string worldFile(const std::string& name);         // a free file name for a new world
bool deleteWorld(const WorldInfo& w);                   // moves it to worlds/deleted, so a slip can be undone by hand
bool rewriteHeader(const WorldInfo& w);
std::string cleanName(const std::string& s, size_t most); // what players type, or send over the network, reduced to plain letters
constexpr size_t NAME_MOST = 14, WORLD_MOST = 24; constexpr int TINTS = 8;
struct Profile { std::string name; int tint = 0; uint64_t id = 0; }; // id: how a world recognises you when you come back
extern Profile g_me;
void loadProfile(); void saveProfile();
