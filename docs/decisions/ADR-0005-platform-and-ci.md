# ADR-0005: Platform boundaries and continuous integration

- **Status:** Accepted
- **Date:** 2026-11-17

## Context

Windows is the first release target. Linux CI is useful for catching compiler and portability defects. Android must remain a deliberate follow-up rather than an unverified compatibility claim.

## Decision

The initial CI matrix builds and runs tests on Windows Server 2022 with Visual Studio 2022 / MSVC and Ubuntu 24.04 with GCC/Ninja. The workflow runs for pull requests and pushes to main, grants only contents: read, and pins actions/checkout to commit df4cb1c069e1874edd31b4311f1884172cec0e10 (v6.0.3).

The Linux runner installs the X11 development dependencies required by SDL3's CMake configuration. SDL3 is the only platform integration in the current executable. Platform-specific implementation is isolated under engine/platform; the existing platform/windows and platform/android folders remain reserved for future native integration.

## Consequences

- Windows and Linux compilation are CI gates.
- The CI compiles but does not launch the GUI application.
- Android, MinGW and other compiler/platform combinations are not claimed as validated.
- A later Android port must add its own toolchain, lifecycle, input, packaging and device validation.
