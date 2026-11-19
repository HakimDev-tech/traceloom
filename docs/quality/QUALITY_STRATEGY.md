# TRACELOOM Quality Strategy

## Scope
This document describes the quality controls available for the engine repository. Validation claims are tied to CI jobs; a configuration existing in CMake is not itself evidence of a passing run.

## Quality layers
- Unit and headless integration tests: deterministic state transitions, entity lifecycle, gameplay, input, codecs, and save/restore.
- Windows/MSVC and Ubuntu/GCC Debug builds.
- Windows/MSVC and Ubuntu/GCC Release builds.
- Headless build without SDL3.
- Clang AddressSanitizer (ASan) and UndefinedBehaviorSanitizer (UBSan) test run.
- GCC `-fanalyzer` build.
- GCC coverage summary for headless engine modules (excluding SDL adapter).
- Clang libFuzzer smoke runs for TLER and TLES binary decoders.

## Commands
Normal headless:
```sh
cmake --preset core-tests
cmake --build --preset core-tests --parallel
ctest --preset core-tests
```

Sanitized headless (Clang required):
```sh
CC=clang CXX=clang++ cmake --preset core-sanitizers
cmake --build --preset core-sanitizers --parallel
ctest --preset core-sanitizers
```

Release:
```sh
cmake --preset release
cmake --build --preset release --parallel
ctest --preset release
```

## Determinism
TRACELOOM's simulation and gameplay core is single-threaded and uses integer ticks and ordered command keys. Results are deterministic for a fixed initial state, fixed command sequence, and deterministic system callbacks. Callbacks must not depend on wall-clock time, external state, unordered iteration, nondeterministic random sources, or external side effects. This does not claim bit-identical behavior across every CPU/compiler/platform; the current game systems avoid floating-point state, but cross-platform replay equivalence is not exhaustively proven.

## Transactionality
Simulation advances commit state only after the due command batch succeeds. World advances on a working copy; system errors discard the candidate World. Callback side effects outside World cannot be rolled back. Input command batches are staged on a World copy and committed only if every command queues successfully. File save commits by same-directory atomic replacement.

## Performance trade-offs
The World tick uses copy-and-commit transactionality; this adds bounded but potentially material per-tick copying. Echo advancement snapshots World for rollback. These are documented correctness trade-offs; no measured benchmark baseline currently exists.

## Static-analysis diagnostics
GCC 13.3 `-fanalyzer` completes without project-source diagnostics after the nullable interaction-sort path was removed. It emits 93 `-Wanalyzer-use-of-uninitialized-value` warnings in libstdc++ vector allocator internals (no TRACELOOM source location); these are retained as toolchain noise rather than globally suppressed.

## Residual gaps
- No hardware-level SDL keyboard/focus test in CI; input state logic is tested headlessly.
- No ThreadSanitizer: engine core is not designed as a concurrent API.
- No performance benchmark suite or measured throughput claims.
- Directory-entry durability after rename is best-effort and filesystem dependent.
- CRC32 detects accidental corruption but is not cryptographic authentication.
- Fuzz smoke runs are bounded and are not substitutes for long-running fuzz campaigns.
