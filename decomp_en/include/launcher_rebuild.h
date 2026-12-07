// The launcher's global item history rebuild (CLauncherApp::InitInstance, the /REBUILD command line switch): the
// layouts it reads from the cloud copies of gdataNN.sav and writes into system.sav, and the achievements that unlock
// items. Used by src/launcher_config.cpp.
#ifndef GURUMIN_EN_LAUNCHER_REBUILD_H
#define GURUMIN_EN_LAUNCHER_REBUILD_H

#include "system_sav.h"

// Parts of the global item history rebuild (the /REBUILD command line switch).
const int GDATA_SLOT_COUNT = 1000;            // gdata00.sav .. gdata999.sav
const int GDATA_FILE_BYTES = 0x4c3a0;         // size of a cloud copy of a gdataNN.sav file
const int GDATA_SCRAMBLED_BYTES = 300000;     // part of the file the scrambling covers
const int GDATA_ITEM_FLAGS_OFFSET = 0x342f4;  // item flags (one byte per item id) inside the unscrambled part
const int GDATA_NAME_STEP = 2;                // every second character of the key name is shifted by the seed
const int GDATA_NAME_SHIFTED = 4;             // number of shifted characters
const int GDATA_KEY_PERIOD = 15;              // key text length
const int GDATA_TABLE_MASK = 0x3f;            // key table index mask
const int GDATA_NAME_OFFSET = 8;              // where the key name goes in the key table
const int GDATA_NAME_LENGTH = 8;
const int ITEM_HISTORY_BITS = 96;             // bits of the global item history
const int ITEM_HISTORY_BYTES = 12;            // ITEM_HISTORY_BITS / 8
const int SYSTEM_SAV_HISTORY_OFFSET = 0x204;  // position of the item history inside system.sav
const int GDATA_SEED_OFFSET = 4;
const int ACHIEVEMENT_COUNT = 29;             // achievements that unlock an item
const int ACHIEVEMENT_NAME_CHARS = 100;       // size of the achievement name field

// A cloud copy of gdataNN.sav: two header words, then the scrambled data.
struct GdataFile {
    int checksum;                                  // 0x00 not used by the rebuild
    int seed;                                      // 0x04 added to the characters of the key name
    unsigned char data[GDATA_FILE_BYTES - 8];      // 0x08 scrambled data (the first GDATA_SCRAMBLED_BYTES bytes)
};

// The part of system.sav the rebuild changes: the global item history bit set.
struct SystemSavImage {
    unsigned char before[SYSTEM_SAV_HISTORY_OFFSET];   // 0x000 other records
    unsigned char itemHistory[ITEM_HISTORY_BYTES];     // 0x204 one bit per item id 0..95
    unsigned char after[SYSTEM_SAV_SIZE - SYSTEM_SAV_HISTORY_OFFSET - ITEM_HISTORY_BYTES];
};

// An achievement that unlocks an item: the item id and the Steam achievement name.
struct AchievementItem {
    int itemId;                                    // item flag index (2 for the wallpapers)
    char name[ACHIEVEMENT_NAME_CHARS];             // Steam achievement name
};

#endif
