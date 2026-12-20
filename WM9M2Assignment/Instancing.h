// ============================================================================
// Instancing.h - draws many copies of one static mesh in a single draw call
// A group = one model + a list of world matrices (one per copy). The matrices are
// uploaded once at load time to a GPU buffer, which is bound as a second vertex
// buffer (slot 1, PER_INSTANCE_DATA) next to the mesh's own vertex buffer.
// The GPU then repeats the mesh once per matrix: 1200 grass clumps cost one
// draw call per sub-mesh instead of 1200.
// ============================================================================
#pragma once
#include "Core.h"
#include "StaticMesh.h"
#include <vector>

#define INSTANCED_SHADER "Instanced"
#define INSTANCED_PSO    "InstancedPSO"

class InstanceGroup
{
public:
    StaticMesh* model = NULL;
    std::vector<Matrix> worlds;          // one world matrix per copy (filled by Level.h)
    float sway = 0.0f;                   // wind sway amount at the top (0 = rigid)
    ID3D12Resource* instanceBuffer = NULL;
    D3D12_VERTEX_BUFFER_VIEW instanceView = {};

    // Upload the matrices to the GPU. Called once after the level is loaded.
    // Note: calling it again would leak the old buffer (it is only called once).
    void build(Core* core)
    {
        if (worlds.empty()) return;
        unsigned int size = (unsigned int)(worlds.size() * sizeof(Matrix));

        // DEFAULT heap = GPU-only memory, the fastest for the GPU to read.
        // The data never changes, so it's copied in once through an upload buffer.
        D3D12_HEAP_PROPERTIES heapprops = {};
        heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
        heapprops.CreationNodeMask = 1;
        heapprops.VisibleNodeMask = 1;

        D3D12_RESOURCE_DESC desc = {};
        desc.Width = size;
        desc.Height = 1;
        desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        desc.DepthOrArraySize = 1;
        desc.MipLevels = 1;
        desc.SampleDesc.Count = 1;
        desc.SampleDesc.Quality = 0;
        desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
        core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &desc,
            D3D12_RESOURCE_STATE_COMMON, NULL, IID_PPV_ARGS(&instanceBuffer));

        // Copy the matrices in, then transition the buffer so it can be read as vertex data
        core->uploadResource(instanceBuffer, &worlds[0], size, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

        // Each instance steps forward one Matrix (64 bytes = the WORLD0..WORLD3 rows in the shader)
        instanceView.BufferLocation = instanceBuffer->GetGPUVirtualAddress();
        instanceView.StrideInBytes = sizeof(Matrix);
        instanceView.SizeInBytes = size;
    }

    // Draw every copy: one DrawInstanced call per sub-mesh of the model
    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
        Matrix& vp, float time)
    {
        if (!instanceBuffer || !model) return;

        // The sway reaches full strength at the model's top, so tall trees and short grass both bend from the base
        float swayHeight = model->maxHeight;

        // Constant buffer values must be set before every apply (ring-buffer constant buffers)
        shaders->updateConstantVS(INSTANCED_SHADER, "instancedMeshBuffer", "VP", &vp);
        shaders->updateConstantVS(INSTANCED_SHADER, "instancedMeshBuffer", "time", &time);
        shaders->updateConstantVS(INSTANCED_SHADER, "instancedMeshBuffer", "swayStrength", &sway);
        shaders->updateConstantVS(INSTANCED_SHADER, "instancedMeshBuffer", "swayHeight", &swayHeight);
        sceneLighting().apply(shaders, INSTANCED_SHADER);   // sun direction and colours for the pixel shader
        shaders->apply(core, INSTANCED_SHADER);
        psos->bind(core, INSTANCED_PSO);

        for (int i = 0; i < (int)model->meshes.size(); i++)
        {
            // Bind this sub-mesh's material (albedo + normal map table), then draw all copies of it
            shaders->updateTexturePS(core, INSTANCED_SHADER, "tex", model->materialTables[i]);
            model->meshes[i]->drawInstanced(core, instanceView, (int)worlds.size());
        }
    }
};