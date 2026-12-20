// ============================================================================
// Lighting.h - scene lighting values shared by every lit shader
// One directional "sun" light plus a constant ambient term.
// A single global instance (sceneLighting()) is updated once per frame in WinMain
// (the sun moves across the sky) and copied into each lit shader's "lightBuffer"
// constant buffer just before that shader is applied.
// ============================================================================
#pragma once
#include "Math.h"
#include "Shader.h"
#include <string>

class Lighting
{
public:
    // Direction the light TRAVELS (from the sun towards the ground), so it points downwards.
    // Starting value only: WinMain recalculates it every frame as the sun moves.
    // The pixel shaders normalise it, so it doesn't need to be unit length here.
    Vec3 sunDirection = Vec3(-0.5f, -0.8f, -0.3f);
    Vec3 sunColour = Vec3(3.0f, 2.85f, 2.6f);       // > 1 because the Lambert BRDF (albedo / PI) divides by PI; warm white
    Vec3 ambient = Vec3(0.25f, 0.28f, 0.35f);       // fake sky bounce light so shadowed sides aren't black, slightly blue
    float normalMapping = 1.0f;                     // 1 = use normal maps, 0 = vertex normals only (N key, used in the benchmark)

    // Copy the values into the named shader's pixel-shader constant buffer.
    // Must be called before shaders->apply() for that shader, every time it's used.
    void apply(ShaderManager* shaders, const std::string& shaderName)
    {
        shaders->updateConstantPS(shaderName, "lightBuffer", "sunDirection", &sunDirection);
        shaders->updateConstantPS(shaderName, "lightBuffer", "sunColour", &sunColour);
        shaders->updateConstantPS(shaderName, "lightBuffer", "ambient", &ambient);
        shaders->updateConstantPS(shaderName, "lightBuffer", "normalMapping", &normalMapping);
    }
};

// One shared Lighting object for the whole program.
// A function-local static is created the first time it's called, so every file
// that includes this header uses the same object (avoids a global defined in a header).
inline Lighting& sceneLighting()
{
    static Lighting lighting;
    return lighting;
}