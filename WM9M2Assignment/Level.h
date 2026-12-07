#pragma once
#include "Math.h"
#include "StaticMesh.h"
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

    Vec3 playerStart = Vec3(0.0f, 1.7f, 0.0f);
    float playerYaw = 0.0f;     

    bool hasTrex = false;
    std::string trexModelFile;
    Matrix trexWorld;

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
            float x, y, z, rotY, scale = 1.0f;
            ss >> type >> model >> x >> y >> z >> rotY;
            if (ss.fail())
            {
                OutputDebugStringA(("bad line " + std::to_string(lineNumber) + ": " + line + "\n").c_str());
                continue;
            }
            ss >> scale;   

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
                trexWorld = Matrix::Translation(Vec3(x, y, z))
                    .mul(Matrix::RotationY(rotRadians))
                    .mul(Matrix::Scale(Vec3(scale, scale, scale)));
                continue;
            }

            // Load each model file only once
            if (models.find(model) == models.end())
            {
                if (!TextureManager::fileExists(model))
                {
                    OutputDebugStringA(("model notfound: " + model + "\n").c_str());
                    continue;
                }
                StaticMesh* mesh = new StaticMesh();
                mesh->load(core, model, textures);
                models.insert({ model, mesh });
            }

            LevelObject object;
            object.type = type;
            object.model = model;
            object.world = Matrix::Translation(Vec3(x, y, z))
                .mul(Matrix::RotationY(rotRadians))
                .mul(Matrix::Scale(Vec3(scale, scale, scale)));
            objects.push_back(object);
        }
        return true;
    }

    // Draw every object with its own world matrix
    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures, Matrix& vp)
    {
        for (int i = 0; i < objects.size(); i++)
        {
            shaders->updateConstantVS(TEXTURED_SHADER, "staticMeshBuffer", "W", &objects[i].world);
            shaders->updateConstantVS(TEXTURED_SHADER, "staticMeshBuffer", "VP", &vp);
            models[objects[i].model]->draw(core, psos, shaders, textures);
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