# TRACELOOM

**TRACELOOM** is a deterministic 2D puzzle game built on TLE (TRACELOOM Engine), a lightweight C++20 engine using SDL3.

> **Development status:** Chantiers 1–3 implemented: foundation, deterministic simulation, and reusable recording/replay subsystem. The game executable remains a technical window/render smoke test; no gameplay, Echoes, puzzle mechanics or levels are implemented yet.

## Stack

- C++20, CMake 3.25+, Ninja
- SDL3 3.4.20 for platform windowing and rendering
- GoogleTest 1.17, CTest
- CI: Windows/MSVC, Ubuntu/GCC and headless engine tests

Dependencies are pinned to upstream commit hashes.

## Engine architecture

```
traceloom_game -> tle_platform -> tle_core
traceloom_game -> tle_simulation -> tle_core
tle_recording -> tle_simulation
tle_tests -> tle_core + tle_simulation + tle_recording + GoogleTest
```

- `tle_core`: platform-neutral core types.
- `tle_simulation`: deterministic tick-based state and command transitions; no frame timing.
- `tle_recording`: capture lifecycle, validation, TLER binary format, integrity check, persistence and replay controls. SDL-free.
- `tle_platform`: SDL lifecycle, window, events and sample drawing.
- `traceloom_game`: application entry point/composition.

See [architecture](docs/architecture/FOUNDATION.md), [simulation](docs/engine/SIMULATION.md), and [Recording & Replay](docs/engine/RECORDING_REPLAY.md).

## Build and test

For Windows, use Visual Studio 2022 C++ workload, CMake 3.25+, Git and Internet for first configure.

### Headless engine (no SDL fetch/build)

```sh
cmake --preset core-tests
cmake --build --preset core-tests --parallel
ctest --preset core-tests
```

### Full application

Windows Debug:
```powershell
cmake --preset windows-debug
cmake --build --preset windows-debug --parallel
ctest --preset windows-debug
& "build/windows-debug/game/Debug/traceloom_game.exe"
```

Ubuntu/Linux Debug:
```sh
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
./build/debug/game/traceloom_game
```

CI builds/tests full targets on Windows and Ubuntu, plus a headless core/simulation/recording job.

## Recording format

TLER v1 uses little-endian fixed-width fields, explicit command IDs and CRC-32. It is not cryptographically authenticated. See the detailed format specification and ADR-0007.

## Scope remaining

Chantier 3 does not implement player actions, Echo entities, gameplay, movement, physics, collision, levels, UI, audio, Android, networking or save-game progression. Those will be implemented in later chantiers.
