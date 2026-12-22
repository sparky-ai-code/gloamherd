#include "worlds.h"
#include "gl.h"
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
namespace fs = std::filesystem;
Profile g_me;
static const char *DIR = "worlds", *BIN = "worlds/deleted", *ME = "gloamherd_player.cfg";

std::string cleanName(const std::string& s, size_t most) {
    std::string o; for (char c : s) if (c >= 32 && c < 127 && o.size() < most && !(c == ' ' && (o.empty() || o.back() == ' '))) o += c;
    while (!o.empty() && o.back() == ' ') o.pop_back(); return o;
}
std::string worldHeader(const WorldInfo& w) { std::ostringstream o; o << "WORLD 1 " << int(w.shared) << ' ' << w.played << ' ' << w.day << ' ' << w.coins << ' ' << cleanName(w.name, WORLD_MOST) << '\n'; return o.str(); }
bool readHeader(const std::string& line, WorldInfo& w) {
    std::istringstream s(line); std::string tag, name; int ver = 0, shared = 0; if (!(s >> tag >> ver >> shared >> w.played >> w.day >> w.coins) || tag != "WORLD") return false;
    std::getline(s, name); w.name = cleanName(name, WORLD_MOST); if (w.name.empty()) w.name = "Unnamed"; w.shared = shared; return true;
}
std::vector<WorldInfo> listWorlds() {
    std::vector<WorldInfo> o; std::error_code e;
    for (auto& f : fs::directory_iterator(DIR, e)) try { if (!f.is_regular_file(e) || f.path().extension() != ".save") continue; WorldInfo w; w.file = std::string(DIR) + "/" + f.path().filename().string(); std::ifstream in(w.file, std::ios::binary); std::string line; if (std::getline(in, line) && readHeader(line, w)) o.push_back(w); } catch (const std::exception&) {} // a name this computer cannot spell
    std::sort(o.begin(), o.end(), [](const WorldInfo& a, const WorldInfo& b) { return a.played != b.played ? a.played > b.played : a.file < b.file; }); return o;
}
std::string worldFile(const std::string& name) {
    std::string base; for (char c : name) if (isalnum(static_cast<unsigned char>(c))) base += char(tolower(c)); else if (!base.empty() && base.back() != '-') base += '-';
    while (!base.empty() && base.back() == '-') base.pop_back(); base = "ranch-" + (base.empty() ? "world" : base); // the prefix keeps clear of names Windows reserves
    std::error_code e; fs::create_directories(DIR, e); std::string f = std::string(DIR) + "/" + base + ".save"; for (int i = 2; fs::exists(f, e); i++) f = std::string(DIR) + "/" + base + "-" + std::to_string(i) + ".save"; return f;
}
bool deleteWorld(const WorldInfo& w) {
    std::error_code e; fs::create_directories(BIN, e); fs::path from = w.file, to = fs::path(BIN) / from.filename(); for (int i = 2; fs::exists(to, e); i++) to = fs::path(BIN) / (from.stem().string() + "-" + std::to_string(i) + ".save");
    fs::rename(from, to, e); return !e;
}
bool rewriteHeader(const WorldInfo& w) {
    std::ifstream in(w.file, std::ios::binary); std::string line, tmp = w.file + ".tmp"; WorldInfo old; if (!std::getline(in, line) || !readHeader(line, old)) return false;
    { std::ofstream o(tmp, std::ios::binary); o << worldHeader(w) << in.rdbuf(); if (!o.good()) return false; } in.close(); std::error_code e; fs::rename(tmp, w.file, e); return !e;
}
static uint64_t s_id = 0; // as written in the file
void loadProfile() {
    std::ifstream f(ME); std::string name; if (f >> std::hex >> s_id >> std::dec >> g_me.tint) { f.ignore(); std::getline(f, name); g_me.name = cleanName(name, NAME_MOST); } g_me.tint = std::clamp(g_me.tint, 0, TINTS - 1);
    if (!s_id) { std::random_device r; s_id = (uint64_t(r()) << 32) | r() | 1; g_me.tint = int(r() % TINTS); saveProfile(); }
    // A copy of the game folder on a friend's computer must be a different player, so the number also depends on the disk it is on.
    DWORD disk = 0; GetVolumeInformationA("C:\\", nullptr, 0, &disk, nullptr, nullptr, nullptr, 0); uint64_t x = s_id ^ (uint64_t(disk) * 0x9e3779b97f4a7c15ull); x = (x ^ (x >> 31)) * 0xbf58476d1ce4e5b9ull; g_me.id = (x ^ (x >> 29)) | 1;
}
void saveProfile() { std::ofstream f(ME); f << std::hex << s_id << std::dec << ' ' << g_me.tint << '\n' << g_me.name << '\n'; }
