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
    std::vector<Matrix> worlds;     
    float sway = 0.0f; // wind sway at the top
    ID3D12Resource* instanceBuffer = NULL;
    D3D12_VERTEX_BUFFER_VIEW instanceView = {};

    void build(Core* core)
    {
        if (worlds.empty()) return;
        unsigned int size = (unsigned int)(worlds.size() * sizeof(Matrix));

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
        core->uploadResource(instanceBuffer, &worlds[0], size, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

        instanceView.BufferLocation = instanceBuffer->GetGPUVirtualAddress();
        instanceView.StrideInBytes = sizeof(Matrix);
        instanceView.SizeInBytes = size;
    }

    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
        Matrix& vp, float time)
    {
        if (!instanceBuffer || !model) return;
        float swayHeight = model->maxHeight;
        shaders->updateConstantVS(INSTANCED_SHADER, "instancedMeshBuffer", "VP", &vp);
        shaders->updateConstantVS(INSTANCED_SHADER, "instancedMeshBuffer", "time", &time);
        shaders->updateConstantVS(INSTANCED_SHADER, "instancedMeshBuffer", "swayStrength", &sway);
        shaders->updateConstantVS(INSTANCED_SHADER, "instancedMeshBuffer", "swayHeight", &swayHeight);
        sceneLighting().apply(shaders, INSTANCED_SHADER);
        shaders->apply(core, INSTANCED_SHADER);
        psos->bind(core, INSTANCED_PSO);
        for (int i = 0; i < model->meshes.size(); i++)
        {
            shaders->updateTexturePS(core, INSTANCED_SHADER, "tex", textures->find(model->textureFilenames[i]));
            model->meshes[i]->drawInstanced(core, instanceView, (int)worlds.size());
        }
    }
};