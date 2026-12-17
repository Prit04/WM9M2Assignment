#pragma once
#include "GEMLoader.h"
#include "Animation.h"
#include "Mesh.h"
#include "Shader.h"
#include "PSOManager.h"
#include "Texture.h"
#include "Lighting.h"
#include "MaterialTable.h"
#include "collision.h"
#include <cstring>
#include <string>
#include <vector>

#define ANIMATED_SHADER "Animated"
#define ANIMATED_PSO    "AnimatedPSO"

class AnimatedModel
{
public:
    std::vector<Mesh*> meshes;
    std::vector<std::string> textureFilenames;
	std::vector<int> materialTables;
    Animation animation;
    AABB bounds;

    bool load(Core* core, const std::string& filename, TextureManager* textures)
    {
        if (!TextureManager::fileExists(filename))  
        {
            return false;
        }

        GEMLoader::GEMModelLoader loader;
        std::vector<GEMLoader::GEMMesh> gemmeshes;
        GEMLoader::GEMAnimation gemanimation;
        loader.load(filename, gemmeshes, gemanimation);

        for (int i = 0; i < gemmeshes.size(); i++)
        {
            Mesh* mesh = new Mesh();
            std::vector<ANIMATED_VERTEX> vertices;
            for (int j = 0; j < gemmeshes[i].verticesAnimated.size(); j++)
            {
                ANIMATED_VERTEX v;
                memcpy(&v, &gemmeshes[i].verticesAnimated[j], sizeof(ANIMATED_VERTEX));
                bounds.expand(v.pos);
                vertices.push_back(v);
            }
            std::string albedoFile = gemmeshes[i].material.find("albedo").getValue();
            std::string normalFile = gemmeshes[i].material.find("nh").getValue();
            textureFilenames.push_back(albedoFile);
            materialTables.push_back(createMaterialTable(core, textures, albedoFile, normalFile));
            mesh->init(core, vertices, gemmeshes[i].indices);
            meshes.push_back(mesh);
        }

        // bones
        for (int i = 0; i < gemanimation.bones.size(); i++)
        {
            Bone bone;
            bone.name = gemanimation.bones[i].name;
            memcpy(&bone.offset, &gemanimation.bones[i].offset, 16 * sizeof(float));
            bone.parentIndex = gemanimation.bones[i].parentIndex;
            animation.skeleton.bones.push_back(bone);
        }
        memcpy(&animation.skeleton.globalInverse, &gemanimation.globalInverse, 16 * sizeof(float));

        // animations
        for (int i = 0; i < gemanimation.animations.size(); i++)
        {
            std::string name = gemanimation.animations[i].name;
            AnimationSequence aseq;
            aseq.ticksPerSecond = gemanimation.animations[i].ticksPerSecond;
            for (int n = 0; n < gemanimation.animations[i].frames.size(); n++)
            {
                AnimationFrame frame;
                for (int index = 0; index < gemanimation.animations[i].frames[n].positions.size(); index++)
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

    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
        AnimationInstance* instance, Matrix& world, Matrix& vp)
    {
        shaders->updateConstantVS(ANIMATED_SHADER, "animatedMeshBuffer", "W", &world);
        shaders->updateConstantVS(ANIMATED_SHADER, "animatedMeshBuffer", "VP", &vp);
        shaders->updateConstantVS(ANIMATED_SHADER, "animatedMeshBuffer", "bones", instance->matrices);
        sceneLighting().apply(shaders, ANIMATED_SHADER);
        shaders->apply(core, ANIMATED_SHADER);
        psos->bind(core, ANIMATED_PSO);
        for (int i = 0; i < meshes.size(); i++)
        {
            shaders->updateTexturePS(core, ANIMATED_SHADER, "tex", materialTables[i]);
            meshes[i]->draw(core);
        }
    }

    ~AnimatedModel()
    {
        for (int i = 0; i < meshes.size(); i++)
        {
            delete meshes[i];
        }
    }
};