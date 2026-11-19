# Hardening Follow-up

This follow-up closes the four previously tracked engineering gaps with executable checks, not documentation-only claims.

## 1. Performance baseline harness
- Opt-in CMake target: `TLE_BUILD_BENCHMARKS=ON`.
- Measures the deterministic simulation scheduler with one scheduled integer-delta command per tick, 100,000 ticks by default, five repetitions, correctness assertions, elapsed time and throughput.
- CI runs it in Release on Ubuntu and retains raw results for 90 days.
- It is a microbenchmark and does not represent full-game performance. A hard regression threshold is intentionally not set until repeated runner-specific baselines are stable.

## 2. Cross-platform replay equivalence
- Canonical TLER fixture is checked in as hex and tested on Linux/GCC and Windows/MSVC.
- The fixture covers four ordered commands over ticks 8, 9 and 11, including signed deltas, and verifies final replay state (tick 11, value 23).
- CI independently verifies golden bytes on each platform, uploads each result, then compares the Linux and Windows output byte-for-byte.

## 3. SDL platform integration smoke
- A platform smoke executable initializes SDL video, creates a hidden window, injects focus-lost/focus-gained events, pumps and drains the event queue, resets the keyboard adapter, and polls it against a valid gameplay actor.
- CI executes this under the SDL dummy video driver on Linux and on the Windows runner.
- This tests SDL integration/event lifecycle without physical hardware. It does not claim physical keyboard device coverage or full application rendering.

## 4. SBOM and dependency vulnerability scan
- A repository script generates SPDX 2.3 inventory for pinned FetchContent Git dependencies and SHA-pinned GitHub Actions references.
- CI installs OSV-Scanner v2.7.1, scans the SBOM, and uploads the SPDX and JSON report for 90 days.
- Inventory scope is explicit: pinned direct Git sources and workflow actions; scanner-detected package dependencies may be included if found. It is not a complete transitive binary SBOM for the final executable because SDL3/GoogleTest are not built in this scan job.

## Extended fuzz and dependency updates
- Weekly/manual fuzzing: 100,000 runs each for TLER and TLES with ASan/UBSan and artifacts.
- Dependabot weekly Actions updates.
- CI is configured to run on main pushes and PRs.

## Remaining limitations
- Benchmark data are collected but no universal regression threshold is enforced.
- SDL tests exercise synthetic focus events, not hardware input.
- SPDX inventory includes pinned Git sources and Actions, not every runtime OS library.
- CRC32 detects accidental corruption; it does not authenticate hostile files.
- Directory-entry durability after atomic replace is best-effort.
- Callback side effects outside World remain non-transactional; use deferred effects/outbox design if needed.
