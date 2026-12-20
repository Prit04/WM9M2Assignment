// ============================================================================
// Weapon.h - the first-person gun (viewmodel): animation, firing, ammo, reload
// The gun is an animated, skinned model (arms + carbine) attached to the camera.
// WinMain draws it LAST, after clearing the depth buffer, with its own narrower
// projection (gunFov), so it never clips into walls and its framing doesn't
// change with the window's aspect ratio.
// ============================================================================
#pragma once
#include "AnimatedModel.h"
#include "Camera.h"
#include "Window.h"
#include <string>

class Weapon
{
public:
    AnimatedModel model;
    AnimationInstance instance;
    bool loaded = false;

    int magazineSize = 30;
    int ammo = 30;
    float fireCooldown = 0.0f;    // time until the next shot is allowed
    float fireInterval = 0.15f;   // seconds between shots when holding the button (~400 rounds/min)

    // One-shot animation in progress ("08 fire", "17 reload", "16 dryfire"), empty = none.
    // While empty, the gun plays idle / walk / run depending on the player's movement.
    std::string action;
    float actionTime = 0.0f;

    Vec3 offset = Vec3(0.017f, 0.033f, 0.080f);     // camera-space position (right, up, forward), tuned by eye
    Vec3 muzzlePoint = Vec3(-3.8f, -7.0f, 45.0f);   // barrel tip in the model's own units, tuned by eye

    // World position for the muzzle-flash particles.
    // The gun is drawn with gunFov but the particles are drawn with the world's FOV,
    // so the barrel tip appears in a different place on screen for each projection.
    // Fix: express the muzzle in camera space, then scale its sideways and up parts by
    // k = tan(worldFov/2) / tan(gunFov/2), so it lands on the same pixel under the world projection.
    Vec3 getMuzzle(const Camera& camera, float gunFovDegrees, float worldFovDegrees) const
    {
        Vec3 p = getWorld(camera).mulPoint(muzzlePoint);
        Vec3 d = p - camera.position;
        Vec3 f = camera.forward();
        Vec3 r = camera.right();
        Vec3 u = f.Cross(r);   // camera up
        float k = tanf(worldFovDegrees * 0.5f * (float)M_PI / 180.0f) /
            tanf(gunFovDegrees * 0.5f * (float)M_PI / 180.0f);
        // d in camera space (dot products with the camera axes)
        float along = d.x * f.x + d.y * f.y + d.z * f.z;
        float side = d.x * r.x + d.y * r.y + d.z * r.z;
        float up = d.x * u.x + d.y * u.y + d.z * u.z;
        return camera.position + f * along + r * (side * k) + u * (up * k);
    }

    bool load(Core* core, TextureManager* textures)
    {
        loaded = model.load(core, "Models/Carbine.gem", textures);
        if (loaded) instance.init(&model.animation);
        return loaded;
    }

    // Attach the gun to the camera: move to the camera, turn with its yaw then pitch,
    // offset in camera space, then scale.
    // x scale is negative to MIRROR the model: the asset is right-handed but sat on the wrong side.
    // Mirroring flips the triangle winding; that's fine because the PSOs don't cull back faces.
    Matrix getWorld(const Camera& camera) const
    {
        return Matrix::Translation(camera.position)
            .mul(Matrix::RotationY(camera.yaw))
            .mul(Matrix::RotationX(-camera.pitch))
            .mul(Matrix::Translation(offset))
            .mul(Matrix::Scale(Vec3(-0.01f, 0.01f, 0.01f)));
    }

    // Handle input and animation. Returns true on a frame where a bullet was fired
    // (WinMain then does the ray cast, particles and damage).
    bool update(float dt, Window& win, bool moving, bool sprinting, bool allowInput)
    {
        if (!loaded) return false;
        bool shot = false;
        fireCooldown -= dt;

        // Finish the current one-shot action when its clip ends
        if (!action.empty())
        {
            actionTime += dt;
            if (actionTime >= model.animation.animations[action].duration())
            {
                // Ammo is refilled at the END of the reload, so cancelling isn't possible and timing matters
                if (action == "17 reload") ammo = magazineSize;
                action.clear();
            }
        }

        if (allowInput)   // false in menus, when dead, or during a benchmark recording
        {
            // R to reload (not while another action plays, and not if already full)
            if (win.keys['R'] && action.empty() && ammo < magazineSize)
            {
                startAction("17 reload");
            }
            // Left mouse to fire (hold for automatic fire); can't fire during a reload
            if (win.mouseButtons[0] && fireCooldown <= 0.0f && action != "17 reload")
            {
                if (ammo > 0)
                {
                    ammo--;
                    shot = true;
                    fireCooldown = fireInterval;
                    startAction("08 fire");   // restarts the recoil animation every shot
                }
                else if (action.empty())
                {
                    startAction("16 dryfire");   // empty: click animation, no bullet
                    fireCooldown = 0.3f;
                }
            }
        }

        // Choose the clip: one-shot action first, otherwise movement-based
        std::string anim;
        if (!action.empty()) anim = action;
        else if (moving) anim = sprinting ? "07 run" : "06 walk";
        else anim = "04 idle";
        instance.update(anim, dt);
        return shot;
    }

    void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
        const Camera& camera, Matrix& vp)
    {
        if (!loaded) return;
        Matrix w = getWorld(camera);
        model.draw(core, psos, shaders, textures, &instance, w, vp);   // vp = the gun's own view * projection
    }

private:
    void startAction(const std::string& name)
    {
        action = name;
        actionTime = 0.0f;
        instance.currentAnimation = "";   // forces the clip to restart from t = 0, even if it's the same clip
    }
};