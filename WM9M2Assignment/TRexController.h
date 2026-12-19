#pragma once
#include "Math.h"
#include "Animation.h"
#include "Collision.h"
#include <string>

enum class TRexState { Idle, Roar, Run, Attack, Death };

class TRexController
{
public:
    AnimationInstance instance;

    Vec3 position;
    float yaw = 0.0f;      
    float scale = 0.01f;

    TRexState state = TRexState::Idle;
    float health = 100.0f;
	float maxHealth = 100.0f;

    float sightRange = 40.0f;
    float attackRange = 7.0f;
    float loseRange = 50.0f;
    float runSpeed = 7.0f;
    float turnSpeed = 2.5f;
    float agroTimer = 0.0f;
    bool hitPlayer = false;
    float attackTime = 1.0f;
    float attackDamage = 25.0f;

    void init(Animation* animation, Vec3 startPosition, float startYaw, float startScale)
    {
        instance.init(animation);
        position = startPosition;
        yaw = startYaw;
        scale = startScale;
        state = TRexState::Idle;
        health = 100.0f;
		maxHealth = 100.0f;
		runSpeed = 7.0f;
		agroTimer = 0.0f;
    }

    std::string animationName() const
    {
        switch (state)
        {
        case TRexState::Idle:   return "idle2";
        case TRexState::Roar:   return "roar";
        case TRexState::Run:    return "Run";
        case TRexState::Attack: return "attack";
        default:                return "death";
        }
    }

    bool isDead() const
    {
        return state == TRexState::Death;
    }

    void takeDamage(float amount)
    {
        if (isDead()) return;
        health -= amount;
        agroTimer = 10.0f;
		if (state == TRexState::Idle) state = TRexState::Roar;
    }


    void respawn(const Vec3& pos, float newHealth, float newSpeed)
    {
        instance.init(instance.animation);
        position = pos;
        health = newHealth;
        maxHealth = newHealth;
        runSpeed = newSpeed;
        state = TRexState::Roar;
        agroTimer = 1000.0f;
    }

    Vec3 forward() const
    {
        return Vec3(-sinf(yaw), 0.0f, -cosf(yaw));
    }

    Matrix getWorld() const
    {
        return Matrix::Translation(position)
            .mul(Matrix::RotationY(yaw))
            .mul(Matrix::Scale(Vec3(scale, scale, scale)));
    }

    AABB getBox() const
    {
        return AABB(Vec3(position.x - 1.5f, position.y, position.z - 1.5f),
            Vec3(position.x + 1.5f, position.y + 5.0f, position.z + 1.5f));
    }

    AABB getHitBox(const AABB& modelBounds) const
    {
		return modelBounds.transformed(getWorld());
    }

    void update(float dt, const Vec3& playerPosition)
    {
		if (agroTimer > 0.0f) agroTimer -= dt;
		hitPlayer = false;
        Vec3 toPlayer = playerPosition - position;
        toPlayer.y = 0.0f;
        float distance = toPlayer.Length();

        bool finished = currentAnimationFinishing(dt);

        if (health <= 0.0f && state != TRexState::Death)
        {
            state = TRexState::Death;
        }

        switch (state)
        {
        case TRexState::Idle:
            if (distance < sightRange) state = TRexState::Roar;
            break;
        case TRexState::Roar:
            if (finished) state = TRexState::Run;
            break;
        case TRexState::Run:
            if (distance < attackRange) state = TRexState::Attack;
            else if (distance > loseRange && agroTimer <= 0.0f) state = TRexState::Idle;
            break;
        case TRexState::Attack:
            if (finished && distance >= attackRange) state = TRexState::Run;
            break;   
        case TRexState::Death:
            break;
        }

        if (state == TRexState::Roar || state == TRexState::Run || state == TRexState::Attack)
        {
            turnTowards(toPlayer, dt);
        }
        if (state == TRexState::Run && distance > attackRange)
        {
            position += forward() * (runSpeed * dt);
        }

        if (state == TRexState::Death && instance.currentAnimation == "death" && finished)
        {
            instance.t = instance.animation->animations["death"].duration() - 0.001f;
            instance.update("death", 0.0f);
        }
        else
        {
            float tBefore = (instance.currentAnimation == "attack") ? instance.t : -1.0f;
            float animDt = dt;
			if (state == TRexState::Run) animDt = dt * (runSpeed / 7.0f);   // speed up run animation if trex is faster than 7 m/s
            instance.update(animationName(), animDt);
            if (state == TRexState::Attack && tBefore >= 0.0f && tBefore < attackTime && instance.t >= attackTime && distance <
                attackRange + 1.5f)
            {
				hitPlayer = true;
            }
        }
    }

private:
    bool currentAnimationFinishing(float dt)
    {
        std::string name = animationName();
        if (instance.currentAnimation != name)
        {
            return false;
        }
        return instance.t + dt >= instance.animation->animations[name].duration();
    }

    void turnTowards(const Vec3& direction, float dt)
    {
        if (direction.LengthSquare() < 0.0001f) return;
        float targetYaw = atan2f(-direction.x, -direction.z);
        float diff = targetYaw - yaw;
        while (diff > (float)M_PI) diff -= 2.0f * (float)M_PI;     
        while (diff < -(float)M_PI) diff += 2.0f * (float)M_PI;
        float maxTurn = turnSpeed * dt;
        if (diff > maxTurn) diff = maxTurn;
        if (diff < -maxTurn) diff = -maxTurn;
        yaw += diff;
    }
};