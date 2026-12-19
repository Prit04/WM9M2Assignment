#pragma once
#include "Core.h"
#include "Shader.h"
#include "PSOManager.h"
#include <vector>

#define HUD_SHADER "Hud"
#define HUD_PSO    "HudPSO"

struct HudRect
{
    float x0, y0, x1, y1;   // pixels
    float colour[4];
};

class HUD
{
public:
    static const int MAX_RECTS = 4096;
    std::vector<HudRect> rects;
    ID3D12Resource* buffers[2] = { NULL, NULL };
    HudRect* mapped[2] = { NULL, NULL };
    int current = 0;
    static const D3D12_INPUT_LAYOUT_DESC& getLayout()
    {
        static const D3D12_INPUT_ELEMENT_DESC elements[] = {
            { "HUDRECT",   0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0,  D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
            { "HUDCOLOUR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
        };
        static const D3D12_INPUT_LAYOUT_DESC desc = { elements, 2 };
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
        desc.Width = MAX_RECTS * sizeof(HudRect);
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

    void begin()
    {
        rects.clear();
    }

    void rect(float x, float y, float w, float h, float r, float g, float b, float a)
    {
        if (rects.size() >= MAX_RECTS) return;
        HudRect hr = { x, y, x + w, y + h,{ r, g, b, a } };
        rects.push_back(hr);
    }

    void bar(float x, float y, float w, float h, float fraction, float r, float g, float b)
    {
        if (fraction < 0.0f) fraction = 0.0f;
        if (fraction > 1.0f) fraction = 1.0f;
        rect(x - 2.0f, y - 2.0f, w + 4.0f, h + 4.0f, 0.0f, 0.0f, 0.0f, 0.5f);   // border/background
        rect(x, y, w * fraction, h, r, g, b, 0.9f);
    }

    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, float screenW, float screenH)
    {
        if (rects.empty()) return;
        current = 1 - current;
        int n = (int)rects.size();
        memcpy(mapped[current], rects.data(), n * sizeof(HudRect));

        D3D12_VERTEX_BUFFER_VIEW view = {};
        view.BufferLocation = buffers[current]->GetGPUVirtualAddress();
        view.StrideInBytes = sizeof(HudRect);
        view.SizeInBytes = n * sizeof(HudRect);

        float screenSize[2] = { screenW, screenH };
        shaders->updateConstantVS(HUD_SHADER, "hudBuffer", "screenSize", screenSize);
        shaders->apply(core, HUD_SHADER);
        psos->bind(core, HUD_PSO);
        core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        core->getCommandList()->IASetVertexBuffers(0, 1, &view);
        core->getCommandList()->DrawInstanced(6, n, 0, 0);
    }
};