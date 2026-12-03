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

extern "C" {
    _declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001; 
}

#define WIDTH 1024
#define HEIGHT 1024

#define TREE_FILE      "Models/acacia.gem"
#define CONTAINER_FILE "Models/Containers.gem"

static void setMatrices(ShaderManager& shaders, const std::string& shaderName, Matrix& world, Matrix& vp)
{
    shaders.updateConstantVS(shaderName, "staticMeshBuffer", "W", &world);
    shaders.updateConstantVS(shaderName, "staticMeshBuffer", "VP", &vp);
}

static bool loadModel(StaticMesh& mesh, Core& core, const char* filename, TextureManager& textures)
{
    if (!TextureManager::fileExists(filename))
    {
        MessageBoxA(NULL, filename, "Model not found", MB_OK);
        return false;
    }
    mesh.load(&core, filename, &textures);
    return true;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow)
{
    Window win;
    win.create(WIDTH, HEIGHT, "Game");

    Core core;
    core.init(win.hwnd, WIDTH, HEIGHT);

    ShaderManager shaders;
    if (!shaders.load(&core, TEXTURED_SHADER, "StaticVS.hlsl", "TexturedPS.hlsl") ||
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

    TextureManager textures;
    int groundTex = textures.load(&core, "Models/Textures/mossybark02_ALB.png");

    Plane ground;
    ground.init(&core);

    StaticMesh tree;
    bool haveTree = loadModel(tree, core, TREE_FILE, textures);
    StaticMesh containers;
    bool haveContainers = loadModel(containers, core, CONTAINER_FILE, textures);

    Matrix projection = Matrix::Perspective(60.0f, (float)WIDTH / (float)HEIGHT, 0.1f, 1000.0f);

    GamesEngineeringBase::Timer timer;
    float t = 0;

    while (true)
    {
        core.beginFrame();
        win.processMessages();
        if (win.keys[VK_ESCAPE]) break;

        t += timer.dt();

        Vec3 from = Vec3(15.0f * cosf(t * 0.3f), 6.0f, 15.0f * sinf(t * 0.3f));
        Matrix view = Matrix::LookAt(from, Vec3(0, 1, 0), Vec3(0, 1, 0));
        Matrix vp = projection.mul(view);

        core.beginRenderPass();   

        Matrix groundWorld = Matrix::Scale(Vec3(4.0f, 1.0f, 4.0f));
        setMatrices(shaders, TEXTURED_SHADER, groundWorld, vp);
        shaders.updateTexturePS(&core, TEXTURED_SHADER, "tex", groundTex);
        ground.draw(&core, &psos, &shaders);

        if (haveTree)
        {
            Matrix treeWorld = Matrix::Translation(Vec3(-4.0f, 0.0f, 0.0f))
                .mul(Matrix::Scale(Vec3(0.01f, 0.01f, 0.01f)));
            setMatrices(shaders, TEXTURED_SHADER, treeWorld, vp);
            tree.draw(&core, &psos, &shaders, &textures);
        }

        if (haveContainers)
        {
            Matrix containerWorld = Matrix::Translation(Vec3(5.0f, 0.0f, 0.0f))
                .mul(Matrix::Scale(Vec3(0.01f, 0.01f, 0.01f)));
            setMatrices(shaders, TEXTURED_SHADER, containerWorld, vp);
            containers.draw(&core, &psos, &shaders, &textures);
        }

        core.finishFrame();
    }

    core.flushGraphicsQueue();
    return 0;
}