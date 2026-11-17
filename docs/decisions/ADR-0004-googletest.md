# ADR-0004: GoogleTest for unit testing

- **Status:** Accepted
- **Date:** 2026-11-17

## Context

The core library needs automated tests that run without initializing SDL, opening a window or requiring a GPU/display server.

## Decision

Use GoogleTest 1.17.0 from the official google/googletest repository, pinned to commit 52eb8108c5bdec04579160ae17225d66034bd723. Build only GoogleTest (not GoogleMock), do not install it, and register discovered test cases with CTest using gtest_discover_tests.

## Consequences

- The first test-enabled configure fetches GoogleTest.
- Tests link to tle_core and GoogleTest only.
- The current test suite is headless and validates real behavior in the core dimensions type.
- GoogleTest is distributed under the BSD-3-Clause license.
