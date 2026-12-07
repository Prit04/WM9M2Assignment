#pragma once
#include "Math.h"

struct STATIC_VERTEX
{
    Vec3 pos;       
    Vec3 normal;    
    Vec4 tangent;   
    float tu;     
    float tv;    
};

static_assert(sizeof(STATIC_VERTEX) == 48, "STATIC_VERTEX must be 48 bytes to match the input layout");

inline STATIC_VERTEX addVertex(Vec3 p, Vec3 n, float tu, float tv)
{
    STATIC_VERTEX v;
    v.pos = p;
    v.normal = n;
    v.tangent = Vec4(0, 0, 0, 1.0f);   
    v.tu = tu;
    v.tv = tv;
    return v;
}

struct ANIMATED_VERTEX
{
    Vec3 pos;
    Vec3 normal;
    Vec4 tangent;
    float tu;
    float tv;
    unsigned int bonesIDs[4];
    float boneWeights[4];
};