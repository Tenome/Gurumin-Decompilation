// Halving an RGB image (used by the texture loader for the smaller texture quality setting).

#include "engine_memory.h"
#include "texture_load_iti.h"

#define RGB_BYTES 3

// 0x10161770 (Image_HalveRgb). Shrinks the `width` x `height` 24-bit image in `rgb` to half the size in place: every
// output pixel is the average of a 2x2 block (each colour byte averaged separately), written to a temporary buffer
// that is copied back over `rgb`. Returns 0 when `rgb` is null, otherwise 1.
extern "C" int FUN_10161770(void *rgb, int width, int height)
{
    if (rgb == 0)
        return 0;
    int halfWidth = width / 2;
    height = height / 2;
    unsigned char *result = (unsigned char *)DAT_11b0b938(height * halfWidth * RGB_BYTES, "a");
    if (height > 0)
    {
        int rowBytes = halfWidth * RGB_BYTES;
        unsigned char *source = (unsigned char *)rgb;
        int y = 0;
        do
        {
            int x = 0;
            if (rowBytes > 0)
            {
                do
                {
                    result[y * rowBytes + x + 0] = (unsigned char)((source[y * width * 6 + x * 2 + 0] + source[y * width * 6 + x * 2 + 3] +
                                                                     source[(y * 2 + 1) * width * RGB_BYTES + x * 2 + 0] +
                                                                     source[(y * 2 + 1) * width * RGB_BYTES + x * 2 + 3]) / 4);
                    result[y * rowBytes + x + 1] = (unsigned char)((source[y * width * 6 + x * 2 + 1] + source[y * width * 6 + x * 2 + 4] +
                                                                     source[(y * 2 + 1) * width * RGB_BYTES + x * 2 + 1] +
                                                                     source[(y * 2 + 1) * width * RGB_BYTES + x * 2 + 4]) / 4);
                    result[y * rowBytes + x + 2] = (unsigned char)((source[y * width * 6 + x * 2 + 2] + source[y * width * 6 + x * 2 + 5] +
                                                                     source[(y * 2 + 1) * width * RGB_BYTES + x * 2 + 2] +
                                                                     source[(y * 2 + 1) * width * RGB_BYTES + x * 2 + 5]) / 4);
                    x += RGB_BYTES;
                } while (x < rowBytes);
            }
            y++;
        } while (y < height);
    }
    DAT_11b07530(rgb, result, height * halfWidth * RGB_BYTES);
    DAT_11b1ba40(result);
    return 1;
}
