#pragma once
#include "Math.h"
#include "StaticMesh.h"
#include "Instancing.h"
#include <cmath>
#include <fstream>
#include <sstream>
#include <map>
#include <string>
#include <vector>

struct LevelObject
{
    std::string type;
    std::string model;
    Matrix world;
};

class Level
{
public:
    std::map<std::string, StaticMesh*> models;          
    std::vector<LevelObject> objects;                  
    std::map<std::string, InstanceGroup> instanceGroups;
    std::vector<AABB> colliders;

    Vec3 playerStart = Vec3(0.0f, 1.7f, 0.0f);
    float playerYaw = 0.0f;

    bool hasTrex = false;
    std::string trexModelFile;
    Vec3 trexStart;
    float trexYaw = 0.0f;
    float trexScale = 0.01f;

    static Matrix makeWorld(float x, float y, float z, float rotRadians, float scale)
    {
        return Matrix::Translation(Vec3(x, y, z))
            .mul(Matrix::RotationY(rotRadians))
            .mul(Matrix::Scale(Vec3(scale, scale, scale)));
    }

    StaticMesh* getModel(Core* core, const std::string& model, TextureManager* textures)
    {
        auto it = models.find(model);
        if (it != models.end())
        {
            return it->second;
        }
        if (!TextureManager::fileExists(model))  
        {
            return NULL;
        }
        StaticMesh* mesh = new StaticMesh();
        mesh->load(core, model, textures);
        models.insert({ model, mesh });
        return mesh;
    }

    bool load(Core* core, const std::string& filename, TextureManager* textures)
    {
        std::ifstream file(filename);
        if (!file.is_open())
        {
            return false;
        }

        std::string line;
        int lineNumber = 0;
        while (std::getline(file, line))
        {
            lineNumber++;
            if (line.empty() || line[0] == '#')
            {
                continue;
            }

            std::istringstream ss(line);
            std::string type, model;
            ss >> type >> model;

            if (type == "scatter")
            {
                float cx, cz, radius, scale, sway = 0.0f, tmp;
                int count;
                ss >> cx >> cz >> radius >> count >> scale;
                if (ss.fail()) continue;
                if (ss >> tmp) sway = tmp;

                StaticMesh* mesh = getModel(core, model, textures);
                if (!mesh) continue;
                InstanceGroup& group = instanceGroups[model];
                group.model = mesh;
                if (sway > 0.0f) group.sway = sway;

                unsigned int seed = 12345u + lineNumber * 7919u;
                auto rnd = [&seed]() { seed = seed * 1664525u + 1013904223u; return (seed >> 8) / 16777216.0f; };
                for (int i = 0; i < count; i++)
                {
                    float r = radius * sqrtf(rnd());              
                    float angle = rnd() * 2.0f * (float)M_PI;
                    float x = cx + r * cosf(angle);
                    float z = cz + r * sinf(angle);
                    float rot = rnd() * 2.0f * (float)M_PI;
                    float s = scale * (0.75f + 0.5f * rnd());     
                    group.worlds.push_back(makeWorld(x, 0.0f, z, rot, s));
                }
                continue;
                }

            if (type == "ring")
            {
                float cx, cz, radius, scale, sway = 0.0f, tmp;
                int count;
                ss >> cx >> cz >> radius >> count >> scale;
                if (ss.fail()) continue;
                if (ss >> tmp) sway = tmp;

                StaticMesh* mesh = getModel(core, model, textures);
                if (!mesh) continue;
                InstanceGroup& group = instanceGroups[model];
                group.model = mesh;
                if (sway > 0.0f) group.sway = sway;

                unsigned int seed = 777u + lineNumber * 7919u;
                auto rnd = [&seed]() { seed = seed * 1664525u + 1013904223u; return (seed >> 8) / 16777216.0f; };
                for (int i = 0; i < count; i++)
                {
                    float angle = ((float)i + rnd() * 0.6f) / count * 2.0f * (float)M_PI;
                    float r = radius + (rnd() - 0.5f) * 4.0f;
                    Matrix world = makeWorld(cx + r * cosf(angle), 0.0f, cz + r * sinf(angle),
                        rnd() * 2.0f * (float)M_PI, scale * (0.8f + 0.4f * rnd()));
                    group.worlds.push_back(world);
                    colliders.push_back(mesh->trunkBounds.transformed(world));
                }
                continue;
            }

            float x, y, z, rotY, scale = 1.0f, sway = 0.0f, tmp;
            ss >> x >> y >> z >> rotY;
            if (ss.fail())
            {
                continue;
            }
            if (ss >> tmp)
            {
                scale = tmp;
                if (ss >> tmp) sway = tmp;
            }
            float rotRadians = rotY * (float)M_PI / 180.0f;

            if (type == "player")
            {
                playerStart = Vec3(x, y, z);
                playerYaw = rotRadians;
                continue;
            }

            if (type == "trex")
            {
                hasTrex = true;
                trexModelFile = model;
                trexStart = Vec3(x, y, z);
                trexYaw = rotRadians;
                trexScale = scale;
                continue;
            }

            // Load each model file only once
            StaticMesh* mesh = getModel(core, model, textures);
            if (!mesh) continue;

            if (type == "instanced")
            {
                InstanceGroup& group = instanceGroups[model];
                group.model = mesh;
                if (sway > 0.0f) group.sway = sway;
				Matrix world = makeWorld(x, y, z, rotRadians, scale);
                group.worlds.push_back(world);
				colliders.push_back(mesh->trunkBounds.transformed(world));
                continue;
            }

            LevelObject object;
            object.type = type;
            object.model = model;
            object.world = makeWorld(x, y, z, rotRadians, scale);
            objects.push_back(object);
			for (int i = 0; i < mesh->meshBounds.size(); i++)
			{
				colliders.push_back(mesh->meshBounds[i].transformed(object.world));
			}
        }

        for (auto& g : instanceGroups)
        {
            g.second.build(core);
        }
        return true;
    }

    // Draw every object with its own world matrix
    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
        Matrix& vp, float time)
    {
        for (int i = 0; i < objects.size(); i++)
        {
            shaders->updateConstantVS(TEXTURED_SHADER, "staticMeshBuffer", "W", &objects[i].world);
            shaders->updateConstantVS(TEXTURED_SHADER, "staticMeshBuffer", "VP", &vp);
            models[objects[i].model]->draw(core, psos, shaders, textures);
        }
        for (auto& g : instanceGroups)
        {
            g.second.draw(core, psos, shaders, textures, vp, time);
        }
    }

    ~Level()
    {
        for (auto& m : models)
        {
            delete m.second;
        }
    }
};