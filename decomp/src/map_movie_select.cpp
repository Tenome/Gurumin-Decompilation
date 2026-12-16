// Choosing the background movie of the map (run from 0x100ba2a0): the camera point nearest to the player picks
// the movie, which is opened into the movie player and rendered into the movie texture.

#include "mmv_player.h"
#include "vec4.h"

#include "matrix4.h"

#include "node_data.h"

#include "node.h"
#include "game_vars.h"
#include "ui_vars.h"
#include "minigame_area.h"

#include "camera_point.h"

#include "texture_object.h"
#include "map_vars.h"

#include "map_records.h"
#include "app_calls_1001.h"
#include "game_load_data.h"

// 0x1001f270 (Map_SelectMovie). A C++ function (an extern "C" one gets no EH frame for the temporary matrix). Picks the camera point nearest to the player (within 100 units, else point 0x5c) and, when its movie
// differs from the one playing, finishes decoding the old one's first 0x30 frames, opens the new movie, decodes as
// many frames as were shown of the old one (mirrored past 0x30) and renders it into the movie texture. Returns 0.
int Map_SelectMovie()
{
    Vec4 point;
    Vec4 player;
    float best = 10000.0f;
    int nearest = -1;
    player.Copy(DAT_1086df38.GetTranslation());
    for (int i = 0; i < DAT_10216dc4; i++)
    {
        point.Copy(DAT_104c03ac->extra->AnimatedMatrix(DAT_10210fc0[i].camera.frame).GetTranslation());
        float distance = (player - point).LengthSquared3();
        if (distance < best)
        {
            nearest = i;
            best = distance;
        }
    }
    if (nearest == -1 || best > 10000.0f)
        DAT_1020c2b0.cameraPoint = 0x5c;
    else
        DAT_1020c2b0.cameraPoint = nearest;
    // The chosen point's movie number comes from its map record.
    int framesDecoded = DAT_104bfe70;
    if (DAT_10210fc0[DAT_1020c2b0.cameraPoint].camera.movie != DAT_1020c2b0.movie)
    {
        if (framesDecoded != 0 && framesDecoded < 0x30)
        {
            // The old movie is in its first half: decode the rest of that half and take over the new movie's
            // number. The test below then fails, so this call does not open the new movie.
            for (int frame = framesDecoded; frame < 0x2f; frame += 2)
                DAT_10f08ab0.M_10161050();
            DAT_104bfe70 = 0x30;
            DAT_1020c2b0.movie = DAT_10210fc0[DAT_1020c2b0.cameraPoint].camera.movie;
        }
        if (DAT_10210fc0[DAT_1020c2b0.cameraPoint].camera.movie != DAT_1020c2b0.movie)
        {
            DAT_1020c2b0.movie = DAT_10210fc0[DAT_1020c2b0.cameraPoint].camera.movie;
            if (DAT_1020c2b0.movie >= 0 && DAT_1020c2b0.movie < 0x40)
            {
                // The new movie continues from the frame the old one had reached.
                int shown = DAT_104bfe70;
                FUN_10016580(DAT_10875e48[DAT_1020c2b0.movie]);
                DAT_1020b228 = FUN_1001e240();
                if (shown != 0)
                    DAT_104bfe70 = shown;
                if (DAT_104bfe70 > 0x2f)
                {
                    int remaining = 0x61 - DAT_104bfe70;
                    if (remaining <= 1)
                        remaining = 1;
                    DAT_104bfe70 = remaining;
                    for (int frame = 1; frame < DAT_104bfe70; frame += 2)
                        DAT_10f08ab0.M_10161050();
                    DAT_10f08ab0.DrawToTexture(&DAT_118d0ba8[DAT_10202478]);
                }
            }
        }
    }
    DAT_10c64a5c = DAT_1020c2b0.cameraPoint;
    return 0;
}
