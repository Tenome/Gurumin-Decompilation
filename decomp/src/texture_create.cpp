// Creating named textures from pixel data in memory (font pages, model textures read from .it3 files and the like).

#include <string.h>

#include "texture_object.h"

#include "minigame_hud.h"
#include "render_vars.h"
#include "engine_memory.h"
#include "game_load_data.h"
#include "model_load_vars.h"

// 0x10175c90 (Texture_CreateFromPixels). Returns the slot of the texture named `name`: the existing one when that
// name is loaded, else a free slot that gets a new texture from `pixels` (all white when `pixels` is 0) with one
// reference. Returns -1 for an empty name, when no slot is free or when the texture cannot be created.
extern "C" int FUN_10175c90(const char *name, int width, int height, const unsigned char *pixels, int alpha,
                            int flags)
{
    if (name[0] == 0)
        return -1;
    int slot = FUN_10161920(name);
    if (slot != -1)
        return slot;
    for (slot = 0; slot < 1600; slot++)
    {
        if (DAT_10ffe5f8[slot][0] == 0)
            break;
    }
    if (slot != 1600)
    {
        if (pixels == 0)
        {
            int size = width * height * 3;
            unsigned char *white = (unsigned char *)DAT_11b0b938(size, "rgb");
            memset(white, 0xff, size);
            if (DAT_118d0ba8[slot].Create(width, height, white, alpha, flags))
            {
                strcpy(DAT_10ffe5f8[slot], name);
                DAT_11b1ba40(white);
            }
            else
            {
                DAT_11b1ba40(white);
                return -1;
            }
        }
        else if (DAT_118d0ba8[slot].Create(width, height, pixels, alpha, flags))
            strcpy(DAT_10ffe5f8[slot], name);
        else
            return -1;
        DAT_10fdeb90[slot] = 1;
        return slot;
    }
    return -1;
}

// 0x10175a90 (Texture_CreateCopy). Like Texture_CreateFromPixels, with the size, pixels and alpha taken from
// `source` (all white when it kept no pixels): returns the slot of the texture named `name` (the existing one
// when that name is loaded), or -1 for an empty name, when no slot is free or when the texture cannot be created.
extern "C" int FUN_10175a90(const char *name, const TextureObject *source, int flags)
{
    const unsigned char *pixels = source->sourcePixels;
    int alpha = (int)source->sourceAlpha;   // a pixel buffer or ALPHA_NONE / ALPHA_GENERATED_*
    int width = source->sourceWidth;
    int height = source->sourceHeight;
    if (name[0] == 0)
        return -1;
    int slot = FUN_10161920(name);
    if (slot != -1)
        return slot;
    for (slot = 0; slot < 1600; slot++)
    {
        if (DAT_10ffe5f8[slot][0] == 0)
            break;
    }
    if (slot != 1600)
    {
        if (pixels == 0)
        {
            int size = width * height * 3;
            unsigned char *white = (unsigned char *)DAT_11b0b938(size, "rgb");
            memset(white, 0xff, size);
            if (DAT_118d0ba8[slot].Create(width, height, white, alpha, flags))
            {
                strcpy(DAT_10ffe5f8[slot], name);
                DAT_11b1ba40(white);
                DAT_10fdeb90[slot] = 1;
                return slot;
            }
            DAT_11b1ba40(white);
        }
        else if (DAT_118d0ba8[slot].Create(width, height, pixels, alpha, flags))
        {
            strcpy(DAT_10ffe5f8[slot], name);
            DAT_10fdeb90[slot] = 1;
            return slot;
        }
    }
    return -1;
}
