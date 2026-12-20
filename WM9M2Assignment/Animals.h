// ============================================================================
// Animals.h - farm animals (cows, sheep, pigs, hens, horse)
// Each animal is an animated model with a simple state machine:
//     Graze --(timer runs out)--> Walk --(arrived)--> Graze
//     any state --(T-Rex closer than fleeRange)--> Flee --(T-Rex far enough away)--> Graze
// The Herd loads each model file once and shares it between animals of that type.
// ============================================================================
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
	AnimationInstance instance;     // this animal's own animation playback (time, current clip, bone matrices)
	AnimatedModel* model = NULL;    // shared mesh + skeleton (one per model file)

	Vec3 position;
	Vec3 home;                      // wanders around this point
	Vec3 walkTarget;
	float yaw = 0.0f;
	float scale = 0.01f;            // the models are in centimetres
	float wanderRadius = 8.0f;      // metres from home (from the level file)

	AnimalState state = AnimalState::Graze;
	float stateTimer = 0.0f;        // how long to keep grazing / give-up time when walking
	std::string grazeAnimation = "eating";   // "eating" or "idle" while grazing

	float walkSpeed = 1.2f;         // m/s, scaled by body size in init()
	float runSpeed = 5.0f;
	float turnSpeed = 3.0f;         // radians per second
	float fleeRange = 20.0f;        // T-Rex closer than this: run
	float safeRange = 35.0f;        // stop running once the T-Rex is this far away

	float halfSize = 0.5f;          // collision box half-width (m)
	float height = 1.0f;            // collision box height (m)
	unsigned int seed = 1;          // per-animal random seed

	// Simple repeatable random number in [0, 1) (linear congruential generator)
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

		// Collision box from the model's size. AABBs don't rotate with the animal,
		// so use the average of its length and width as a square footprint.
		Vec3 h = m->bounds.halfSize() * scale;
		halfSize = 0.5f * (h.x + h.z);
		height = m->bounds.maxP.y * scale;

		// Smaller animals move more slowly (a hen shouldn't walk as fast as a horse)
		float sizeFactor = height / 1.5f;
		if (sizeFactor < 0.4f) sizeFactor = 0.4f;
		if (sizeFactor > 1.2f) sizeFactor = 1.2f;
		walkSpeed *= sizeFactor;
		runSpeed *= sizeFactor;

		startGrazing(1.0f, 6.0f);

		// Start at a random point in the animation so the herd doesn't move in sync
		instance.update(grazeAnimation, 0.0f);
		instance.t = rnd() * m->animation.animations[grazeAnimation].duration();
	}

	// The animal models face +z
	Vec3 forward() const
	{
		return Vec3(sinf(yaw), 0.0f, cosf(yaw));
	}

	// World matrix: scale (cm -> m), then rotate, then move into place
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

	// Which animation clip to play for the current state
	std::string animationName() const
	{
		if (state == AnimalState::Walk) return "walk forward";
		if (state == AnimalState::Flee) return "run forward";
		return grazeAnimation;
	}

	void update(float dt, const Vec3& threat, bool frozen)
	{
		// Frozen (benchmarks / T key): stand still but keep animating
		if (frozen)
		{
			instance.update(grazeAnimation, dt);
			return;
		}

		// Distance to the T-Rex, ignoring height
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
				// Pick a random spot near home (sqrt gives an even spread over the circle)
				float a = rnd() * 2.0f * (float)M_PI;
				float r = wanderRadius * sqrtf(rnd());
				walkTarget = Vec3(home.x + r * cosf(a), position.y, home.z + r * sinf(a));
				state = AnimalState::Walk;
				stateTimer = 15.0f;   // give up after 15 s if blocked by something
			}
			break;

		case AnimalState::Walk:
		{
			Vec3 toTarget = walkTarget - position;
			toTarget.y = 0.0f;
			stateTimer -= dt;
			if (toTarget.Length() < 0.5f || stateTimer <= 0.0f)
			{
				startGrazing(3.0f, 9.0f);   // arrived (or gave up)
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
				home = position;            // settle down wherever it ended up
				startGrazing(2.0f, 5.0f);
			}
			else
			{
				turnTowards(away, dt);      // run directly away from the T-Rex
				position += forward() * (runSpeed * dt);
			}
			break;
		}

		instance.update(animationName(), dt);
	}

private:
	// Graze for a random time, randomly eating or just standing idle
	void startGrazing(float minTime, float maxTime)
	{
		state = AnimalState::Graze;
		stateTimer = minTime + rnd() * (maxTime - minTime);
		grazeAnimation = (rnd() < 0.6f) ? "eating" : "idle";
	}

	// Turn gradually (at most turnSpeed rad/s) to face a direction
	void turnTowards(const Vec3& direction, float dt)
	{
		if (direction.LengthSquare() < 0.0001f) return;
		float targetYaw = atan2f(direction.x, direction.z);   // +z facing
		float diff = targetYaw - yaw;
		// Wrap to -PI..PI so it always turns the short way round
		while (diff > (float)M_PI) diff -= 2.0f * (float)M_PI;
		while (diff < -(float)M_PI) diff += 2.0f * (float)M_PI;
		float maxTurn = turnSpeed * dt;
		if (diff > maxTurn) diff = maxTurn;
		if (diff < -maxTurn) diff = -maxTurn;
		yaw += diff;
	}
};

// ----------------------------------------------------------------------------
// Herd: loads each animal model once, owns all the animals, updates and draws them.
// Skinned characters are drawn one at a time: each needs its own bone matrices,
// so they can't share one instanced draw call like the trees do.
// ----------------------------------------------------------------------------
class Herd
{
public:
	std::map<std::string, AnimatedModel*> models;   // model file -> loaded model (shared)
	std::vector<AnimalController> animals;

	void load(Core* core, Level& level, TextureManager* textures)
	{
		for (int i = 0; i < (int)level.animalSpawns.size(); i++)
		{
			AnimalSpawn& s = level.animalSpawns[i];

			// Load each model file only once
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
				models[s.model] = m;   // remember failures too
			}
			if (!m) continue;

			// Every animal needs these four animation clips
			if (!m->animation.hasAnimation("idle") || !m->animation.hasAnimation("eating") ||
				!m->animation.hasAnimation("walk forward") || !m->animation.hasAnimation("run forward"))
			{
				continue;
			}

			AnimalController a;
			a.init(m, s.position, s.yaw, s.scale, s.wander, 1234u + i * 7919u);   // different seed per animal
			animals.push_back(a);
		}
	}

	// player: the player's position to push out of animals (NULL = no player collision)
	void update(float dt, const Vec3& threat, bool frozen, Level& level, Vec3* player)
	{
		for (int i = 0; i < (int)animals.size(); i++)
		{
			AnimalController& a = animals[i];
			a.update(dt, threat, frozen);
			a.position += resolveCollisions(a.getBox(), level.colliders);   // slide around obstacles
			a.position = level.clampToBoundary(a.position, a.halfSize);     // stay inside the play area

			if (player)
			{
				AABB playerBox(Vec3(player->x - 0.3f, player->y - 1.7f, player->z - 0.3f),
					Vec3(player->x + 0.3f, player->y + 0.1f, player->z + 0.3f));
				*player += resolveCollision(playerBox, a.getBox());   // player can't walk through animals
			}
		}
	}

	void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures, Matrix& vp)
	{
		for (int i = 0; i < (int)animals.size(); i++)
		{
			Matrix w = animals[i].getWorld();
			animals[i].model->draw(core, psos, shaders, textures, &animals[i].instance, w, vp);
		}
	}

	// Draw calls per frame (one per mesh part per animal), for the benchmark
	int drawCalls() const
	{
		int count = 0;
		for (int i = 0; i < (int)animals.size(); i++) count += (int)animals[i].model->meshes.size();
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