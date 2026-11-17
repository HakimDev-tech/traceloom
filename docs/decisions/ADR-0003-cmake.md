# ADR-0003: CMake and immutable FetchContent dependencies

- **Status:** Accepted
- **Date:** 2026-11-17

## Context

The project needs a reproducible Windows-first build, shared Debug/Release workflows and dependency management without paid package services or committed third-party source copies.

## Decision

Use CMake 3.25 as the minimum version. This is the minimum needed for CMake Presets schema version 6. Use target-based configuration and separate module-level CMakeLists.txt files. Provide Visual Studio 2022 x64 presets for Windows and Ninja presets for portable single-configuration builds.

SDL3 and GoogleTest are retrieved with FetchContent from official Git repositories, pinned to full commit hashes, with shallow checkout disabled. FetchContent updates are disconnected by default so an existing checkout is not silently refreshed. SDL3 is fetched only when TLE_BUILD_GAME is enabled. No moving branch or version-only tag is used as the build input. SDL3 is fetched only when TLE_BUILD_GAME is enabled. This allows the core-only test preset to configure, build and test tle_core without SDL or a display-server SDK.

## Consequences

- The first application configure needs Git and HTTPS access to GitHub.
- A previously populated dependency checkout is not updated automatically.
- Developers can reproduce the intended configuration using checked-in presets.
- Core-only tests still fetch GoogleTest, but do not fetch or configure SDL3.
- Vendoring is avoided until there is a concrete offline-build or supply-chain requirement.
- CMake 3.25+ is required on all supported build hosts.
