# Build TRACELOOM

## Desktop prerequisites
- Windows 10/11 x64: Visual Studio 2022 / Build Tools with Desktop C++, CMake 3.25+, Git.
- Linux: CMake 3.25+, Ninja, GCC/Clang, Git and SDL3 X11 build dependencies.
- First configure downloads pinned SDL3 and GoogleTest source commits.

## Windows Debug
From PowerShell:
```powershell
cmake --preset windows-debug
cmake --build --preset windows-debug --parallel
ctest --preset windows-debug
& "build/windows-debug/game/Debug/traceloom_game.exe"
```

## Windows Release
```powershell
cmake --preset windows-release
cmake --build --preset windows-release --parallel
ctest --preset windows-release
& "build/windows-release/game/Release/traceloom_game.exe"
```
The post-build target copies runtime DLL dependencies beside the executable. CI packaging is not yet a clean-machine installation proof.

## Linux
On Ubuntu/Debian install the SDL build dependencies:
```sh
sudo apt-get update
sudo apt-get install --yes --no-install-recommends \
  libx11-dev libxext-dev libxrandr-dev libxcursor-dev \
  libxfixes-dev libxi-dev libxss-dev libxtst-dev libxkbcommon-dev
```
Build and test:
```sh
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
./build/debug/game/traceloom_game
```
Use the release preset for optimized builds.

## Headless tests
```sh
cmake --preset core-tests
cmake --build --preset core-tests --parallel
ctest --preset core-tests
```
This omits SDL3 and the graphical executable, but now includes the SDL-free campaign content library and its LevelData/Echo tests.

## Gameplay controls
- WASD or arrow keys: move
- E, F, or Space: interact
- R: record/finalize a track
- Esc or P: pause
- X: restart
- F11: fullscreen
- Menus: arrows/W/S and Enter/Space; mouse buttons supported where drawn

## Android status
No Android Gradle project, SDL Java activity wrapper, APK export or device/emulator validation exists in this C6 branch. SDL3 native code is not by itself a distributable Android app. Android work is explicitly pending and must not be reported as complete.

## Troubleshooting
- CMake too old: minimum 3.25.
- MSVC unavailable: install VS 2022 C++ Desktop workload and use Developer PowerShell.
- FetchContent download errors: confirm HTTPS GitHub access.
- Missing Ninja: install Ninja or use a different CMake generator.
- SDL3 X11 build errors: install the Linux development packages above.
- Missing Windows SDL DLL: rebuild using the Windows preset; CMake copies runtime DLLs post-build.
- No desktop session: CTest can still run; launching the SDL frontend requires a graphical session.
