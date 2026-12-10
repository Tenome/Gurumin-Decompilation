// A character pushing a wheeled cart back and forth (0x10047440, behaviour 0x1e of Char_RunBehaviour 0x100dfcf0):
// the cart's "EEQ_25" model part turns with the distance rolled.

#include <math.h>

#include "vec4.h"

#include "matrix4.h"

Matrix4 RotationX(float angle);                  // 0x101b1ad0

#include "node.h"

#include "anim_model.h"
#include "enemy_chase_hop.h"
#include "hop_spit_enemy.h"
#include "npc_route_walk.h"

typedef char check_charrecord[sizeof(AnimModel) == 0x249c ? 1 : -1];

#include "char_state.h"

#include "char_slot.h"

#include "char_tables.h"

#include "char_vars.h"
#include "key_prompt.h"


// 0x10047440 (Npc_PushCart). Finds the cart's wheel node ("EEQ_25" or "EEQ_25b"; with neither its state is
// reset) and saves its matrix. Then it pushes the cart forwards (motion 2) with a growing push while the way
// ahead is clear, easing off when blocked; at speed over 5 it pulls back until the speed drops below 0, kicking up
// dust (effect 0x2df) every other frame. The wheel turns with the backwards speed. When it sees the player (within
// the talk id's units) it wakes the enemies within 1500 and stops checking; when told to react it shows prompt 15,
// turns to the player and its state is reset (kinds 0x44 and 0x59 keep the wheel angle). Returns 0.
int FUN_10047440(int index)
{
    Vec4 player;
    Vec4 self;
    player.Copy(DAT_10db6ee8[0].matrix.GetTranslation());
    self.Copy(DAT_10db6ee8[index].matrix.GetTranslation());
    int *react = &DAT_10210b30[index];
    if (DAT_10210b30[index] == 0 && (DAT_1020b430[index].state != 1 || DAT_1020b430[index].sawPlayer == 0))
    {
        if ((DAT_1020b430[index].sawPlayer |= FUN_10043e20(&self, &player, DAT_10db6ee8[index].heading,
                                                         (float)DAT_1020b430[index].talk, 1.099525f, 250.0f, 1)) != 0)
            FUN_1001b670(index, 1500.0f, 0);
        DAT_10db6ee8[index].PlayMotion(2, 0, 5, 1.0f);
        if (DAT_1020b430[index].state == 0)
        {
            if ((DAT_1021bdf8[index][0] = DAT_10db6ee8[index].root->Find("@EEQ_25:Layer1", 0)) == 0 &&
                (DAT_1021bdf8[index][0] = DAT_10db6ee8[index].root->Find("@EEQ_25b:Layer1", 0)) == 0)
            {
                FUN_10043cc0(index);
                return 0;
            }
            DAT_10868838[index][0] = DAT_1021bdf8[index][0]->matrix;
            DAT_1020b430[index].state = 1;
        }
        else if (DAT_1020b430[index].state == 1)
        {
            Vec4 move;
            Vec4 ahead;
            ahead.y = -20.0f;
            move.y = (float)DAT_1020b430[index].push / 4.0f - 20.0f;
            float speed = move.y;
            if (move.y > 5.0f)
                DAT_1020b430[index].state = 2;
            move.RotateZ(-DAT_10db6ee8[index].heading);
            ahead.RotateZ(-DAT_10db6ee8[index].heading);
            if (DAT_10db6ee8[index].IsClearOfMapLimited(&ahead) == 0)
                DAT_1020b430[index].push++;
            else
            {
                DAT_1020b430[index].push -= 3;
                if (DAT_1020b430[index].push < 0)
                    DAT_1020b430[index].push = 0;
            }
            FUN_100241e0(index, move.x, move.y, 0);
            if (speed < 0.0f)
            {
                // The (float) cast is a rounding point under /Op: without it cl 13.00 rewrites `x * -0.01f + y` as `y - x * 0.01f`.
                speed = (float)(speed * -0.01f) + DAT_10255160[index][0];
                DAT_10255160[index][0] = speed;
                if (speed > 6.283f)
                    DAT_10255160[index][0] = speed - 6.283f;
                DAT_1021bdf8[index][0]->matrix = RotationX(-DAT_10255160[index][0]);
                DAT_1021bdf8[index][0]->matrix.SetTranslation(DAT_10868838[index][0].GetTranslation());
            }
        }
        else if (DAT_1020b430[index].state == 2)
        {
            Vec4 move;
            Vec4 ahead;
            ahead.y = 20.0f;
            move.y = (float)DAT_1020b430[index].push / 4.0f - 20.0f;
            if (move.y < 0.0f)
                DAT_1020b430[index].state = 1;
            ahead.z = -5.0f;
            move.RotateZ(-DAT_10db6ee8[index].heading);
            ahead.RotateZ(-DAT_10db6ee8[index].heading);
            if (DAT_10db6ee8[index].IsClearOfMapLimited(&ahead) == 0)
                DAT_1020b430[index].push -= 2;
            else
                DAT_1020b430[index].push++;
            if (DAT_104c0380 % 2 != 0)
            {
                Vec4 offset;
                Matrix4 matrix;
                matrix.SetIdentity();
                matrix.SetTranslation(self);
                FUN_1001d8b0(index, 0x2df, offset, -1, -1, 0, 0, 0, &matrix, 0);
            }
            FUN_100241e0(index, move.x, move.y, 0);
        }
    }
    else
    {
        float saved = DAT_10255160[index][0];
        float *angle = &DAT_10255160[index][0];
        FUN_1000d620(index, 15, 60);
        DAT_10db6ee8[index].targetHeading = atan2f(player.x - self.x, player.y - self.y) + 3.1415f;
        FUN_10043cc0(index);
        int kind = DAT_10daaae8[index].kind;
        if (kind == 0x44 || kind == 0x59)
            *angle = saved;
        *react = 0;
    }
    return 0;
}
