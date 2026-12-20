// ============================================================================
// Collision.h - axis-aligned bounding boxes (AABBs)
//   - overlap test between two boxes
//   - collision response: push a box out along the axis of least penetration
//   - ray vs box ("slab" test) for shooting
// An AABB's edges always line up with the world x/y/z axes, which makes the tests
// very cheap: just comparisons, no rotation maths.
// (Members are minP/maxP rather than min/max because Windows.h defines min()/max() macros.)
// ============================================================================
#pragma once
#include "Math.h"
#include <cmath>
#include <vector>

struct AABB
{
	// Starts "inside out" (min huge, max tiny) so the first expand() sets both corners
	Vec3 minP = Vec3(1e9f, 1e9f, 1e9f);
	Vec3 maxP = Vec3(-1e9f, -1e9f, -1e9f);

	AABB() {}
	AABB(const Vec3& lo, const Vec3& hi)
	{
		minP = lo;
		maxP = hi;
	}

	// False until at least one point has been added
	bool valid() const { return minP.x <= maxP.x; }

	// Grow the box to include point p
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

	// Two boxes overlap only if their ranges overlap on ALL three axes.
	// If there is a gap on any one axis, they can't be touching (separating axis test).
	bool overlaps(const AABB& o) const
	{
		return minP.x < o.maxP.x && maxP.x > o.minP.x &&
			minP.y < o.maxP.y && maxP.y > o.minP.y &&
			minP.z < o.maxP.z && maxP.z > o.minP.z;
	}

	// Model-space box -> world-space AABB: transform all 8 corners and fit a new box around them.
	// For a rotated object this box is bigger than the object (an OBB would fit tighter).
	AABB transformed(const Matrix& world) const
	{
		AABB out;
		for (int i = 0; i < 8; i++)
		{
			// The bits of i pick min or max on each axis: 000 = all min ... 111 = all max
			Vec3 corner((i & 1) ? maxP.x : minP.x,
				(i & 2) ? maxP.y : minP.y,
				(i & 4) ? maxP.z : minP.z);
			out.expand(world.mulPoint(corner));
		}
		return out;
	}
};

// Collision RESPONSE: if 'box' overlaps 'other', return the smallest push (along x OR z)
// that moves it back out. Only y is ignored (characters stay on the ground).
// Pushing along a single axis means a player walking into a wall at an angle
// keeps their movement along the wall: they slide instead of stopping dead.
inline Vec3 resolveCollision(const AABB& box, const AABB& other)
{
	if (!box.overlaps(other)) return Vec3(0.0f, 0.0f, 0.0f);

	// The distance needed to leave through each side
	float pushX1 = other.minP.x - box.maxP.x;   // out through the -x side (negative)
	float pushX2 = other.maxP.x - box.minP.x;   // out through the +x side (positive)
	float pushZ1 = other.minP.z - box.maxP.z;   // out through the -z side
	float pushZ2 = other.maxP.z - box.minP.z;   // out through the +z side

	// Shortest way out on each axis
	float px = (fabsf(pushX1) < fabsf(pushX2)) ? pushX1 : pushX2;
	float pz = (fabsf(pushZ1) < fabsf(pushZ2)) ? pushZ1 : pushZ2;

	// Then the shorter of the two axes (minimum penetration)
	if (fabsf(px) < fabsf(pz)) return Vec3(px, 0.0f, 0.0f);
	return Vec3(0.0f, 0.0f, pz);
}

// Resolve against every collider in turn; returns the total correction to add to the position.
// The box is moved after each push so later colliders see the corrected position.
inline Vec3 resolveCollisions(AABB box, const std::vector<AABB>& colliders)
{
	Vec3 total(0.0f, 0.0f, 0.0f);
	for (int i = 0; i < (int)colliders.size(); i++)
	{
		Vec3 push = resolveCollision(box, colliders[i]);
		box.minP += push;
		box.maxP += push;
		total += push;
	}
	return total;
}

// Ray vs AABB "slab" test. The box is where three slabs overlap (each slab is the space
// between a pair of parallel planes, e.g. minP.x <= x <= maxP.x).
// For each axis, find the distances t where the ray enters and leaves that slab.
// The ray hits the box only if it is inside all three slabs at once, i.e. if the
// latest entry (tMin) comes before the earliest exit (tMax).
// Returns true and the distance to the first hit (tHit) along the ray.
inline bool rayIntersectsAABB(const Vec3& origin, const Vec3& dir, const AABB& box, float& tHit)
{
	float o[3] = { origin.x, origin.y, origin.z };
	float d[3] = { dir.x, dir.y, dir.z };
	float lo[3] = { box.minP.x, box.minP.y, box.minP.z };
	float hi[3] = { box.maxP.x, box.maxP.y, box.maxP.z };
	float tMin = 0.0f;    // only count hits in front of the origin
	float tMax = 1e9f;
	for (int i = 0; i < 3; i++)
	{
		if (fabsf(d[i]) < 1e-6f)
		{
			// Ray is parallel to this slab: it misses unless it starts inside it
			if (o[i] < lo[i] || o[i] > hi[i]) return false;
		}
		else
		{
			// Where the ray crosses the two planes of this slab
			float t1 = (lo[i] - o[i]) / d[i];
			float t2 = (hi[i] - o[i]) / d[i];
			if (t1 > t2) { float tmp = t1; t1 = t2; t2 = tmp; }   // t1 = entry, t2 = exit
			if (t1 > tMin) tMin = t1;
			if (t2 < tMax) tMax = t2;
			if (tMin > tMax) return false;   // left one slab before entering another: miss
		}
	}
	tHit = tMin;
	return true;
}