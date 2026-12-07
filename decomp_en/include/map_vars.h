// Per-map state of the EN build that a map unload clears (JP: decomp/include/map_vars.h). This is the one declaration of
// these globals in decomp_en: include this header, never redeclare them. Names that carry an address are not recovered.
#ifndef GURUMIN_EN_MAP_VARS_H
#define GURUMIN_EN_MAP_VARS_H

#include "char.h"

struct Node;
struct Playback;   // anim_model.h

// Entries of the two per-map character tables below the 0x200-byte clears.
extern "C" int g_charTable88a0[CHAR_SLOT_COUNT];      // EN 0x00bc88a0 (JP DAT_103086b0): cleared by the map unload
extern "C" int g_charTable8aa0[CHAR_SLOT_COUNT];      // EN 0x00bc8aa0 (JP DAT_1030b8f8): cleared by the map unload
extern "C" int g_mapValue8894;                        // EN 0x00bc8894 (JP DAT_104c0350): cleared by the map unload

// Words of the large per-map table the map unload clears (EN 0x00918ae0, JP DAT_103088d0).
const int MAP_TABLE_WORDS = 0xb64;
extern "C" int g_mapTable918ae0[MAP_TABLE_WORDS];

extern "C" Node *g_mapHeldNode;                       // EN 0x0091d790 (JP DAT_104c0390): the model of the map's held object
extern "C" Playback *g_playerPlayback;                // EN 0x0091da30 (JP DAT_104c03a0): the motion playback of the player model (character 0)
extern "C" int g_mapValue91da34;                      // EN 0x0091da34 (JP DAT_104c03a4): cleared by the map unload
extern "C" Node *g_mapNode91da38;                     // EN 0x0091da38 (JP DAT_104c03a8): a node freed by the map unload
extern "C" int g_mapValue91dda4;                      // EN 0x0091dda4 (JP DAT_104c03b8): cleared by the map unload
extern "C" int g_mapValue91ddac;                      // EN 0x0091ddac (JP DAT_104c03bc): cleared by the map unload
extern "C" int g_mapValue908124;                      // EN 0x00908124 (JP DAT_102028d4): -1 after a map unload
extern "C" int g_mapValue90812c;                      // EN 0x0090812c (JP DAT_102028dc): 1 after a map unload
extern "C" float g_mapValue9160dc;                    // EN 0x009160dc (JP DAT_104c038c): cleared by the map unload

// Texture slots held by the map (-1 = none); the map unload releases them.
extern "C" int g_mapTextureSlotA;                     // EN 0x00908118 (JP DAT_102028c8)
extern "C" int g_mapTextureSlotB;                     // EN 0x0090811c (JP DAT_102028cc)

// Per-character tables cleared by the map unload.
extern "C" int g_charTable91cc00[CHAR_SLOT_COUNT];    // EN 0x0091cc00 (JP DAT_1020e138)
extern "C" int g_charTable91d200[CHAR_SLOT_COUNT];    // EN 0x0091d200 (JP DAT_10253a58)
extern "C" int g_charTable91d400[CHAR_SLOT_COUNT];    // EN 0x0091d400 (JP DAT_1042dba8)
extern "C" char g_charFlag91d710[CHAR_SLOT_COUNT];    // EN 0x0091d710 (JP DAT_10256420)
extern "C" char g_charFlag91d9a0[CHAR_SLOT_COUNT];    // EN 0x0091d9a0 (JP DAT_1021f940)

// Per-character-group tables cleared by the map unload (g_charGroupTimer, g_charGroup and g_charGroupValue91fc18 are
// the other three).
extern "C" int g_charGroupValue91fa18[CHAR_GROUP_COUNT];   // EN 0x0091fa18
extern "C" int g_charGroupValue91fe20[CHAR_GROUP_COUNT];   // EN 0x0091fe20

// Frees the map's regions, held models and textures and resets every per-map table (called by the game reset, the game
// start-up and the map loader). Returns 0. EN 0x6cbad0 (JP 0x10023d30).
extern "C" int Map_Unload(void);

#endif
