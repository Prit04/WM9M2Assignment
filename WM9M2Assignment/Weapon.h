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
    float fireCooldown = 0.0f;
    float fireInterval = 0.15f;
    std::string action;
    float actionTime = 0.0f;
    Vec3 offset = Vec3(0.017f, 0.033f, 0.080f);
    Vec3 muzzlePoint = Vec3(-3.8f, -7.0f, 45.0f);

    Vec3 getMuzzle(const Camera& camera, float gunFovDegrees, float worldFovDegrees) const
    {
        Vec3 p = getWorld(camera).mulPoint(muzzlePoint);
        Vec3 d = p - camera.position;
        Vec3 f = camera.forward();
        Vec3 r = camera.right();
        Vec3 u = f.Cross(r);
        float k = tanf(worldFovDegrees * 0.5f * (float)M_PI / 180.0f) /
            tanf(gunFovDegrees * 0.5f * (float)M_PI / 180.0f);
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

    Matrix getWorld(const Camera& camera) const
    {
        return Matrix::Translation(camera.position)
            .mul(Matrix::RotationY(camera.yaw))
            .mul(Matrix::RotationX(-camera.pitch))
            .mul(Matrix::Translation(offset))
            .mul(Matrix::Scale(Vec3(-0.01f, 0.01f, 0.01f)));
    }

    bool update(float dt, Window& win, bool moving, bool sprinting, bool allowInput)
    {
        if (!loaded) return false;
        bool shot = false;
        fireCooldown -= dt;

        if (!action.empty())
        {
            actionTime += dt;
            if (actionTime >= model.animation.animations[action].duration())
            {
                if (action == "17 reload") ammo = magazineSize;
                action.clear();
            }
        }

        if (allowInput)
        {
			// R to reload (can't reload if already reloading or full)
            if (win.keys['R'] && action.empty() && ammo < magazineSize)
            {
                startAction("17 reload");
            }
            // left mouse to fire (hold for auto). cant fire during reload.
            if (win.mouseButtons[0] && fireCooldown <= 0.0f && action != "17 reload")
            {
                if (ammo > 0)
                {
                    ammo--;
                    shot = true;
                    fireCooldown = fireInterval;
                    startAction("08 fire");
                }
                else if (action.empty())
                {
                    startAction("16 dryfire");
                    fireCooldown = 0.3f;
                }
            }
        }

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
        model.draw(core, psos, shaders, textures, &instance, w, vp);
    }

private:
    void startAction(const std::string& name)
    {
        action = name;
        actionTime = 0.0f;
        instance.currentAnimation = "";
    }
};