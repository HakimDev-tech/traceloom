# ADR-0003: CMake and immutable FetchContent dependencies

- **Status:** Accepted
- **Date:** 2026-11-17

## Context

The project needs a reproducible Windows-first build, shared Debug/Release workflows and dependency management without paid package services or committed third-party source copies.

## Decision

Use CMake 3.25 as the minimum version. This is the minimum needed for CMake Presets schema version 6. Use target-based configuration and separate module-level CMakeLists.txt files. Provide Visual Studio 2022 x64 presets for Windows and Ninja presets for portable single-configuration builds.

SDL3 and GoogleTest are retrieved with FetchContent from official Git repositories, pinned to full commit hashes, with shallow checkout disabled. No moving branch or version-only tag is used as the build input.

## Consequences

- The first configure needs Git and HTTPS access to GitHub.
- A previously populated dependency checkout is not updated automatically.
- Developers can reproduce the intended configuration using checked-in presets.
- Vendoring is avoided until there is a concrete offline-build or supply-chain requirement.
- CMake 3.25+ is required on all supported build hosts.
