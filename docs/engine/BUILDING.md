# Build the project on Windows

## Prerequisites

- Windows 10/11 x64.
- Visual Studio 2022 or Build Tools 2022 with the **Desktop development with C++** workload (MSVC and Windows SDK).
- CMake 3.25 or newer.
- Git.
- Internet access on the first configure. CMake fetches the pinned SDL3 and GoogleTest source revisions from GitHub.

No system-wide SDL installation or package manager is required. The fetched dependency source and all build outputs remain under the ignored build directory.

## Debug

Run from PowerShell at the repository root:

    cmake --preset windows-debug
    cmake --build --preset windows-debug --parallel
    ctest --preset windows-debug
    & "build/windows-debug/game/Debug/traceloom_game.exe"

## Release

    cmake --preset windows-release
    cmake --build --preset windows-release --parallel
    ctest --preset windows-release
    & "build/windows-release/game/Release/traceloom_game.exe"

The Visual Studio generator is multi-configuration, so the configuration name (Debug or Release) appears in the executable path. The build copies runtime DLL dependencies beside the executable.

## Linux (GCC / Ninja)

With CMake 3.25+, Ninja, a C/C++ compiler and Git installed, also install the SDL3 X11 build prerequisites on Ubuntu/Debian:

    sudo apt-get update
    sudo apt-get install --yes --no-install-recommends \
      libx11-dev libxext-dev libxrandr-dev libxcursor-dev \
      libxfixes-dev libxi-dev libxss-dev libxtst-dev libxkbcommon-dev

Then configure and build:

    cmake --preset debug
    cmake --build --preset debug --parallel
    ctest --preset debug
    ./build/debug/game/traceloom_game

Use the release preset for an optimized build.

## Core-only headless tests

This preset deliberately omits the SDL3 dependency and graphical application:

    cmake --preset core-tests
    cmake --build --preset core-tests --parallel
    ctest --preset core-tests

GoogleTest is still retrieved from its pinned upstream commit. The tests require no display server or SDL development packages.

## Dependency retrieval

The first application configure downloads dependencies using full, immutable Git commit hashes. It requires HTTPS access to GitHub. Subsequent configures do not automatically update already-fetched dependencies.

## Headless tests

The current tests validate tle_core only. They do not initialize SDL, create a window, or require a display server. The CI builds the GUI executable but does not launch it; hosted runners do not guarantee an interactive desktop session.

## Troubleshooting

- **CMake is too old:** verify with cmake --version; the minimum is 3.25.
- **MSVC is not found:** install the Visual Studio 2022 C++ desktop workload and use a Developer PowerShell or Developer Command Prompt.
- **FetchContent cannot download a dependency:** verify HTTPS access to GitHub and retry the configure command.
- **Ninja is not found on Linux:** install Ninja or use a local CMake generator override.
- **SDL3 cannot find X11 or Wayland:** install the Linux development packages listed above, then remove the build directory and configure again.
- **SDL3 DLL is missing on Windows:** rebuild with the Windows preset; the post-build step copies runtime DLLs reported by CMake.
- **No graphical desktop is available:** run CTest independently; launching the SDL window requires a functioning graphical session.
