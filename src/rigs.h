#pragma once
#include "game.h"
#include "render.h"
// Monsters, bosses and keepers with moving joints. look: where the nearest player's eyes are.
void drawShade(Scene& s, const Foe& f, vec3 look);
void drawBoss(Scene& s, const Boss& b, vec3 look);
void drawKeeperBody(Scene& s, int w, int land, vec3 at, float yaw, vec3 size, bool hurt, const Boss* fight, vec3 look); // fight: null while it sleeps
