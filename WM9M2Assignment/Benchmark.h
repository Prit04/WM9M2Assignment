#pragma once
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
#include "Math.h"
#include "Window.h"
#include "Core.h"
#include "Camera.h"
#include "Level.h"
#include "Lighting.h"

struct Viewpoint
{
    const char* name;
    Vec3 position;
    float yaw;
    float pitch;
};

class Benchmark
{
public:
    Viewpoint views[5] = {
        { "1_spawn",       Vec3(0.0f, 1.7f, -20.0f), 0.0f,     -0.05f },
        { "2_grass_field", Vec3(0.0f, 1.7f, 0.0f),   0.0f,     -0.30f },
        { "3_trees",       Vec3(0.0f, 1.7f, -5.0f),  -0.93f,    0.10f },
        { "4_containers",  Vec3(0.0f, 1.7f, 2.0f),   1.37f,     0.00f },
        { "5_map_edge",    Vec3(0.0f, 1.7f, -75.0f), 3.14159f,  0.35f },
    };

    std::vector<Vec3> path = {
        Vec3(0.0f, 1.7f, -20.0f), Vec3(0.0f, 1.7f, 0.0f),   Vec3(-20.0f, 1.7f, 10.0f),
        Vec3(-40.0f, 1.7f, 35.0f), Vec3(0.0f, 1.7f, 40.0f), Vec3(35.0f, 1.7f, 20.0f),
        Vec3(15.0f, 1.7f, -5.0f),  Vec3(0.0f, 1.7f, -20.0f) };

    bool recording = false;
    bool flying = false;
    float recordTime = 0.0f;
    float recordLength = 0.0f;
    std::string viewName = "free";
    std::string runLabel;
    std::vector<float> frameMs;
    std::vector<Vec3> framePositions;
    int runNumber = 1;

    int drawCalls = 0;
    int instanceCount = 0;
    float loadSeconds = 0.0f;

    float titleTimer = 0.0f;
    int titleFrames = 0;
    std::string message;
    float messageTimer = 0.0f;
    bool wasDown[256] = {};

    void init()
    {
        std::ifstream f("benchmark_summary.csv");
        std::string line;
        int lines = 0;
        while (std::getline(f, line)) lines++;
        runNumber = (lines > 0) ? lines : 1;
    }

    void countScene(Level& level, int trexMeshCount)
    {
        drawCalls = 1 + trexMeshCount;
        instanceCount = 0;
        for (int i = 0; i < level.objects.size(); i++)
        {
            drawCalls += (int)level.models[level.objects[i].model]->meshes.size();
        }
        for (auto& g : level.instanceGroups)
        {
            if (!g.second.model) continue;
            drawCalls += (int)g.second.model->meshes.size();
            instanceCount += (int)g.second.worlds.size();
        }
    }

    bool pressed(Window& win, int key)
    {
        bool down = win.keys[key];
        bool result = down && !wasDown[key];
        wasDown[key] = down;
        return result;
    }

    void handleInput(Window& win, Camera& camera, Core& core)
    {
        for (int i = 0; i < 5; i++)
        {
            if (pressed(win, '1' + i) && !recording)
            {
                camera.position = views[i].position;
                camera.yaw = views[i].yaw;
                camera.pitch = views[i].pitch;
                viewName = views[i].name;
            }
        }
        if (pressed(win, 'V'))
        {
            core.syncInterval = (core.syncInterval == 0) ? 1 : 0;
        }
        if (pressed(win, VK_F5) && !recording) start(false, 10.0f, camera, core);
        if (pressed(win, VK_F6) && !recording) start(true, 30.0f, camera, core);
    }

    void start(bool flyThrough, float seconds, Camera& camera, Core& core)
    {
        recording = true;
        flying = flyThrough;
        recordTime = 0.0f;
        recordLength = seconds;
        frameMs.clear();
        framePositions.clear();

        if (flying)
        {
            runLabel = "flythrough";
        }
        else
        {
            runLabel = viewName;
            for (int i = 0; i < 5; i++)
            {
                if (viewName == views[i].name)
                {
                    float dx = camera.position.x - views[i].position.x;
                    float dz = camera.position.z - views[i].position.z;
                    if (dx * dx + dz * dz > 0.01f) runLabel = "free";
                }
            }
            if (runLabel == "free")
            {
                char buf[64];
                sprintf_s(buf, "pos(%.0f;%.0f)", camera.position.x, camera.position.z);
                runLabel = buf;
            }
        }
    }

    void driveCamera(Camera& camera)
    {
        int segments = (int)path.size() - 1;
        float f = (recordTime / recordLength) * segments;
        int s = (std::min)((int)f, segments - 1);
        float u = f - (float)s;
        Vec3 a = path[s];
        Vec3 b = path[s + 1];
        camera.position = Vec3(a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u, a.z + (b.z - a.z) * u);
        camera.yaw = atan2f(b.x - a.x, b.z - a.z);
        camera.pitch = -0.1f;
    }

    void recordFrame(float dt, Camera& camera, Core& core)
    {
        if (!recording) return;
        frameMs.push_back(dt * 1000.0f);
        framePositions.push_back(camera.position);
        recordTime += dt;
        if (recordTime >= recordLength)
        {
            finish(core);
        }
    }

    void finish(Core& core)
    {
        recording = false;
        int n = (int)frameMs.size();
        if (n == 0) return;

        double total = 0.0;
        float bestMs = 1e9f;
        float worstMs = 0.0f;
        for (int i = 0; i < n; i++)
        {
            total += frameMs[i];
            bestMs = (std::min)(bestMs, frameMs[i]);
            worstMs = (std::max)(worstMs, frameMs[i]);
        }
        double avgMs = total / n;

        std::vector<float> sorted = frameMs;
        std::sort(sorted.begin(), sorted.end(), std::greater<float>());
        int worstCount = (std::max)(1, n / 100);
        double worstTotal = 0.0;
        for (int i = 0; i < worstCount; i++) worstTotal += sorted[i];
        double onePercentLowFps = 1000.0 / (worstTotal / worstCount);

        bool newFile = !std::ifstream("benchmark_summary.csv").good();
        FILE* f = fopen("benchmark_summary.csv", "a");
        if (f)
        {
            if (newFile)
            {
                fprintf(f, "run,test,vsync,normal_mapping,draw_calls,instances,load_seconds,frames,seconds,"
                    "avg_fps,avg_ms,best_ms,worst_ms,one_percent_low_fps\n");
            }
            fprintf(f, "%d,%s,%s,%s,%d,%d,%.2f,%d,%.2f,%.1f,%.3f,%.3f,%.3f,%.1f\n",
                runNumber, runLabel.c_str(), core.syncInterval ? "on" : "off",
                sceneLighting().normalMapping > 0.5f ? "on" : "off",
                drawCalls, instanceCount, loadSeconds, n, recordTime,
                1000.0 / avgMs, avgMs, bestMs, worstMs, onePercentLowFps);
            fclose(f);
        }

        if (flying)
        {
            char name[64];
            sprintf_s(name, "flythrough_%d.csv", runNumber);
            FILE* ff = fopen(name, "w");
            if (ff)
            {
                fprintf(ff, "frame,time_s,ms,fps,x,z\n");
                float t = 0.0f;
                for (int i = 0; i < n; i++)
                {
                    t += frameMs[i] / 1000.0f;
                    fprintf(ff, "%d,%.3f,%.3f,%.1f,%.2f,%.2f\n", i, t, frameMs[i],
                        1000.0f / frameMs[i], framePositions[i].x, framePositions[i].z);
                }
                fclose(ff);
            }
        }

        char buf[128];
        sprintf_s(buf, "SAVED run %d (%s): avg %.0f FPS / %.2f ms", runNumber, runLabel.c_str(),
            1000.0 / avgMs, avgMs);
        message = buf;
        messageTimer = 4.0f;
        runNumber++;
    }

    void updateTitle(float dt, Window& win, Core& core, Camera& camera)
    {
        titleTimer += dt;
        titleFrames++;
        if (messageTimer > 0.0f) messageTimer -= dt;
        if (titleTimer < 0.5f) return;

        float fps = titleFrames / titleTimer;
        float ms = 1000.0f * titleTimer / titleFrames;
        titleTimer = 0.0f;
        titleFrames = 0;

        char title[256];
        if (recording)
        {
            sprintf_s(title, "RECORDING %s  %.1f / %.0f s  |  %.0f FPS  %.2f ms",
                runLabel.c_str(), recordTime, recordLength, fps, ms);
        }
        else if (messageTimer > 0.0f)
        {
            sprintf_s(title, "%s", message.c_str());
        }
        else
        {
            sprintf_s(title, "Game | %.0f FPS | %.2f ms | vsync %s | draws %d | instances %d | pos (%.1f, %.1f) | %s",
                fps, ms, core.syncInterval ? "ON" : "off", drawCalls, instanceCount,
                camera.position.x, camera.position.z, viewName.c_str());
        }
        SetWindowTextA(win.hwnd, title);
    }
};