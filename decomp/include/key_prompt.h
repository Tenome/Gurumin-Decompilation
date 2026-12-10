#ifndef GURUMIN_KEY_PROMPT_H
#define GURUMIN_KEY_PROMPT_H

#include "char_tables.h"

// 0x1000d620 (KeyPrompt_Show). An inline function: units that include this header expand a call with a constant
// key in place, and calls with a computed key go to the out-of-line copy.
// Shows key prompt `key` over character `index` for `frames` frames (only refreshes the timer when the same
// prompt is already shown).
extern "C" inline int FUN_1000d620(int index, int key, int frames)
{
    if (DAT_104bf8f8[index] != 0 && DAT_1021d138[index] == key)
    {
        DAT_1021f740[index] = frames;
        return 0;
    }
    DAT_1021f740[index] = frames;
    DAT_104bf8f8[index] = 1;
    DAT_1021d138[index] = key;
    return 0;
}

#endif
