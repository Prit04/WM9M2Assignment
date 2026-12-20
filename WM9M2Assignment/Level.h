// ============================================================================
// Level.h - loads a level from a text file and draws its static scenery
// Each line of the file is one command, e.g.
//   player   -       x y z rotY
//   trex     file    x y z rotY scale
//   animal   file    x y z rotY scale [wanderRadius]
//   static   file    x y z rotY [scale]                 -> one draw per object
//   instanced file   x y z rotY [scale] [sway]          -> added to an instance group
//   scatter  file    cx cz radius count scale [sway]    -> random copies in a disc (grass, rocks)
//   ring     file    cx cz radius count scale [sway]    -> copies around a circle (treeline)
//   boundary -       cx cz radius                       -> circular play area
// Lines that are empty or start with # are ignored. Angles in the file are in degrees.
// Keeping the layout in data means the level can be changed without recompiling.
// ============================================================================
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

// A single (non-instanced) placed model
struct LevelObject
{
    std::string type;
    std::string model;
    Matrix world;
};

// Where an animal starts; Animals.h creates the actual animal from this
struct AnimalSpawn
{
    std::string model;
    Vec3 position;
    float yaw;
    float scale;
    float wander;   // how far it may roam from its spawn point
};

class Level
{
public:
    std::map<std::string, StaticMesh*> models;               // each model file loaded once, shared by every use
    std::vector<LevelObject> objects;                        // individually drawn objects
    std::map<std::string, InstanceGroup> instanceGroups;     // one group per model file
    std::vector<AABB> colliders;                             // world-space boxes for collision and shooting
    std::vector<AnimalSpawn> animalSpawns;

    // Circular play area (keeps the player and the T-Rex inside the treeline)
    bool hasBoundary = false;
    float boundaryX = 0.0f;
    float boundaryZ = 0.0f;
    float boundaryRadius = 1e9f;

    // If p is outside the circle (shrunk by margin), pull it back onto the edge (x/z only)
    Vec3 clampToBoundary(const Vec3& p, float margin = 0.0f) const
    {
        if (!hasBoundary) return p;
        float dx = p.x - boundaryX;
        float dz = p.z - boundaryZ;
        float d = sqrtf(dx * dx + dz * dz);
        float maxD = boundaryRadius - margin;
        if (d <= maxD) return p;
        return Vec3(boundaryX + dx / d * maxD, p.y, boundaryZ + dz / d * maxD);
    }

    Vec3 playerStart = Vec3(0.0f, 1.7f, 0.0f);
    float playerYaw = 0.0f;

    bool hasTrex = false;
    std::string trexModelFile;
    Vec3 trexStart;
    float trexYaw = 0.0f;
    float trexScale = 0.01f;

    // World matrix = T * R * S (scale first, then rotate about Y, then move into place)
    static Matrix makeWorld(float x, float y, float z, float rotRadians, float scale)
    {
        return Matrix::Translation(Vec3(x, y, z))
            .mul(Matrix::RotationY(rotRadians))
            .mul(Matrix::Scale(Vec3(scale, scale, scale)));
    }

    // Small linear congruential generator returning 0..1.
    // Seeded from the line number, so the same file always gives the same layout
    // (repeatable benchmarks), unlike rand().
    static float nextRandom(unsigned int& seed)
    {
        seed = seed * 1664525u + 1013904223u;
        return (seed >> 8) / 16777216.0f;   // top 24 bits / 2^24
    }

    // Return the model for a file, loading it the first time it's used
    StaticMesh* getModel(Core* core, const std::string& model, TextureManager* textures)
    {
        auto it = models.find(model);
        if (it != models.end())
        {
            return it->second;
        }
        if (!TextureManager::fileExists(model))
        {
            return NULL;   // missing file: skip this line rather than crash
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

            // --- scatter: random copies inside a disc (grass, rocks, bushes) ---
            if (type == "scatter")
            {
                float cx, cz, radius, scale, sway = 0.0f, tmp;
                int count;
                ss >> cx >> cz >> radius >> count >> scale;
                if (ss.fail()) continue;
                if (ss >> tmp) sway = tmp;   // optional

                StaticMesh* mesh = getModel(core, model, textures);
                if (!mesh) continue;
                InstanceGroup& group = instanceGroups[model];
                group.model = mesh;
                if (sway > 0.0f) group.sway = sway;

                unsigned int seed = 12345u + lineNumber * 7919u;
                for (int i = 0; i < count; i++)
                {
                    // sqrt spreads points evenly over the disc's area (without it they bunch at the centre)
                    float r = radius * sqrtf(nextRandom(seed));
                    float angle = nextRandom(seed) * 2.0f * (float)M_PI;
                    float x = cx + r * cosf(angle);
                    float z = cz + r * sinf(angle);
                    float rot = nextRandom(seed) * 2.0f * (float)M_PI;     // random facing
                    float s = scale * (0.75f + 0.5f * nextRandom(seed));   // 75-125% size variation
                    group.worlds.push_back(makeWorld(x, 0.0f, z, rot, s));
                }
                // No colliders for scatter: you can walk through grass
                continue;
            }

            // --- ring: copies spaced around a circle (the treeline) ---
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
                for (int i = 0; i < count; i++)
                {
                    // Evenly spaced with some jitter in angle and radius so it doesn't look regular
                    float angle = ((float)i + nextRandom(seed) * 0.6f) / count * 2.0f * (float)M_PI;
                    float r = radius + (nextRandom(seed) - 0.5f) * 4.0f;
                    Matrix world = makeWorld(cx + r * cosf(angle), 0.0f, cz + r * sinf(angle),
                        nextRandom(seed) * 2.0f * (float)M_PI, scale * (0.8f + 0.4f * nextRandom(seed)));
                    group.worlds.push_back(world);
                    colliders.push_back(mesh->trunkBounds.transformed(world));   // collide with the trunk only
                }
                continue;
            }

            if (type == "boundary")
            {
                ss >> boundaryX >> boundaryZ >> boundaryRadius;
                if (!ss.fail()) hasBoundary = true;
                continue;
            }

            // --- Everything else: x y z rotY [scale] [sway] ---
            float x, y, z, rotY, scale = 1.0f, sway = 0.0f, tmp;
            ss >> x >> y >> z >> rotY;
            if (ss.fail())
            {
                continue;   // malformed line
            }
            if (ss >> tmp)
            {
                scale = tmp;
                if (ss >> tmp) sway = tmp;   // for animals, this column is the wander radius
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
                trexModelFile = model;   // animated model, loaded by WinMain rather than here
                trexStart = Vec3(x, y, z);
                trexYaw = rotRadians;
                trexScale = scale;
                continue;
            }

            if (type == "animal")
            {
                AnimalSpawn spawn;
                spawn.model = model;
                spawn.position = Vec3(x, y, z);
                spawn.yaw = rotRadians;
                spawn.scale = scale;
                spawn.wander = (sway > 0.0f) ? sway : 8.0f;
                animalSpawns.push_back(spawn);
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

            // Any other type (e.g. "static"): a single object with one box per sub-mesh
            LevelObject object;
            object.type = type;
            object.model = model;
            object.world = makeWorld(x, y, z, rotRadians, scale);
            objects.push_back(object);
            for (int i = 0; i < (int)mesh->meshBounds.size(); i++)
            {
                colliders.push_back(mesh->meshBounds[i].transformed(object.world));
            }
        }

        // All lines read: upload each group's matrices to the GPU once
        for (auto& g : instanceGroups)
        {
            g.second.build(core);
        }
        return true;
    }

    // Draw the single objects (one draw per object), then each instance group (one draw per sub-mesh)
    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
        Matrix& vp, float time)
    {
        for (int i = 0; i < (int)objects.size(); i++)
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