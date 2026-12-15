#pragma once
#include "GEMLoader.h"
#include "Shapes.h"
#include "Texture.h"
#include "Lighting.h"
#include "MaterialTable.h"
#include "Collision.h"
#include <string>
#include <vector>

class StaticMesh
{
public:
    std::vector<Mesh*> meshes;
    std::vector<std::string> textureFilenames;
    std::vector<int> materialTables;
    float maxHeight = 0.0f;
	std::vector<AABB> meshBounds;
    AABB trunkBounds;

    void load(Core* core, const std::string& filename, TextureManager* textures)
    {
        GEMLoader::GEMModelLoader loader;
        std::vector<GEMLoader::GEMMesh> gemmeshes;
        loader.load(filename, gemmeshes);
        for (int i = 0; i < gemmeshes.size(); i++)
        {
            Mesh* mesh = new Mesh();
            std::vector<STATIC_VERTEX> vertices;
            AABB bounds;
            for (int j = 0; j < gemmeshes[i].verticesStatic.size(); j++)
            {
                STATIC_VERTEX v;
                memcpy(&v, &gemmeshes[i].verticesStatic[j], sizeof(STATIC_VERTEX));
                if (v.pos.y > maxHeight) maxHeight = v.pos.y;
                bounds.expand(v.pos);
                if (i == 0 && v.pos.y < 150.0f) trunkBounds.expand(v.pos);
                vertices.push_back(v);
            }
            meshBounds.push_back(bounds);

            if (!trunkBounds.valid() && !meshBounds.empty()) trunkBounds = meshBounds[0];
            trunkBounds.minP.y = 0.0f;
            trunkBounds.maxP.y = maxHeight;

			std::string albedoFile = gemmeshes[i].material.find("albedo").getValue();
			std::string normalFile = gemmeshes[i].material.find("nh").getValue();
            textureFilenames.push_back(albedoFile);
			materialTables.push_back(createMaterialTable(core, textures, albedoFile, normalFile));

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
