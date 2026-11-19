#include "tle/gameplay/World.hpp"
#include "tle/platform/KeyboardInputAdapter.hpp"
#include <SDL3/SDL.h>
#include <iostream>

int main() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL video init failed: " << SDL_GetError() << '\n';
        return 1;
    }
    SDL_Window* window = SDL_CreateWindow("TRACELOOM SDL smoke", 320, 240, SDL_WINDOW_HIDDEN);
    if (!window) {
        std::cerr << "SDL hidden window creation failed: " << SDL_GetError() << '\n';
        SDL_Quit();
        return 2;
    }
    tle::gameplay::World world{4, 4};
    tle::gameplay::EntityDescriptor player{};
    player.position = {1, 1};
    player.actor = tle::gameplay::ActorKind::Player;
    const auto spawned = world.Spawn(player);
    if (!spawned.id.IsValid()) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 3;
    }
    tle::platform::KeyboardInputAdapter adapter{};
    SDL_Event event{};
    event.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    event.window.windowID = SDL_GetWindowID(window);
    if (!SDL_PushEvent(&event)) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 4;
    }
    event.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
    if (!SDL_PushEvent(&event)) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 5;
    }
    SDL_PumpEvents();
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST || event.type == SDL_EVENT_WINDOW_FOCUS_GAINED) {
            adapter.Reset();
        }
    }
    const auto poll = adapter.Poll(world, spawned.id, world.Tick() + 1);
    if (!poll.Succeeded() || poll.queued != 0) {
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 6;
    }
    SDL_DestroyWindow(window);
    SDL_Quit();
    std::cout << "SDL hidden-window, focus event queue, and keyboard adapter smoke passed\n";
    return 0;
}
