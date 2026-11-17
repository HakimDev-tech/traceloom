#include <SDL3/SDL_main.h>

#include "tle/platform/Application.hpp"

int main(int, char*[]) {
    tle::platform::Application application;
    return application.Run();
}
