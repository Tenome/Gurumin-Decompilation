// Port stand-ins: hand-written native versions of functions that the compiled decomp files call but that the JP
// decompilation does not define yet. They are NOT decompiled code and are not checked against APP.dll; each one is
// written from the declaration's comment in decomp/include/. Delete a stand-in as soon as the decomp defines the
// function.
//
// They are weak symbols on gcc/clang, so the day a decomp file that defines one joins gurumin_core, the decomp's
// definition wins instead of the link failing with a duplicate.
#include "vec4.h"
#include "matrix4.h"
#include "key_track.h"
#include "frame_vars.h"

#if defined(__GNUC__) || defined(__clang__)
#define PORT_STANDIN __attribute__((weak))
#else
#define PORT_STANDIN
#endif

// 0x1013eda0 in APP.dll (an empty destructor shared with other types). Nothing to release.
PORT_STANDIN Matrix4::~Matrix4()
{
}

// Matrix4::operator* (0x101b0670) is defined by decomp/src/vec4.cpp now; its stand-in is gone. The decomp version
// counts each product in the per-frame counter below.

// DAT_11b07528 (decomp/include/frame_vars.h): products counted this frame, cleared by the frame step. The decomp
// declares it but no compiled file defines it yet, so the port provides the storage.
int DAT_11b07528 = 0;

// "Multiplies by `matrix` in place" (vec4.h). Provisional: the vector is treated as the row vector (x, y, z, w)
// times the 4x4 matrix. Whether the original keeps w or forces it to 1 is not yet known.
PORT_STANDIN void Vec4::Transform(const Matrix4 &matrix)
{
    const float *m = matrix.m;
    float nx = x * m[0] + y * m[4] + z * m[8] + w * m[12];
    float ny = x * m[1] + y * m[5] + z * m[9] + w * m[13];
    float nz = x * m[2] + y * m[6] + z * m[10] + w * m[14];
    float nw = x * m[3] + y * m[7] + z * m[11] + w * m[15];
    x = nx;
    y = ny;
    z = nz;
    w = nw;
}

// "Appends a key (used by CopyFrom)" (key_track.h). Writes the key after the last one with flag 0 and keeps the
// same 16-key headroom that KeyTrack::Insert keeps. Returns the new key's index.
PORT_STANDIN int KeyTrack::AddKey(int frame, float x, float y, float z, float w)
{
    if (count + 16 > capacity)
        Reserve(16);
    int index = count;
    frames[index] = frame;
    values[index].x = x;
    values[index].y = y;
    values[index].z = z;
    values[index].w = w;
    flags[index] = 0;
    count++;
    return index;
}
