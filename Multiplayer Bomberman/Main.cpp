#include "Engine.h"
#include "SplashState.h"
#include "Visualisation.h"

#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char *argv[])
{
    SDL_SetMainReady();

    if (argc == 2 && std::string(argv[1]) == "--smoke-test")
    {
        Visualisation renderer;
        if (!renderer.Initialise(480, 640))
        {
            std::cerr << "SDL startup failed: " << SDL_GetError() << '\n';
            return 1;
        }

        renderer.BeginScene();
        renderer.EndScene();
        return 0;
    }

    char *base_path = SDL_GetBasePath();
    if (base_path != nullptr)
    {
        const std::filesystem::path executable_dir(base_path);
        SDL_free(base_path);

        if (std::filesystem::is_directory(executable_dir / "data"))
        {
            std::filesystem::current_path(executable_dir);
        }
    }

    if (!std::filesystem::is_regular_file("data/bitmaps/splash.spr"))
    {
        std::cerr << "Missing game assets. Place the original data directory beside "
            "the executable or set BOMBERMAN_DATA_DIR when configuring CMake.\n";
        return 1;
    }

    Engine engine;
    if (!engine.Initialise())
    {
        std::cerr << "SDL startup failed: " << SDL_GetError() << '\n';
        return 1;
    }

    engine.ChangeState(SplashState::GetInstance());
    if (!engine.IsRunning())
    {
        return 1;
    }

    while (engine.IsRunning())
    {
        engine.HandleEvents();

        if (!engine.IsRunning())
        {
            break;
        }

        engine.Update();
        engine.Render();
    }

    return 0;
}
