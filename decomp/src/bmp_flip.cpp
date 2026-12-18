// 0x10161200 (Bmp_FlipVertical): swaps the rows of a 24-bit (BGR) image in place so the bottom-up BMP row order
// becomes top-down: row y trades places with row height-1-y for the upper half of the image. Returns 1.
#include "texture_load_bmp.h"
// Puts the pixel of the mirror row (height - 1 - y) at (x, y), then writes the given colour, the one (x, y) had,
// into the mirror row. x is the byte offset of the pixel in its row.
static inline void SwapWithMirrorRow(unsigned char *pixels, int width, int height, int x, int y, unsigned char red,
                                     unsigned char green, unsigned char blue)
{
    pixels[y * width * 3 + x] = pixels[(height - 1 - y) * width * 3 + x];
    pixels[y * width * 3 + x + 1] = pixels[(height - 1 - y) * width * 3 + x + 1];
    pixels[y * width * 3 + x + 2] = pixels[(height - 1 - y) * width * 3 + x + 2];
    pixels[(height - 1 - y) * width * 3 + x] = blue;
    pixels[(height - 1 - y) * width * 3 + x + 1] = green;
    pixels[(height - 1 - y) * width * 3 + x + 2] = red;
}

extern "C" int FUN_10161200(unsigned char *pixels, int width, int height)
{
    for (int y = 0; y < height / 2; y++)
    {
        for (int x = 0; x < width * 3; x += 3)
        {
            SwapWithMirrorRow(pixels, width, height, x, y, pixels[y * width * 3 + x + 2],
                              pixels[y * width * 3 + x + 1], pixels[y * width * 3 + x]);
        }
    }
    return 1;
}
