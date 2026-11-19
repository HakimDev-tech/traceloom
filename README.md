# TRACELOOM

**TRACELOOM** is a 2D puzzle game built on TLE (TRACELOOM Engine), a lightweight C++ engine using SDL3.

> **Development status:** Chantiers 1–3 are implemented: foundation, deterministic simulation, and a headless Recording & Replay subsystem. Gameplay, Echoes, levels, and Android remain out of scope.

## Technology

- C++20 (standard required, compiler extensions disabled)
- SDL 3.4.20 — windowing, events and 2D rendering
- CMake 3.25+ and CMake Presets
- GoogleTest 1.17.0 and CTest
- GitHub Actions — Windows/MSVC and Ubuntu/GCC build-and-test jobs

Dependencies are fetched from upstream Git repositories using full commit hashes. No paid software, package manager, or system-wide SDL installation is required. The first configure requires an Internet connection.

## Architecture

    engine/
      core/       Platform-independent C++ types and utilities
      simulation/ Deterministic ticks, state and scheduled transitions
      recording/  Recording data, persistence and deterministic replay
      platform/   SDL3 lifecycle, window, events and demonstration rendering
    game/
      src/        TRACELOOM executable entry point
    tests/
      unit/       Headless GoogleTest unit tests
    cmake/        Shared CMake compiler-warning policy
    docs/
      architecture/
      decisions/
      engine/
    platform/     Reserved for future platform-specific integration
    tools/         Reserved for development tools
    third_party/   Reserved for dependencies only if vendoring becomes necessary
    .github/workflows/ CI configuration

The current build graph is intentionally small:

    traceloom_game -> tle_platform -> tle_core
    traceloom_game -> tle_simulation -> tle_core
    tle_recording -> tle_simulation
    traceloom_game -> SDL3 (bootstrap)

    tle_tests -> tle_core + tle_simulation + tle_recording + GoogleTest

The engine never depends on game-specific code. Public platform headers do not expose SDL types. The executable links SDL3 for its native entry-point bootstrap; the runtime windowing, events and drawing remain encapsulated in tle_platform. A separate renderer library is intentionally deferred until it has an independent responsibility.

See docs/architecture/FOUNDATION.md and docs/decisions/.

## Prerequisites

### Windows (primary target)

- Windows 10/11 x64
- Visual Studio 2022 or Build Tools 2022 with **Desktop development with C++**
- CMake 3.25+
- Git
- Internet access on the first configure

### Linux (CI and developer convenience)

- Ubuntu 24.04 or a compatible Linux distribution
- CMake 3.25+
- GCC or Clang with C++20 support
- Ninja
- Git
- X11 development headers/libraries required by SDL3's Linux window backend for the full application build

For Ubuntu/Debian, the CI installs the SDL3 X11 build dependencies with:

    sudo apt-get install --yes --no-install-recommends \
      libx11-dev libxext-dev libxrandr-dev libxcursor-dev \
      libxfixes-dev libxi-dev libxss-dev libxtst-dev libxkbcommon-dev

SDL detects optional audio and graphics development libraries itself. Their absence can disable optional backends without affecting the core TLE tests.

## Build and run

### Windows — Debug

Run these commands from PowerShell at the repository root:

    cmake --preset windows-debug
    cmake --build --preset windows-debug --parallel
    ctest --preset windows-debug
    & "build/windows-debug/game/Debug/traceloom_game.exe"

### Windows — Release

    cmake --preset windows-release
    cmake --build --preset windows-release --parallel
    ctest --preset windows-release
    & "build/windows-release/game/Release/traceloom_game.exe"

### Linux — Debug

    cmake --preset debug
    cmake --build --preset debug --parallel
    ctest --preset debug
    ./build/debug/game/traceloom_game

### Linux — Release

    cmake --preset release
    cmake --build --preset release --parallel
    ctest --preset release
    ./build/release/game/traceloom_game

The application opens a resizable SDL window and draws one colored rectangle. Close the window normally to exit. This is a runtime smoke-test only, not a gameplay scene.

For build instructions, see docs/engine/BUILDING.md. Coding, formatting and contribution conventions are defined in docs/engine/CONVENTIONS.md.

## Tests

The GoogleTest suite validates the core extent type, simulation kernel and recording/replay subsystem:

- zero/default dimensions are rejected;
- positive dimensions are accepted;
- area is computed correctly;
- the area calculation safely covers the full uint32_t dimension range;
- logical tick progression, scheduled commands and stable ordering;
- command validation, cancellation and future scheduling;
- positive/negative overflow and atomic rollback;
- deterministic results across independent 10,000-tick runs and insertion permutations;
- recording lifecycle, command canonicalization, format round trips, CRC and malformed-input rejection;
- replay progression, status/cursor, reset, tick-by-tick equivalence and simulation error propagation.

The tests do not initialize SDL or require a display. For a core-only build that does not even fetch or configure SDL3:

    cmake --preset core-tests
    cmake --build --preset core-tests --parallel
    ctest --preset core-tests

The regular Debug/Release presets also run the tests alongside the application build.

## Continuous integration

The .github/workflows/ci.yml workflow runs on pull requests and pushes to main. It builds and tests:

- Windows Server 2022 hosted runner with Visual Studio 2022 / MSVC;
- Ubuntu 24.04 hosted runner with Ninja / GCC;
- headless Ubuntu engine job that builds and tests core, simulation and recording/replay without SDL3.

The full Linux job installs SDL3's X11 development prerequisites before configuring SDL. The workflow has read-only repository contents permission and pins actions/checkout to a full commit SHA. The graphical application is compiled but not launched in CI because hosted runners do not guarantee an interactive desktop session.

## Dependency and license notes

| Dependency | Version | Upstream | License |
| --- | --- | --- | --- |
| SDL | 3.4.20 | libsdl-org/SDL | zlib |
| GoogleTest | 1.17.0 | google/googletest | BSD-3-Clause |
| CMake | 3.25+ | cmake.org | BSD-3-Clause |
| GitHub Actions checkout | v6.0.3, commit-pinned | actions/checkout | MIT |

TRACELOOM itself is distributed under the repository's MIT license (LICENSE). Each dependency retains its own license; upstream license texts are present in the fetched dependency source trees under build/_deps/.

## Current scope and next work

**Implemented so far:**
- C++20 and CMake build structure;
- pinned SDL3 and GoogleTest source dependencies;
- SDL initialization, RAII resource lifetime, event handling and basic 2D drawing;
- platform-independent core, deterministic simulation, recording/replay and headless tests;
- Windows/Linux CI build and test workflow.

**Explicitly out of scope:**

- player commands, Echo entities and gameplay;
- entities, collisions, puzzle mechanics and levels;
- level persistence, editor tooling and Android packaging.

Android is a future target, not a currently supported build configuration.
