// Transform: declared here once (first used by src/texture_mgr.cpp).
#ifndef GURUMIN_TEXTURE_MGR_H
#define GURUMIN_TEXTURE_MGR_H

#include "vec4.h"
#include "node.h"
#include "tri_batch.h"

struct Transform
{
    int m_0000;
    Vec4 position;
    Vec4 rotation;
    Vec4 scale;
    Matrix4 matrix;
    Transform();
    ~Transform();  // 0x10172a30: destroys the matrix member (never called)
};
#endif
