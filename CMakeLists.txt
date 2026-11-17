cmake_minimum_required(VERSION 3.25)

project(TRACELOOM VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
include(CTest)

option(TLE_BUILD_GAME "Build the TRACELOOM application" ON)
option(TLE_BUILD_TESTS "Build TLE unit tests" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(TLE_BUILD_GAME)
    set(FETCHCONTENT_UPDATES_DISCONNECTED ON CACHE BOOL "Do not update already-fetched pinned dependencies" FORCE)

    # SDL3 is built from an immutable upstream release commit.
    set(SDL_SHARED ON CACHE BOOL "Build SDL3 as a shared library" FORCE)
    set(SDL_STATIC OFF CACHE BOOL "Do not build the unused SDL3 static library" FORCE)
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "Do not build SDL3's test helper library" FORCE)
    set(SDL_TESTS OFF CACHE BOOL "Do not build SDL3's own test programs" FORCE)
    set(SDL_EXAMPLES OFF CACHE BOOL "Do not build SDL3 examples" FORCE)
    set(SDL_INSTALL OFF CACHE BOOL "Do not install the fetched SDL3 dependency" FORCE)
    set(SDL_INSTALL_TESTS OFF CACHE BOOL "Do not install SDL3 test programs" FORCE)

    FetchContent_Declare(
        SDL3
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG f00dc919ca35b9756316e86c4777392de442f9b2
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(SDL3)
endif()

add_subdirectory(engine)

if(TLE_BUILD_GAME)
    add_subdirectory(game)
endif()

if(BUILD_TESTING AND TLE_BUILD_TESTS)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG 52eb8108c5bdec04579160ae17225d66034bd723
        GIT_SHALLOW FALSE
    )

    set(gtest_force_shared_crt ON CACHE BOOL "Use the shared MSVC runtime for GoogleTest" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "Do not install GoogleTest" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "Build only GoogleTest" FORCE)

    FetchContent_MakeAvailable(googletest)
    enable_testing()
    add_subdirectory(tests)
endif()
