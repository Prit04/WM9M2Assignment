#pragma once
#include "Math.h"
#include <cmath>
#include <vector>

struct AABB
{
    Vec3 minP = Vec3(1e9f, 1e9f, 1e9f);
    Vec3 maxP = Vec3(-1e9f, -1e9f, -1e9f);

    AABB() {}
    AABB(const Vec3& lo, const Vec3& hi)
    {
        minP = lo;
        maxP = hi;
    }

    bool valid() const { return minP.x <= maxP.x; }

    void expand(const Vec3& p)
    {
        if (p.x < minP.x) minP.x = p.x;
        if (p.y < minP.y) minP.y = p.y;
        if (p.z < minP.z) minP.z = p.z;
        if (p.x > maxP.x) maxP.x = p.x;
        if (p.y > maxP.y) maxP.y = p.y;
        if (p.z > maxP.z) maxP.z = p.z;
    }

    Vec3 centre() const { return (minP + maxP) * 0.5f; }
    Vec3 halfSize() const { return (maxP - minP) * 0.5f; }

    bool overlaps(const AABB& o) const
    {
        return minP.x < o.maxP.x && maxP.x > o.minP.x &&
            minP.y < o.maxP.y && maxP.y > o.minP.y &&
            minP.z < o.maxP.z && maxP.z > o.minP.z;
    }

    AABB transformed(const Matrix& world) const
    {
        AABB out;
        for (int i = 0; i < 8; i++)
        {
            Vec3 corner((i & 1) ? maxP.x : minP.x,
                (i & 2) ? maxP.y : minP.y,
                (i & 4) ? maxP.z : minP.z);
            out.expand(world.mulPoint(corner));
        }
        return out;
    }
};

inline Vec3 resolveCollision(const AABB& box, const AABB& other)
{
    if (!box.overlaps(other)) return Vec3(0.0f, 0.0f, 0.0f);

    float pushX1 = other.minP.x - box.maxP.x;
    float pushX2 = other.maxP.x - box.minP.x;
    float pushZ1 = other.minP.z - box.maxP.z;
    float pushZ2 = other.maxP.z - box.minP.z;
    float px = (fabsf(pushX1) < fabsf(pushX2)) ? pushX1 : pushX2;
    float pz = (fabsf(pushZ1) < fabsf(pushZ2)) ? pushZ1 : pushZ2;

    if (fabsf(px) < fabsf(pz)) return Vec3(px, 0.0f, 0.0f);
    return Vec3(0.0f, 0.0f, pz);
}

inline Vec3 resolveCollisions(AABB box, const std::vector<AABB>& colliders)
{
    Vec3 total(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < colliders.size(); i++)
    {
        Vec3 push = resolveCollision(box, colliders[i]);
        box.minP += push;
        box.maxP += push;
        total += push;
    }
    return total;
}

inline bool rayIntersectsAABB(const Vec3& origin, const Vec3& dir, const AABB& box, float& tHit)
{
    float o[3] = { origin.x, origin.y, origin.z };
    float d[3] = { dir.x, dir.y, dir.z };
    float lo[3] = { box.minP.x, box.minP.y, box.minP.z };
    float hi[3] = { box.maxP.x, box.maxP.y, box.maxP.z };
    float tMin = 0.0f;
    float tMax = 1e9f;
    for (int i = 0; i < 3; i++)
    {
        if (fabsf(d[i]) < 1e-6f)
        {
            if (o[i] < lo[i] || o[i] > hi[i]) return false;
        }
        else
        {
            float t1 = (lo[i] - o[i]) / d[i];
            float t2 = (hi[i] - o[i]) / d[i];
            if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }
            if (t1 > tMin) tMin = t1;
            if (t2 < tMax) tMax = t2;
            if (tMin > tMax) return false;
        }
    }
    tHit = tMin;
    return true;
}