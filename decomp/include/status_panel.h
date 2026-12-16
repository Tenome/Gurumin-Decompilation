// The status panel at the lower right (drawn by FUN_1001e340 in status_panel.cpp, filled by StatusPanel_UpdateText).
#ifndef GURUMIN_STATUS_PANEL_H
#define GURUMIN_STATUS_PANEL_H

#include "minigame_area.h"


extern "C" int FUN_1001e4b0(int recordFlag, int notCleared);  // 0x1001e4b0
extern "C" int FUN_1001e340(float alpha);                     // 0x1001e340 (status_panel.cpp): draws the panel at `alpha`

#endif
