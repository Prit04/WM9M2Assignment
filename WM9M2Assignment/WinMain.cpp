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
#include "HUD.h"
#include "Font.h"
#include "Benchmark.h"

#define SKY_SHADER "Sky"
#define SKY_PSO    "SkyPSO"

extern "C" {
    _declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001; 
}

#define WIDTH 1600
#define HEIGHT 1100

static void setMatrices(ShaderManager& shaders, const std::string& shaderName, Matrix& world, Matrix& vp)
{
    shaders.updateConstantVS(shaderName, "staticMeshBuffer", "W", &world);
    shaders.updateConstantVS(shaderName, "staticMeshBuffer", "VP", &vp);
}

enum class GameState { Menu, Playing, WaveBreak, GameOver };

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow)
{
    GamesEngineeringBase::Timer loadTimer;

    SetProcessDPIAware();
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

    if (!shaders.load(&core, HUD_SHADER, "HudVS.hlsl", "HudPS.hlsl"))
    {
        return 1;
    }
    Shader* hudShader = shaders.find(HUD_SHADER);
    psos.createPSO(&core, HUD_PSO, hudShader->vs, hudShader->ps,
        HUD::getLayout(), false, true);

    HUD hud;
    hud.init(&core);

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
    bench.drawCalls += 1;//partcilers
    bench.drawCalls += 1;//hud

    Matrix projection = Matrix::Perspective(60.0f, (float)WIDTH / (float)HEIGHT, 0.1f, 1000.0f);

    float gunFov = 33.1f;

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
    float damageFlash = 0.0f;
    float hitMarker = 0.0f;
    bool playerDead = false;

    GameState gameState = GameState::Menu;

    int wave = 1;
    int score = 0;
    float waveBreakTimer = 0.0f;
    unsigned int spawnSeed = 2024u;

    // fresh start to game
    auto startNewGame = [&]()
        {
            playerHealth = 100.0f;
            playerDead = false;
            damageFlash = 0.0f;
            camera.position = level.playerStart;
            camera.yaw = level.playerYaw;
            camera.pitch = 0.0f;
            camera.firstFrame = true;
            gun.ammo = gun.magazineSize;
            if (haveTrex) trex.init(&trexModel.animation, level.trexStart, level.trexYaw, level.trexScale);
            wave = 1;
            score = 0;
            gameState = GameState::Playing;
        };

    auto spawnNextWave = [&]()
        {
            wave++;
            spawnSeed = spawnSeed * 1664525u + 1013904223u;
            float jitter = ((spawnSeed >> 8) / 16777216.0f - 0.5f) * 1.5f;
            float playerAngle = atan2f(camera.position.z, camera.position.x);
            float angle = playerAngle + (float)M_PI + jitter;
            Vec3 spawn(58.0f * cosf(angle), 0.0f, 58.0f * sinf(angle));
            float health = 100.0f * powf(1.6f, (float)(wave - 1));
            float speed = (std::min)(7.0f + 0.6f * (wave - 1), 11.0f);
            if (haveTrex) trex.respawn(spawn, health, speed);
            gameState = GameState::Playing;
        };

    while (true)
    {
        core.beginFrame();
        win.processMessages();
        if (win.keys[VK_ESCAPE]) break;

        bool inGame = (gameState == GameState::Playing || gameState == GameState::WaveBreak);
        float dt = timer.dt();
        totalTime += dt;

        bench.handleInput(win, camera, core);
        if (bench.recording)
        {
            if (bench.flying) bench.driveCamera(camera);
            camera.firstFrame = true;     
        }
        else if (inGame && !playerDead)
        {
            camera.update(win, dt);
        }
        else if (gameState == GameState::Menu)
        {
            camera.yaw += dt * 0.08f;//title scren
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

        float sunSpeed = win.keys['L'] ? 0.8f : 0.035f;
        sunAngle += dt * sunSpeed;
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
        bool shot = gun.update(dt, win, moving, sprinting, !bench.recording && !playerDead && inGame);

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

            if (hit == 2) {
                trex.takeDamage(10.0f);
                hitMarker = 0.15f;
				score += 10;
            }

            if (hit != 0)
            {
                Vec3 hitPoint = origin + dir * bestT;
                Vec3 back = dir * -1.0f;
                if (hit == 2) particles.impact(hitPoint, back, 1.0f, 0.25f, 0.1f);
                else          particles.impact(hitPoint, back, 1.0f, 0.8f, 0.4f);
            }
            particles.muzzleFlash(gun.getMuzzle(camera, gunFov, 60.0f), dir);
        }
        particles.update(dt);

        if (haveTrex)
        {
            Vec3 trexTarget = (bench.recording || trexFrozen || !inGame) ? Vec3(1000.0f, 0.0f, 1000.0f) : camera.position;
            trex.update(dt, trexTarget);

            if (trex.hitPlayer && !playerDead)
            {
                playerHealth -= trex.attackDamage;
                damageFlash = 0.6f;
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

        // game state machine
        if ((gameState == GameState::Menu || gameState == GameState::GameOver) && bench.pressed(win, VK_RETURN))
        {
            startNewGame();
        }
        else if (gameState == GameState::Playing)
        {
            if (playerDead) 
            {
				gameState = GameState::GameOver;
                if (haveTrex) trex.agroTimer = 0.0f;
            }
			else if (haveTrex && trex.isDead())
			{
				score += 100 * wave;
				playerHealth = (std::min)(100.f, playerHealth + 25.0f);
				gun.ammo = gun.magazineSize;
                waveBreakTimer = 6.0f;
				gameState = GameState::WaveBreak;
			}
        }
		else if (gameState == GameState::WaveBreak)
		{
			waveBreakTimer -= dt;
			if (waveBreakTimer <= 0.0f) spawnNextWave();
		}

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
        if (inGame)
        {
            core.getCommandList()->ClearDepthStencilView(core.dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, NULL);
            Matrix gunProjection = Matrix::Perspective(gunFov, (float)WIDTH / (float)HEIGHT, 0.01f, 10.0f);
            Matrix gunVP = gunProjection.mul(view);
            gun.draw(&core, &psos, &shaders, &textures, camera, gunVP);
        }

        // hud
        damageFlash -= dt;
        hitMarker -= dt;
        float W = (float)WIDTH;
        float H = (float)HEIGHT;
        hud.begin();
        char text[128];

        if (gameState == GameState::Menu)
        {
            // title screen
            hud.rect(0, 0, W, H, 0.0f, 0.0f, 0.0f, 0.55f);
            drawTextCentred(hud, "CALL OF DINO", W * 0.5f, H * 0.14f, 14, 1.0f, 0.85f, 0.3f, 1.0f);
            drawTextCentred(hud, "TYRANNOSAURUS TEX", W * 0.5f, H * 0.14f + 125, 8, 1.0f, 0.6f, 0.2f, 1.0f);
            drawTextCentred(hud, "SURVIVE AS MANY WAVES AS YOU CAN", W * 0.5f, H * 0.14f + 215, 4, 1, 1, 1, 0.9f);
            float pulse = 0.7f + 0.3f * sinf(totalTime * 4.0f);   // gently flashing
            drawTextCentred(hud, "PRESS ENTER TO START", W * 0.5f, H * 0.5f, 7, 1, 1, 1, pulse);
            drawTextCentred(hud, "WASD MOVE - MOUSE AIM - SHIFT SPRINT", W * 0.5f, H * 0.72f, 4, 0.85f, 0.85f, 0.85f, 0.9f);
            drawTextCentred(hud, "LEFT CLICK SHOOT - R RELOAD - ESC QUIT", W * 0.5f, H * 0.72f + 45, 4, 0.85f, 0.85f, 0.85f, 0.9f);
        }
        else
        {
            if (inGame)
            {
                // crosshair
                float cr = 1.0f, cg = 1.0f, cb = 1.0f;
                if (hitMarker > 0.0f) { cg = 0.2f; cb = 0.2f; }
                float cx = W * 0.5f, cy = H * 0.5f;
                hud.rect(cx - 14, cy - 1, 9, 2, cr, cg, cb, 0.9f); // left
                hud.rect(cx + 5, cy - 1, 9, 2, cr, cg, cb, 0.9f);  // right
                hud.rect(cx - 1, cy - 14, 2, 9, cr, cg, cb, 0.9f); // top
                hud.rect(cx - 1, cy + 5, 2, 9, cr, cg, cb, 0.9f);  // bottom

                // players health bar
                float hp = playerHealth / 100.0f;
                drawText(hud, "HEALTH", 30, H - 80, 3.0f, 1.0f, 1.0f, 1.0f, 0.9f);
                hud.bar(30, H - 50, 260, 18, hp, 1.0f - hp, hp, 0.1f);

                // the players ammo
                drawText(hud, "AMMO", W - 30 - textWidth("AMMO", 3), H - 80, 3.0f, 1.0f, 1.0f, 1.0f, 0.9f);
                for (int i = 0; i < gun.magazineSize; i++)
                {
                    float x = W - 30 - (gun.magazineSize - i) * 8.0f;
                    bool full = i < gun.ammo;
                    hud.rect(x, H - 50, 6, 18, full ? 1.0f : 0.3f, full ? 0.85f : 0.3f, 0.3f, full ? 0.95f : 0.5f);
                }

                // t rex health appears once agroed
                if (haveTrex && !trex.isDead() && (trex.state != TRexState::Idle || trex.health < trex.maxHealth))
                {
                    hud.bar(W * 0.5f - 200, 30, 400, 14, trex.health / trex.maxHealth, 0.85f, 0.1f, 0.1f);
                }

                //wave
                sprintf_s(text, "WAVE %d", wave);
                drawText(hud, text, 30, 25, 4, 1, 1, 1, 0.95f);
                sprintf_s(text, "SCORE %d", score);
                drawText(hud, text, W - 30 - textWidth(text, 4), 25, 4, 1.0f, 0.85f, 0.3f, 0.95f);
            }

            // between waves
            if (gameState == GameState::WaveBreak)
            {
                sprintf_s(text, "WAVE %d CLEARED!", wave);
                drawTextCentred(hud, text, W * 0.5f, H * 0.3f, 8, 1.0f, 0.85f, 0.3f, 1.0f);
                sprintf_s(text, "NEXT WAVE IN %d", (int)ceilf(waveBreakTimer));   // ceil: 5.2 s shows as 6
                drawTextCentred(hud, text, W * 0.5f, H * 0.3f + 80, 5, 1, 1, 1, 0.9f);
            }

            // red flash when damaged
            if (damageFlash > 0.0f)
            {
                float a = damageFlash / 0.6f * 0.6f;
                float t = 40.0f;   // thickness
                hud.rect(0, 0, W, t, 0.8f, 0.0f, 0.0f, a);
                hud.rect(0, H - t, W, t, 0.8f, 0.0f, 0.0f, a);
                hud.rect(0, t, t, H - 2 * t, 0.8f, 0.0f, 0.0f, a);
                hud.rect(W - t, t, t, H - 2 * t, 0.8f, 0.0f, 0.0f, a);
            }

            // game over screen
            if (gameState == GameState::GameOver)
            {
                hud.rect(0, 0, W, H, 0.35f, 0.0f, 0.0f, 0.55f);
                drawTextCentred(hud, "YOU WERE EATEN", W * 0.5f, H * 0.3f, 12, 1.0f, 0.3f, 0.2f, 1.0f);
                sprintf_s(text, "WAVES SURVIVED: %d", wave - 1);
                drawTextCentred(hud, text, W * 0.5f, H * 0.45f, 6, 1, 1, 1, 0.95f);
                sprintf_s(text, "SCORE: %d", score);
                drawTextCentred(hud, text, W * 0.5f, H * 0.45f + 70, 6, 1.0f, 0.85f, 0.3f, 0.95f);
                float pulse = 0.7f + 0.3f * sinf(totalTime * 4.0f);
                drawTextCentred(hud, "PRESS ENTER TO PLAY AGAIN", W * 0.5f, H * 0.6f, 5, 1, 1, 1, pulse);
            }
        }

        hud.draw(&core, &psos, &shaders, W, H);

        char status[128];
        sprintf_s(status, "HP %.0f | Ammo %d/%d | T-Rex %.0f",
                  playerHealth, gun.ammo, gun.magazineSize, haveTrex ? trex.health : 0.0f);
        bench.status = status;

        core.finishFrame();
    }

    core.flushGraphicsQueue();
    return 0;
}