// Globals of the path walk (player_path_walk.cpp): how the player walks along the map's camera path.
#ifndef GURUMIN_PATH_WALK_H
#define GURUMIN_PATH_WALK_H

#include "minigame_area.h"

extern "C" float DAT_10e3dec0;   // heading of the last step plus pi
extern "C" int DAT_10c64a58;     // copy of MapWorkWords::cameraPathKey

int Player_WalkAlongPath(int stickX, int stickY);

#endif
