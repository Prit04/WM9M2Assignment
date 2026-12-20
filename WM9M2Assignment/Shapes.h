// ============================================================================
// Shapes.h - GPU versions of the simple shapes (Plane, Cube, Sphere)
// Each class builds its vertices with ShapeGeometry.h and uploads them once as a Mesh.
// Also defines the names of the two basic static-mesh shaders and PSOs.
// ============================================================================
#pragma once
#include "Core.h"
#include "Mesh.h"
#include "Shader.h"
#include "PSOManager.h"
#include "ShapeGeometry.h"
#include <string>

#define STATIC_SHADER   "StaticModelUntextured"     // StaticVS + NormalPS: debug boxes coloured by normal
#define STATIC_PSO      "StaticModelUntexturedPSO"
#define TEXTURED_SHADER "StaticModelTextured"       // StaticVS + LitPS: ground and single static objects
#define TEXTURED_PSO    "StaticModelTexturedPSO"

// Shared draw path. The caller must already have set the shader's constants
// (W, VP, and the texture table if lit) before calling this.
inline void drawStatic(Core* core, PSOManager* psos, ShaderManager* shaders, Mesh& mesh,
	const std::string& shaderName, const std::string& psoName)
{
	shaders->apply(core, shaderName);
	psos->bind(core, psoName);
	mesh.draw(core);
}

// Ground plane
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

// Unit cube; scaled to each collider's size to visualise collision boxes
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

// Sphere; used as the sky dome (drawn with the sky shaders, seen from the inside)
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