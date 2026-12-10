// Camera matrices: the projection (perspective with the 4:3 aspect correction) and the view (look-at with roll).
// C++ rather than extern "C": the function keeps an exception frame for its matrix temporaries.

#include "vec4.h"

#include "matrix4.h"

Matrix4 PerspectiveMatrix(float nearPlane, float farPlane, float fov);       // 0x101b0c10
#include "matrix_build.h"

// 0x10194360 (Camera_SetMatrices). Fills `projection` with a perspective of fov 0.785375 (about pi/4) from 20 to 10000
// units, stretched by 1.333 in y, and `view` with the look-at from `eye` to `target` (y up) turned by `roll`.
// Returns 1.
int Camera_SetMatrices(const Vec4 *eye, const Vec4 *target, Matrix4 *view, Matrix4 *projection, float roll)
{
    Vec4 up;
    up.Set(0, 1.0f, 0, 0);
    *projection = PerspectiveMatrix(20.0f, 10000.0f, 0.785375f) * Scaling(1.0f, 1.333f, 1.0f);
    *view = LookAt(*eye, *target, &up, roll);
    return 1;
}
