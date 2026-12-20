// ============================================================================
// ShapeGeometry.h - builds vertex and index lists for simple shapes
//   plane  -> the ground
//   cube   -> debug collision boxes
//   sphere -> the sky dome
// Only fills CPU-side vectors; Shapes.h uploads them to the GPU as a Mesh.
// ============================================================================
#pragma once
#include "Vertex.h"
#include <vector>

// Flat square on the XZ plane, facing up. uvRepeat tiles the texture that many
// times across it (the sampler wraps), so a 200 m ground doesn't stretch one texture.
inline void buildPlane(std::vector<STATIC_VERTEX>& vertices, std::vector<unsigned int>& indices,
    float halfSize = 15.0f, float uvRepeat = 1.0f)
{
    vertices.clear();
    indices.clear();
    float h = halfSize;
    float r = uvRepeat;
    vertices.push_back(addVertex(Vec3(-h, 0, -h), Vec3(0, 1, 0), 0, 0));
    vertices.push_back(addVertex(Vec3(h, 0, -h), Vec3(0, 1, 0), r, 0));
    vertices.push_back(addVertex(Vec3(-h, 0, h), Vec3(0, 1, 0), 0, r));
    vertices.push_back(addVertex(Vec3(h, 0, h), Vec3(0, 1, 0), r, r));
    // Two triangles, wound so the front face points up
    indices.push_back(2); indices.push_back(1); indices.push_back(0);
    indices.push_back(1); indices.push_back(2); indices.push_back(3);

    // Tangent for normal mapping: u increases along +x, so T = +x.
    // The shader builds B = cross(N, T) * w = cross(+y, +x) * -1 = +z, which is the direction v increases.
    for (int i = 0; i < (int)vertices.size(); i++)
    {
        vertices[i].tangent = Vec4(1.0f, 0.0f, 0.0f, -1.0f);
    }
}

// Unit cube from -1 to 1. 24 vertices (4 per face) rather than 8, because each face
// needs its own normal and UVs: a shared corner vertex can only have one normal,
// which would make the edges look rounded.
// No tangents: only drawn with the untextured debug shader.
inline void buildCube(std::vector<STATIC_VERTEX>& vertices, std::vector<unsigned int>& indices)
{
    vertices.clear();
    indices.clear();

    // The 8 corners
    Vec3 p0 = Vec3(-1.0f, -1.0f, -1.0f);
    Vec3 p1 = Vec3(1.0f, -1.0f, -1.0f);
    Vec3 p2 = Vec3(1.0f, 1.0f, -1.0f);
    Vec3 p3 = Vec3(-1.0f, 1.0f, -1.0f);
    Vec3 p4 = Vec3(-1.0f, -1.0f, 1.0f);
    Vec3 p5 = Vec3(1.0f, -1.0f, 1.0f);
    Vec3 p6 = Vec3(1.0f, 1.0f, 1.0f);
    Vec3 p7 = Vec3(-1.0f, 1.0f, 1.0f);

    // Front (-z)
    vertices.push_back(addVertex(p0, Vec3(0.0f, 0.0f, -1.0f), 0.0f, 1.0f));
    vertices.push_back(addVertex(p1, Vec3(0.0f, 0.0f, -1.0f), 1.0f, 1.0f));
    vertices.push_back(addVertex(p2, Vec3(0.0f, 0.0f, -1.0f), 1.0f, 0.0f));
    vertices.push_back(addVertex(p3, Vec3(0.0f, 0.0f, -1.0f), 0.0f, 0.0f));
    // Back (+z)
    vertices.push_back(addVertex(p5, Vec3(0.0f, 0.0f, 1.0f), 0.0f, 1.0f));
    vertices.push_back(addVertex(p4, Vec3(0.0f, 0.0f, 1.0f), 1.0f, 1.0f));
    vertices.push_back(addVertex(p7, Vec3(0.0f, 0.0f, 1.0f), 1.0f, 0.0f));
    vertices.push_back(addVertex(p6, Vec3(0.0f, 0.0f, 1.0f), 0.0f, 0.0f));
    // Left (-x)
    vertices.push_back(addVertex(p4, Vec3(-1.0f, 0.0f, 0.0f), 0.0f, 1.0f));
    vertices.push_back(addVertex(p0, Vec3(-1.0f, 0.0f, 0.0f), 1.0f, 1.0f));
    vertices.push_back(addVertex(p3, Vec3(-1.0f, 0.0f, 0.0f), 1.0f, 0.0f));
    vertices.push_back(addVertex(p7, Vec3(-1.0f, 0.0f, 0.0f), 0.0f, 0.0f));
    // Right (+x)
    vertices.push_back(addVertex(p1, Vec3(1.0f, 0.0f, 0.0f), 0.0f, 1.0f));
    vertices.push_back(addVertex(p5, Vec3(1.0f, 0.0f, 0.0f), 1.0f, 1.0f));
    vertices.push_back(addVertex(p6, Vec3(1.0f, 0.0f, 0.0f), 1.0f, 0.0f));
    vertices.push_back(addVertex(p2, Vec3(1.0f, 0.0f, 0.0f), 0.0f, 0.0f));
    // Top (+y)
    vertices.push_back(addVertex(p3, Vec3(0.0f, 1.0f, 0.0f), 0.0f, 1.0f));
    vertices.push_back(addVertex(p2, Vec3(0.0f, 1.0f, 0.0f), 1.0f, 1.0f));
    vertices.push_back(addVertex(p6, Vec3(0.0f, 1.0f, 0.0f), 1.0f, 0.0f));
    vertices.push_back(addVertex(p7, Vec3(0.0f, 1.0f, 0.0f), 0.0f, 0.0f));
    // Bottom (-y)
    vertices.push_back(addVertex(p4, Vec3(0.0f, -1.0f, 0.0f), 0.0f, 1.0f));
    vertices.push_back(addVertex(p5, Vec3(0.0f, -1.0f, 0.0f), 1.0f, 1.0f));
    vertices.push_back(addVertex(p1, Vec3(0.0f, -1.0f, 0.0f), 1.0f, 0.0f));
    vertices.push_back(addVertex(p0, Vec3(0.0f, -1.0f, 0.0f), 0.0f, 0.0f));

    // Each face is a quad of 4 vertices -> 2 triangles (0,1,2) and (0,2,3)
    for (unsigned int face = 0; face < 6; face++)
    {
        unsigned int b = face * 4;
        indices.push_back(b);     indices.push_back(b + 1); indices.push_back(b + 2);
        indices.push_back(b);     indices.push_back(b + 2); indices.push_back(b + 3);
    }
}

// UV sphere: a grid of (rings + 1) x (segments + 1) vertices wrapped around a sphere.
// theta goes from the top pole (0) to the bottom pole (PI); phi goes once around (0..2PI).
// The last column repeats the first with a different u, so the texture seam has correct UVs.
inline void buildSphere(std::vector<STATIC_VERTEX>& vertices, std::vector<unsigned int>& indices,
    int rings, int segments, float radius)
{
    vertices.clear();
    indices.clear();

    for (int lat = 0; lat <= rings; lat++)
    {
        float theta = lat * (float)M_PI / rings;
        float sinTheta = sinf(theta);
        float cosTheta = cosf(theta);
        for (int lon = 0; lon <= segments; lon++)
        {
            float phi = lon * 2.0f * (float)M_PI / segments;
            float sinPhi = sinf(phi);
            float cosPhi = cosf(phi);
            // Spherical -> Cartesian, with y up
            Vec3 position(radius * sinTheta * cosPhi, radius * cosTheta, radius * sinTheta * sinPhi);
            Vec3 normal = position.normalize();   // on a sphere the normal is the direction from the centre
            float tu = 1.0f - (float)lon / segments;
            float tv = 1.0f - (float)lat / rings;
            vertices.push_back(addVertex(position, normal, tu, tv));
        }
    }

    // Two triangles per grid cell
    for (int lat = 0; lat < rings; lat++)
    {
        for (int lon = 0; lon < segments; lon++)
        {
            int current = lat * (segments + 1) + lon;   // this vertex
            int next = current + segments + 1;          // the vertex directly below, on the next ring
            indices.push_back(current);
            indices.push_back(next);
            indices.push_back(current + 1);
            indices.push_back(current + 1);
            indices.push_back(next);
            indices.push_back(next + 1);
        }
    }
}