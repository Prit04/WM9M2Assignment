#pragma once
#include "Math.h"
#include "Animation.h"
#include "AnimatedModel.h"
#include "Collision.h"
#include "Level.h"
#include <cmath>
#include <map>
#include <string>
#include <vector>

enum class AnimalState { Graze, Walk, Flee };

class AnimalController
{
public:
    AnimationInstance instance;
    AnimatedModel* model = NULL;

    Vec3 position;
    Vec3 home;
    Vec3 walkTarget;
    float yaw = 0.0f;
    float scale = 0.01f;
    float wanderRadius = 8.0f;

    AnimalState state = AnimalState::Graze;
    float stateTimer = 0.0f;
    std::string grazeAnimation = "eating";

    float walkSpeed = 1.2f;
    float runSpeed = 5.0f;
    float turnSpeed = 3.0f;
    float fleeRange = 20.0f;
    float safeRange = 35.0f;

    float halfSize = 0.5f;
    float height = 1.0f;
    unsigned int seed = 1;

    // Simple repeatable random number
    float rnd()
    {
        seed = seed * 1664525u + 1013904223u;
        return (seed >> 8) / 16777216.0f;
    }

    void init(AnimatedModel* m, const Vec3& start, float startYaw, float startScale, float wander, unsigned int randomSeed)
    {
        model = m;
        instance.init(&m->animation);
        position = start;
        home = start;
        walkTarget = start;
        yaw = startYaw;
        scale = startScale;
        wanderRadius = wander;
        seed = randomSeed;

        Vec3 h = m->bounds.halfSize() * scale;
        halfSize = 0.5f * (h.x + h.z);
        height = m->bounds.maxP.y * scale;

        float sizeFactor = height / 1.5f;
        if (sizeFactor < 0.4f) sizeFactor = 0.4f;
        if (sizeFactor > 1.2f) sizeFactor = 1.2f;
        walkSpeed *= sizeFactor;
        runSpeed *= sizeFactor;
        startGrazing(1.0f, 6.0f);
        instance.update(grazeAnimation, 0.0f);
        instance.t = rnd() * m->animation.animations[grazeAnimation].duration();
    }

    Vec3 forward() const
    {
        return Vec3(sinf(yaw), 0.0f, cosf(yaw));
    }

    Matrix getWorld() const
    {
        return Matrix::Translation(position)
            .mul(Matrix::RotationY(yaw))
            .mul(Matrix::Scale(Vec3(scale, scale, scale)));
    }

    AABB getBox() const
    {
        return AABB(Vec3(position.x - halfSize, position.y, position.z - halfSize),
            Vec3(position.x + halfSize, position.y + height, position.z + halfSize));
    }

    std::string animationName() const
    {
        if (state == AnimalState::Walk) return "walk forward";
        if (state == AnimalState::Flee) return "run forward";
        return grazeAnimation;
    }

    void update(float dt, const Vec3& threat, bool frozen)
    {
        if (frozen)
        {
            instance.update(grazeAnimation, dt);
            return;
        }

        Vec3 away = position - threat;
        away.y = 0.0f;
        float threatDistance = away.Length();
        if (state != AnimalState::Flee && threatDistance < fleeRange)
        {
            state = AnimalState::Flee;
        }

        switch (state)
        {
        case AnimalState::Graze:
            stateTimer -= dt;
            if (stateTimer <= 0.0f)
            {
                float a = rnd() * 2.0f * (float)M_PI;
                float r = wanderRadius * sqrtf(rnd());
                walkTarget = Vec3(home.x + r * cosf(a), position.y, home.z + r * sinf(a));
                state = AnimalState::Walk;
                stateTimer = 15.0f;
            }
            break;

        case AnimalState::Walk:
        {
            Vec3 toTarget = walkTarget - position;
            toTarget.y = 0.0f;
            stateTimer -= dt;
            if (toTarget.Length() < 0.5f || stateTimer <= 0.0f)
            {
                startGrazing(3.0f, 9.0f);
            }
            else
            {
                turnTowards(toTarget, dt);
                position += forward() * (walkSpeed * dt);
            }
            break;
        }

        case AnimalState::Flee:
            if (threatDistance > safeRange)
            {
                home = position;
                startGrazing(2.0f, 5.0f);
            }
            else
            {
                turnTowards(away, dt);
                position += forward() * (runSpeed * dt);
            }
            break;
        }

        instance.update(animationName(), dt);
    }

private:
    void startGrazing(float minTime, float maxTime)
    {
        state = AnimalState::Graze;
        stateTimer = minTime + rnd() * (maxTime - minTime);
        grazeAnimation = (rnd() < 0.6f) ? "eating" : "idle";
    }

    void turnTowards(const Vec3& direction, float dt)
    {
        if (direction.LengthSquare() < 0.0001f) return;
        float targetYaw = atan2f(direction.x, direction.z);
        float diff = targetYaw - yaw;
        while (diff > (float)M_PI) diff -= 2.0f * (float)M_PI;
        while (diff < -(float)M_PI) diff += 2.0f * (float)M_PI;
        float maxTurn = turnSpeed * dt;
        if (diff > maxTurn) diff = maxTurn;
        if (diff < -maxTurn) diff = -maxTurn;
        yaw += diff;
    }
};

class Herd
{
public:
    std::map<std::string, AnimatedModel*> models;
    std::vector<AnimalController> animals;

    void load(Core* core, Level& level, TextureManager* textures)
    {
        for (int i = 0; i < level.animalSpawns.size(); i++)
        {
            AnimalSpawn& s = level.animalSpawns[i];

            AnimatedModel* m = NULL;
            auto it = models.find(s.model);
            if (it != models.end())
            {
                m = it->second;
            }
            else
            {
                m = new AnimatedModel();
                if (!m->load(core, s.model, textures))
                {
                    delete m;
                    m = NULL;
                }
                models[s.model] = m;
            }
            if (!m) continue;

            if (!m->animation.hasAnimation("idle") || !m->animation.hasAnimation("eating") ||
                !m->animation.hasAnimation("walk forward") || !m->animation.hasAnimation("run forward"))
            {
                continue;
            }

            AnimalController a;
            a.init(m, s.position, s.yaw, s.scale, s.wander, 1234u + i * 7919u);
            animals.push_back(a);
        }
    }

    void update(float dt, const Vec3& threat, bool frozen, Level& level, Vec3* player)
    {
        for (int i = 0; i < animals.size(); i++)
        {
            AnimalController& a = animals[i];
            a.update(dt, threat, frozen);
            a.position += resolveCollisions(a.getBox(), level.colliders);
            a.position = level.clampToBoundary(a.position, a.halfSize);

            if (player)
            {
                AABB playerBox(Vec3(player->x - 0.3f, player->y - 1.7f, player->z - 0.3f),
                    Vec3(player->x + 0.3f, player->y + 0.1f, player->z + 0.3f));
                *player += resolveCollision(playerBox, a.getBox());
            }
        }
    }

    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures, Matrix& vp)
    {
        for (int i = 0; i < animals.size(); i++)
        {
            Matrix w = animals[i].getWorld();
            animals[i].model->draw(core, psos, shaders, textures, &animals[i].instance, w, vp);
        }
    }

    int drawCalls() const
    {
        int count = 0;
        for (int i = 0; i < animals.size(); i++) count += (int)animals[i].model->meshes.size();
        return count;
    }

    ~Herd()
    {
        for (auto& m : models)
        {
            delete m.second;
        }
    }
};