# ADR-0009: Native SDL3 frontend for C6

- **Status:** Accepted for C6 desktop integration
- **Date:** 2026-11-20

## Context
The repository has a deterministic C++20 engine and SDL3 fetched at a pinned upstream commit. The requested Godot/GDExtension approach would require a separate Godot project, ABI bridge, engine resource lifecycle, and platform packaging, while Android support would still need a tested export pipeline.

## Decision
Use SDL3 directly for the C++ desktop game frontend in C6. Keep the engine libraries SDL-free. Campaign definitions are compiled into an SDL-free traceloom_content target. The frontend composes TLE World/Level/Recording/Echo and only renders state derived from the World.

## Consequences
- Reuses the existing pinned dependency, CMake and Windows/Linux CI.
- Avoids duplicate gameplay and an unvalidated GDExtension boundary.
- UI rendering and native input remain in the game layer.
- Android is not implied by SDL usage: the Java/Gradle wrapper, NDK build/export, touch controls, lifecycle and device validation remain open.
- If a Godot editor workflow, Android release, or asset-heavy production scope becomes the next requirement, revisit this ADR using measured integration costs rather than preference.
