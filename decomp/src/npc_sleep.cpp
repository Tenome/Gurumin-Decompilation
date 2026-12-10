// A sleeping NPC (0x10045830, called from the behaviour dispatch 0x100dfcf0): it holds its sleep motion until the
// player wakes it, then looks around and turns to the player. Views the character records from their model part
// (0x10db6ee8) like char_move.cpp.

#include "last_position.h"
#include <math.h>

#include "vec4.h"

#include "matrix4.h"

#include "anim_model.h"
#include "app_calls_1004.h"

typedef char check_charrecord[sizeof(AnimModel) == 0x249c ? 1 : -1];

#include "char_state.h"

#include "char_tables.h"
#include "char_vars.h"

#include "field_item_menu.h"
#include "npc_route_walk.h"
#include "key_prompt.h"

// 0x10045830 (Npc_SleepUntilWoken). A sleeper (motion 2 held at its current frame, prompt 10 shown) that wakes
// when it saw the player and its talk id has hundreds, when the player comes within the talk id's line * 10 units
// running fast (speed over 16) or while DAT_104c00e0 is set, when told to react or when DAT_102550e0 is set: it
// shows prompt 4, looks left and right (40 degrees either side of where it faced, every 6 frames for 35 frames),
// turns to the player at frame 45 and shows prompt 9 before its state is reset. Returns 0.
extern "C" int FUN_10045830(int index)
{
    int awake = 0;
    DAT_10db6ee8[index].mode = 0;
    Vec4 player;
    Vec4 self;
    player.Copy(DAT_10db6ee8[0].matrix.GetTranslation());
    self.Copy(DAT_10db6ee8[index].matrix.GetTranslation());
    (player - self).Length();      // computed and not used
    float distance = (player - self).Length2D();
    DAT_10255a88[index] = 0;
    if ((DAT_1020b430[index].sawPlayer != 0 && DAT_1020b430[index].talk / 100 != 0) ||
        (distance < (float)(DAT_1020b430[index].talk % 100 * 10) && DAT_10db6ee8[0].m_238c != 0 &&
         DAT_10db6ee8[0].velocity.LengthSquared3() > 256.0f) ||
        (distance < (float)(DAT_1020b430[index].talk % 100 * 10) && DAT_104c00e0 != 0) ||
        DAT_10210b30[index] != 0 || DAT_102550e0[index] != 0)
    {
        awake = 1;
        DAT_10210b30[index] = 0;
    }
    if (DAT_1020b430[index].state == 0)
    {
        DAT_10db6ee8[index].PlayMotion(2, 1, 0, 1.0f);
        DAT_1020b430[index].state = 1;
    }
    else if (DAT_1020b430[index].state == 1)
    {
        if (DAT_10db6ee8[index].motion->layer == 2 && DAT_10db6ee8[index].motion->blending == 0)
        {
            DAT_10db6ee8[index].motionFrame = DAT_10db6ee8[index].motion->frame;
            DAT_10db6ee8[index].holding = 1;
        }
        FUN_1000d620(index, 10, 15);
        if (awake != 0)
        {
            DAT_1020b430[index].state = 2;
            FUN_1000d620(index, 4, 30);
            DAT_10255160[index][0] = DAT_10db6ee8[index].heading;
            DAT_10db6ee8[index].holding = 0;
        }
        DAT_10802bf8[index].position.Copy(player);
    }
    else if (DAT_1020b430[index].state == 2)
    {
        DAT_10db6ee8[index].PlayMotion(2, 0, 5, 1.0f);
        if (++DAT_1020b430[index].wait < 35)
        {
            if (DAT_1020b430[index].wait % 12 == 0)
                DAT_10db6ee8[index].targetHeading = DAT_10255160[index][0] + 0.69813f;
            else if (DAT_1020b430[index].wait % 12 == 6)
                DAT_10db6ee8[index].targetHeading = DAT_10255160[index][0] - 0.69813f;
        }
        if (DAT_1020b430[index].wait == 45)
            DAT_10db6ee8[index].targetHeading = atan2f(player.x - self.x, player.y - self.y) + 3.1415f;
        if (DAT_1020b430[index].wait == 45)
        {
            DAT_10255a88[index] = 1;
            FUN_1000d620(index, 9, 60);
            FUN_10043cc0(index);
        }
    }
    if (DAT_102550e0[index] != 0)
    {
        // key prompt 9 for 60 frames
        DAT_10255a88[index] = 1;
        FUN_1000d620(index, 9, 60);
        FUN_10043cc0(index);
    }
    return 0;
}
