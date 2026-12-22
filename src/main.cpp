#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#include <cmath>

#ifdef _WIN32
#include <windows.h>
#endif

#include "platform/Window.h"
#include "render/Renderer.h"
#include "world/World.h"
#include "game/Game.h"
#include "core/Log.h"

using namespace c18;

int main(int argc, char** argv) {
    (void)argc; (void)argv;
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif
    LogMsg("=== 18: Свободный Город — вертикальный срез ===");

    Window win;
    if (!win.Init(1280, 720, "18: Свободный Город")) {
        LogMsg("Не удалось создать окно/контекст OpenGL 3.3 (нужен драйвер с OpenGL 3.3)");
        return 1;
    }
    LogMsg("OpenGL: %s", (const char*)glGetString(GL_VERSION));

    Renderer renderer;
    if (!renderer.Init(1024)) {
        LogMsg("Renderer::Init не удался");
        win.Shutdown();
        return 1;
    }

    World world;
    Game game;
    if (!game.Init(&world, &renderer, "data")) {
        LogMsg("Game::Init не удался");
        renderer.Shutdown();
        win.Shutdown();
        return 1;
    }

    std::vector<Instance> instances;
    instances.reserve(4096);

    // предыдущие состояния клавиш для фронтов нажатия
    bool prevE = false, prevF = false, prevF5 = false, prevF9 = false, prev1 = false, prevEsc = false;
    double prevTime = win.Time();
    double fpsAccum = 0;
    int fpsFrames = 0;
    double fpsTimer = 0;
    double fpsValue = 0;
    double titleTimer = 0;

    while (!win.ShouldClose()) {
        win.Poll();

        double now = win.Time();
        double dt = now - prevTime;
        prevTime = now;
        if (dt > 0.1) dt = 0.1;

        Input in;
        in.fwd = win.Key(GLFW_KEY_W) || win.Key(GLFW_KEY_UP);
        in.back = win.Key(GLFW_KEY_S) || win.Key(GLFW_KEY_DOWN);
        in.left = win.Key(GLFW_KEY_A) || win.Key(GLFW_KEY_LEFT);
        in.right = win.Key(GLFW_KEY_D) || win.Key(GLFW_KEY_RIGHT);
        in.run = win.Key(GLFW_KEY_LEFT_SHIFT);
        in.crouch = win.Key(GLFW_KEY_C);
        in.handbrake = win.Key(GLFW_KEY_SPACE);

        bool kE = win.Key(GLFW_KEY_E);
        bool kF = win.Key(GLFW_KEY_F);
        bool kF5 = win.Key(GLFW_KEY_F5);
        bool kF9 = win.Key(GLFW_KEY_F9);
        bool k1 = win.Key(GLFW_KEY_1);
        bool kEsc = win.Key(GLFW_KEY_ESCAPE);

        in.interact = kE && !prevE;
        in.enterCar = kF && !prevF;
        in.save = kF5 && !prevF5;
        in.load = kF9 && !prevF9;
        in.toggleQuality = k1 && !prev1;
        in.quit = kEsc && !prevEsc;
        prevE = kE; prevF = kF; prevF5 = kF5; prevF9 = kF9; prev1 = k1; prevEsc = kEsc;

        if (in.quit) break;

        game.Update(dt, in);
        world.Update(game.PlayerX(), game.PlayerZ(), game.LoadRadius());

        float viewDist = game.ViewDistance();
        game.BuildRender(instances, viewDist);

        Camera cam;
        Env env;
        game.CameraFor(cam, env);
        env.fogStart = viewDist * 0.35f;
        env.fogEnd = viewDist;

        renderer.Render(cam, instances, env);

        // FPS
        fpsAccum += dt; fpsFrames++; fpsTimer += dt;
        if (fpsTimer >= 0.5) {
            fpsValue = (double)fpsFrames / std::max(1e-6, fpsAccum);
            fpsAccum = 0; fpsFrames = 0; fpsTimer = 0;
        }
        titleTimer += dt;
        if (titleTimer >= 0.5) {
            titleTimer = 0;
            std::string hud = game.Hud(fpsValue, renderer.DrawCalls(), renderer.InstanceCount());
            win.SetTitle(hud);
        }

        win.Swap();
    }

    renderer.Shutdown();
    win.Shutdown();
    LogMsg("Выход");
    return 0;
}
