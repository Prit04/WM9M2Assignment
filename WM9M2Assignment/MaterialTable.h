// ============================================================================
// MaterialTable.h - builds a material's descriptor table (albedo + normal map)
// The root signature has ONE descriptor table (t0-t7) for pixel-shader textures.
// A table is a range of consecutive slots in the SRV heap, so to give a shader
// t0 = albedo and t1 = normal map in a single bind, the two views must sit next
// to each other in the heap. createMaterialTable() makes that adjacent pair
// and returns the index of the first one; binding that index binds both.
// ============================================================================
#pragma once
#include "Core.h"
#include "Texture.h"
#include <string>
#include <vector>

// Fallback normal map for meshes that don't have one: every texel is (128,128,255),
// which unpacks to (0,0,1) = "straight out of the surface", so lighting is unchanged.
// Created once and reused (stored in the texture manager under a reserved name).
inline Texture* getFlatNormalTexture(Core* core, TextureManager* textures)
{
    const std::string name = "__flatNormal";
    if (textures->textures.find(name) == textures->textures.end())
    {
        const int N = 64;
        std::vector<unsigned char> img(N * N * 4);
        for (int i = 0; i < N * N; i++)
        {
            img[i * 4 + 0] = 128;   // x = 0
            img[i * 4 + 1] = 128;   // y = 0
            img[i * 4 + 2] = 255;   // z = 1
            img[i * 4 + 3] = 255;
        }
        textures->add(core, name, N, N, img.data(), false);   // false = linear (UNORM), not sRGB
    }
    return textures->textures[name];
}

// Look up a loaded texture, or return the "missing" placeholder texture
inline Texture* findTexture(TextureManager* textures, const std::string& name)
{
    auto it = textures->textures.find(name);
    if (it != textures->textures.end())
    {
        return it->second;
    }
    return textures->missing;
}

// Create the two adjacent SRVs [albedo, normal] and return the heap index of the first.
// This index is what StaticMesh stores per sub-mesh and passes to updateTexturePS("tex", ...).
inline int createMaterialTable(Core* core, TextureManager* textures,
    const std::string& albedoFile, const std::string& normalFile)
{
    // Albedo is colour data, so it's loaded as sRGB: the GPU converts it to linear when sampled
    textures->load(core, albedoFile, true);
    Texture* albedo = findTexture(textures, albedoFile);

    // Normal maps are DATA (directions), not colours, so they must stay linear (UNORM);
    // treating them as sRGB would bend every normal
    Texture* normals = NULL;
    if (!normalFile.empty() && TextureManager::fileExists(normalFile))
    {
        textures->load(core, normalFile, false);
        normals = findTexture(textures, normalFile);
    }
    else
    {
        normals = getFlatNormalTexture(core, textures);
    }

    // Write the two views into the next two free heap slots, so they are consecutive
    Texture* table[2] = { albedo, normals };
    int first = -1;
    for (int i = 0; i < 2; i++)
    {
        D3D12_CPU_DESCRIPTOR_HANDLE handle = core->srvHeap.getNextCPUHandle();
        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.Format = table[i]->format;
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = 1;   // no mipmaps
        core->device->CreateShaderResourceView(table[i]->tex, &srvDesc, handle);
        if (i == 0)
        {
            first = core->srvHeap.used - 1;   // index of the albedo view = start of the table
        }
    }
    return first;
}