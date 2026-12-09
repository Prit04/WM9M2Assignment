#pragma once
#include "Math.h"
#include "Shader.h"
#include <string>

class Lighting
{
public:
	Vec3 sunDirection = Vec3(-0.5f, -0.8f, -0.3f);  // direction the light travelled from, normalized
    Vec3 sunColour = Vec3(3.0f, 2.85f, 2.6f);       // > 1 because the diffuse BRDF divides by PI
    Vec3 ambient = Vec3(0.25f, 0.28f, 0.35f);       // fake sky bounce light, slightly blue
    float normalMapping = 1.0f;                     // 1 = on, 0 = off

    void apply(ShaderManager* shaders, const std::string& shaderName)
    {
        shaders->updateConstantPS(shaderName, "lightBuffer", "sunDirection", &sunDirection);
        shaders->updateConstantPS(shaderName, "lightBuffer", "sunColour", &sunColour);
        shaders->updateConstantPS(shaderName, "lightBuffer", "ambient", &ambient);
        shaders->updateConstantPS(shaderName, "lightBuffer", "normalMapping", &normalMapping);
    }
};

inline Lighting& sceneLighting()
{
    static Lighting lighting;
    return lighting;
}