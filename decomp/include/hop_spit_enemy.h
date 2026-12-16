// The hopping spitter of kind 4 (enemy_hop_spit.cpp, run from 0x100f9670): a flier-like enemy that turns about,
// hops at the player and spits a fan of effects at him.
#ifndef GURUMIN_HOP_SPIT_ENEMY_H
#define GURUMIN_HOP_SPIT_ENEMY_H
#include "char_hikari.h"
#include "hikari_button.h"

#include "vec4.h"
#include "matrix4.h"

struct EffectOptions;

// 0x10065bf0 (Enemy_WanderHopAndSpit; C++ linkage: the original has an EH frame)
int Enemy_WanderHopAndSpit(int index);

extern "C" int FUN_10015860(Vec4 pos);
extern "C" int FUN_100242c0(int index, Vec4 *ground, float depth, int fromHead, int testOnly, const Vec4 *offset);   // Char_ProbeAhead
int FUN_1001d8b0(int index, int effect, Vec4 position, int parent, int unused, const Matrix4 *owner, int value, int frame, const Matrix4 *matrix, const EffectOptions *options);

#endif
