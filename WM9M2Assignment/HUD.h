// ============================================================================
// HUD.h - 2D screen overlay (crosshair, bars, text, menus, damage flash)
// Everything on the HUD is a coloured rectangle given in PIXELS (origin top-left).
// Each frame: begin() clears the list, rect()/bar()/drawText() add to it, and
// draw() sends the whole list to the GPU as ONE instanced draw call
// (6 vertices per quad x N instances; the vertex shader builds each quad from SV_VertexID).
// ============================================================================
#pragma once
#include "Core.h"
#include "Shader.h"
#include "PSOManager.h"
#include <vector>

#define HUD_SHADER "Hud"
#define HUD_PSO    "HudPSO"   // alpha blending on, depth test off (always drawn on top)

// One rectangle = one instance. The layout must match the input layout below and HudVS.hlsl.
struct HudRect
{
    float x0, y0, x1, y1;   // corners in pixels (top-left, bottom-right)
    float colour[4];        // RGBA, A used for transparency
};

class HUD
{
public:
    static const int MAX_RECTS = 4096;   // fixed buffer size; extra rects are ignored
    std::vector<HudRect> rects;          // this frame's rectangles (CPU side)

    // Two upload buffers used alternately, so the CPU never overwrites the data
    // the GPU may still be reading from the previous frame
    ID3D12Resource* buffers[2] = { NULL, NULL };
    HudRect* mapped[2] = { NULL, NULL };  // persistently mapped CPU pointers
    int current = 0;

    // Input layout: there is no vertex buffer, just per-instance data in slot 0
    // (instance step rate 1 = advance once per rectangle)
    static const D3D12_INPUT_LAYOUT_DESC& getLayout()
    {
        static const D3D12_INPUT_ELEMENT_DESC elements[] = {
            { "HUDRECT",   0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0,  D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
            { "HUDCOLOUR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
        };
        static const D3D12_INPUT_LAYOUT_DESC desc = { elements, 2 };
        return desc;
    }

    // Create the two upload-heap buffers and map them once (they stay mapped for the program's life)
    void init(Core* core)
    {
        D3D12_HEAP_PROPERTIES heap = {};
        heap.Type = D3D12_HEAP_TYPE_UPLOAD;   // CPU-writable, GPU-readable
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
            D3D12_RANGE noRead = { 0, 0 };   // we never read this memory back on the CPU
            buffers[i]->Map(0, &noRead, (void**)&mapped[i]);
        }
    }

    // Start a new frame's HUD
    void begin()
    {
        rects.clear();
    }

    // Add a rectangle: top-left (x, y), size w x h in pixels, colour RGBA
    void rect(float x, float y, float w, float h, float r, float g, float b, float a)
    {
        if ((int)rects.size() >= MAX_RECTS) return;
        HudRect hr = { x, y, x + w, y + h,{ r, g, b, a } };
        rects.push_back(hr);
    }

    // Progress bar (health, ammo, T-Rex health): dark border, then a fill
    // whose width is the fraction (clamped to 0..1)
    void bar(float x, float y, float w, float h, float fraction, float r, float g, float b)
    {
        if (fraction < 0.0f) fraction = 0.0f;
        if (fraction > 1.0f) fraction = 1.0f;
        rect(x - 2.0f, y - 2.0f, w + 4.0f, h + 4.0f, 0.0f, 0.0f, 0.0f, 0.5f);   // border/background
        rect(x, y, w * fraction, h, r, g, b, 0.9f);                              // fill
    }

    // Upload this frame's rectangles and draw them all in one call.
    // Called last in the frame so the HUD sits on top of everything.
    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, float screenW, float screenH)
    {
        if (rects.empty()) return;
        current = 1 - current;   // swap to the buffer not used last frame
        int n = (int)rects.size();
        memcpy(mapped[current], rects.data(), n * sizeof(HudRect));

        D3D12_VERTEX_BUFFER_VIEW view = {};
        view.BufferLocation = buffers[current]->GetGPUVirtualAddress();
        view.StrideInBytes = sizeof(HudRect);
        view.SizeInBytes = n * sizeof(HudRect);

        // The vertex shader needs the screen size to convert pixels to NDC (-1..1)
        float screenSize[2] = { screenW, screenH };
        shaders->updateConstantVS(HUD_SHADER, "hudBuffer", "screenSize", screenSize);
        shaders->apply(core, HUD_SHADER);
        psos->bind(core, HUD_PSO);
        core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        core->getCommandList()->IASetVertexBuffers(0, 1, &view);
        core->getCommandList()->DrawInstanced(6, n, 0, 0);   // 6 vertices (2 triangles) per rectangle
    }
};