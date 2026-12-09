#pragma once
#include "GEMLoader.h"
#include "Shapes.h"
#include "Texture.h"
#include "Lighting.h"
#include <string>
#include <vector>

class StaticMesh
{
public:
    std::vector<Mesh*> meshes;
    std::vector<std::string> textureFilenames;  
    float maxHeight = 0.0f;

    void load(Core* core, const std::string& filename, TextureManager* textures)
    {
        GEMLoader::GEMModelLoader loader;
        std::vector<GEMLoader::GEMMesh> gemmeshes;
        loader.load(filename, gemmeshes);
        for (int i = 0; i < gemmeshes.size(); i++)
        {
            Mesh* mesh = new Mesh();
            std::vector<STATIC_VERTEX> vertices;
            for (int j = 0; j < gemmeshes[i].verticesStatic.size(); j++)
            {
                STATIC_VERTEX v;
                memcpy(&v, &gemmeshes[i].verticesStatic[j], sizeof(STATIC_VERTEX));
                if (v.pos.y > maxHeight) maxHeight = v.pos.y;
                vertices.push_back(v);
            }

            textureFilenames.push_back(gemmeshes[i].material.find("albedo").getValue());
            textures->load(core, textureFilenames[i], true);

            mesh->init(core, vertices, gemmeshes[i].indices);
            meshes.push_back(mesh);
        }
    }

    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures)
    {
        sceneLighting().apply(shaders, TEXTURED_SHADER);
        shaders->apply(core, TEXTURED_SHADER);
        psos->bind(core, TEXTURED_PSO);
        for (int i = 0; i < meshes.size(); i++)
        {
            shaders->updateTexturePS(core, TEXTURED_SHADER, "tex", textures->find(textureFilenames[i]));
            meshes[i]->draw(core);
        }
    }

    ~StaticMesh()
    {
        for (int i = 0; i < meshes.size(); i++)
        {
            delete meshes[i];
        }
    }
};
