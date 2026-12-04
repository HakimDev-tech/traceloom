cmake_minimum_required(VERSION 3.25)

project(TRACELOOM VERSION 0.1.0 LANGUAGES C CXX)

# Static MSVC CRT for portable Windows release packages (SDL remains a DLL).
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "MSVC runtime" FORCE)
endif()

include(FetchContent)
include(CTest)

option(TLE_BUILD_GAME "Build the TRACELOOM application" ON)
option(TLE_BUILD_TESTS "Build TLE unit tests" ON)
option(TLE_ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(TLE_BUILD_FUZZERS "Build Clang libFuzzer targets" OFF)
option(TLE_BUILD_BENCHMARKS "Build opt-in performance microbenchmarks" OFF)

if(TLE_ENABLE_SANITIZERS)
    if(MSVC OR NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR "TLE_ENABLE_SANITIZERS requires GCC or Clang on a non-MSVC platform")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
    add_link_options(-fsanitize=address,undefined -fno-sanitize-recover=all)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT DEFINED FETCHCONTENT_UPDATES_DISCONNECTED)
    set(FETCHCONTENT_UPDATES_DISCONNECTED ON)
endif()

if(TLE_BUILD_GAME)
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

    # Text shaping and sample playback stay in the SDL frontend layer.
    # Pin upstream releases to immutable commits for reproducible builds.
    set(SDLTTF_VENDORED ON CACHE BOOL "Build SDL_ttf dependencies from vendored sources" FORCE)
    set(SDLTTF_HARFBUZZ ON CACHE BOOL "Enable complex-script shaping (Arabic)" FORCE)
    set(SDLTTF_SAMPLES OFF CACHE BOOL "Disable SDL_ttf samples" FORCE)
    set(SDLTTF_INSTALL OFF CACHE BOOL "Disable SDL_ttf installation" FORCE)
    FetchContent_Declare(
        SDL3_ttf
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_ttf.git
        GIT_TAG a1ce3670aec736ecbf0936c43f2f0cc53aa61e5b
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(SDL3_ttf)

    set(SDLMIXER_VENDORED ON CACHE BOOL "Build SDL_mixer dependencies from vendored sources" FORCE)
    set(SDLMIXER_TESTS OFF CACHE BOOL "Disable SDL_mixer tests" FORCE)
    set(SDLMIXER_EXAMPLES OFF CACHE BOOL "Disable SDL_mixer examples" FORCE)
    set(SDLMIXER_WAVE ON CACHE BOOL "Enable WAV sound effects" FORCE)
    set(SDLMIXER_FLAC OFF CACHE BOOL "Disable unused FLAC decoder" FORCE)
    set(SDLMIXER_GME OFF CACHE BOOL "Disable unused game music decoder" FORCE)
    set(SDLMIXER_MOD OFF CACHE BOOL "Disable unused module music decoder" FORCE)
    set(SDLMIXER_MP3 OFF CACHE BOOL "Disable unused MP3 decoder" FORCE)
    set(SDLMIXER_MIDI OFF CACHE BOOL "Disable unused MIDI decoder" FORCE)
    set(SDLMIXER_OPUS OFF CACHE BOOL "Disable unused Opus decoder" FORCE)
    set(SDLMIXER_VORBIS_STB OFF CACHE BOOL "Disable unused Vorbis decoder" FORCE)
    set(SDLMIXER_VORBIS_VORBISFILE OFF CACHE BOOL "Disable unused Vorbis decoder" FORCE)
    set(SDLMIXER_VORBIS_TREMOR OFF CACHE BOOL "Disable unused Vorbis decoder" FORCE)
    set(SDLMIXER_WAVPACK OFF CACHE BOOL "Disable unused WavPack decoder" FORCE)
    FetchContent_Declare(
        SDL3_mixer
        GIT_REPOSITORY https://github.com/libsdl-org/SDL_mixer.git
        GIT_TAG 53390b72d605efddbd7385e6fcfcef592e9d82c0
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(SDL3_mixer)
endif()

add_subdirectory(engine)

add_subdirectory(game)

if(TLE_BUILD_BENCHMARKS)
    add_executable(tle_simulation_benchmark tests/performance/SimulationBenchmark.cpp)
    target_link_libraries(tle_simulation_benchmark PRIVATE tle_simulation)
    add_executable(tle_gameplay_benchmark tests/performance/GameplayBenchmark.cpp)
    target_link_libraries(tle_gameplay_benchmark PRIVATE tle_gameplay traceloom_content)
    include(${PROJECT_SOURCE_DIR}/cmake/CompilerWarnings.cmake)
    foreach(target IN ITEMS tle_simulation_benchmark tle_gameplay_benchmark)
        target_compile_features(${target} PRIVATE cxx_std_20)
        set_target_properties(${target} PROPERTIES CXX_STANDARD 20 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
        tle_enable_warnings(${target})
    endforeach()
endif()

if(TLE_BUILD_FUZZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR TLE_BUILD_GAME)
        message(FATAL_ERROR "TLE_BUILD_FUZZERS requires Clang and TLE_BUILD_GAME=OFF")
    endif()

    # Instrument parser dependencies for libFuzzer coverage feedback. The
    # harnesses link the full fuzzer runtime; libraries use fuzzer-no-link.
    foreach(target tle_core tle_simulation tle_recording tle_gameplay)
        target_compile_options(${target} PRIVATE -fsanitize=fuzzer-no-link)
    endforeach()
    add_subdirectory(tests/fuzz)
endif()

if(BUILD_TESTING AND TLE_BUILD_TESTS)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG 52eb8108c5bdec04579160ae17225d66034bd723
        GIT_SHALLOW FALSE
    )

    set(gtest_force_shared_crt OFF CACHE BOOL "Use the project static MSVC runtime for GoogleTest" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "Do not install GoogleTest" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "Build only GoogleTest" FORCE)

    FetchContent_MakeAvailable(googletest)
    enable_testing()
    add_subdirectory(tests)
endif()
