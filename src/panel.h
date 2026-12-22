#pragma once
#include "ui.h"
// Colours and small pieces every screen shares.
inline const vec4 WHITE{.96f, .95f, .91f, 1}, DIM{.66f, .69f, .71f, 1}, GOLD{.96f, .74f, .34f, 1}, PANEL{.050f, .060f, .078f, .965f}, CARD{.085f, .102f, .125f, 1}, RED{.90f, .36f, .32f, 1}, GREEN{.45f, .80f, .56f, 1};
inline const vec4 SHADOW{.035f, .040f, .052f, 1}, MYSTERY{.17f, .205f, .245f, 1}; // unknown creatures are black shapes on a paler card
inline vec4 fade(vec4 c, float a) { c.w *= a; return c; }
std::string num(int n);
void openPanel(float w, float h, const std::string& title, float& x, float& y, Game& g);
void coinsAt(Game& g, float x, float y);
bool titlePanel(Game& g); void worldsPanel(Game& g); bool pausePanel(Game& g); // menu.cpp; true means quit
void benchPanel(Game& g); void workPanel(Game& g); void machinePanel(Game& g); // workshop.cpp
