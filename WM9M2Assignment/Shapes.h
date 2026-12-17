#pragma once
#include "Core.h"
#include "Mesh.h"
#include "Shader.h"
#include "PSOManager.h"
#include "ShapeGeometry.h"
#include <string>

#define STATIC_SHADER   "StaticModelUntextured"     
#define STATIC_PSO      "StaticModelUntexturedPSO"
#define TEXTURED_SHADER "StaticModelTextured"       
#define TEXTURED_PSO    "StaticModelTexturedPSO"

inline void drawStatic(Core* core, PSOManager* psos, ShaderManager* shaders, Mesh& mesh,
                       const std::string& shaderName, const std::string& psoName)
{
    shaders->apply(core, shaderName);
    psos->bind(core, psoName);
    mesh.draw(core);
}

class Plane
{
public:
    Mesh mesh;
    void init(Core* core, float halfSize = 15.0f, float uvRepeat = 1.0f)
    {
        std::vector<STATIC_VERTEX> vertices;
        std::vector<unsigned int> indices;
        buildPlane(vertices, indices, halfSize, uvRepeat);
        mesh.init(core, vertices, indices);
    }
    void draw(Core* core, PSOManager* psos, ShaderManager* shaders,
              const std::string& shaderName = TEXTURED_SHADER, const std::string& psoName = TEXTURED_PSO)
    {
        drawStatic(core, psos, shaders, mesh, shaderName, psoName);
    }
};

class Cube
{
public:
    Mesh mesh;
    void init(Core* core)
    {
        std::vector<STATIC_VERTEX> vertices;
        std::vector<unsigned int> indices;
        buildCube(vertices, indices);
        mesh.init(core, vertices, indices);
    }
    void draw(Core* core, PSOManager* psos, ShaderManager* shaders,
              const std::string& shaderName = TEXTURED_SHADER, const std::string& psoName = TEXTURED_PSO)
    {
        drawStatic(core, psos, shaders, mesh, shaderName, psoName);
    }
};

class Sphere
{
public:
    Mesh mesh;
    void init(Core* core, int rings, int segments, float radius)
    {
        std::vector<STATIC_VERTEX> vertices;
        std::vector<unsigned int> indices;
        buildSphere(vertices, indices, rings, segments, radius);
        mesh.init(core, vertices, indices);
    }
    void draw(Core* core, PSOManager* psos, ShaderManager* shaders,
              const std::string& shaderName = TEXTURED_SHADER, const std::string& psoName = TEXTURED_PSO)
    {
        drawStatic(core, psos, shaders, mesh, shaderName, psoName);
    }
};
