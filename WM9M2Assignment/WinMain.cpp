#define _CRT_SECURE_NO_WARNINGS  
#include "Math.h"             

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#undef STB_IMAGE_IMPLEMENTATION

#include "Window.h"
#include "Core.h"
#include "Shader.h"
#include "PSOManager.h"
#include "Mesh.h"
#include "Shapes.h"
#include "Texture.h"
#include "StaticMesh.h"
#include "GamesEngineeringBase.h"
#include "Camera.h"
#include "Level.h"
#include "AnimatedModel.h"
#include "TRexController.h"
#include "Animals.h"
#include "Weapon.h"
#include "Particles.h"
#include "Benchmark.h"

#define SKY_SHADER "Sky"
#define SKY_PSO    "SkyPSO"

extern "C" {
    _declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001; 
}

#define WIDTH 1024
#define HEIGHT 1024

static void setMatrices(ShaderManager& shaders, const std::string& shaderName, Matrix& world, Matrix& vp)
{
    shaders.updateConstantVS(shaderName, "staticMeshBuffer", "W", &world);
    shaders.updateConstantVS(shaderName, "staticMeshBuffer", "VP", &vp);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow)
{
    GamesEngineeringBase::Timer loadTimer;

    Window win;
    win.create(WIDTH, HEIGHT, "Game");

    Core core;
    core.init(win.hwnd, WIDTH, HEIGHT);

    ShaderManager shaders;
    if (!shaders.load(&core, TEXTURED_SHADER, "StaticVS.hlsl", "LitPS.hlsl") ||
        !shaders.load(&core, STATIC_SHADER, "StaticVS.hlsl", "NormalPS.hlsl"))
    {
        return 1; 
    }
    PSOManager psos;
    Shader* texturedShader = shaders.find(TEXTURED_SHADER);
    psos.createPSO(&core, TEXTURED_PSO, texturedShader->vs, texturedShader->ps,
        VertexLayoutCache::getStaticLayout());
    Shader* normalShader = shaders.find(STATIC_SHADER);
    psos.createPSO(&core, STATIC_PSO, normalShader->vs, normalShader->ps,
        VertexLayoutCache::getStaticLayout());

    if (!shaders.load(&core, ANIMATED_SHADER, "AnimatedVS.hlsl", "LitPS.hlsl"))
    {
        return 1;
    }
    Shader* animatedShader = shaders.find(ANIMATED_SHADER);
    psos.createPSO(&core, ANIMATED_PSO, animatedShader->vs, animatedShader->ps,
        VertexLayoutCache::getAnimatedLayout());

    if (!shaders.load(&core, INSTANCED_SHADER, "InstancedVS.hlsl", "LitPS.hlsl"))
    {
        return 1;
    }
    Shader* instancedShader = shaders.find(INSTANCED_SHADER);
    psos.createPSO(&core, INSTANCED_PSO, instancedShader->vs, instancedShader->ps,
        VertexLayoutCache::getStaticInstancedLayout());

    if (!shaders.load(&core, SKY_SHADER, "SkyVS.hlsl", "SkyPS.hlsl"))
    {
        return 1;
    }
    Shader* skyShader = shaders.find(SKY_SHADER);
    psos.createPSO(&core, SKY_PSO, skyShader->vs, skyShader->ps,
        VertexLayoutCache::getStaticLayout());

    if (!shaders.load(&core, PARTICLE_SHADER, "ParticleVS.hlsl", "ParticlePS.hlsl"))
    {
        return 1;
    }
    Shader* particleShader = shaders.find(PARTICLE_SHADER);
    psos.createPSO(&core, PARTICLE_PSO, particleShader->vs, particleShader->ps,
        ParticleSystem::getLayout(), true);

    ParticleSystem particles;
    particles.init(&core);

    Sphere skyDome;
    skyDome.init(&core, 32, 64, 1.0f);

    TextureManager textures;
    int groundMaterial = createMaterialTable(&core, &textures, "Models/Textures/mossybark02_ALB.png", "Models/Textures/mossybark02_NH.png");

    Plane ground;
    ground.init(&core, 100.0f, 17.0f);

    Level level;
    if (!level.load(&core, "Levels/level1.txt", &textures))
    {
        MessageBoxA(NULL, "Couldnt open lvl text file", "Level error", MB_OK);
        return 1;
    }

    AnimatedModel trexModel;
    TRexController trex;
    bool haveTrex = level.hasTrex && trexModel.load(&core, level.trexModelFile, &textures);
    if (haveTrex)
    {
        trex.init(&trexModel.animation, level.trexStart, level.trexYaw, level.trexScale);
    }

    Herd herd;
	herd.load(&core, level, &textures);
    Weapon gun;
	gun.load(&core, &textures);

    Benchmark bench;
    bench.init();
    bench.loadSeconds = loadTimer.dt();
	bench.countScene(level, haveTrex ? trexModel.meshes.size() : 0);
    bench.drawCalls += 1;
	bench.drawCalls += herd.drawCalls();
	bench.drawCalls += (int)gun.model.meshes.size();
    bench.drawCalls += 1;

    Matrix projection = Matrix::Perspective(60.0f, (float)WIDTH / (float)HEIGHT, 0.1f, 1000.0f);

	Matrix gunProjection = Matrix::Perspective(60.0f, (float)WIDTH / (float)HEIGHT, 0.1f, 10.0f);

    GamesEngineeringBase::Timer timer;

    Camera camera;
    camera.init();
    camera.position = level.playerStart;
    camera.yaw = level.playerYaw;

    float totalTime = 0.0f;
    float sunAngle = 0.6f;
    bool nWasDown = false;
    bool trexFrozen = false;
    Cube debugCube;
    debugCube.init(&core);
    bool showBoxes = false;
    float playerHealth = 100.0f;
    bool playerDead = false;

    while (true)
    {
        core.beginFrame();
        win.processMessages();
        if (win.keys[VK_ESCAPE]) break;

        float dt = timer.dt();
        totalTime += dt;

        bench.handleInput(win, camera, core);
        if (bench.recording)
        {
            if (bench.flying) bench.driveCamera(camera);
            camera.firstFrame = true;     
        }
		else if (!playerDead)
		{
			camera.update(win, dt);
		}
        bench.recordFrame(dt, camera, core);
        bench.updateTitle(dt, win, core, camera);

        if (!bench.flying) {
            AABB playerBox(
				Vec3(camera.position.x - 0.3f, camera.position.y - 1.7f, camera.position.z - 0.3f),
				Vec3(camera.position.x + 0.3f, camera.position.y +0.1f, camera.position.z + 0.3f));
			camera.position += resolveCollisions(playerBox, level.colliders);
            camera.position = level.clampToBoundary(camera.position);
        }

        if (win.keys['L'])
        {
            sunAngle += dt * 0.8f;   // about 0.8 radians per second
        }
        sceneLighting().sunDirection = Vec3(cosf(sunAngle) * 0.6f, -0.75f, sinf(sunAngle) * 0.6f);

        // n key toggle normal mapping
        bool nDown = win.keys['N'];
        if (nDown && !nWasDown)
        {
            sceneLighting().normalMapping = (sceneLighting().normalMapping > 0.5f) ? 0.0f : 1.0f;
        }
        nWasDown = nDown;

		if (bench.pressed(win, 'T'))
		{
			trexFrozen = !trexFrozen;
		}

        if (bench.pressed(win, 'B'))
        {
            showBoxes = !showBoxes;
        }

        //weapon
        bool moving = win.keys['W'] || win.keys['A'] || win.keys['S'] || win.keys['D'];
        bool sprinting = moving && win.keys[VK_SHIFT];
        bool shot = gun.update(dt, win, moving, sprinting, !bench.recording && !playerDead);

        Matrix view = camera.getView();
        Matrix vp = projection.mul(view);

        core.beginRenderPass();   

        Matrix groundWorld = Matrix::Identity();
        setMatrices(shaders, TEXTURED_SHADER, groundWorld, vp);
        shaders.updateTexturePS(&core, TEXTURED_SHADER, "tex", groundMaterial);
        sceneLighting().apply(&shaders, TEXTURED_SHADER);
        ground.draw(&core, &psos, &shaders);

        level.draw(&core, &psos, &shaders, &textures, vp, totalTime);

        // debug: draw every collider as a box
        if (showBoxes)
        {
            for (int i = 0; i < level.colliders.size(); i++)
            {
                Matrix w = Matrix::Translation(level.colliders[i].centre())
                    .mul(Matrix::Scale(level.colliders[i].halfSize() * 1.02f));
                setMatrices(shaders, STATIC_SHADER, w, vp);
                debugCube.draw(&core, &psos, &shaders, STATIC_SHADER, STATIC_PSO);
            }
        }

        // shooting
        if (shot)
        {
            Vec3 origin = camera.position;
            Vec3 dir = camera.forward();
            float bestT = 1e9f;
            int hit = 0;

            for (int i = 0; i < level.colliders.size(); i++)
            {
                float t;
                if (rayIntersectsAABB(origin, dir, level.colliders[i], t) && t < bestT) { bestT = t; hit = 1; }
            }
            if (dir.y < -0.0001f)
            {
                float t = -origin.y / dir.y;
                if (t < bestT) { bestT = t; hit = 1; }
            }
            if (haveTrex && !trex.isDead())
            {
                float t;
                if (rayIntersectsAABB(origin, dir, trex.getHitBox(trexModel.bounds), t) && t < bestT) { bestT = t; hit = 2; }
            }

            if (hit == 2) trex.takeDamage(10.0f);
            if (hit != 0)
            {
                Vec3 hitPoint = origin + dir * bestT;
                Vec3 back = dir * -1.0f;
                if (hit == 2) particles.impact(hitPoint, back, 1.0f, 0.25f, 0.1f);
                else          particles.impact(hitPoint, back, 1.0f, 0.8f, 0.4f);
            }
            particles.muzzleFlash(gun.getMuzzle(camera), dir);
        }
        particles.update(dt);

        if (haveTrex)
        {
            Vec3 trexTarget = (bench.recording || trexFrozen) ? Vec3(1000.0f, 0.0f, 1000.0f) : camera.position;
            trex.update(dt, trexTarget);

            if (trex.hitPlayer && !playerDead)
            {
                playerHealth -= trex.attackDamage;
                if (playerHealth <= 0.0f)
                {
                    playerHealth = 0.0f;
                    playerDead = true;
                }
            }

			trex.position += resolveCollisions(trex.getBox(), level.colliders); // simple collision for the trex

			AABB playerBox(
				Vec3(camera.position.x - 0.3f, camera.position.y - 1.7f, camera.position.z - 0.3f),
				Vec3(camera.position.x + 0.3f, camera.position.y + 0.1f, camera.position.z + 0.3f));
			camera.position += resolveCollision(playerBox, trex.getBox()); // simple collision for the player with the trex
            trex.position = level.clampToBoundary(trex.position, 2.0f);
            Matrix trexWorld = trex.getWorld();
            trexModel.draw(&core, &psos, &shaders, &textures, &trex.instance, trexWorld, vp);
        }

        // Farm animals
        bool animalsFrozen = bench.recording || trexFrozen;
        Vec3 threat = (haveTrex && !trex.isDead()) ? trex.position : Vec3(10000.0f, 0.0f, 10000.0f);
        herd.update(dt, threat, animalsFrozen, level, bench.flying ? NULL : &camera.position);
        herd.draw(&core, &psos, &shaders, &textures, vp);

        // skydome
        Matrix skyWorld = Matrix::Translation(camera.position).mul(Matrix::Scale(Vec3(500.0f, 500.0f, 500.0f)));   // centred on the camera so its never reachable
        setMatrices(shaders, SKY_SHADER, skyWorld, vp);
        shaders.updateConstantPS(SKY_SHADER, "skyBuffer", "sunDirection", &sceneLighting().sunDirection);
        shaders.updateConstantPS(SKY_SHADER, "skyBuffer", "time", &totalTime);
        skyDome.draw(&core, &psos, &shaders, SKY_SHADER, SKY_PSO);
        // particles

        Vec3 camRight = camera.right();
        Vec3 camUp = camera.forward().Cross(camRight);
        particles.draw(&core, &psos, &shaders, vp, camRight, camUp);

        // fps gun
        core.getCommandList()->ClearDepthStencilView(core.dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, NULL);
        Matrix gunVP = gunProjection.mul(view);
        gun.draw(&core, &psos, &shaders, &textures, camera, gunVP);

        char status[128];
        if (playerDead) sprintf_s(status, "you got eaten by the T-Rex");
        else if (haveTrex && trex.isDead()) sprintf_s(status, "you win, you killed the T-Rex");
        else sprintf_s(status, "HP %.0f | Ammo %d/%d | T-Rex %.0f",
            playerHealth, gun.ammo, gun.magazineSize, haveTrex ? trex.health : 0.0f);
        bench.status = status;

        core.finishFrame();
    }

    core.flushGraphicsQueue();
    return 0;
}