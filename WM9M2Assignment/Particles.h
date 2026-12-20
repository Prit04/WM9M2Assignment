// ============================================================================
// Particles.h - CPU particle system (bullet impacts, blood, muzzle flash)
// Each particle is simulated on the CPU (position, velocity, gravity, drag, lifetime).
// Each frame the live particles are written into an upload buffer as instance data
// and drawn in ONE instanced call: 6 vertices per particle, a camera-facing quad
// built in ParticleVS.hlsl, a soft round glow from ParticlePS.hlsl, additive blending.
// ============================================================================
#pragma once
#include "Core.h"
#include "Shader.h"
#include "PSOManager.h"
#include "Math.h"
#include <cmath>
#include <vector>

#define PARTICLE_SHADER "Particles"
#define PARTICLE_PSO    "ParticlePSO"   // additive blend, depth test on but depth write off

// What the GPU gets per particle (32 bytes). Must match getLayout() and ParticleVS.hlsl.
struct ParticleInstance
{
    Vec3 position;      // world-space centre
    float size;         // full width of the quad in world units
    float colour[4];    // rgb + fade
};

// Full simulation state, CPU only
struct Particle
{
    Vec3 position;
    Vec3 velocity;
    float life;         // seconds remaining
    float maxLife;      // starting life (life / maxLife = 1 at birth, 0 at death)
    float startSize;
    float endSize;      // shrinks from startSize to endSize over its life
    float r, g, b;
    float gravity;      // downward acceleration (9.8 for sparks and blood, 0 for flashes)
    float drag;         // fraction of velocity lost per second (air resistance)
};

class ParticleSystem
{
public:
    static const int MAX_PARTICLES = 2048;
    std::vector<Particle> particles;   // live particles

    // Two upload buffers used alternately: the CPU writes one
    // while the GPU may still be reading last frame's
    ID3D12Resource* buffers[2] = { NULL, NULL };
    ParticleInstance* mapped[2] = { NULL, NULL };
    int current = 0;
    unsigned int seed = 99u;   // for rnd()

    // Instance-only input layout: no vertex buffer, the quad corners come from SV_VertexID
    static const D3D12_INPUT_LAYOUT_DESC& getLayout()
    {
        static const D3D12_INPUT_ELEMENT_DESC elements[] = {
            { "PARTICLEPOS",    0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 0,  D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
            { "PARTICLESIZE",   0, DXGI_FORMAT_R32_FLOAT,          0, 12, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
            { "PARTICLECOLOUR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
        };
        static const D3D12_INPUT_LAYOUT_DESC desc = { elements, 3 };
        return desc;
    }

    // Create and permanently map the two upload buffers
    void init(Core* core)
    {
        D3D12_HEAP_PROPERTIES heap = {};
        heap.Type = D3D12_HEAP_TYPE_UPLOAD;
        heap.CreationNodeMask = 1;
        heap.VisibleNodeMask = 1;

        D3D12_RESOURCE_DESC desc = {};
        desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        desc.Width = MAX_PARTICLES * sizeof(ParticleInstance);
        desc.Height = 1;
        desc.DepthOrArraySize = 1;
        desc.MipLevels = 1;
        desc.SampleDesc.Count = 1;
        desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

        for (int i = 0; i < 2; i++)
        {
            core->device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
                D3D12_RESOURCE_STATE_GENERIC_READ, NULL, IID_PPV_ARGS(&buffers[i]));
            D3D12_RANGE noRead = { 0, 0 };
            buffers[i]->Map(0, &noRead, (void**)&mapped[i]);
        }
    }

    // Random float 0..1
    float rnd()
    {
        seed = seed * 1664525u + 1013904223u;
        return (seed >> 8) / 16777216.0f;
    }

    // Uniform random unit vector on a sphere: pick z uniformly in -1..1 and an angle around it
    // (picking random x, y, z and normalising would bunch directions towards the cube's corners)
    Vec3 randomDirection()
    {
        float z = rnd() * 2.0f - 1.0f;
        float a = rnd() * 2.0f * (float)M_PI;
        float r = sqrtf(1.0f - z * z);
        return Vec3(r * cosf(a), r * sinf(a), z);
    }

    // Spawn one particle (ignored if the pool is full)
    void emit(const Vec3& position, const Vec3& velocity, float life, float startSize, float endSize,
        float r, float g, float b, float gravity, float drag)
    {
        if ((int)particles.size() >= MAX_PARTICLES) return;
        Particle p;
        p.position = position;
        p.velocity = velocity;
        p.life = life;
        p.maxLife = life;
        p.startSize = startSize;
        p.endSize = endSize;
        p.r = r; p.g = g; p.b = b;
        p.gravity = gravity;
        p.drag = drag;
        particles.push_back(p);
    }

    // Bullet hit: 16 sparks (or blood) bursting out of the surface, plus one short bright flash.
    // Colour is chosen by the caller (e.g. red for the T-Rex, dust for the ground).
    void impact(const Vec3& point, const Vec3& normal, float r, float g, float b)
    {
        Vec3 start = point + normal * 0.05f;   // just off the surface so they don't start inside it
        for (int i = 0; i < 16; i++)
        {
            Vec3 d = randomDirection();
            // Flip directions that point into the surface, giving a hemisphere around the normal
            if (d.x * normal.x + d.y * normal.y + d.z * normal.z < 0.0f) d = d * -1.0f;
            float speed = 2.0f + rnd() * 5.0f;
            emit(start, d * speed, 0.3f + rnd() * 0.4f, 0.12f, 0.02f, r, g, b, 9.8f, 1.5f);
        }
        emit(start, Vec3(0.0f, 0.0f, 0.0f), 0.08f, 0.6f, 0.2f, r, g, b, 0.0f, 0.0f);   // flash
    }

    // Gun fired: one large short-lived orange flash + 4 fast sparks along the barrel direction
    void muzzleFlash(const Vec3& point, const Vec3& dir)
    {
        emit(point, dir * 1.0f, 0.05f, 0.35f, 0.15f, 1.0f, 0.75f, 0.35f, 0.0f, 0.0f);
        for (int i = 0; i < 4; i++)
        {
            Vec3 v = dir * (6.0f + rnd() * 4.0f) + randomDirection() * 1.5f;
            emit(point, v, 0.08f + rnd() * 0.05f, 0.06f, 0.01f, 1.0f, 0.8f, 0.4f, 0.0f, 2.0f);
        }
    }

    // Simulate one step
    void update(float dt)
    {
        for (int i = 0; i < (int)particles.size(); )
        {
            Particle& p = particles[i];
            p.life -= dt;
            if (p.life <= 0.0f)
            {
                // Remove a dead particle in O(1): copy the last one over it and shrink.
                // Order doesn't matter (additive blending), and i isn't advanced so the moved one is processed too.
                particles[i] = particles.back();
                particles.pop_back();
                continue;
            }
            // Semi-implicit Euler: update velocity first, then move with the new velocity
            p.velocity.y -= p.gravity * dt;
            float keep = 1.0f - p.drag * dt;   // linear drag approximation, clamped so it can't reverse
            if (keep < 0.0f) keep = 0.0f;
            p.velocity = p.velocity * keep;
            p.position += p.velocity * dt;
            i++;
        }
    }

    // Write the live particles to this frame's buffer and draw them all in one call.
    // cameraRight and cameraUp let the vertex shader build quads that always face the camera (billboards).
    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, Matrix& vp,
        Vec3 cameraRight, Vec3 cameraUp)
    {
        if (particles.empty()) return;
        current = 1 - current;
        int n = (int)particles.size();

        for (int i = 0; i < n; i++)
        {
            Particle& p = particles[i];
            float t = p.life / p.maxLife;   // 1 at birth -> 0 at death
            ParticleInstance& inst = mapped[current][i];   // written straight into mapped GPU memory
            inst.position = p.position;
            inst.size = p.endSize + (p.startSize - p.endSize) * t;   // shrink over its life
            inst.colour[0] = p.r;
            inst.colour[1] = p.g;
            inst.colour[2] = p.b;
            inst.colour[3] = t;   // fade out
        }

        D3D12_VERTEX_BUFFER_VIEW view = {};
        view.BufferLocation = buffers[current]->GetGPUVirtualAddress();
        view.StrideInBytes = sizeof(ParticleInstance);
        view.SizeInBytes = n * sizeof(ParticleInstance);

        shaders->updateConstantVS(PARTICLE_SHADER, "particleBuffer", "VP", &vp);
        shaders->updateConstantVS(PARTICLE_SHADER, "particleBuffer", "cameraRight", &cameraRight);
        shaders->updateConstantVS(PARTICLE_SHADER, "particleBuffer", "cameraUp", &cameraUp);
        shaders->apply(core, PARTICLE_SHADER);
        psos->bind(core, PARTICLE_PSO);
        core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        core->getCommandList()->IASetVertexBuffers(0, 1, &view);
        core->getCommandList()->DrawInstanced(6, n, 0, 0);   // 6 vertices per particle
    }
};