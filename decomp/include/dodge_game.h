// The map 0x16 mini game (dodge_game.cpp): up to 15 obstacles (walls, falling poles and sweeping diagonals, each a
// line segment between two matrices) cross the arena; touching one knocks the player down and ends the game, one that
// leaves the arena scores a point.
#ifndef GURUMIN_DODGE_GAME_H
#define GURUMIN_DODGE_GAME_H
#include "app_calls_1000.h"
#include "app_calls_1001.h"

#include "matrix4.h"
#include "minigame_area.h"

// DodgeObjectState::kind: 0 = free slot, else the obstacle's shape and motion; kinds above 4 are the fast variants.
// 1/5 wall sweeping +x, 2/6 wall sweeping -x, 3/4 bar falling along -y, 7/8 pole falling along -y, 9/11 and 10/12
// diagonals that run round the arena's edge from the top left / right corner.
#define DODGE_KIND_SWEEP_RIGHT 1
#define DODGE_KIND_SWEEP_LEFT 2
#define DODGE_KIND_BAR 3
#define DODGE_KIND_FAST_BAR 4
#define DODGE_KIND_FAST_SWEEP_RIGHT 5
#define DODGE_KIND_FAST_SWEEP_LEFT 6
#define DODGE_KIND_POLE 7
#define DODGE_KIND_FAST_POLE 8
#define DODGE_KIND_DIAGONAL_RIGHT 9
#define DODGE_KIND_DIAGONAL_LEFT 10
#define DODGE_KIND_FAST_DIAGONAL_RIGHT 11
#define DODGE_KIND_FAST_DIAGONAL_LEFT 12

// MapWorkWords::state in the dodge game: 0 = set up on the first frame, 1 = running, 2 = over.
#define DODGE_STATE_SETUP 0
#define DODGE_STATE_RUNNING 1
#define DODGE_STATE_OVER 2

// The arena (DAT_10803a78, floats read from the map record DAT_10210fc0[0] at set-up): obstacles enter at spawnY and
// leave at endY, x runs from minX to maxX, z is the height the segments lie at.
struct DodgeArena
{
    float minX;
    float spawnY;
    float minZ;
    float pad_000c;
    float maxX;
    float endY;
    float maxZ;
    float pad_001c;
};

extern "C" int DAT_1020c6b0;                        // 2 once the player was hit
extern "C" DodgeArena DAT_10803a78;


int Map16_UpdateDodgeGame();    // 0x10053020

#endif
