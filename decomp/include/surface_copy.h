// VideoSurface: declared here once (first used by src/surface_copy.cpp).
#ifndef GURUMIN_SURFACE_COPY_H
#define GURUMIN_SURFACE_COPY_H

#include "ddraw_min.h"

struct TextureObject;   // texture_object.h
// Owner of an off-screen DirectDraw surface (the video frame).
struct VideoSurface
{
    char pad_0000[0x10];
    IDirectDrawSurfaceLike *surface;
    char pad_0014[0xc];
    int width;
    int height;
    void CopyTo(TextureObject *texture);
};

#endif
