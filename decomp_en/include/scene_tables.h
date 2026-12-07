// Scene tables cleared when a scene is reset (EN build). Their meaning is not recovered yet; names carry the EN address.
// This is the one declaration of these globals in decomp_en: include this header, never redeclare them.
#ifndef GURUMIN_EN_SCENE_TABLES_H
#define GURUMIN_EN_SCENE_TABLES_H

#include "char.h"

// Groups of the first table, and ints per group (11 used, 1 spare).
const int SCENE_TABLE_GROUPS = 3;
const int SCENE_TABLE_GROUP_INTS = 12;
// Entries of the first table a reset clears per group, and the entry that is set to SCENE_TABLE_NONE afterwards.
const int SCENE_TABLE_CLEARED_ENTRIES = 11;
const int SCENE_TABLE_NONE_ENTRY = 9;
const int SCENE_TABLE_NONE = -1;
// Rows of the picture table a scene reset clears the first value of.
const int SCENE_ROW_COUNT = 6;
// Pictures the text windows can show.
const int PICTURE_RECORD_COUNT = 10;

// Where a picture lies in its texture slot (0x18 bytes; JP: PictureRecord in decomp/include/text_window.h).
const int PICTURE_RECORD_WORDS = 6;
struct PictureRecord
{
    union
    {
        struct
        {
            int slot;       // 0x00: texture slot
            int m_0004;     // 0x04: cleared by the scene reset
            int left;       // 0x08
            int top;        // 0x0c
            int right;      // 0x10
            int bottom;     // 0x14
        };
        int words[PICTURE_RECORD_WORDS];   // 0x00: the whole record as raw words (clear loops)
    };
};

extern "C" int g_sceneTable9185d0[SCENE_TABLE_GROUPS][SCENE_TABLE_GROUP_INTS];   // EN 0x009185d0: three groups of values; entry 9 is -1 while unused
extern "C" PictureRecord g_pictureRecords[PICTURE_RECORD_COUNT];                // EN 0x009182e0 (JP DAT_1049efd8): the pictures the text windows show
extern "C" int g_charGroupValue91fc18[CHAR_GROUP_COUNT];                         // EN 0x0091fc18: a value per character group, cleared like g_charGroupTimer

// Clears the scene tables above and the per-group timers (g_charGroupTimer, g_charGroupValue91fc18). Returns 0. Called by
// the scene update (EN 0x5b49d0). EN 0x6de960 (see scene_tables.cpp).
extern "C" int SceneTables_Reset(void);

#endif
