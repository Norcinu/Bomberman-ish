#include "Events.h"
#include "Messenger.h"
#include "Sprite.h"
#include "Timer.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>

namespace
{
    bool Check(bool condition, const char *message)
    {
        if (!condition)
        {
            std::cerr << message << '\n';
        }

        return condition;
    }
}

int main()
{
    SDL_SetMainReady();
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0)
    {
        std::cerr << SDL_GetError() << '\n';
        return 1;
    }

    bool passed = true;
    Timer timer;
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    passed &= Check(timer.Seconds() > 0.0 && timer.Seconds() < 1.0,
        "Timer must retain subsecond precision");
    timer.Reset();
    passed &= Check(timer.Milliseconds() < 20.0, "Reset must restart the timer");

    const auto directory = std::filesystem::temp_directory_path() /
        ("bomberman-tests-" + std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directory(directory);
    const auto bitmap_path = directory / "sprite.bmp";
    SDL_Surface *bitmap = SDL_CreateRGBSurfaceWithFormat(0, 32, 32, 32,
        SDL_PIXELFORMAT_RGBA32);
    passed &= Check(bitmap != nullptr, "Create test bitmap");
    if (bitmap != nullptr)
    {
        passed &= Check(SDL_SaveBMP(bitmap, bitmap_path.string().c_str()) == 0,
            "Save test bitmap");
        SDL_FreeSurface(bitmap);
    }

    for (const char *newline : {"\n", "\r\n"})
    {
        const auto config_path = directory / "sprite.spr";
        std::ofstream config(config_path, std::ios::binary);
        config << "# Test sprite" << newline << newline
            << "bitmap " << bitmap_path.generic_string() << newline
            << "width 32" << newline << "height 32" << newline
            << "start 0" << newline;
        config.close();

        Sprite sprite;
        passed &= Check(sprite.Load(config_path.string()),
            "Sprite config must accept LF and CRLF without truncating filenames");
    }

    const auto invalid_path = directory / "invalid.spr";
    std::ofstream(invalid_path) << "# Empty config\n\n";
    Sprite invalid;
    passed &= Check(!invalid.Load(invalid_path.string()),
        "Incomplete sprite config must fail cleanly");
    std::filesystem::remove_all(directory);

    Events events;
    Messenger messages;
    events.Update(&messages);
    passed &= Check(messages.IsEmpty(), "Empty polling must not read stale keyboard events");

    SDL_Event key{};
    key.type = SDL_KEYDOWN;
    key.key.keysym.sym = SDLK_w;
    SDL_PushEvent(&key);
    events.Update(&messages);
    passed &= Check(!messages.IsEmpty(), "SDL2 keyboard events must reach the game");
    if (!messages.IsEmpty())
    {
        passed &= Check(messages.PopFront().event_type == EventMessage_t::FORWARD,
            "W must move forwards");
    }

    events.Update(&messages);
    passed &= Check(messages.IsEmpty(), "Empty polling must not replay the last key");

    key.key.keysym.sym = SDLK_ESCAPE;
    SDL_PushEvent(&key);
    events.Update(&messages);
    passed &= Check(!events.Running(), "Escape must stop the event loop");

    Events closing_events;
    SDL_Event quit{};
    quit.type = SDL_QUIT;
    SDL_PushEvent(&quit);
    closing_events.Update(&messages);
    passed &= Check(!closing_events.Running(), "Window close must stop the event loop");

    SDL_Quit();
    return passed ? 0 : 1;
}
