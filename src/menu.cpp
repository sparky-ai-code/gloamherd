#include "panel.h"
#include "net.h"
#include <ctime>
// The title, the list of worlds, making one, joining one, and the pause menu.
static std::vector<WorldInfo> s_list; static bool s_fresh = false; static int s_page = 0; static WorldInfo s_edit; static bool s_new = true, s_sure = false; static std::string s_note;
static vec4 coat(int t, float a = 1) { const vec3 c = COAT[t]; return {sqrtf(c.x), sqrtf(c.y), sqrtf(c.z), a}; } // light values to screen values
static void refresh() { s_list = listWorlds(); s_fresh = true; }
static void go(Game& g, Panel p) { g.panel = p; g.panelBack = PANEL_NONE; s_note.clear(); s_sure = false; s_fresh = false; stopTyping(); g_net.trouble.clear(); }
static void play(Game& g, const WorldInfo& w, bool fresh) { if (w.shared && g_me.name.empty()) g_me.name = "Rancher"; saveProfile(); stopTyping(); if (!g.startWorld(w, fresh)) s_note = "That world file is damaged"; s_fresh = false; }
static std::string ago(int64_t t) { const int64_t now = int64_t(std::time(nullptr)), d = (now - t) / 86400; if (t <= 0) return "not played yet"; return now - t < 3600 ? "played just now" : d < 1 ? "played today" : d == 1 ? "played yesterday" : "played " + std::to_string(d) + " days ago"; }

bool titlePanel(Game& g) {
    if (!s_fresh) refresh(); box(-20, 0, 800, 1080, {.02f, .025f, .045f, .60f}, 0); text("Gloamherd", 98, 180, 108, WHITE, LEFT, HEAD); text("Tame them. Feed them. Mind the dark.", 102, 312, 30, GOLD); float y = 430; bool quit = false;
    if (!s_list.empty()) { if (button("Continue " + s_list[0].name, 102, y, 480, 68, true, true, 28)) { play(g, s_list[0], false); return false; } y += 84; }
    if (button("Worlds", 102, y, 480, 68, true, s_list.empty(), 30)) go(g, PANEL_WORLDS); y += 84; if (button("Join a friend", 102, y, 480, 68, true, false, 30)) go(g, PANEL_JOIN); y += 84;
    if (button("How to play", 102, y, 480, 68, true, false, 30)) g.panel = PANEL_HELP, g.panelBack = PANEL_TITLE; y += 84; if (button("Settings", 102, y, 480, 68, true, false, 30)) g.panel = PANEL_SETTINGS, g.panelBack = PANEL_TITLE; y += 84; if (button("Quit", 102, y, 480, 68, true, false, 30)) quit = true;
    if (!s_note.empty()) text(s_note, 102, 960, 24, RED); return quit;
}
static void youRow(float x, float y) { // your name and coat, as the others will see them
    text("Your name", x, y + 13, 23, DIM, LEFT, BODY, false); if (field("me", x + 124, y, 280, g_me.name, NAME_MOST, "Rancher")) stopTyping(); for (int t = 0; t < TINTS; t++) { const float X = x + 434 + t * 52; if (g_me.tint == t) frame(X - 4, y + 3, 48, 48, WHITE, 24); box(X, y + 7, 40, 40, coat(t), 20); if (hover(X - 4, y + 3, 48, 48) && g_mouse.pressed) g_mouse.pressed = false, g_me.tint = t, sfx(S_CLICK, .6f); }
}
static void pill(const std::string& s, float right, float y, bool on) { const float w = textW(s, 19) + 28; box(right - w, y, w, 32, on ? vec4{.10f, .30f, .27f, 1} : vec4{.13f, .155f, .185f, 1}, 16); text(s, right - w / 2, y + 5, 19, on ? WHITE : DIM, CENTER, BODY, false); }
static void listPanel(Game& g, float x, float y) {
    if (!s_fresh) refresh(); constexpr int ROWS = 5; const int pages = std::max(1, (int(s_list.size()) + ROWS - 1) / ROWS); s_page = std::clamp(s_page, 0, pages - 1);
    if (s_list.empty()) { text("No worlds yet", x + 590, y + 300, 34, WHITE, CENTER, HEAD, false); text("Make your first one below.", x + 590, y + 350, 24, DIM, CENTER, BODY, false); }
    for (int i = 0; i < ROWS && s_page * ROWS + i < int(s_list.size()); i++) { const WorldInfo w = s_list[size_t(s_page * ROWS + i)]; const float Y = y + 116 + i * 116; box(x + 40, Y, 1100, 104, CARD, 16); text(w.name, x + 66, Y + 16, 32, WHITE, LEFT, HEAD, false); text("Day " + std::to_string(w.day) + ", " + num(w.coins) + " coins, " + ago(w.played), x + 66, Y + 62, 22, DIM, LEFT, BODY, false); pill(w.shared ? "Friends can join" : "Just me", x + 810, Y + 36, w.shared);
        if (button("Change", x + 830, Y + 25, 130, 54, true, false, 22)) { go(g, PANEL_CREATE); s_edit = w; s_new = false; return; } if (button("Play", x + 974, Y + 25, 146, 54, true, true, 26)) { play(g, w, false); return; } }
    if (pages > 1) { if (button("Newer", x + 700, y + 712, 130, 54, s_page > 0, false, 22)) s_page--; text(std::to_string(s_page + 1) + " / " + std::to_string(pages), x + 885, y + 726, 23, DIM, CENTER, BODY, false); if (button("Older", x + 940, y + 712, 130, 54, s_page + 1 < pages, false, 22)) s_page++; }
    if (button("Create a new world", x + 40, y + 710, 420, 60, true, true, 27)) { go(g, PANEL_CREATE); s_edit = WorldInfo(); s_edit.name.clear(); s_new = true; return; } if (!s_note.empty()) text(s_note, x + 480, y + 726, 23, RED, LEFT, BODY, false);
    youRow(x + 40, y + 806);
}
static void joinPanel(float x, float y) { // whoever has a world open shows up here by themselves
    static uint64_t last = 0; const uint64_t now_ = GetTickCount64(); g_net.look(std::min(.5f, float(now_ - last) / 1000)); last = now_; const float t = float(GetTickCount64() % 100000) / 1000; for (int k = 0; k < 3; k++) box(x + 44 + k * 22, y + 122 - 5 * std::max(0.f, sinf(t * 4 - k * .9f)), 12, 12, GOLD, 6); text(g_net.joining ? "Joining..." : "Looking for open worlds around you", x + 120, y + 112, 24, WHITE, LEFT, BODY, false);
    std::vector<FoundWorld> now = g_net.found; std::sort(now.begin(), now.end(), [](const FoundWorld& a, const FoundWorld& b) { return a.world != b.world ? a.world < b.world : a.host < b.host; });
    if (now.empty()) { text("Nobody has a world open right now", x + 590, y + 330, 32, WHITE, CENTER, HEAD, false); wrapText("Ask a friend on the same Wi-Fi to play a world that friends can join. It shows up here by itself.", x + 590, y + 384, 700, 24, DIM, CENTER); }
    for (size_t i = 0; i < now.size() && i < 5; i++) { const FoundWorld& w = now[i]; const float Y = y + 160 + float(i) * 112; box(x + 40, Y, 1100, 100, CARD, 16); text(w.world, x + 66, Y + 14, 32, WHITE, LEFT, HEAD, false); text(w.host + "'s world, " + std::to_string(w.players) + (w.players == 1 ? " player" : " players") + " inside", x + 66, Y + 59, 22, DIM, LEFT, BODY, false); const bool full = w.players >= MOST_PLAYERS; if (button(full ? "Full" : "Join", x + 954, Y + 22, 166, 56, !full && !g_net.joining, true, 26)) { if (g_me.name.empty()) g_me.name = "Rancher"; saveProfile(); stopTyping(); g_net.join(w); } }
    if (!g_net.trouble.empty()) text(g_net.trouble, x + 590, y + 742, 24, RED, CENTER, BODY, false); youRow(x + 40, y + 806);
}
static void createPanel(Game& g) {
    float x = (UW - 980) / 2, y = 130; box(0, 0, UW, 1080, {.01f, .015f, .03f, .52f}, 0); box(x, y, 980, 800, PANEL, 22); text(s_new ? "Create a new world" : "Change this world", x + 40, y + 28, 42, WHITE, LEFT, HEAD, false);
    text("Name", x + 40, y + 112, 25, DIM, LEFT, BODY, false); field("world", x + 40, y + 150, 900, s_edit.name, WORLD_MOST, "My ranch"); text("Who can play", x + 40, y + 240, 25, DIM, LEFT, BODY, false);
    const char *head[2] = {"Just me", "Friends can join"}, *what[2] = {"Nobody else sees this world. The game waits while you are in a menu.", "While you play it, friends on your Wi-Fi see it in their list and join with one click. Coins, pens and creatures belong to everybody."};
    for (int k = 0; k < 2; k++) { const float X = x + 40 + k * 460; const bool on = s_edit.shared == (k == 1), ho = hover(X, y + 280, 440, 214); box(X, y + 280, 440, 214, ho ? vec4{.11f, .13f, .16f, 1} : CARD, 16); if (on) frame(X, y + 280, 440, 214, GOLD, 16); text(head[k], X + 26, y + 302, 30, on ? GOLD : WHITE, LEFT, HEAD, false); wrapText(what[k], X + 26, y + 350, 390, 22, DIM); if (ho && g_mouse.pressed) g_mouse.pressed = false, s_edit.shared = k == 1, sfx(S_CLICK, .6f); }
    if (s_edit.shared) youRow(x + 40, y + 530); auto tidy = [&] { s_edit.name = cleanName(s_edit.name, WORLD_MOST); if (s_edit.name.empty()) s_edit.name = "My ranch"; };
    if (!s_new && s_sure) { text("Delete " + s_edit.name + " and everything in it?", x + 490, y + 618, 26, WHITE, CENTER, BODY, false); if (button("Delete it", x + 220, y + 676, 260, 60, true, true, 25)) { if (deleteWorld(s_edit)) go(g, PANEL_WORLDS); else s_note = "Could not delete it", s_sure = false; return; } if (button("Keep it", x + 500, y + 676, 260, 60, true, false, 25)) s_sure = false; return; }
    if (!s_note.empty()) text(s_note, x + 490, y + 630, 23, RED, CENTER, BODY, false);
    if (s_new) { if (button("Create and play", x + 40, y + 700, 560, 64, true, true, 28)) { tidy(); s_edit.file = worldFile(s_edit.name); play(g, s_edit, true); return; } }
    else { if (button("Save changes", x + 40, y + 700, 340, 64, true, true, 27)) { tidy(); if (rewriteHeader(s_edit)) { saveProfile(); go(g, PANEL_WORLDS); return; } s_note = "Could not save the change"; } if (button("Delete world", x + 400, y + 700, 200, 64, true, false, 23)) s_sure = true; }
    if (button("Back", x + 740, y + 700, 200, 64, true, false, 25)) go(g, PANEL_WORLDS);
}
void worldsPanel(Game& g) {
    if (g.panel == PANEL_CREATE) { createPanel(g); return; } const float x = (UW - 1180) / 2, y = 90; box(0, 0, UW, 1080, {.01f, .015f, .03f, .52f}, 0); box(x, y, 1180, 890, PANEL, 22); const bool joining = g.panel == PANEL_JOIN;
    if (button("My worlds", x + 40, y + 30, 230, 58, true, !joining, 26) && joining) { g_net.stop(); go(g, PANEL_WORLDS); return; } if (button("Join a friend", x + 284, y + 30, 230, 58, true, joining, 26) && !joining) { go(g, PANEL_JOIN); return; } if (button("Back", x + 990, y + 30, 150, 58, true, false, 24)) { g_net.stop(); saveProfile(); go(g, PANEL_TITLE); return; }
    if (joining) joinPanel(x, y); else listPanel(g, x, y);
}
bool pausePanel(Game& g) {
    const bool guest = g_net.role == GUEST, open_ = g_net.role == HOST; float x, y; openPanel(520, open_ || guest ? 730 : 600, open_ || guest ? "Menu" : "Paused", x, y, g); bool quit = false; auto row = [&](const char* s, bool main = false) { bool b = button(s, x + 50, y + 120, 420, 64, true, main, 28); y += 80; return b; };
    if (row("Resume", true)) g.panel = PANEL_NONE; if (row("How to play")) g.panel = PANEL_HELP, g.panelBack = PANEL_PAUSE; if (row("Settings")) g.panel = PANEL_SETTINGS, g.panelBack = PANEL_PAUSE; if (row(guest ? "Leave this world" : "Save and go to title")) { g.leaveWorld(); s_fresh = false; } if (row(guest ? "Leave and quit" : "Save and quit")) { g.leaveWorld(); quit = true; }
    if (open_ || guest) wrapText(guest ? "You are in " + g.info.name + ". It keeps going while this menu is open." : g.others.empty() ? "This world is open. Friends on your Wi-Fi find it under Join a friend." : "This world is open and keeps going while this menu is up. It closes for everybody when you leave.", x + 50, y + 126, 420, 21, DIM); return quit;
}
