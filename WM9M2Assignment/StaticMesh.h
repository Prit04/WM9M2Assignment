// ============================================================================
// StaticMesh.h - a non-animated model loaded from a .gem file
// One model = several sub-meshes (e.g. trunk + leaves), each with its own material.
// Also works out collision boxes while loading:
//   meshBounds  - one box per sub-mesh (used for "static" objects like containers)
//   trunkBounds - a thin box around the bottom of the first sub-mesh, so trees block
//                 the player at the trunk rather than at the full width of their leaves
// ============================================================================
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
    std::vector<Mesh*> meshes;          // GPU vertex and index buffers, one per sub-mesh
    std::vector<int> materialTables;    // heap index of each sub-mesh's [albedo, normal] table
    float maxHeight = 0.0f;             // tallest vertex (model space); used as the sway height
    std::vector<AABB> meshBounds;       // model-space box per sub-mesh
    AABB trunkBounds;                   // model-space trunk box (see above)

    void load(Core* core, const std::string& filename, TextureManager* textures)
    {
        GEMLoader::GEMModelLoader loader;
        std::vector<GEMLoader::GEMMesh> gemmeshes;
        loader.load(filename, gemmeshes);

        for (int i = 0; i < (int)gemmeshes.size(); i++)
        {
            Mesh* mesh = new Mesh();
            std::vector<STATIC_VERTEX> vertices;
            AABB bounds;
            for (int j = 0; j < (int)gemmeshes[i].verticesStatic.size(); j++)
            {
                // The GEM static vertex has the same layout as STATIC_VERTEX, so it can be copied directly
                STATIC_VERTEX v;
                memcpy(&v, &gemmeshes[i].verticesStatic[j], sizeof(STATIC_VERTEX));
                if (v.pos.y > maxHeight) maxHeight = v.pos.y;
                bounds.expand(v.pos);
                // Trunk = vertices of the first sub-mesh below 150 model units (about 1.5 m at 0.01 scale)
                if (i == 0 && v.pos.y < 150.0f) trunkBounds.expand(v.pos);
                vertices.push_back(v);
            }
            meshBounds.push_back(bounds);

            // Material: albedo + normal ("nh") texture as one adjacent descriptor pair
            std::string albedoFile = gemmeshes[i].material.find("albedo").getValue();
            std::string normalFile = gemmeshes[i].material.find("nh").getValue();
            materialTables.push_back(createMaterialTable(core, textures, albedoFile, normalFile));

            mesh->init(core, vertices, gemmeshes[i].indices);
            meshes.push_back(mesh);
        }

        // If the first sub-mesh had no low vertices, fall back to its whole box.
        // Then stretch the trunk box from the ground to the top, so you can't walk under the canopy edge.
        if (!trunkBounds.valid() && !meshBounds.empty()) trunkBounds = meshBounds[0];
        trunkBounds.minP.y = 0.0f;
        trunkBounds.maxP.y = maxHeight;
    }

    // Draw as a single object. The caller must have set W and VP on TEXTURED_SHADER first.
    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures)
    {
        sceneLighting().apply(shaders, TEXTURED_SHADER);
        shaders->apply(core, TEXTURED_SHADER);
        psos->bind(core, TEXTURED_PSO);
        for (int i = 0; i < (int)meshes.size(); i++)
        {
            // Bind the material table so t0 = albedo and t1 = this sub-mesh's own normal map
            shaders->updateTexturePS(core, TEXTURED_SHADER, "tex", materialTables[i]);
            meshes[i]->draw(core);
        }
    }

    ~StaticMesh()
    {
        for (int i = 0; i < (int)meshes.size(); i++)
        {
            delete meshes[i];
        }
    }
};