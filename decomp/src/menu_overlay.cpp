// The scene routine of the menus that show no preview: the title screen, the name entry and the item dictionary
// store it in DAT_10f6553c while they run.

#include "game.h"
#include "game_vars.h"
#include "hud_frame.h"
#include "game_load_data.h"
#include "item_dictionary.h"
#include "tracker.h"
#include "ui_vars.h"

// 0x10038010. Draws the dark panel over the HUD, the menu windows (with the prompt's size), the name banners while a
// message window is open, the screen fade while it is visible and the message box while a message is up, then
// reports the cursor. Returns 1.
extern "C" int FUN_10038010(void)
{
    FUN_1000f4d0();
    DAT_104b7200.DrawWindows(DAT_104bf88c);
    if (DAT_104bf8d4 != 0)
        FUN_1000cc30();
    if (DAT_104bf8f0 > 0.1f)
        FUN_1000dba0();
    if (DAT_104bf8c8 != 0)
        FUN_1000eed0();
    DAT_1020d9e0.M_100014b0();
    return 1;
}
