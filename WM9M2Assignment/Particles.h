#pragma once
#include "Core.h"
#include "Shader.h"
#include "PSOManager.h"
#include "Math.h"
#include <cmath>
#include <vector>

#define PARTICLE_SHADER "Particles"
#define PARTICLE_PSO    "ParticlePSO"

struct ParticleInstance
{
    Vec3 position;
    float size;
    float colour[4];
};

struct Particle
{
    Vec3 position;
    Vec3 velocity;
    float life;
    float maxLife;
    float startSize;
    float endSize;
    float r, g, b;
    float gravity;
    float drag;
};

class ParticleSystem
{
public:
    static const int MAX_PARTICLES = 2048;
    std::vector<Particle> particles;

    ID3D12Resource* buffers[2] = { NULL, NULL };
    ParticleInstance* mapped[2] = { NULL, NULL };
    int current = 0;
    unsigned int seed = 99u;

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

    float rnd()
    {
        seed = seed * 1664525u + 1013904223u;
        return (seed >> 8) / 16777216.0f;
    }

    Vec3 randomDirection()
    {
        float z = rnd() * 2.0f - 1.0f;
        float a = rnd() * 2.0f * (float)M_PI;
        float r = sqrtf(1.0f - z * z);
        return Vec3(r * cosf(a), r * sinf(a), z);
    }

    void emit(const Vec3& position, const Vec3& velocity, float life, float startSize, float endSize,
        float r, float g, float b, float gravity, float drag)
    {
        if (particles.size() >= MAX_PARTICLES) return;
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

    void impact(const Vec3& point, const Vec3& normal, float r, float g, float b)
    {
        Vec3 start = point + normal * 0.05f;
        for (int i = 0; i < 16; i++)
        {
            Vec3 d = randomDirection();
            if (d.x * normal.x + d.y * normal.y + d.z * normal.z < 0.0f) d = d * -1.0f;
            float speed = 2.0f + rnd() * 5.0f;
            emit(start, d * speed, 0.3f + rnd() * 0.4f, 0.12f, 0.02f, r, g, b, 9.8f, 1.5f);
        }
        emit(start, Vec3(0.0f, 0.0f, 0.0f), 0.08f, 0.6f, 0.2f, r, g, b, 0.0f, 0.0f);
    }

    void muzzleFlash(const Vec3& point, const Vec3& dir)
    {
        emit(point, dir * 1.0f, 0.05f, 0.35f, 0.15f, 1.0f, 0.75f, 0.35f, 0.0f, 0.0f);
        for (int i = 0; i < 4; i++)
        {
            Vec3 v = dir * (6.0f + rnd() * 4.0f) + randomDirection() * 1.5f;
            emit(point, v, 0.08f + rnd() * 0.05f, 0.06f, 0.01f, 1.0f, 0.8f, 0.4f, 0.0f, 2.0f);
        }
    }

    void update(float dt)
    {
        for (int i = 0; i < (int)particles.size(); )
        {
            Particle& p = particles[i];
            p.life -= dt;
            if (p.life <= 0.0f)
            {
                particles[i] = particles.back();
                particles.pop_back();
                continue;
            }
            p.velocity.y -= p.gravity * dt;
            float keep = 1.0f - p.drag * dt;
            if (keep < 0.0f) keep = 0.0f;
            p.velocity = p.velocity * keep;
            p.position += p.velocity * dt;
            i++;
        }
    }

    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, Matrix& vp,
        Vec3 cameraRight, Vec3 cameraUp)
    {
        if (particles.empty()) return;
        current = 1 - current;
        int n = (int)particles.size();

        for (int i = 0; i < n; i++)
        {
            Particle& p = particles[i];
            float t = p.life / p.maxLife;
            ParticleInstance& inst = mapped[current][i];
            inst.position = p.position;
            inst.size = p.endSize + (p.startSize - p.endSize) * t;
            inst.colour[0] = p.r;
            inst.colour[1] = p.g;
            inst.colour[2] = p.b;
            inst.colour[3] = t;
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
        core->getCommandList()->DrawInstanced(6, n, 0, 0);
    }
};