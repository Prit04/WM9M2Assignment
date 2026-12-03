#pragma once
#include "Core.h"
#include <d3d12shader.h>   
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>


struct ConstantBufferVariable
{
    unsigned int offset; 
    unsigned int size;     
};

class ConstantBuffer
{
public:
    std::string name;
    std::map<std::string, ConstantBufferVariable> constantBufferData;

    ID3D12Resource* constantBuffer = NULL;
    unsigned char* buffer = NULL;      
    unsigned int cbSizeInBytes = 0;     
    unsigned int maxDrawCalls = 0;
    unsigned int offsetIndex = 0;      

    void init(Core* core, unsigned int sizeInBytes, unsigned int _maxDrawCalls = 1024)
    {
        maxDrawCalls = _maxDrawCalls;   
        cbSizeInBytes = (sizeInBytes + 255) & ~255;
        unsigned int cbSizeInBytesAligned = cbSizeInBytes * maxDrawCalls;
        offsetIndex = 0;

        D3D12_HEAP_PROPERTIES heapprops = {};
        heapprops.Type = D3D12_HEAP_TYPE_UPLOAD;
        heapprops.CreationNodeMask = 1;
        heapprops.VisibleNodeMask = 1;

        D3D12_RESOURCE_DESC cbDesc = {};
        cbDesc.Width = cbSizeInBytesAligned;
        cbDesc.Height = 1;
        cbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
        cbDesc.DepthOrArraySize = 1;
        cbDesc.MipLevels = 1;
        cbDesc.SampleDesc.Count = 1;
        cbDesc.SampleDesc.Quality = 0;
        cbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

        core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &cbDesc,
            D3D12_RESOURCE_STATE_GENERIC_READ, NULL, IID_PPV_ARGS(&constantBuffer));
        constantBuffer->Map(0, NULL, (void**)&buffer);
    }

    void update(const std::string& variableName, const void* data)
    {
        auto it = constantBufferData.find(variableName);
        if (it == constantBufferData.end())
        {
            OutputDebugStringA(("cbuffer '" + name + "' has no variable '" + variableName + "'\n").c_str());
            return;
        }
        unsigned int offset = offsetIndex * cbSizeInBytes;
        memcpy(&buffer[offset + it->second.offset], data, it->second.size);
    }

    D3D12_GPU_VIRTUAL_ADDRESS getGPUAddress() const
    {
        return constantBuffer->GetGPUVirtualAddress() + (offsetIndex * cbSizeInBytes);
    }

    void next()
    {
        offsetIndex++;
        if (offsetIndex >= maxDrawCalls)
        {
            offsetIndex = 0;
        }
    }

    void free()
    {
        if (constantBuffer)
        {
            constantBuffer->Unmap(0, NULL);
            constantBuffer->Release();
            constantBuffer = NULL;
        }
    }
};

class Shader
{
public:
    ID3DBlob* vs = NULL;
    ID3DBlob* ps = NULL;
    std::vector<ConstantBuffer> vsConstantBuffers;
    std::vector<ConstantBuffer> psConstantBuffers;
    std::map<std::string, int> textureBindPoints;   

    static std::string readFile(const std::string& filename)
    {
        std::ifstream file(filename);
        std::stringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }

    static ID3DBlob* compile(const std::string& filename, const char* entryPoint, const char* target)
    {
        std::string source = readFile(filename);
        if (source.empty())
        {
            std::string msg = "Could not open shader file: " + filename +
                "\nCheck it's in the project folder.";
            MessageBoxA(NULL, msg.c_str(), "Shader error", MB_OK);
            return NULL;
        }
        ID3DBlob* shader = NULL;
        ID3DBlob* status = NULL;
        HRESULT hr = D3DCompile(source.c_str(), source.size(), filename.c_str(), NULL, NULL,
                                entryPoint, target, 0, 0, &shader, &status);
        if (FAILED(hr))
        {
            if (status)
            {
                OutputDebugStringA((char*)status->GetBufferPointer());
                MessageBoxA(NULL, (char*)status->GetBufferPointer(), "Shader compile error", MB_OK);
            }
            shader = NULL;
        }
        if (status) status->Release();
        return shader;
    }

    static void reflectConstantBuffers(Core* core, ID3DBlob* shader, std::vector<ConstantBuffer>& buffers)
    {
        ID3D12ShaderReflection* reflection = NULL;
        D3DReflect(shader->GetBufferPointer(), shader->GetBufferSize(), IID_PPV_ARGS(&reflection));
        D3D12_SHADER_DESC desc;
        reflection->GetDesc(&desc);

        for (UINT i = 0; i < desc.ConstantBuffers; i++)
        {
            ConstantBuffer buffer;
            ID3D12ShaderReflectionConstantBuffer* constantBuffer = reflection->GetConstantBufferByIndex(i);
            D3D12_SHADER_BUFFER_DESC cbDesc;
            constantBuffer->GetDesc(&cbDesc);
            buffer.name = cbDesc.Name;

            for (UINT j = 0; j < cbDesc.Variables; j++)   
            {
                ID3D12ShaderReflectionVariable* var = constantBuffer->GetVariableByIndex(j);
                D3D12_SHADER_VARIABLE_DESC vDesc;
                var->GetDesc(&vDesc);
                ConstantBufferVariable bufferVariable;
                bufferVariable.offset = vDesc.StartOffset;
                bufferVariable.size = vDesc.Size;
                buffer.constantBufferData.insert({ vDesc.Name, bufferVariable });
            }
            buffer.init(core, cbDesc.Size);   
            buffers.push_back(buffer);
        }
        reflection->Release();
    }

    static void reflectTextures(ID3DBlob* shader, std::map<std::string, int>& bindPoints)
    {
        ID3D12ShaderReflection* reflection = NULL;
        D3DReflect(shader->GetBufferPointer(), shader->GetBufferSize(), IID_PPV_ARGS(&reflection));
        D3D12_SHADER_DESC desc;
        reflection->GetDesc(&desc);
        for (UINT i = 0; i < desc.BoundResources; i++)
        {
            D3D12_SHADER_INPUT_BIND_DESC bindDesc;
            reflection->GetResourceBindingDesc(i, &bindDesc);
            if (bindDesc.Type == D3D_SIT_TEXTURE)
            {
                bindPoints.insert({ bindDesc.Name, (int)bindDesc.BindPoint });
            }
        }
        reflection->Release();
    }

    bool init(Core* core, const std::string& vsFilename, const std::string& psFilename)
    {
        vs = compile(vsFilename, "VS", "vs_5_0");
        ps = compile(psFilename, "PS", "ps_5_0");
        if (!vs || !ps)
        {
            return false;
        }
        reflectConstantBuffers(core, vs, vsConstantBuffers);
        reflectConstantBuffers(core, ps, psConstantBuffers);
        reflectTextures(ps, textureBindPoints);
        return true;
    }

    void updateTexturePS(Core* core, const std::string& name, int heapOffset)
    {
        auto it = textureBindPoints.find(name);
        if (it == textureBindPoints.end())
        {
            OutputDebugStringA(("No texture named '" + name + "' in this pixel shader\n").c_str());
            return;
        }
        UINT bindPoint = (UINT)it->second;
        D3D12_GPU_DESCRIPTOR_HANDLE handle = core->srvHeap.gpuHandle;
        handle.ptr = handle.ptr + (UINT64)(heapOffset - (int)bindPoint) * (UINT64)core->srvHeap.incrementSize;
        core->getCommandList()->SetGraphicsRootDescriptorTable(2, handle);
    }

    void updateConstant(std::vector<ConstantBuffer>& buffers, const std::string& bufferName,
                        const std::string& variableName, const void* data)
    {
        for (int i = 0; i < buffers.size(); i++)
        {
            if (buffers[i].name == bufferName)
            {
                buffers[i].update(variableName, data);
                return;
            }
        }
        OutputDebugStringA(("No cbuffer named '" + bufferName + "' in this shader\n").c_str());
    }

    void updateConstantVS(const std::string& bufferName, const std::string& variableName, const void* data)
    {
        updateConstant(vsConstantBuffers, bufferName, variableName, data);
    }

    void updateConstantPS(const std::string& bufferName, const std::string& variableName, const void* data)
    {
        updateConstant(psConstantBuffers, bufferName, variableName, data);
    }

    void apply(Core* core)
    {
        for (int i = 0; i < vsConstantBuffers.size(); i++)
        {
            core->getCommandList()->SetGraphicsRootConstantBufferView(0, vsConstantBuffers[i].getGPUAddress());
            vsConstantBuffers[i].next();
        }
        for (int i = 0; i < psConstantBuffers.size(); i++)
        {
            core->getCommandList()->SetGraphicsRootConstantBufferView(1, psConstantBuffers[i].getGPUAddress());
            psConstantBuffers[i].next();
        }
    }

    void free()
    {
        for (auto& cb : vsConstantBuffers) cb.free();
        for (auto& cb : psConstantBuffers) cb.free();
        vsConstantBuffers.clear();
        psConstantBuffers.clear();
        if (vs) { vs->Release(); vs = NULL; }
        if (ps) { ps->Release(); ps = NULL; }
    }
};

class ShaderManager
{
public:
    std::map<std::string, Shader> shaders;

    bool load(Core* core, const std::string& name, const std::string& vsFilename,
              const std::string& psFilename)
    {
        if (shaders.find(name) != shaders.end())
        {
            return true;  
        }
        Shader shader;
        if (!shader.init(core, vsFilename, psFilename))
        {
            shader.free();
            return false;
        }
        shaders.insert({ name, shader });
        return true;
    }

    Shader* find(const std::string& name)
    {
        auto it = shaders.find(name);
        if (it == shaders.end())
        {
            OutputDebugStringA(("No shader named '" + name + "'\n").c_str());
            return NULL;
        }
        return &it->second;
    }

    void updateConstantVS(const std::string& shaderName, const std::string& bufferName,
                          const std::string& variableName, const void* data)
    {
        Shader* shader = find(shaderName);
        if (shader) shader->updateConstantVS(bufferName, variableName, data);
    }

    void updateConstantPS(const std::string& shaderName, const std::string& bufferName,
                          const std::string& variableName, const void* data)
    {
        Shader* shader = find(shaderName);
        if (shader) shader->updateConstantPS(bufferName, variableName, data);
    }

    void apply(Core* core, const std::string& shaderName)
    {
        Shader* shader = find(shaderName);
        if (shader) shader->apply(core);
    }

    void updateTexturePS(Core* core, const std::string& shaderName, const std::string& textureName,
                         int heapOffset)
    {
        Shader* shader = find(shaderName);
        if (shader) shader->updateTexturePS(core, textureName, heapOffset);
    }

    ~ShaderManager()
    {
        for (auto& s : shaders)
        {
            s.second.free();
        }
    }
};
