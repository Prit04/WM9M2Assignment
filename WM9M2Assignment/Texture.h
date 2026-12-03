#pragma once
#include "Core.h"
#include "stb_image.h"     
#include <fstream>
#include <map>
#include <string>
#include <vector>

class Texture
{
public:
    ID3D12Resource* tex = NULL;
    int heapOffset = -1;
    int width = 0;
    int height = 0;
    DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;

    Texture() {}

    void init(Core* core, int _width, int _height, const unsigned char* rgba, bool srgb = true)
    {
        width = _width;
        height = _height;
        format = srgb ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;

        D3D12_HEAP_PROPERTIES heapDesc = {};
        heapDesc.Type = D3D12_HEAP_TYPE_DEFAULT;

        D3D12_RESOURCE_DESC textureDesc = {};
        textureDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
        textureDesc.Width = width;
        textureDesc.Height = height;
        textureDesc.DepthOrArraySize = 1;
        textureDesc.MipLevels = 1;
        textureDesc.Format = format;
        textureDesc.SampleDesc.Count = 1;
        textureDesc.SampleDesc.Quality = 0;
        textureDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;   
        textureDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

        core->device->CreateCommittedResource(&heapDesc, D3D12_HEAP_FLAG_NONE, &textureDesc,
            D3D12_RESOURCE_STATE_COPY_DEST, NULL, IID_PPV_ARGS(&tex));

        D3D12_RESOURCE_DESC desc = tex->GetDesc();
        unsigned long long size;
        D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint;
        core->device->GetCopyableFootprints(&desc, 0, 1, 0, &footprint, NULL, NULL, &size);
        unsigned int alignedWidth = ((width * 4) + 255) & ~255;
        core->uploadResource(tex, rgba, alignedWidth * height,
            D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, &footprint);

        D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();
        D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
        srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        srvDesc.Format = format;
        srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        srvDesc.Texture2D.MipLevels = 1;
        core->device->CreateShaderResourceView(tex, &srvDesc, srvHandle);

        heapOffset = core->srvHeap.used - 1;
    }

    bool load(Core* core, const std::string& filename, bool srgb = true)
    {
        int w = 0, h = 0, channels = 0;
        unsigned char* texels = stbi_load(filename.c_str(), &w, &h, &channels, 4);
        if (!texels)
        {
            return false;
        }
        init(core, w, h, texels, srgb);
        stbi_image_free(texels);
        return true;
    }
};

class TextureManager
{
public:
    std::map<std::string, Texture*> textures;
    Texture* missing = NULL;  

    static bool fileExists(const std::string& filename)
    {
        std::ifstream f(filename, std::ios::binary);
        return f.good();
    }

    void createMissingTexture(Core* core)
    {
        if (missing) return;
        const int N = 64;
        std::vector<unsigned char> img(N * N * 4);
        for (int y = 0; y < N; y++)
        {
            for (int x = 0; x < N; x++)
            {
                bool magenta = ((x / 2 + y / 2) % 2) == 0;
                int i = (y * N + x) * 4;
                img[i + 0] = magenta ? 255 : 0;
                img[i + 1] = 0;
                img[i + 2] = magenta ? 255 : 0;
                img[i + 3] = 255;
            }
        }
        missing = new Texture();
        missing->init(core, N, N, img.data(), true);
    }

    int load(Core* core, const std::string& filename, bool srgb = true)
    {
        auto it = textures.find(filename);
        if (it != textures.end())
        {
            return it->second->heapOffset;
        }
        Texture* texture = new Texture();
        if (!texture->load(core, filename, srgb))
        {
            delete texture;
            OutputDebugStringA(("Texture not found: " + filename + "\n").c_str());
            createMissingTexture(core);
            return missing->heapOffset;
        }
        textures.insert({ filename, texture });
        return texture->heapOffset;
    }

    int add(Core* core, const std::string& name, int width, int height,
            const unsigned char* rgba, bool srgb = true)
    {
        auto it = textures.find(name);
        if (it != textures.end())
        {
            return it->second->heapOffset;
        }
        Texture* texture = new Texture();
        texture->init(core, width, height, rgba, srgb);
        textures.insert({ name, texture });
        return texture->heapOffset;
    }

    int find(const std::string& name)
    {
        auto it = textures.find(name);
        if (it != textures.end())
        {
            return it->second->heapOffset;
        }
        return missing ? missing->heapOffset : 0;
    }

    ~TextureManager()
    {
        for (auto& t : textures)
        {
            delete t.second;
        }
        delete missing;
    }
};
