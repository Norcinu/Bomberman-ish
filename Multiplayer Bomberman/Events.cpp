#include "Events.h"
#include "Messenger.h"

#include <iostream>
#include <string>

Events::Events(void) : running(true), key_table{}, event{}
{
    keymapping.insert(std::make_pair(SDLK_w, EVT_FORWARD));
    keymapping.insert(std::make_pair(SDLK_s, EVT_BACKWARD));
    keymapping.insert(std::make_pair(SDLK_a, EVT_LEFT));
    keymapping.insert(std::make_pair(SDLK_d, EVT_RIGHT));
    keymapping.insert(std::make_pair(SDLK_SPACE, EVT_ACTION));
    keymapping.insert(std::make_pair(SDLK_g, EVT_TOGGLE_SOUND_STREAM));
    keymapping.insert(std::make_pair(SDLK_UP, EVT_VOLUME_UP));
    keymapping.insert(std::make_pair(SDLK_DOWN, EVT_VOLUME_DOWN));
    keymapping.insert(std::make_pair(SDLK_RIGHT, EVT_NEXT_SONG));
    keymapping.insert(std::make_pair(SDLK_LEFT, EVT_PREVIOUS_SONG));
}

Events::~Events(void)
{
}

void Events::Update(Messenger *msg)
{
    while (SDL_PollEvent(&event))
    {
        if (event.type == SDL_QUIT ||
            (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE))
        {
            running = false;
            continue;
        }

        if (event.type != SDL_KEYDOWN)
        {
            continue;
        }

        const auto it = keymapping.find(event.key.keysym.sym);
        if (it == keymapping.end())
        {
            continue;
        }

        EventMessage_t message{};
        switch (it->second)
        {
        case EVT_FORWARD:
            FillMessage(&message, 0, EventMessage_t::FORWARD);
            break;
        case EVT_BACKWARD:
            FillMessage(&message, 0, EventMessage_t::BACK);
            break;
        case EVT_LEFT:
            FillMessage(&message, 0, EventMessage_t::LEFT);
            break;
        case EVT_RIGHT:
            FillMessage(&message, 0, EventMessage_t::RIGHT);
            break;
        case EVT_ACTION:
            FillMessage(&message, 0, EventMessage_t::DROP_BOMB);
            break;
        default:
            continue;
        }

        msg->AddMessage(message);
    }
}

void Events::SetKeyMap()
{
    std::string line;
    while (line.empty() && std::getline(std::cin, line))
    {
    }

    if (line.size() < 5)
    {
        return;
    }

    keymapping.clear();
    keymapping.insert(std::make_pair(line[0], EVT_FORWARD));
    keymapping.insert(std::make_pair(line[1], EVT_BACKWARD));
    keymapping.insert(std::make_pair(line[2], EVT_LEFT));
    keymapping.insert(std::make_pair(line[3], EVT_RIGHT));
    keymapping.insert(std::make_pair(line[4], EVT_ACTION));
}

void Events::FillMessage(EventMessage_t *out, const int id,
    const EventMessage_t::EventType ev)
{
    out->id = id;
    out->event_type = ev;
    out->time_stamp = my_timer.Seconds();
}
