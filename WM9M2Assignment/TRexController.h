// ============================================================================
// TRexController.h - the T-Rex's AI (a finite state machine) and animation control
//
//   Idle --player within sightRange or shot--> Roar --roar finished--> Run
//   Run --within attackRange--> Attack --finished and player out of range--> Run
//   Run --player beyond loseRange and not angry--> Idle
//   any state --health <= 0--> Death (holds the last frame of the death animation)
//
// Each state plays one animation clip. Damage to the player is dealt at a set point
// in the attack animation (attackTime), so the bite lines up with the jaws closing.
// ============================================================================
#pragma once
#include "Math.h"
#include "Animation.h"
#include "Collision.h"
#include <string>

enum class TRexState { Idle, Roar, Run, Attack, Death };

class TRexController
{
public:
    AnimationInstance instance;   // current clip and time, plus the bone matrices for skinning

    Vec3 position;
    float yaw = 0.0f;             // facing angle around Y (radians)
    float scale = 0.01f;          // model units -> metres

    TRexState state = TRexState::Idle;
    float health = 100.0f;
    float maxHealth = 100.0f;     // for the HUD health bar (grows each wave)

    float sightRange = 40.0f;     // notices the player within this distance
    float attackRange = 7.0f;     // starts biting within this distance
    float loseRange = 50.0f;      // gives up the chase beyond this
    float runSpeed = 7.0f;        // m/s (raised each wave)
    float turnSpeed = 2.5f;       // rad/s, so it can't spin instantly and can be dodged
    float agroTimer = 0.0f;       // unless this is > 0 (set when shot, or at a wave start)
    bool hitPlayer = false;       // true for one frame when a bite lands (read by WinMain)
    float attackTime = 1.0f;      // seconds into the attack clip when the jaws close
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

    // Clip name for each state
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

    // Being shot makes it angry: it chases for 10 s even if the player runs out of range
    void takeDamage(float amount)
    {
        if (isDead()) return;
        health -= amount;
        agroTimer = 10.0f;
        if (state == TRexState::Idle) state = TRexState::Roar;
    }

    // Start a new wave: tougher and faster, and it roars and hunts straight away
    void respawn(const Vec3& pos, float newHealth, float newSpeed)
    {
        instance.init(instance.animation);   // reset the animation state
        position = pos;
        health = newHealth;
        maxHealth = newHealth;
        runSpeed = newSpeed;
        state = TRexState::Roar;
        agroTimer = 1000.0f;   // effectively never gives up during a wave
    }

    // Facing direction on the ground. yaw = 0 faces -z (matches the camera's convention).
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

    // Small fixed box around the feet for MOVEMENT collision (trees, containers, the player).
    // Kept small so the T-Rex doesn't get stuck; its head and tail can pass through things.
    AABB getBox() const
    {
        return AABB(Vec3(position.x - 1.5f, position.y, position.z - 1.5f),
            Vec3(position.x + 1.5f, position.y + 5.0f, position.z + 1.5f));
    }

    // Large box around the whole model for SHOOTING, so shots at the head or tail still count.
    // Uses the bind-pose bounds, so it doesn't follow the animation exactly.
    AABB getHitBox(const AABB& modelBounds) const
    {
        return modelBounds.transformed(getWorld());
    }

    void update(float dt, const Vec3& playerPosition)
    {
        if (agroTimer > 0.0f) agroTimer -= dt;
        hitPlayer = false;

        // Flat distance to the player (ignore height)
        Vec3 toPlayer = playerPosition - position;
        toPlayer.y = 0.0f;
        float distance = toPlayer.Length();

        // Will the current clip end during this frame? Used for Roar -> Run and Attack -> Run.
        bool finished = currentAnimationFinishing(dt);

        if (health <= 0.0f && state != TRexState::Death)
        {
            state = TRexState::Death;
        }

        // --- State transitions ---
        switch (state)
        {
        case TRexState::Idle:
            if (distance < sightRange) state = TRexState::Roar;
            break;
        case TRexState::Roar:
            if (finished) state = TRexState::Run;   // the roar always plays in full
            break;
        case TRexState::Run:
            if (distance < attackRange) state = TRexState::Attack;
            else if (distance > loseRange && agroTimer <= 0.0f) state = TRexState::Idle;
            break;
        case TRexState::Attack:
            // Finish the bite before chasing again; if still in range the attack clip loops
            if (finished && distance >= attackRange) state = TRexState::Run;
            break;
        case TRexState::Death:
            break;
        }

        // --- Movement ---
        if (state == TRexState::Roar || state == TRexState::Run || state == TRexState::Attack)
        {
            turnTowards(toPlayer, dt);
        }
        if (state == TRexState::Run && distance > attackRange)
        {
            position += forward() * (runSpeed * dt);   // always runs the way it faces, so turning rate matters
        }

        // --- Animation ---
        if (state == TRexState::Death && instance.currentAnimation == "death" && finished)
        {
            // Hold the last frame of the death clip instead of looping back to the start
            instance.t = instance.animation->animations["death"].duration() - 0.001f;
            instance.update("death", 0.0f);
        }
        else
        {
            // Remember the attack clip time before this frame (-1 if not attacking)
            float tBefore = (instance.currentAnimation == "attack") ? instance.t : -1.0f;

            // Play the run clip faster when the T-Rex is faster than the 7 m/s it was made for,
            // so the feet don't slide over the ground
            float animDt = dt;
            if (state == TRexState::Run) animDt = dt * (runSpeed / 7.0f);
            instance.update(animationName(), animDt);

            // The bite lands on the frame the clip time crosses attackTime (exactly once per bite),
            // if the player is still close (a little extra range for the head reaching forward)
            bool crossedBiteTime = tBefore >= 0.0f && tBefore < attackTime && instance.t >= attackTime;
            if (state == TRexState::Attack && crossedBiteTime && distance < attackRange + 1.5f)
            {
                hitPlayer = true;
            }
        }
    }

private:
    // True if the clip for the current state is already playing and will reach its end this frame
    bool currentAnimationFinishing(float dt)
    {
        std::string name = animationName();
        if (instance.currentAnimation != name)
        {
            return false;   // just switched, so it hasn't started yet
        }
        return instance.t + dt >= instance.animation->animations[name].duration();
    }

    // Turn towards a direction at a limited rate, taking the shortest way round
    void turnTowards(const Vec3& direction, float dt)
    {
        if (direction.LengthSquare() < 0.0001f) return;
        float targetYaw = atan2f(-direction.x, -direction.z);   // inverse of forward()
        float diff = targetYaw - yaw;
        // Wrap to -PI..PI so it never turns 350 degrees one way instead of 10 degrees the other
        while (diff > (float)M_PI) diff -= 2.0f * (float)M_PI;
        while (diff < -(float)M_PI) diff += 2.0f * (float)M_PI;
        float maxTurn = turnSpeed * dt;
        if (diff > maxTurn) diff = maxTurn;
        if (diff < -maxTurn) diff = -maxTurn;
        yaw += diff;
    }
};