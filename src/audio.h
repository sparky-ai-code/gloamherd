#pragma once
#include <cstdint>
#include "math.h"
enum Sfx { S_POP, S_SHOOT, S_SPARK, S_EAT, S_HAPPY, S_RUBY, S_COIN, S_BUILD, S_CLICK, S_ERROR, S_HURT, S_HIT, S_FOEDIE, S_ROAR, S_SLAM, S_ZAP, S_JUMP, S_LAND, S_STEP, S_CHIRP, S_QUEST, S_DEATH, S_WIN, S_BELL, S_SPLASH, S_UPGRADE, S_WARN, S_CHOP, S_CLANG, S_SAW };
void audioInit();
void audioShutdown();
extern uint32_t g_ears; // who hears it: one bit per player, the first is this computer
void sfx(Sfx s, float vol = 1, float pitch = 1);
// Continuous beds: suction, wind, night crickets, sea, lava rumble, boss drums; each 0..1.
struct Beds { float suck = 0, wind = 0, night = 0, sea = 0, rumble = 0, boss = 0, gloom = 0, jet = 0, master = 0; int scale = 0; };
void audioBeds(const Beds& b);
