#pragma once
#include "Core.h"
#include "Texture.h"
#include <string>
#include <vector>

inline Texture* getFlatNormalTexture(Core* core, TextureManager* textures)
{
    const std::string name = "__flatNormal";
    if (textures->textures.find(name) == textures->textures.end())
    {
        const int N = 64;  
        std::vector<unsigned char> img(N * N * 4);
        for (int i = 0; i < N * N; i++)
        {
            img[i * 4 + 0] = 128;
            img[i * 4 + 1] = 128;
            img[i * 4 + 2] = 255;
            img[i * 4 + 3] = 255;
        }
        textures->add(core, name, N, N, img.data(), false);
    }
    return textures->textures[name];
}

inline Texture* findTexture(TextureManager* textures, const std::string& name)
{
    auto it = textures->textures.find(name);
    if (it != textures->textures.end())
    {
        return it->second;
    }
    return textures->missing;
}

inline int createMaterialTable(Core* core, TextureManager* textures,
    const std::string& albedoFile, const std::string& normalFile)
{
    textures->load(core, albedoFile, true);
    Texture* albedo = findTexture(textures, albedoFile);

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

    Texture* table[2] = { albedo, normals };
    int first = -1;
    for (int i = 0; i < 2; i++)
    {
        D3D12_CPU_DESCRIPTOR_HANDLE handle = core->srvHeap.getNextCPUHandle();
        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.Format = table[i]->format;
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = 1;
        core->device->CreateShaderResourceView(table[i]->tex, &srvDesc, handle);
        if (i == 0)
        {
            first = core->srvHeap.used - 1;
        }
    }
    return first;
}