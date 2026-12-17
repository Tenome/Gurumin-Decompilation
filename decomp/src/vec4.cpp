// Vec4 constructors, setters and arithmetic operators (0x101ac990..0x101acc40), plus the vector helpers that call them.
// Placement matters: the compiler only reuses the stack slots of local vectors passed to Vec3_Dot/Vec3_LengthSquared
// when it can see those functions do not keep the pointer, so they live here too. The default constructor zeroes all four
// components. The operators that return a new vector construct it with Vec4() first; because Vec4() is defined in
// this file, the compiler knows it leaves edx alone and keeps `this` in edx across the call (this is why these
// operators only match when they live here).
//
// The matrix builders of the math library (Matrix4 constructor and product, IdentityMatrix, InverseMatrix, LookAt,
// MatrixBlend, ...) follow at the end of this file. The original compiled the whole library as one translation unit, and cl
// only gives those functions their code (a value kept in edx across a call to IdentityMatrix, separate stack slots for the
// call-result temporaries of MatrixBlend and LookAt) when it has seen the bodies of the functions they call earlier in the
// unit: Vec4(), Copy, Vec3_Dot, Vec3_Length, GetTranslation, QuatFromMatrix, KeyBank, the Matrix4 constructor. They cannot
// live in a file of their own.

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "vec4.h"
#include "key_track.h"
#include "vec3.h"
#include "matrix4_empty_dtor.h"
#include "matrix_build.h"
#include "matrix_transform.h"
#include "quat_axis.h"
#include "vec_cross.h"
#include "ground_mesh.h"
#include "anim_move.h"
#include "frame_vars.h"
#include "anim_step_vars.h"

// Dot product of the x/y/z parts of two vectors (free function, cdecl; 0x101ac200).
extern "C" float Vec3_Dot(const Vec4 *a, const Vec4 *b)
{
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

// x*x + y*y + z*z: an inline helper whose float arguments are spilled right to left (see vec_math.cpp).
inline float LengthSquared(float x, float y, float z)
{
    return x * x + y * y + z * z;
}

// Squared length of the x/y/z part (free function, cdecl; 0x101ac220).
extern "C" float Vec3_LengthSquared(const Vec4 *v)
{
    return LengthSquared(v->x, v->y, v->z);
}

inline float Length4(float x, float y, float z, float w)
{
    return (float)sqrt(x * x + y * y + z * z + w * w);
}

// Scales all four components to unit length; a zero vector is left unchanged.
void Vec4::Normalize()
{
    float length = Length4(x, y, z, w);
    if (length > 0.0f)
    {
        x /= length;
        y /= length;
        z /= length;
        w /= length;
    }
}

// 0x101ac4e0. Length of the x/y/z part.
float Vec4::Length()
{
    return (float)sqrt(Vec3_LengthSquared(this));
}

// Zero vector.
Vec4::Vec4()
{
    x = 0;
    y = 0;
    z = 0;
    w = 0;
}

// Vector from four components.
Vec4::Vec4(float nx, float ny, float nz, float nw)
{
    x = nx;
    y = ny;
    z = nz;
    w = nw;
}

// Sets all four components.
void Vec4::Set(float nx, float ny, float nz, float nw)
{
    x = nx;
    y = ny;
    z = nz;
    w = nw;
}

// Copies all four components of `source`.
void Vec4::Copy(const Vec4 &source)
{
    x = source.x;
    y = source.y;
    z = source.z;
    w = source.w;
}

// Sets all four components to the same value.
void Vec4::Fill(const float &value)
{
    x = value;
    y = value;
    z = value;
    w = value;
}

// Component-wise sum (all four components).
Vec4 Vec4::operator+(const Vec4 &other) const
{
    Vec4 result;
    result.x = other.x + x;
    result.y = other.y + y;
    result.z = other.z + z;
    result.w = other.w + w;
    return result;
}

// Component-wise difference (all four components).
Vec4 Vec4::operator-(const Vec4 &other) const
{
    Vec4 result;
    result.x = x - other.x;
    result.y = y - other.y;
    result.z = z - other.z;
    result.w = w - other.w;
    return result;
}

// Component-wise product (all four components).
Vec4 Vec4::operator*(const Vec4 &other) const
{
    Vec4 result;
    result.x = other.x * x;
    result.y = other.y * y;
    result.z = other.z * z;
    result.w = other.w * w;
    return result;
}

// Returns this vector times `scale` (x/y/z; the result's w stays 0).
Vec4 Vec4::operator*(const float &scale) const
{
    Vec4 result;
    result.x = scale * x;
    result.y = y * scale;
    result.z = z * scale;
    return result;
}

// Returns this vector divided by `divisor` (x/y/z; w stays 0).
Vec4 Vec4::Divided(const float &divisor)
{
    Vec4 result;
    result.x = x / divisor;
    result.y = y / divisor;
    result.z = z / divisor;
    return result;
}

// Returns this vector divided by an integer (x/y/z; w stays 0).
Vec4 Vec4::operator/(const int &divisor) const
{
    Vec4 result;
    float d = (float)divisor;
    result.x = x / d;
    result.y = y / d;
    result.z = z / d;
    return result;
}

// 0x101acc60. Squared distance on the x/y plane from this point to the segment (x1, y1)-(x2, y2): the point is
// projected onto the line and the projection is clamped to the ends. A segment of zero length counts as its first
// point. The three exits spell the squared distance out (the original is not a call to a shared helper).
float Vec4::DistanceSquaredToSegment2D(float x1, float y1, float x2, float y2)
{
    if (x1 == x2 && y1 == y2)
        return (x - x1) * (x - x1) + (y - y1) * (y - y1);
    float dx = x2 - x1;
    float dy = y2 - y1;
    float t = (dx * x + (dy * y - (dy * y1 + dx * x1))) / (dx * dx + dy * dy);
    if (t < 0.0f)
        return (x - x1) * (x - x1) + (y - y1) * (y - y1);
    if (t > 1.0f)
        return (x - x2) * (x - x2) + (y - y2) * (y - y2);
    return (x - (t * dx + x1)) * (x - (t * dx + x1)) + (y - (t * dy + y1)) * (y - (t * dy + y1));
}

// Squared distance from this point to the segment a-b (x/y/z): the point is projected onto the line and the
// projection is clamped to the segment's ends. A segment of zero length counts as the point a.
float Vec4::DistanceSquaredToSegment(const Vec4 &a, const Vec4 &b)
{
    Vec4 direction = b - a;
    if (direction.x == 0.0f && direction.y == 0.0f && direction.z == 0.0f)
        return Vec3_LengthSquared(&(a - *this));
    float t = (Vec3_Dot(this, &direction) - Vec3_Dot(&a, &direction)) / Vec3_LengthSquared(&direction);
    if (t < 0.0f)
        return Vec3_LengthSquared(&(a - *this));
    if (t > 1.0f)
        return Vec3_LengthSquared(&(b - *this));
    return Vec3_LengthSquared(&(a + direction * t - *this));
}

// Distance from this point to the segment a-b (x/y/z); the closest point of the segment is stored in `closest`.
float Vec4::DistanceToSegment(const Vec4 &a, const Vec4 &b, Vec4 &closest)
{
    Vec4 direction = b - a;
    float t = (Vec3_Dot(this, &direction) - Vec3_Dot(&a, &direction)) / Vec3_LengthSquared(&direction);
    if (t < 0.0f)
    {
        closest.Copy(a);
        return Distance(a);
    }
    if (t > 1.0f)
    {
        closest.Copy(b);
        return Distance(b);
    }
    closest.Copy(a + direction * t);
    return Vec3_Length(&(closest - *this));
}

// 0x101af140. Distance from this point to the infinite line through a and b (x/y/z): like DistanceToSegment,
// but the projection is not clamped to the segment's ends.
float Vec4::DistanceToLine(const Vec4 &a, const Vec4 &b)
{
    Vec4 direction = b - a;
    float t = (Vec3_Dot(this, &direction) - Vec3_Dot(&a, &direction)) / Vec3_LengthSquared(&direction);
    return Vec3_Length(&(a + direction * t - *this));
}

// 0x101af1d0. Squared distance from this point to the infinite line through a and b (x/y/z).
float Vec4::DistanceSquaredToLine(const Vec4 &a, const Vec4 &b)
{
    Vec4 direction = b - a;
    float t = (Vec3_Dot(this, &direction) - Vec3_Dot(&a, &direction)) / Vec3_LengthSquared(&direction);
    return Vec3_LengthSquared(&(a + direction * t - *this));
}

// 0x101aeee0. 1 when this point, projected onto the plane of triangle a-b-c, lies strictly inside the triangle
// (x/y/z). Uses barycentric coordinates without dividing by the denominator: u and v must be positive and u + v
// below the denominator. Used by the collision code (0x1019f340, 0x101a0cf0, 0x101a1640).
int Vec4::InTriangle(const Vec4 &a, const Vec4 &b, const Vec4 &c)
{
    Vec4 ab = b - a;
    Vec4 ac = c - a;
    Vec4 ap = *this - a;
    float u = Vec3_Dot(&ac, &ac) * Vec3_Dot(&ap, &ab) - Vec3_Dot(&ac, &ab) * Vec3_Dot(&ap, &ac);
    if (!(u > 0.0f))
        return 0;
    float v = Vec3_Dot(&ab, &ab) * Vec3_Dot(&ap, &ac) - Vec3_Dot(&ap, &ab) * Vec3_Dot(&ab, &ac);
    if (!(v > 0.0f))
        return 0;
    float denominator = Vec3_Dot(&ab, &ab) * Vec3_Dot(&ac, &ac) - Vec3_Dot(&ab, &ac) * Vec3_Dot(&ab, &ac);
    if (!(u + v - denominator < 0.0f))
        return 0;
    return 1;
}

#include "matrix4.h"

// 0x101ade80. Returns the translation row as a vector (w stays 0).
Vec4 Matrix4::GetTranslation()
{
    Vec4 result;
    result.x = m[12];
    result.y = m[13];
    result.z = m[14];
    return result;
}

// Transforms `point` (as x, y, z, 1) by `matrix` and divides by the resulting w (perspective projection). When w is
// not positive (behind the camera) the result is negated, so callers can still tell the side.
Vec4 TransformCoord(const Vec4 &point, const Matrix4 &matrix)
{
    float v[4];  // the transformed x, y, z, w
    v[0] = point.x * matrix.m[0] + point.y * matrix.m[4] + point.z * matrix.m[8] + matrix.m[12];
    v[1] = point.x * matrix.m[1] + point.y * matrix.m[5] + point.z * matrix.m[9] + matrix.m[13];
    v[2] = point.x * matrix.m[2] + point.y * matrix.m[6] + point.z * matrix.m[10] + matrix.m[14];
    v[3] = point.x * matrix.m[3] + point.y * matrix.m[7] + point.z * matrix.m[11] + matrix.m[15];
    Vec4 result;
    if (v[3] > 0.0f)
    {
        result.x = v[0] / v[3];
        result.y = v[1] / v[3];
        result.z = v[2] / v[3];
        result.w = v[3];
    }
    else
    {
        result.x = -(v[0] / v[3]);
        result.y = -(v[1] / v[3]);
        result.z = -(v[2] / v[3]);
        result.w = -v[3];
    }
    return result;
}

// 0x101ae060. Transforms `point` by `matrix` and divides x, y and z by the resulting w (perspective divide); w is
// kept. Unlike TransformCoord there is no sign fix for points behind the camera.
Vec4 Project(const Vec4 &point, const Matrix4 &matrix)
{
    float v[4];  // the transformed x, y, z, w
    v[0] = point.x * matrix.m[0] + point.y * matrix.m[4] + point.z * matrix.m[8] + matrix.m[12];
    v[1] = point.x * matrix.m[1] + point.y * matrix.m[5] + point.z * matrix.m[9] + matrix.m[13];
    v[2] = point.x * matrix.m[2] + point.y * matrix.m[6] + point.z * matrix.m[10] + matrix.m[14];
    v[3] = point.x * matrix.m[3] + point.y * matrix.m[7] + point.z * matrix.m[11] + matrix.m[15];
    Vec4 result;
    result.x = v[0] / v[3];
    result.y = v[1] / v[3];
    result.z = v[2] / v[3];
    result.w = v[3];
    return result;
}

// Sets component `index` (0 = x, 1 = y, 2 = z) of the vector `v` to `value`.
#define SET_XYZ(v, index, value)      if ((index) == 0)                      (v).x = (value);               else if ((index) == 1)                 (v).y = (value);               else if ((index) == 2)                 (v).z = (value)

// 0x101ae2a0. Rotation quaternion (x, y, z = vector part, w = scalar part) of the rotation part of `matrix`
// (element [row][column] is m[row * 4 + column]). With a large trace the quaternion follows from the trace
// directly; otherwise from the largest diagonal element i and the two after it, j and k (Shoemake's method).
Vec4 QuatFromMatrix(const Matrix4 &matrix)
{
    Vec4 result;
    float s = matrix.m[0] + matrix.m[5] + matrix.m[10] + matrix.m[15];
    if (s >= 1.0f)
    {
        s = (float)sqrt(s);
        s = s + s;
        result.w = s / 4.0f;
        result.x = (matrix.m[9] - matrix.m[6]) / s;
        result.y = (matrix.m[2] - matrix.m[8]) / s;
        result.z = (matrix.m[4] - matrix.m[1]) / s;
    }
    else
    {
        int i = matrix.m[0] > matrix.m[5] ? 0 : 1;
        if (matrix.m[10] > matrix.m[i * 5])
            i = 2;
        int j = (i + 1) % 3;
        int k = (j + 1) % 3;
        s = (float)sqrt(matrix.m[i * 5] - matrix.m[j * 5] - matrix.m[k * 5] + 1.0f);
        s = s + s;
        SET_XYZ(result, i, s / 4.0f);
        SET_XYZ(result, j, (matrix.m[i * 4 + j] + matrix.m[j * 4 + i]) / s);
        SET_XYZ(result, k, (matrix.m[i * 4 + k] + matrix.m[k * 4 + i]) / s);
        result.w = (matrix.m[k * 4 + j] - matrix.m[j * 4 + k]) / s;
    }
    return result;
}

#define MIN(a, b) ((a) > (b) ? (b) : (a))
#define MAX(a, b) ((a) < (b) ? (b) : (a))

// 0x101ae4d0. 1 when `point` transformed by `matrix` (a view-projection) falls inside the view volume in x and y,
// i.e. -limit <= x, y <= limit. In front of the camera (w > 0) the limit is w widened by 2 * margin * (w - min(w, z)),
// so points just off screen still count (AddFlarePoint passes 24). Behind the camera the coordinates are negated;
// there the widening term w - max(w, z) is never positive, so it can only narrow the volume. The MIN/MAX macros
// evaluate their arguments twice, as the original code does.
extern "C" int FUN_101ae4d0(const Vec4 *point, const Matrix4 *matrix, float margin)
{
    float v[4];  // the transformed x, y, z, w
    v[0] = point->x * matrix->m[0] + point->y * matrix->m[4] + point->z * matrix->m[8] + matrix->m[12];
    v[1] = point->x * matrix->m[1] + point->y * matrix->m[5] + point->z * matrix->m[9] + matrix->m[13];
    v[2] = point->x * matrix->m[2] + point->y * matrix->m[6] + point->z * matrix->m[10] + matrix->m[14];
    v[3] = point->x * matrix->m[3] + point->y * matrix->m[7] + point->z * matrix->m[11] + matrix->m[15];
    if (v[3] > 0.0f)
    {
        float slack = MAX(v[3] - MIN(v[3], v[2]), 0.0f);
        float limit = slack * margin + slack * margin + v[3];
        if (v[0] < -limit || v[0] > limit || v[1] < -limit || v[1] > limit)
            return 0;
        return 1;
    }
    float w = -v[3];
    float z = -v[2];
    float slack = MIN(w - MAX(w, z), 0.0f);
    float limit = slack * margin - v[3];
    if (-v[0] < -limit || -v[0] > limit || -v[1] < -limit || -v[1] > limit)
        return 0;
    return 1;
}

// 0x101af420. Constructor: constructs the 0x80 key values and empties the bank.
KeyBank::KeyBank()
{
    Clear();
}


// Grows the three key arrays by `extra` entries, keeping their contents. Returns nothing; the capacity grows.
void KeyTrack::Reserve(int extra)
{
    int *newFrames = new int[capacity + extra];
    Vec4 *newValues = new Vec4[capacity + extra];
    char *newFlags = new char[capacity + extra];
    if (capacity != 0)
    {
        memcpy(newFrames, frames, capacity * sizeof(int));
        memcpy(newValues, values, capacity * sizeof(Vec4));
        memcpy(newFlags, flags, capacity);
        free(frames);
        frames = newFrames;
        free(values);
        values = newValues;
        free(flags);
        flags = newFlags;
    }
    else
    {
        frames = newFrames;
        flags = newFlags;
        values = newValues;
    }
    capacity += extra;
}

// Inserts key (x, y, z, w) at `frame`, before the first key whose frame is the same or later, so the keys stay
// sorted (an existing key at that frame moves up one place). Returns the new key's index.
int KeyBank::Insert(int frame, float x, float y, float z, float w)
{
    int i;
    for (i = 0; i < count; i++)
    {
        if (frames[i] == frame)
            break;
        if (frames[i] > frame)
            break;
    }
    for (int j = count - 1; j >= i; j--)
    {
        frames[j + 1] = frames[j];
        values[j + 1].Copy(values[j]);
        flags[j + 1] = flags[j];
    }
    values[i].x = x;
    values[i].y = y;
    values[i].z = z;
    values[i].w = w;
    frames[i] = frame;
    flags[i] = 0;
    count++;
    return i;
}

// Sets the key at `frame` to (x, y, z, w): an existing key at that frame gets the new value (returns 1); otherwise a
// new key is inserted in frame order like Insert (returns its index).
int KeyBank::Set(int frame, float x, float y, float z, float w)
{
    int i;
    for (i = 0; i < count; i++)
    {
        if (frames[i] == frame)
        {
            values[i].x = x;
            values[i].y = y;
            values[i].z = z;
            values[i].w = w;
            return 1;
        }
        if (frames[i] > frame)
            break;
    }
    for (int j = count - 1; j >= i; j--)
    {
        frames[j + 1] = frames[j];
        values[j + 1].Copy(values[j]);
        flags[j + 1] = flags[j];
    }
    values[i].x = x;
    values[i].y = y;
    values[i].z = z;
    values[i].w = w;
    frames[i] = frame;
    flags[i] = 0;
    count++;
    return i;
}

// 0x101ae950. Rotation quaternion for `angle` radians about `axis` (x, y, z = vector part, w = scalar part),
// normalised (the sum of squares starts with z). Note that `axis` itself is scaled by sin(angle / 2) on the way.
Vec4 QuatFromAxisAngle(Vec4 &axis, float angle)
{
    Vec4 result;
    float half = angle / 2.0f;
    float s = (float)sin(half);
    axis.x = s * axis.x;
    axis.y = s * axis.y;
    axis.z = s * axis.z;
    angle = (float)cos(half);                           // cos(half) is kept in the parameter's slot
    float length = (float)sqrt(axis.z * axis.z + axis.y * axis.y + axis.x * axis.x + angle * angle);
    result.w = angle / length;
    result.x = axis.x / length;
    result.y = axis.y / length;
    result.z = axis.z / length;
    return result;
}

// Difference a - b between two angles in radians, taking the shorter way round. Both angles are first folded into
// -pi..pi (in steps of pi, as the game does; pi = 3.1415), then the differences a - b and a - b +- 2pi are compared.
float AngleDifference(float a, float b)
{
    while (a > 3.1415f)
        a -= 3.1415f;
    while (a < -3.1415f)
        a += 3.1415f;
    while (b > 3.1415f)
        b -= 3.1415f;
    while (b < -3.1415f)
        b += 3.1415f;
    float difference = a - b;
    float up = a + 6.283f - b;
    float down = a - 6.283f - b;
    if (fabs(difference) > fabs(up))
        difference = up;
    if (fabs(difference) > fabs(down))
        difference = down;
    return difference;
}

// Mirrors this vector at the plane through the origin with normal `normal`: the vector is turned so that the normal
// lies along an axis, that component is negated, and the vector is turned back.
void Vec4::Mirror(const Vec4 &normal)
{
    if (normal.x != 0.0f)
    {
        float yaw = -(float)atan(normal.y / normal.x);
        float pitch = -(float)atan(normal.z / sqrt(normal.y * normal.y + normal.x * normal.x));
        RotateZ(yaw);
        RotateY(-pitch);
        x = -x;
        RotateY(pitch);
        RotateZ(-yaw);
        return;
    }
    float roll = -(float)atan(normal.y / normal.z);
    float pitch = -(float)atan(normal.x / sqrt(normal.z * normal.z + normal.y * normal.y));
    RotateX(-roll);
    RotateY(-pitch);
    z = -z;
    RotateZ(pitch);
    RotateZ(roll);
}

// Cubic Hermite interpolation between `b` (t = 0) and `c` (t = 1) with neighbours `a` and `d`. The tangents are
// (b - a) / 2 + (c - b) at b and (c - b) / 2 + (d - c) at c (not the usual Catmull-Rom halves of both differences).
// The (float) cast on the t3 * -2 product is a rounding point under /Op; without it cl 13.00 rewrites `t3 * -2 + t2x3` as
// t2x3 - (t3 + t3) and shares that with the b term, which the original does not.
// A member of the data-less base KeyInterpolator of KeyTrack and KeyBank (include/key_track.h): every caller loads
// ecx with its own key container first (`mov ecx, edx`), and Spline itself never reads `this`.
float KeyInterpolator::Spline(float t, float a, float b, float c, float d)
{
    float bc = c - b;
    float tangentB = (b - a) * 0.5f + bc;
    float tangentC = (d - c) + bc * 0.5f;
    float t2 = t * t;
    float t3 = t2 * t;
    float t2x3 = t2 * 3.0f;
    return (t3 - (t2 + t2) + t) * tangentB + (t3 + t3 - t2x3 + 1.0f) * b + ((float)(t3 * -2.0f) + t2x3) * c +
           (t3 - t2) * tangentC;
}

Vec4 Slerp(const Vec4 &a, const Vec4 &b, float t);    // 0x101aeae0 (vec_math.cpp)

// Key indices clamped to the bank: not before the first key, not past the last key (`last` = count - 1).
#define AT_LEAST_FIRST(index) ((index) < 0 ? 0 : (index))
#define AT_MOST_LAST(index, last) ((index) > (last) ? (last) : (index))

// The value of the bank at `frame`, written to x/y/z/w. A key exactly at `frame` is copied (returns 2). Before the
// first key and past the last key the first/last value is held. Between two keys: with `rotation` set the values are
// quaternions blended with Slerp; otherwise the later key's flags choose: KEY_FLAG_HOLD keeps the earlier value,
// KEY_FLAG_MOTION (linear) interpolates in a straight line, and anything else follows a Spline through the two
// keys and their outer neighbours (clamped to the bank). Returns 1 unless a key sat exactly at `frame`.
// Called by the motion channels, effect models, camera paths and the world's tables.
int KeyBank::Sample(int frame, float *x, float *y, float *z, float *w, int rotation)
{
    int i;
    for (i = 0; i < count; i++)
    {
        if (frames[i] == frame)
        {
            *x = values[i].x;
            *y = values[i].y;
            *z = values[i].z;
            *w = values[i].w;
            return 2;
        }
        if (frames[i] > frame)
            break;
    }
    if (i == 0)
    {
        *x = values[0].x;
        *y = values[0].y;
        *z = values[0].z;
        *w = values[0].w;
        return 1;
    }
    if (i == count)
    {
        *x = values[i - 1].x;
        *y = values[i - 1].y;
        *z = values[i - 1].z;
        *w = values[i - 1].w;
        return 1;
    }

    // Between key i - 1 and key i.
    int span = frames[i] - frames[i - 1];
    int offset = frame - frames[i - 1];
    if (rotation != 0)
    {
        Vec4 blended;
        blended.Copy(Slerp(values[i - 1], values[i], (float)offset / (float)span));
        *x = blended.x;
        *y = blended.y;
        *z = blended.z;
        *w = blended.w;
        return 1;
    }

    int keyFlags = flags[AT_LEAST_FIRST(i)];
    int linear = (keyFlags >> 2) & 1;     // KEY_FLAG_MOTION
    if (keyFlags & KEY_FLAG_HOLD)
    {
        *x = values[i - 1].x;
        *y = values[i - 1].y;
        *z = values[i - 1].z;
        *w = values[i - 1].w;
        return 1;
    }
    if (linear)
    {
        float along = (float)offset;
        float length = (float)span;
        *x = (values[i].x - values[i - 1].x) * along / length + values[i - 1].x;
        *y = (values[i].y - values[i - 1].y) * along / length + values[i - 1].y;
        *z = (values[i].z - values[i - 1].z) * along / length + values[i - 1].z;
        *w = (values[i].w - values[i - 1].w) * along / length + values[i - 1].w;
        return 1;
    }

    // Spline through keys i - 2 .. i + 1, clamped to the first and last key. The blend factor is written inside
    // each call (cl 13.00 evaluates it once, after the key indices); a separate `t` statement makes it convert
    // `offset` before the linear/spline branch instead.
#define SPLINE_T ((float)offset / (float)span)
    *x = this->Spline(SPLINE_T,
                values[AT_LEAST_FIRST(i - 1 - 1)].x, values[AT_LEAST_FIRST(i - 1)].x, values[AT_MOST_LAST(i, count - 1)].x,
                values[AT_MOST_LAST(i + 1, count - 1)].x);
    *y = this->Spline(SPLINE_T, values[AT_LEAST_FIRST(i - 1 - 1)].y, values[AT_LEAST_FIRST(i - 1)].y, values[AT_MOST_LAST(i, count - 1)].y,
                values[AT_MOST_LAST(i + 1, count - 1)].y);
    *z = this->Spline(SPLINE_T, values[AT_LEAST_FIRST(i - 1 - 1)].z, values[AT_LEAST_FIRST(i - 1)].z, values[AT_MOST_LAST(i, count - 1)].z,
                values[AT_MOST_LAST(i + 1, count - 1)].z);
    *w = this->Spline(SPLINE_T, values[AT_LEAST_FIRST(i - 1 - 1)].w, values[AT_LEAST_FIRST(i - 1)].w, values[AT_MOST_LAST(i, count - 1)].w,
                values[AT_MOST_LAST(i + 1, count - 1)].w);
#undef SPLINE_T
    return 1;
}

// 0x101af960 (KeyBank::Sample, float frame). KeyBank::Sample for a fractional frame: the keys' frames are compared as
// floats and the blend factor is offset / span in float. Returns 1 unless a key sat exactly at `frame`.
int KeyBank::Sample(float frame, float *x, float *y, float *z, float *w, int rotation)
{
    int keyCount = count;
    int i;
    for (i = 0; i < keyCount; i++)
    {
        if ((float)frames[i] == frame)
        {
            *x = values[i].x;
            *y = values[i].y;
            *z = values[i].z;
            *w = values[i].w;
            return 2;
        }
        if ((float)frames[i] > frame)
            break;
    }
    if (i == 0)
    {
        *x = values[0].x;
        *y = values[0].y;
        *z = values[0].z;
        *w = values[0].w;
        return 1;
    }
    if (i == keyCount)
    {
        *x = values[i - 1].x;
        *y = values[i - 1].y;
        *z = values[i - 1].z;
        *w = values[i - 1].w;
        return 1;
    }

    // Between key i - 1 and key i.
    float span = (float)(frames[i] - frames[i - 1]);
    float offset = frame - (float)frames[i - 1];
    if (rotation != 0)
    {
        Vec4 blended;
        blended.Copy(Slerp(values[i - 1], values[i], offset / span));
        *x = blended.x;
        *y = blended.y;
        *z = blended.z;
        *w = blended.w;
        return 1;
    }

    int keyFlags = flags[AT_LEAST_FIRST(i)];
    int linear = (keyFlags >> 2) & 1;     // KEY_FLAG_MOTION
    if (keyFlags & KEY_FLAG_HOLD)
    {
        *x = values[i - 1].x;
        *y = values[i - 1].y;
        *z = values[i - 1].z;
        *w = values[i - 1].w;
        return 1;
    }
    if (linear)
    {
        float along = offset;
        float length = span;
        *x = (values[i].x - values[i - 1].x) * along / length + values[i - 1].x;
        *y = (values[i].y - values[i - 1].y) * along / length + values[i - 1].y;
        *z = (values[i].z - values[i - 1].z) * along / length + values[i - 1].z;
        *w = (values[i].w - values[i - 1].w) * along / length + values[i - 1].w;
        return 1;
    }

    // Spline through keys i - 2 .. i + 1, clamped to the first and last key. The blend factor is written inside
    // each call (cl 13.00 evaluates it once, after the key indices); a separate `t` statement makes it convert
    // `offset` before the linear/spline branch instead.
#define SPLINE_T (offset / span)
    *x = this->Spline(SPLINE_T,
                values[AT_LEAST_FIRST(i - 2)].x, values[AT_LEAST_FIRST(i - 1)].x, values[AT_MOST_LAST(i, keyCount - 1)].x,
                values[AT_MOST_LAST(i + 1, keyCount - 1)].x);
    *y = this->Spline(SPLINE_T, values[AT_LEAST_FIRST(i - 2)].y, values[AT_LEAST_FIRST(i - 1)].y, values[AT_MOST_LAST(i, keyCount - 1)].y,
                values[AT_MOST_LAST(i + 1, keyCount - 1)].y);
    *z = this->Spline(SPLINE_T, values[AT_LEAST_FIRST(i - 2)].z, values[AT_LEAST_FIRST(i - 1)].z, values[AT_MOST_LAST(i, keyCount - 1)].z,
                values[AT_MOST_LAST(i + 1, keyCount - 1)].z);
    *w = this->Spline(SPLINE_T, values[AT_LEAST_FIRST(i - 2)].w, values[AT_LEAST_FIRST(i - 1)].w, values[AT_MOST_LAST(i, keyCount - 1)].w,
                values[AT_MOST_LAST(i + 1, keyCount - 1)].w);
#undef SPLINE_T
    return 1;
}

// 0x101afe00 (KeyTrack::Sample). KeyBank::Sample's lookup over a KeyTrack's separately allocated frame, value and flag
// arrays: a key exactly at `frame` is copied (returns 2); before the first key and past the last the first/last value is
// held; between two keys `rotation` blends quaternions, KEY_FLAG_HOLD holds, KEY_FLAG_MOTION is linear, else a Spline.
// Returns 1 unless a key sat exactly at `frame`. Used by scene nodes, camera paths and the motion channels.
int KeyTrack::Sample(int frame, float *x, float *y, float *z, float *w, int rotation)
{
    int i;
    for (i = 0; i < count; i++)
    {
        if (frames[i] == frame)
        {
            *x = values[i].x;
            *y = values[i].y;
            *z = values[i].z;
            *w = values[i].w;
            return 2;
        }
        if (frames[i] > frame)
            break;
    }
    if (i == 0)
    {
        *x = values[0].x;
        *y = values[0].y;
        *z = values[0].z;
        *w = values[0].w;
        return 1;
    }
    if (i == count)
    {
        *x = values[i - 1].x;
        *y = values[i - 1].y;
        *z = values[i - 1].z;
        *w = values[i - 1].w;
        return 1;
    }

    // Between key i - 1 and key i.
    int span = frames[i] - frames[i - 1];
    int offset = frame - frames[i - 1];
    if (rotation != 0)
    {
        Vec4 blended;
        blended.Copy(Slerp(values[i - 1], values[i], (float)offset / (float)span));
        *x = blended.x;
        *y = blended.y;
        *z = blended.z;
        *w = blended.w;
        return 1;
    }

    unsigned int keyFlags = flags[AT_LEAST_FIRST(i)];
    // The flag byte is shifted as an unsigned value; `linear` is tested twice (see the spline block below).
    int linear = (keyFlags >> KEY_FLAG_MOTION_SHIFT) & 1;
    if (keyFlags & KEY_FLAG_HOLD)
    {
        *x = values[i - 1].x;
        *y = values[i - 1].y;
        *z = values[i - 1].z;
        *w = values[i - 1].w;
        return 1;
    }
    if (linear)
    {
        float along = (float)offset;
        float length = (float)span;
        *x = (values[i].x - values[i - 1].x) * along / length + values[i - 1].x;
        *y = (values[i].y - values[i - 1].y) * along / length + values[i - 1].y;
        *z = (values[i].z - values[i - 1].z) * along / length + values[i - 1].z;
        *w = (values[i].w - values[i - 1].w) * along / length + values[i - 1].w;
        return 1;
    }

    // Neither held nor linear: the same flag is tested once more (the original keeps this second test, which also
    // stops cl folding the first one into a bare `test al, 4`).
    if (!linear)
    {
        // Spline through keys i - 2 .. i + 1, clamped to the first and last key. The blend factor is written inside
        // each call (cl 13.00 evaluates it once, after the key indices); a separate `t` statement makes it convert
        // `offset` before the linear/spline branch instead.
int next = i + 1;
#define SPLINE_T ((float)offset / (float)span)
        *x = this->Spline(SPLINE_T,
                    values[AT_LEAST_FIRST(i - 1 - 1)].x, values[AT_LEAST_FIRST(i - 1)].x, values[AT_MOST_LAST(i, count - 1)].x,
                    values[AT_MOST_LAST(next, count - 1)].x);
        *y = this->Spline(SPLINE_T, values[AT_LEAST_FIRST(i - 1 - 1)].y, values[AT_LEAST_FIRST(i - 1)].y, values[AT_MOST_LAST(i, count - 1)].y,
                    values[AT_MOST_LAST(next, count - 1)].y);
        *z = this->Spline(SPLINE_T, values[AT_LEAST_FIRST(i - 1 - 1)].z, values[AT_LEAST_FIRST(i - 1)].z, values[AT_MOST_LAST(i, count - 1)].z,
                    values[AT_MOST_LAST(next, count - 1)].z);
        *w = this->Spline(SPLINE_T, values[AT_LEAST_FIRST(i - 1 - 1)].w, values[AT_LEAST_FIRST(i - 1)].w, values[AT_MOST_LAST(i, count - 1)].w,
                    values[AT_MOST_LAST(next, count - 1)].w);
#undef SPLINE_T
    }
    return 1;
}


// 0x101b0240 (KeyTrack::Sample, float frame). KeyTrack::Sample for a fractional frame: the keys' frames are compared as
// floats and the blend factor is offset / span in float. Returns 1 unless a key sat exactly at `frame`.
int KeyTrack::Sample(float frame, float *x, float *y, float *z, float *w, int rotation)
{
    int i;
    for (i = 0; i < count; i++)
    {
        if ((float)frames[i] == frame)
        {
            *x = values[i].x;
            *y = values[i].y;
            *z = values[i].z;
            *w = values[i].w;
            return 2;
        }
        if ((float)frames[i] > frame)
            break;
    }
    if (i == 0)
    {
        *x = values[0].x;
        *y = values[0].y;
        *z = values[0].z;
        *w = values[0].w;
        return 1;
    }
    if (i == count)
    {
        *x = values[i - 1].x;
        *y = values[i - 1].y;
        *z = values[i - 1].z;
        *w = values[i - 1].w;
        return 1;
    }

    // Between key i - 1 and key i.
    float span = (float)(frames[i] - frames[i - 1]);
    float offset = frame - (float)frames[i - 1];
    if (rotation != 0)
    {
        Vec4 blended;
        blended.Copy(Slerp(values[i - 1], values[i], offset / span));
        *x = blended.x;
        *y = blended.y;
        *z = blended.z;
        *w = blended.w;
        return 1;
    }

    unsigned int keyFlags = flags[AT_LEAST_FIRST(i)];
    // The flag byte is shifted as an unsigned value; `linear` is tested twice (see the spline block below).
    int linear = (keyFlags >> KEY_FLAG_MOTION_SHIFT) & 1;
    if (keyFlags & KEY_FLAG_HOLD)
    {
        *x = values[i - 1].x;
        *y = values[i - 1].y;
        *z = values[i - 1].z;
        *w = values[i - 1].w;
        return 1;
    }
    if (linear)
    {
        float along = offset;
        float length = span;
        *x = (values[i].x - values[i - 1].x) * along / length + values[i - 1].x;
        *y = (values[i].y - values[i - 1].y) * along / length + values[i - 1].y;
        *z = (values[i].z - values[i - 1].z) * along / length + values[i - 1].z;
        *w = (values[i].w - values[i - 1].w) * along / length + values[i - 1].w;
        return 1;
    }

    // Neither held nor linear: the same flag is tested once more (the original keeps this second test, which also
    // stops cl folding the first one into a bare `test al, 4`).
    if (!linear)
    {
        // Spline through keys i - 2 .. i + 1, clamped to the first and last key. The blend factor is written inside
        // each call (cl 13.00 evaluates it once, after the key indices); a separate `t` statement makes it convert
        // `offset` before the linear/spline branch instead.
int next = i + 1;
#define SPLINE_T (offset / span)
        *x = this->Spline(SPLINE_T,
                    values[AT_LEAST_FIRST(i - 1 - 1)].x, values[AT_LEAST_FIRST(i - 1)].x, values[AT_MOST_LAST(i, count - 1)].x,
                    values[AT_MOST_LAST(next, count - 1)].x);
        *y = this->Spline(SPLINE_T, values[AT_LEAST_FIRST(i - 1 - 1)].y, values[AT_LEAST_FIRST(i - 1)].y, values[AT_MOST_LAST(i, count - 1)].y,
                    values[AT_MOST_LAST(next, count - 1)].y);
        *z = this->Spline(SPLINE_T, values[AT_LEAST_FIRST(i - 1 - 1)].z, values[AT_LEAST_FIRST(i - 1)].z, values[AT_MOST_LAST(i, count - 1)].z,
                    values[AT_MOST_LAST(next, count - 1)].z);
        *w = this->Spline(SPLINE_T, values[AT_LEAST_FIRST(i - 1 - 1)].w, values[AT_LEAST_FIRST(i - 1)].w, values[AT_MOST_LAST(i, count - 1)].w,
                    values[AT_MOST_LAST(next, count - 1)].w);
#undef SPLINE_T
    }
    return 1;
}


// Length of the x/y/z part of a vector (free function, cdecl; declared in vec4.h; 0x101ae890). It sits ahead of the matrix builders because Vec3_Normalized calls it:
// with its body known, cl knows which registers Vec3_Normalized (and so LookAt's calls to it) leaves alone.
extern "C" float Vec3_Length(const Vec4 *v)
{
    return (float)sqrt(Vec3_LengthSquared(v));
}

// 0x101ae770: the Matrix4 constructor. It zeroes every element except m[5], m[9] and m[13] (no identity is set);
// callers that need a defined matrix overwrite it. The chained assignment reproduces the original store order (right
// to left). It is defined here, ahead of the matrix builders, because the original math library was one unit and cl knew this
// body (it touches only eax and ecx) when it compiled the builders: that is why InverseMatrix and LookAt keep a value
// in edx across the call to IdentityMatrix.
Matrix4::Matrix4()
{
    m[12] = m[1] = m[14] = m[15] = m[8] = m[10] = m[11] = m[4] = m[6] = m[7] = m[0] = m[2] = m[3] = 0;
}

// 0x101b0670: the matrix product this * other: result[row][column] = sum over k of this[row][k] * other[k][column],
// written out element by element as in the original (elements 9 and 14 have their products the other way round).
// Counts the product in DAT_11b07528, a per-frame counter that the frame step clears.
Matrix4 Matrix4::operator*(const Matrix4 &other)
{
    Matrix4 result;
    result.m[0] = m[0] * other.m[0] + m[1] * other.m[4] + m[2] * other.m[8] + m[3] * other.m[12];
    result.m[1] = m[0] * other.m[1] + m[1] * other.m[5] + m[2] * other.m[9] + m[3] * other.m[13];
    result.m[2] = m[0] * other.m[2] + m[1] * other.m[6] + m[2] * other.m[10] + m[3] * other.m[14];
    result.m[3] = m[0] * other.m[3] + m[1] * other.m[7] + m[2] * other.m[11] + m[3] * other.m[15];
    result.m[4] = m[4] * other.m[0] + m[5] * other.m[4] + m[6] * other.m[8] + m[7] * other.m[12];
    result.m[5] = m[4] * other.m[1] + m[5] * other.m[5] + m[6] * other.m[9] + m[7] * other.m[13];
    result.m[6] = m[4] * other.m[2] + m[5] * other.m[6] + m[6] * other.m[10] + m[7] * other.m[14];
    result.m[7] = m[4] * other.m[3] + m[5] * other.m[7] + m[6] * other.m[11] + m[7] * other.m[15];
    result.m[8] = m[8] * other.m[0] + m[9] * other.m[4] + m[10] * other.m[8] + m[11] * other.m[12];
    result.m[9] = other.m[1] * m[8] + other.m[5] * m[9] + other.m[9] * m[10] + other.m[13] * m[11];
    result.m[10] = m[8] * other.m[2] + m[9] * other.m[6] + m[10] * other.m[10] + m[11] * other.m[14];
    result.m[11] = m[8] * other.m[3] + m[9] * other.m[7] + m[10] * other.m[11] + m[11] * other.m[15];
    result.m[12] = m[12] * other.m[0] + m[13] * other.m[4] + m[14] * other.m[8] + m[15] * other.m[12];
    result.m[13] = m[12] * other.m[1] + m[13] * other.m[5] + m[14] * other.m[9] + m[15] * other.m[13];
    result.m[14] = other.m[2] * m[12] + other.m[6] * m[13] + other.m[10] * m[14] + other.m[14] * m[15];
    result.m[15] = m[12] * other.m[3] + m[13] * other.m[7] + m[14] * other.m[11] + m[15] * other.m[15];
    DAT_11b07528++;
    return result;
}

// Half of a field of view: the angle the projection scale is taken from.
#define HALF 0.5f

// 0x101b08c0: the rotation matrix of the quaternion `q` (x, y, z = vector part, w = scalar part): the standard
// conversion, scaled by 2 / |q|^2 so that a quaternion that is not exactly unit length still gives a rotation (a zero
// quaternion gives the scale 0). The translation row is 0 and _44 is 1. The original copies w first and squares z, y
// and x in that order. Callers: the axis rotation, the move probes, the camera and the key-frame blends. Not
// byte-identical yet: the zero stores of the matrix are interleaved with the products in the original in a way no
// statement order reproduces (about 6 lines).
Matrix4 RotationMatrix(const Vec4 &q)
{
    Matrix4 rotation;
    float w = q.w;
    float norm = w * w + q.x * q.x + q.y * q.y + q.z * q.z;
    float scale;
    if (norm > 0.0f)
        scale = 2.0f / norm;
    else
        scale = 0.0f;
    rotation._34 = 0.0f;
    rotation._24 = 0.0f;
    rotation._14 = 0.0f;
    rotation._43 = 0.0f;
    rotation._42 = 0.0f;
    rotation._41 = 0.0f;
    rotation._44 = 1.0f;
    float xs = q.x * q.x * scale;
    float ys = q.y * q.y * scale;
    float zs = q.z * q.z * scale;
    float xy = q.y * q.x * scale;
    float xz = (q.x * scale) * q.z;
    float yz = (q.y * scale) * q.z;
    float xw = scale * q.x * q.w;
    float yw = scale * q.y * q.w;
    float wz = (q.w * scale) * q.z;
    rotation._11 = 1.0f - (zs + ys);
    rotation._21 = wz + xy;
    rotation._31 = xz - yw;
    rotation._12 = xy - wz;
    rotation._22 = 1.0f - (zs + xs);
    rotation._32 = xw + yz;
    rotation._13 = yw + xz;
    rotation._23 = yz - xw;
    rotation._33 = 1.0f - (ys + xs);
    return rotation;
}

// 0x101b0a80: the heading of the matrix: the x axis (1, 0, 0) turned by the rotation block (translation dropped) and
// read as the angle atan2(x, y) on the ground plane. Callers: the swan, the script heading query and the move probes.
float Matrix4::M_101b0a80()
{
    Vec4 axis;
    Matrix4 rotation = *this;
    axis.y = 0.0f;
    axis.z = 0.0f;
    rotation._41 = 0.0f;
    rotation._42 = 0.0f;
    rotation._43 = 0.0f;
    axis.x = 1.0f;
    axis.Copy(Project(axis, rotation));
    return (float)atan2(axis.x, axis.y);
}

// 0x101b0b10: the same for the y axis (0, 1, 0): the heading of the matrix's transformed y axis. The original is a Matrix4
// member; it is declared as a __fastcall function (matrix in ecx, the same call) because a further member in matrix4.h
// shifts the stack slots of char_equip_models.cpp. Caller: the broken kskon props of the effect hit hook.
float __fastcall HeadingOfYAxis(Matrix4 *matrix)
{
    Vec4 axis;
    Matrix4 rotation = *matrix;
    axis.x = 0.0f;
    axis.z = 0.0f;
    rotation._41 = 0.0f;
    rotation._42 = 0.0f;
    rotation._43 = 0.0f;
    axis.y = 1.0f;
    axis.Copy(Project(axis, rotation));
    return (float)atan2(axis.x, axis.y);
}

// 0x101b0ba0: the identity matrix. The original writes the zeros first in an order of its own, then the ones.
Matrix4 IdentityMatrix()
{
    Matrix4 identity;
    identity._34 = 0.0f;
    identity._43 = 0.0f;
    identity._32 = 0.0f;
    identity._31 = 0.0f;
    identity._24 = 0.0f;
    identity._23 = 0.0f;
    identity._42 = 0.0f;
    identity._21 = 0.0f;
    identity._14 = 0.0f;
    identity._13 = 0.0f;
    identity._12 = 0.0f;
    identity._41 = 0.0f;
    identity._44 = 1.0f;
    identity._33 = 1.0f;
    identity._22 = 1.0f;
    identity._11 = 1.0f;
    return identity;
}

// 0x101b0c10: a perspective projection for the vertical and horizontal field of view `fieldOfView` (radians) with
// the clip planes at nearPlane and farPlane: _11 = _22 = 1 / tan(fov / 2), _33 = far / (far - near), _34 = 1 and
// _43 = -_33 * near (the Direct3D layout). The original builds it in 16 plain floats (no Matrix4 constructor call) and
// copies them out as a Matrix4; callers: map view and camera setup.
Matrix4 Perspective(float nearPlane, float farPlane, float fieldOfView)
{
    float cells[MATRIX_ELEMENT_COUNT];
    float width = 1.0f / (float)tan(fieldOfView * HALF);
    float height = 1.0f / (float)tan(fieldOfView * HALF);
    memset(cells, 0, sizeof cells);
    cells[0] = width;
    cells[11] = 1.0f;
    cells[5] = height;
    float depthScale = farPlane / (farPlane - nearPlane);
    cells[10] = depthScale;
    cells[14] = -depthScale * nearPlane;
    return *(Matrix4 *)cells;
}

// 0x101b0cd0: the zero matrix. The original stores the sixteen zeros from the last element to the first.
Matrix4 ZeroMatrix()
{
    Matrix4 zero;
    zero._44 = 0.0f;
    zero._43 = 0.0f;
    zero._42 = 0.0f;
    zero._41 = 0.0f;
    zero._34 = 0.0f;
    zero._33 = 0.0f;
    zero._32 = 0.0f;
    zero._31 = 0.0f;
    zero._24 = 0.0f;
    zero._23 = 0.0f;
    zero._22 = 0.0f;
    zero._21 = 0.0f;
    zero._14 = 0.0f;
    zero._13 = 0.0f;
    zero._12 = 0.0f;
    zero._11 = 0.0f;
    return zero;
}

// Determinants whose ratio to the spread of their products is below this are treated as zero (no inverse).
#define DETERMINANT_RATIO_LIMIT 1.0e-15

// Adds a product of the determinant to the sum of the positive products or to the sum of the negative ones. Keeping
// the two apart gives the spread (positive - negative) that the rounding-noise test of InverseMatrix needs.
#define ACCUMULATE_PRODUCT(term)     if ((term) >= 0.0)                   positive += (term);          else                                 negative += (term)

// 0x101b0d40: the inverse of `matrix` (the rotation block and the translation row; the last column is taken as
// 0, 0, 0, 1). The determinant of the 3x3 block is summed from its six products, the positive and the negative ones
// apart, so that the ratio of the determinant to the spread (positive - negative) can reject a determinant that is
// only rounding noise. A singular or nearly singular matrix gives the identity. The inverse of the block is the
// cofactors over the determinant; its translation is the old translation carried through the inverted block.
// Callers: the scene node animation and the camera. Not byte-identical yet (53 differing bytes, 17 lines): the original
// finishes the _41 expression before it schedules the copy setup (lea esi, mov edi) and the four constant stores, ours
// interleaves them one floating-point step earlier; moving the statements does not change the schedule. The hidden result
// pointer stays in edx across the call to IdentityMatrix because this unit defines the Matrix4 constructor (a leaf that
// leaves edx alone) before IdentityMatrix, so cl knows that call leaves edx alone.
Matrix4 InverseMatrix(const Matrix4 &matrix)
{
    Matrix4 inverse;
    float negative;
    float positive;
    positive = negative = 0.0f;
    float term;
    term = matrix._22 * matrix._33 * matrix._11;
    ACCUMULATE_PRODUCT(term);
    term = matrix._23 * matrix._31 * matrix._12;
    ACCUMULATE_PRODUCT(term);
    term = matrix._21 * matrix._32 * matrix._13;
    ACCUMULATE_PRODUCT(term);
    term = -(matrix._31 * matrix._22 * matrix._13);
    ACCUMULATE_PRODUCT(term);
    term = -(matrix._21 * matrix._33 * matrix._12);
    ACCUMULATE_PRODUCT(term);
    term = -(matrix._23 * matrix._32 * matrix._11);
    ACCUMULATE_PRODUCT(term);
    float determinant = negative + positive;
    if (determinant != 0.0)
    {
        float ratio = determinant / (positive - negative);
        float magnitude = ratio < 0.0f ? -ratio : ratio;
        if (!(magnitude < DETERMINANT_RATIO_LIMIT))  // a NaN ratio is not rejected here
        {
            determinant = 1.0f / determinant;
            inverse._11 = (matrix._22 * matrix._33 - matrix._23 * matrix._32) * determinant;
            inverse._21 = -((matrix._21 * matrix._33 - matrix._23 * matrix._31) * determinant);
            inverse._31 = (matrix._21 * matrix._32 - matrix._31 * matrix._22) * determinant;
            inverse._12 = -((matrix._12 * matrix._33 - matrix._32 * matrix._13) * determinant);
            inverse._22 = (matrix._11 * matrix._33 - matrix._31 * matrix._13) * determinant;
            inverse._32 = -((matrix._32 * matrix._11 - matrix._31 * matrix._12) * determinant);
            inverse._13 = (matrix._23 * matrix._12 - matrix._22 * matrix._13) * determinant;
            inverse._23 = -((matrix._23 * matrix._11 - matrix._21 * matrix._13) * determinant);
            inverse._33 = (matrix._22 * matrix._11 - matrix._21 * matrix._12) * determinant;
            inverse._41 = -(inverse._21 * matrix._42 + inverse._31 * matrix._43 + inverse._11 * matrix._41);
            inverse._34 = 0.0f;
            inverse._24 = 0.0f;
            inverse._14 = 0.0f;
            inverse._44 = 1.0f;
            inverse._42 = -(inverse._22 * matrix._42 + inverse._32 * matrix._43 + inverse._12 * matrix._41);
            inverse._43 = -(inverse._23 * matrix._42 + inverse._33 * matrix._43 + inverse._13 * matrix._41);
            return inverse;
        }
    }
    return IdentityMatrix();
}

// 0x101b1090: the transpose of `matrix` (rows and columns swapped). Callers: mesh release and debug box.
Matrix4 Transpose(const Matrix4 &matrix)
{
    Matrix4 result;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++)
            result.m[row * 4 + column] = matrix.m[column * 4 + row];
    return result;
}

// 0x101b10f0: the product of two matrices, result[row][column] = sum over k of right[row][k] * left[k][column]
// (the same product as Matrix4::operator*, with the operands the other way round). Callers: map view and camera.
Matrix4 Multiply(const Matrix4 &left, const Matrix4 &right)
{
    Matrix4 result = ZeroMatrix();
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++)
            for (int k = 0; k < 4; k++)
                result.m[row * 4 + column] += right.m[row * 4 + k] * left.m[k * 4 + column];
    return result;
}

// 0x101b1180: normalises the x/y/z of `v` in place (a zero-length v becomes all zero, w included) and returns a copy of
// it. Both branches return their own copy (the early return in the zero branch is what gives the original's frame). Callers: every movement and aiming routine.
Vec4 Vec3_Normalized(Vec4 *v)
{
    float length = Vec3_Length(v);
    if (length == 0.0f)
    {
        float zero = 0;
        v->Fill(zero);
        return *v;
    }
    v->x /= length;
    v->y /= length;
    v->z /= length;
    return *v;
}

// 0x101b1200: the unit normal of the triangle (a, b, c): the cross product of (a - b) and (c - b), normalised.
// Caller: the ground mesh builder (vertex normals).
Vec4 Triangle_Normal(const Vec4 &a, const Vec4 &b, const Vec4 &c)
{
    Vec4 edgeB;
    Vec4 edgeA;
    Vec4 normal;
    edgeA.Copy(a - b);
    edgeB.Copy(c - b);
    normal.Copy(Cross(edgeA, edgeB));
    return normal.Normalized3();
}

// 0x101b1290: turns this vector about `axis` by `angle` radians: the axis is copied (the quaternion builder scales its
// argument), the quaternion is normalised and turned into a rotation matrix, and the vector is projected through it.
// Caller: the debug shape and pendulum code.
void Vec4::RotateAxis(const Vec4 &axis, float angle)
{
    Vec4 quaternion;
    Vec4 work;
    work.Copy(axis);
    quaternion.Copy(QuatFromAxisAngle(work, angle));
    quaternion.Normalize();
    Matrix4 rotation = Matrix4(RotationMatrix(quaternion));
    work.x = x;
    work.y = y;
    work.z = z;
    work.Copy(Project(work, rotation));
    x = work.x;
    y = work.y;
    z = work.z;
}

// 0x101b1360: the identity moved by (x, y, z): the translation row of the matrix.
Matrix4 TranslationMatrix(float x, float y, float z)
{
    Matrix4 matrix = Matrix4(IdentityMatrix());
    matrix.m[MATRIX_TRANSLATION_X] = x;
    matrix.m[MATRIX_TRANSLATION_Y] = y;
    matrix.m[MATRIX_TRANSLATION_Z] = z;
    return matrix;
}

// 0x101b13c0: the identity scaled by (x, y, z): the diagonal of the rotation block.
Matrix4 Scaling(float x, float y, float z)
{
    Matrix4 matrix = Matrix4(IdentityMatrix());
    matrix._11 = x;
    matrix._22 = y;
    matrix._33 = z;
    return matrix;
}

// 0x101b1420: fills out[0 .. frameCount - 1] with the poses that blend the pose `from` into the pose `to`. The rotation of
// each end is a quaternion (the translation of `from` is cleared first) and the frames in between come from a spherical
// interpolation between two keys, at frame 0 and frame frameCount - 1. The translation is interpolated the same way
// when blendTranslation is non-zero, else every frame takes the translation of `to`. Always returns 1. Caller:
// Node::BlendFrames (skeleton roots blend their translation too).
int MatrixBlend(Matrix4 *out, Matrix4 from, Matrix4 to, int frameCount, int blendTranslation)
{
    Vec4 fromTranslation;
    Vec4 toTranslation;
    Vec4 noTranslation;
    Vec4 fromRotation;
    Vec4 toRotation;
    KeyBank translationKeys;
    KeyBank rotationKeys;
    noTranslation.Set(0.0f, 0.0f, 0.0f, 0.0f);
    fromTranslation.Copy(from.GetTranslation());
    from.SetTranslation(noTranslation);
    fromRotation.Copy(QuatFromMatrix(from));
    toTranslation.Copy(to.GetTranslation());
    toRotation.Copy(QuatFromMatrix(to));
    rotationKeys.Clear();
    rotationKeys.Insert(0, fromRotation.x, fromRotation.y, fromRotation.z, fromRotation.w);
    rotationKeys.Insert(frameCount - 1, toRotation.x, toRotation.y, toRotation.z, toRotation.w);
    if (blendTranslation)
    {
        translationKeys.Clear();
        translationKeys.Insert(0, fromTranslation.x, fromTranslation.y, fromTranslation.z, fromTranslation.w);
        translationKeys.Insert(frameCount - 1, toTranslation.x, toTranslation.y, toTranslation.z, toTranslation.w);
    }
    for (int i = 0; i < frameCount; i++)
    {
        rotationKeys.Sample(i, &fromRotation.x, &fromRotation.y, &fromRotation.z, &fromRotation.w, KEY_SAMPLE_ROTATION);
        out[i] = RotationMatrix(fromRotation);
        if (blendTranslation)
        {
            translationKeys.Sample(i, &fromTranslation.x, &fromTranslation.y, &fromTranslation.z, &fromTranslation.w, 0);
            out[i].SetTranslation(fromTranslation);
        }
        else
            out[i].SetTranslation(toTranslation);
    }
    return 1;
}

// 0x101b16f0: `point` turned by `angle` radians about `axis` (the point's w is 0 in the result). The original passes
// the caller's `axis` straight to QuatFromAxisAngle, which scales it by sin(angle / 2). Caller: the move probes of
// AnimModel::MoveWithCollisions.
Vec4 RotateAboutAxis(Vec4 *axis, float angle, const Vec4 *point)
{
    Vec4 quaternion;
    Vec4 result;
    quaternion.Copy(QuatFromAxisAngle(*axis, angle));
    Matrix4 rotation = Matrix4(RotationMatrix(quaternion));
    result.Copy(Project(*point, rotation));
    return result;
}

// 0x101b17a0: `matrix` with its scale divided out (translation dropped): the lengths of the three transformed unit
// axes are the scale, and the inverse scale times the rotation block leaves the pure rotation. Caller: the scene
// node animation (FUN_10175f20).
Matrix4 UnscaledMatrix(const Matrix4 *matrix)
{
    Matrix4 rotation = *matrix;
    rotation._41 = 0.0f;
    rotation._42 = 0.0f;
    rotation._43 = 0.0f;
    Vec4 axis;
    Vec3 scale;
    axis.Set(1.0f, 0.0f, 0.0f, 0.0f);
    axis.Copy(Project(axis, rotation));
    scale.x = axis.Length();
    axis.Set(0.0f, 1.0f, 0.0f, 0.0f);
    axis.Copy(Project(axis, rotation));
    scale.y = axis.Length();
    axis.Set(0.0f, 0.0f, 1.0f, 0.0f);
    axis.Copy(Project(axis, rotation));
    scale.z = axis.Length();
    Matrix4 inverseScale = Scaling(scale.x, scale.y, scale.z);
    inverseScale = InverseMatrix(inverseScale);
    return Matrix4(inverseScale * rotation);
}

// 0x101b1910: splits `matrix` into its scale (lengths of the three transformed unit axes), rotation (a normalised
// quaternion) and translation (the last row, w = 0). Always returns 0. Caller: Node::ApplyCommandText.
int DecomposeMatrix(const Matrix4 *matrix, Vec4 *scale, Vec4 *rotation, Vec4 *translation)
{
    translation->x = matrix->_41;
    translation->y = matrix->_42;
    translation->z = matrix->_43;
    translation->w = 0.0f;
    Matrix4 rotationBlock = *matrix;
    rotationBlock._41 = 0.0f;
    rotationBlock._42 = 0.0f;
    rotationBlock._43 = 0.0f;
    float scaleZ;
    {
        Vec4 axis;
        axis.Set(1.0f, 0.0f, 0.0f, 0.0f);
        axis.Copy(Project(axis, rotationBlock));
        scale->x = axis.Length();
        axis.Set(0.0f, 1.0f, 0.0f, 0.0f);
        axis.Copy(Project(axis, rotationBlock));
        scale->y = axis.Length();
        axis.Set(0.0f, 0.0f, 1.0f, 0.0f);
        axis.Copy(Project(axis, rotationBlock));
        scaleZ = axis.Length();
    }
    scale->z = scaleZ;
    Matrix4 inverseScale = Scaling(scale->x, scale->y, scaleZ);
    inverseScale = InverseMatrix(inverseScale);
    rotationBlock = inverseScale * rotationBlock;
    {
        Vec4 quaternion = QuatFromMatrix(rotationBlock);
        quaternion.Normalize();
        rotation->x = quaternion.x;
        rotation->y = quaternion.y;
        rotation->z = quaternion.z;
        rotation->w = quaternion.w;
    }
    return 0;
}

// 0x101b1ad0: a turn of `angle` radians about the x axis (_22 = _33 = cos, _23 = -sin, _32 = sin).
Matrix4 RotationX(float angle)
{
    float cosine = (float)cos(angle);
    float sine = (float)sin(angle);
    Matrix4 matrix = IdentityMatrix();
    matrix._22 = cosine;
    matrix._23 = -sine;
    matrix._32 = sine;
    matrix._33 = cosine;
    return matrix;
}

// 0x101b1b40: a turn of `angle` radians about the z axis (_11 = _22 = cos, _12 = -sin, _21 = sin).
Matrix4 RotationZ(float angle)
{
    float cosine = (float)cos(angle);
    float sine = (float)sin(angle);
    Matrix4 matrix = IdentityMatrix();
    matrix._11 = cosine;
    matrix._12 = -sine;
    matrix._21 = sine;
    matrix._22 = cosine;
    return matrix;
}

// 0x101b1bb0: a turn of `angle` radians about the y axis (_11 = _33 = cos, _13 = sin, _31 = -sin).
Matrix4 RotationY(float angle)
{
    float cosine = (float)cos(angle);
    float sine = (float)sin(angle);
    Matrix4 matrix = IdentityMatrix();
    matrix._11 = cosine;
    matrix._13 = sine;
    matrix._31 = -sine;
    matrix._33 = cosine;
    return matrix;
}

// 0x101b1c20: the view matrix of a camera at `eye` looking at `target`, with `up` as the up direction and `roll` radians
// of turn about the view axis (0 = none). Eye and target are in the game's z-up world; the eye's y and z are swapped
// into the y-up view space the basis is built in, and the result is turned back by a y/z swap matrix. A camera
// that looks at itself (eye == target) gets the identity. The basis is the usual look-at one: forward = normalised
// (target - eye), right = up x forward, up' = forward x right, laid in the columns of the rotation block, with the
// translation row -(axis . eye). Callers: the camera refresh, the map view and the camera setup.
Matrix4 LookAt(Vec4 eye, Vec4 target, const Vec4 *up, float roll)
{
    if (target.x == eye.x && target.y == eye.y && target.z == eye.z)
        return IdentityMatrix();
    // swap y and z of both points (z-up world to y-up view space)
    float eyeHeight = eye.y;
    eye.y = eye.z;
    eye.z = eyeHeight;
    float targetHeight = target.y;
    target.y = target.z;
    target.z = targetHeight;
    Matrix4 view = IdentityMatrix();
    Vec4 upAxis;
    Vec4 right;
    Vec4 forward;
    Vec4 toTarget;
    toTarget.x = target.x - eye.x;
    toTarget.y = target.y - eye.y;
    toTarget.z = target.z - eye.z;
    forward.Copy(Vec3_Normalized(&toTarget));
    right.Copy(Cross(*up, forward));
    upAxis.Copy(Cross(forward, right));
    right.Copy(Vec3_Normalized(&right));
    upAxis.Copy(Vec3_Normalized(&upAxis));
    view._11 = right.x;
    view._21 = right.y;
    view._31 = right.z;
    view._12 = upAxis.x;
    view._22 = upAxis.y;
    view._32 = upAxis.z;
    view._13 = forward.x;
    view._23 = forward.y;
    view._33 = forward.z;
    view._41 = -Vec3_Dot(&right, &eye);
    view._42 = -Vec3_Dot(&upAxis, &eye);
    view._43 = -Vec3_Dot(&forward, &eye);
    // the matrix that exchanges y and z: 1 in _11, _23, _32 and _44
    Matrix4 swapYZ = Matrix4(ZeroMatrix());
    swapYZ._11 = 1.0f;
    swapYZ._23 = 1.0f;
    swapYZ._32 = 1.0f;
    swapYZ._44 = 1.0f;
    view = Multiply(view, swapYZ);
    if (roll != 0.0f)
        view = view * RotationZ(-roll);
    return view;
}

// 0x101b1f30: the matrix that turns the z axis into `direction`: the heading of the direction about z, then the pitch
// of what is left, as RotationX(pitch) * RotationZ(heading). The original also builds RotationX(-pitch) and drops it.
// Callers: the move probes and the drill claws.
Matrix4 DirectionMatrix(Vec4 direction)
{
    Vec4 turned;
    turned.Copy(direction);
    float heading = (float)atan2(direction.x, direction.y);
    {
        Matrix4 undoHeading = Matrix4(RotationZ(-heading));
        turned.Copy(Project(turned, undoHeading));
    }
    float pitch = (float)atan2(turned.y, turned.z);
    RotationX(-pitch);
    return Matrix4(RotationX(pitch) * RotationZ(heading));
}
