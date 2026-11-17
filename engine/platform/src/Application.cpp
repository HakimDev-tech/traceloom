#include "tle/platform/Application.hpp"

#include "tle/core/Extent2D.hpp"

#include <SDL3/SDL.h>

#include <iostream>
#include <memory>

namespace tle::platform {
namespace {

constexpr tle::core::Extent2D kWindowExtent{960U, 540U};
constexpr SDL_FRect kDemoRectangle{400.0F, 220.0F, 160.0F, 100.0F};
constexpr Sint32 kFrameWaitMilliseconds{16};

struct SdlLifetime final {
    ~SdlLifetime() {
        SDL_Quit();
    }
};

using WindowPtr = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>;
using RendererPtr = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>;

[[nodiscard]] bool RenderFrame(SDL_Renderer* renderer) noexcept {
    if (!SDL_SetRenderDrawColor(renderer, 18U, 24U, 38U, 255U)) {
        return false;
    }

    if (!SDL_RenderClear(renderer)) {
        return false;
    }

    if (!SDL_SetRenderDrawColor(renderer, 104U, 190U, 170U, 255U)) {
        return false;
    }

    if (!SDL_RenderFillRect(renderer, &kDemoRectangle)) {
        return false;
    }

    return SDL_RenderPresent(renderer);
}

} // namespace

int Application::Run() noexcept {
    if (!kWindowExtent.IsValid()) {
        std::cerr << "Invalid window dimensions.\n";
        return 1;
    }

    [[maybe_unused]] const SdlLifetime sdlLifetime{};
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL initialization failed: " << SDL_GetError() << '\n';
        return 1;
    }

    WindowPtr window{
        SDL_CreateWindow(
            "TRACELOOM - TLE foundation",
            static_cast<int>(kWindowExtent.width),
            static_cast<int>(kWindowExtent.height),
            SDL_WINDOW_RESIZABLE
        ),
        SDL_DestroyWindow
    };

    if (!window) {
        std::cerr << "SDL window creation failed: " << SDL_GetError() << '\n';
        return 2;
    }

    RendererPtr renderer{SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer};
    if (!renderer) {
        std::cerr << "SDL renderer creation failed: " << SDL_GetError() << '\n';
        return 3;
    }

    bool running = true;
    while (running) {
        SDL_Event event{};
        if (SDL_WaitEventTimeout(&event, kFrameWaitMilliseconds)) {
            do {
                if (event.type == SDL_EVENT_QUIT ||
                    event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                    running = false;
                }
            } while (running && SDL_PollEvent(&event));
        }

        if (running && !RenderFrame(renderer.get())) {
            std::cerr << "SDL rendering failed: " << SDL_GetError() << '\n';
            return 4;
        }
    }

    return 0;
}

} // namespace tle::platform
