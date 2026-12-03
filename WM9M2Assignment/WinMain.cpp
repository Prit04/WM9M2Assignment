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

#include "GamesEngineeringBase.h"

#define LOAD_GEM_MODEL 1
#if LOAD_GEM_MODEL
#include "StaticMesh.h"
#endif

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



    Plane plane;
    plane.init(&core);
    Cube cube;
    cube.init(&core);
    Sphere sphere;
    sphere.init(&core, 16, 32, 1.0f);


    Matrix projection = Matrix::Perspective(60.0f, (float)WIDTH / (float)HEIGHT, 0.1f, 1000.0f);

    GamesEngineeringBase::Timer timer;
    float t = 0;

    while (true)
    {
        core.beginFrame();
        win.processMessages();
        if (win.keys[VK_ESCAPE]) break;

        t += timer.dt();

        Vec3 from = Vec3(11.0f * cosf(t * 0.5f), 5.0f, 11.0f * sinf(t * 0.5f));
        Matrix view = Matrix::LookAt(from, Vec3(0, 1, 0), Vec3(0, 1, 0));
        Matrix vp = projection.mul(view);

        core.beginRenderPass();  



        core.finishFrame();
    }

    core.flushGraphicsQueue();
    return 0;
}
