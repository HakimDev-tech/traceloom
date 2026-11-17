# ADR-0002: SDL3 as the platform and multimedia layer

- **Status:** Accepted
- **Date:** 2026-11-17

## Context

TRACELOOM requires window creation, input events and a lightweight 2D renderer on desktop, with a plausible path to Android. A custom OS abstraction and graphics backend would be unnecessary scope in the foundation phase.

## Decision

Use SDL 3.4.20 from the official libsdl-org/SDL repository. FetchContent checks out the full commit f00dc919ca35b9756316e86c4777392de442f9b2, corresponding to the release-3.4.20 release tag. Build the shared SDL library; disable SDL's own tests, examples and test helper library.

TLE links the official SDL3::SDL3 target. SDL types are confined to the platform implementation and do not appear in public TLE headers. The executable includes SDL3/SDL_main.h exactly once in its entry-point translation unit so SDL can provide the native Windows entry point. The game target links SDL3 for this bootstrap; runtime windowing, events and drawing remain behind tle_platform.

## Consequences

- The first configure requires Git and network access.
- Windows runtime DLLs are copied beside the game executable after build.
- SDL's upstream CMake integration is reused rather than reimplemented.
- SDL3 supports Android, but this decision does not claim that TRACELOOM's Android port is implemented.
- SDL is distributed under the zlib license; the fetched source contains the upstream license file.
