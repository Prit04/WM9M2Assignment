// ============================================================================
// AnimatedModel.h - a skinned (animated) model loaded from a GEM file
// Holds the meshes, materials, skeleton and animation clips. Several characters
// can share one AnimatedModel; each has its own AnimationInstance for playback.
// Based on the loading code from the Animation lecture.
// ============================================================================
#pragma once
#include "GEMLoader.h"
#include "Animation.h"
#include "Mesh.h"
#include "Shader.h"
#include "PSOManager.h"
#include "Texture.h"
#include "Lighting.h"
#include "MaterialTable.h"
#include "Collision.h"
#include <cstring>
#include <string>
#include <vector>

#define ANIMATED_SHADER "Animated"
#define ANIMATED_PSO    "AnimatedPSO"

class AnimatedModel
{
public:
	std::vector<Mesh*> meshes;                  // one mesh per material
	std::vector<std::string> textureFilenames;  // albedo texture of each mesh
	std::vector<int> materialTables;            // heap slot of [albedo, normal map] for each mesh
	Animation animation;                        // skeleton + all animation clips
	AABB bounds;                                // model-space size (bind pose), for collision and hit boxes

	bool load(Core* core, const std::string& filename, TextureManager* textures)
	{
		// GEMLoader exits the program on a missing file, so check first
		if (!TextureManager::fileExists(filename))
		{
			return false;
		}

		GEMLoader::GEMModelLoader loader;
		std::vector<GEMLoader::GEMMesh> gemmeshes;
		GEMLoader::GEMAnimation gemanimation;
		loader.load(filename, gemmeshes, gemanimation);

		// ---- Meshes: vertices (with bone IDs and weights) + materials ----
		for (int i = 0; i < (int)gemmeshes.size(); i++)
		{
			Mesh* mesh = new Mesh();
			std::vector<ANIMATED_VERTEX> vertices;
			for (int j = 0; j < (int)gemmeshes[i].verticesAnimated.size(); j++)
			{
				ANIMATED_VERTEX v;
				memcpy(&v, &gemmeshes[i].verticesAnimated[j], sizeof(ANIMATED_VERTEX));
				bounds.expand(v.pos);
				vertices.push_back(v);
			}
			std::string albedoFile = gemmeshes[i].material.find("albedo").getValue();
			std::string normalFile = gemmeshes[i].material.find("nh").getValue();   // normal (RGB) + height (A)
			textureFilenames.push_back(albedoFile);
			materialTables.push_back(createMaterialTable(core, textures, albedoFile, normalFile));
			mesh->init(core, vertices, gemmeshes[i].indices);
			meshes.push_back(mesh);
		}

		// ---- Skeleton: each bone's offset (inverse bind) matrix and parent ----
		for (int i = 0; i < (int)gemanimation.bones.size(); i++)
		{
			Bone bone;
			bone.name = gemanimation.bones[i].name;
			memcpy(&bone.offset, &gemanimation.bones[i].offset, 16 * sizeof(float));
			bone.parentIndex = gemanimation.bones[i].parentIndex;
			animation.skeleton.bones.push_back(bone);
		}
		memcpy(&animation.skeleton.globalInverse, &gemanimation.globalInverse, 16 * sizeof(float));

		// ---- Animation clips: for every frame, each bone's position, rotation and scale ----
		for (int i = 0; i < (int)gemanimation.animations.size(); i++)
		{
			std::string name = gemanimation.animations[i].name;
			AnimationSequence aseq;
			aseq.ticksPerSecond = gemanimation.animations[i].ticksPerSecond;
			for (int n = 0; n < (int)gemanimation.animations[i].frames.size(); n++)
			{
				AnimationFrame frame;
				for (int index = 0; index < (int)gemanimation.animations[i].frames[n].positions.size(); index++)
				{
					Vec3 p;
					Quaternion q;
					Vec3 s;
					memcpy(&p, &gemanimation.animations[i].frames[n].positions[index], sizeof(Vec3));
					frame.positions.push_back(p);
					memcpy(&q, &gemanimation.animations[i].frames[n].rotations[index], sizeof(Quaternion));
					frame.rotations.push_back(q);
					memcpy(&s, &gemanimation.animations[i].frames[n].scales[index], sizeof(Vec3));
					frame.scales.push_back(s);
				}
				aseq.frames.push_back(frame);
			}
			animation.animations.insert({ name, aseq });
		}
		return true;
	}

	// Draw one character: 'instance' holds that character's current bone matrices
	void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
		AnimationInstance* instance, Matrix& world, Matrix& vp)
	{
		shaders->updateConstantVS(ANIMATED_SHADER, "animatedMeshBuffer", "W", &world);
		shaders->updateConstantVS(ANIMATED_SHADER, "animatedMeshBuffer", "VP", &vp);
		shaders->updateConstantVS(ANIMATED_SHADER, "animatedMeshBuffer", "bones", instance->matrices);   // skinning palette
		sceneLighting().apply(shaders, ANIMATED_SHADER);   // sun + ambient (must be set before apply)
		shaders->apply(core, ANIMATED_SHADER);
		psos->bind(core, ANIMATED_PSO);
		for (int i = 0; i < (int)meshes.size(); i++)
		{
			shaders->updateTexturePS(core, ANIMATED_SHADER, "tex", materialTables[i]);   // albedo t0 + normal map t1
			meshes[i]->draw(core);
		}
	}

	// Owns its meshes. Note: copying an AnimatedModel would delete them twice,
	// which is why the Herd stores pointers to models instead of copies.
	~AnimatedModel()
	{
		for (int i = 0; i < (int)meshes.size(); i++)
		{
			delete meshes[i];
		}
	}
};