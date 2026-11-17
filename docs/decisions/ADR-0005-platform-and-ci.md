# ADR-0005: Platform boundaries and continuous integration

- **Status:** Accepted
- **Date:** 2026-11-17

## Context

Windows is the first release target. Linux CI is useful for catching compiler and portability defects. Android must remain a deliberate follow-up rather than an unverified compatibility claim.

## Decision

The initial CI matrix builds and runs tests on Windows with MSVC (Visual Studio 2022) and Ubuntu with GCC/Ninja. The workflow runs for pull requests and pushes to main, grants only contents: read, and pins checkout to commit 11bd71901bbe5b1630ceea73d27597364c9af683 (actions/checkout v4.2.2).

SDL3 is the only platform integration in the current executable. Platform-specific implementation is isolated under engine/platform; the existing platform/windows and platform/android folders remain reserved for future native integration.

## Consequences

- Windows and Linux compilation are intended CI gates.
- The CI compiles but does not launch the GUI application.
- Android, MinGW and other compiler/platform combinations are not claimed as validated.
- A later Android port must add its own toolchain, lifecycle, input, packaging and device validation.
