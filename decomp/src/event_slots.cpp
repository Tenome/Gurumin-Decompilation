// A pool of 0x60 timed event slots (DAT_1020d660 = in use, DAT_104463f8 = elapsed, DAT_10468230 = duration,
// DAT_10447fd8 = event id, DAT_1021f640 = a flag byte). The scripts add events; a per-frame update elsewhere runs
// them. The search loops are unrolled by 8 by the compiler (the plain `for` below gives exactly that).

#include "script_vars.h"
#include "game_vars.h"
#include "dodge_game.h"
#include "game_frame.h"
#include <stdlib.h>
#include "damage_zone.h"
#include "vec3.h"
#include "anim_model.h"
#include "char_slot.h"
#include "game.h"
#include "char_state.h"
#include "map_records.h"
#include "char_tables.h"
#include "world.h"
#include "game_script_flag.h"
#include "app_calls_1002.h"


// Adds an event `id` lasting |value| frames with `flag` to the first free slot (nothing happens when all
// 0x60 slots are in use). Returns 0.
extern "C" int FUN_100119d0(int id, int value, char flag)
{
    int i;
    for (i = 0; i < 0x60; i++)
    {
        if (DAT_1020d660[i] == 0)
            break;
    }
    if (i != 0x60)
    {
        DAT_1020d660[i] = 1;
        DAT_104463f8[i] = 0;
        if (value < 0)
            value = -value;
        DAT_10468230[i] = value;
        DAT_10447fd8[i] = id;
        DAT_1021f640[i] = flag;
    }
    return 0;
}

// Adds an event `id` with a negative duration (-100000 - |value|): the update treats such slots as
// waiting for something else rather than counting frames. Returns 0.
extern "C" int FUN_10011aa0(int id, int value)
{
    int i;
    for (i = 0; i < 0x60; i++)
    {
        if (DAT_1020d660[i] == 0)
            break;
    }
    if (i != 0x60)
    {
        DAT_1020d660[i] = 1;
        DAT_104463f8[i] = 0;
        if (value < 0)
            value = -value;
        DAT_10468230[i] = -100000 - value;
        DAT_10447fd8[i] = id;
    }
    return 0;
}

// 0x1002ebf0 (DamageZone_Update). One frame of zone character `index`: unless its zone's on flag is clear or its
// off flag set, the turn counter advances (wrapping after `step`) and the enemies from slot 0x3a + turn on, every
// step-th one, that stand inside the box (or are away with their saved position inside it, when the zone
// character allows that) lose `damage` health. Returns 0.
extern "C" int FUN_1002ebf0(int index)
{
    int zone = DAT_10db6ee8[index].zone;
    if (DAT_10210fc0[zone].zone.onFlag != 0)
    {
        int offFlag = DAT_10210fc0[zone].zone.offFlag;
        if (offFlag != 0)
        {
            if (DAT_10874848.TestScriptFlag(DAT_10210fc0[zone].zone.onFlag) == 0)
                return 0;
            if (DAT_10874848.TestScriptFlag(offFlag) != 0)
                return 0;
        }
        else
        {
            if (DAT_10874848.TestScriptFlag(DAT_10210fc0[zone].zone.onFlag) == 0)
                return 0;
        }
    }
    if (++DAT_1020b430[index].turn > DAT_10210fc0[zone].zone.step)
        DAT_1020b430[index].turn = 0;
    for (int slot = DAT_1020b430[index].turn + 0x3a; slot < 0x5c;
         slot += __max(1, DAT_10210fc0[zone].zone.step))
    {
        if ((DAT_10db6ee8[slot].matrix.translation.x > DAT_10210fc0[zone].zone.left &&
             DAT_10db6ee8[slot].matrix.translation.x < DAT_10210fc0[zone].zone.right &&
             DAT_10db6ee8[slot].matrix.translation.y > DAT_10210fc0[zone].zone.front &&
             DAT_10db6ee8[slot].matrix.translation.y < DAT_10210fc0[zone].zone.back &&
             DAT_10db6ee8[slot].matrix.translation.z > DAT_10210fc0[zone].zone.bottom &&
             DAT_10db6ee8[slot].matrix.translation.z < DAT_10210fc0[zone].zone.top) ||
            (DAT_10210d30[slot] == 0 && DAT_1020d540[index] != 0 && DAT_10db6ee8[slot].matrix.translation.x < -20000.0f &&
             DAT_10867e18[slot].x > DAT_10210fc0[zone].zone.left && DAT_10867e18[slot].x < DAT_10210fc0[zone].zone.right &&
             DAT_10867e18[slot].y > DAT_10210fc0[zone].zone.front && DAT_10867e18[slot].y < DAT_10210fc0[zone].zone.back &&
             DAT_10867e18[slot].z > DAT_10210fc0[zone].zone.bottom && DAT_10867e18[slot].z < DAT_10210fc0[zone].zone.top))
        {
            int damage = DAT_10210fc0[zone].zone.damage;
            FUN_100119d0(slot, damage, 0);
            DAT_10daaae8[slot].stats[STAT_HEALTH] -= damage;
        }
    }
    return 0;
}
