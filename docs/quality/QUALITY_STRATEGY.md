# TRACELOOM Quality Strategy

## Scope
Validation claims are tied to actual CI jobs or explicit local evidence. Workflow configuration alone is not evidence that a campaign passed.

## Quality layers
- Unit and headless integration tests: deterministic state transitions, entity lifecycle, gameplay, input, codecs, and save/restore.
- Windows/MSVC and Ubuntu/GCC Debug and Release builds.
- Headless build without SDL3.
- Clang AddressSanitizer (ASan) and UndefinedBehaviorSanitizer (UBSan).
- GCC `-fanalyzer` build.
- GCC coverage summary for headless engine modules (excluding SDL adapter).
- Fast libFuzzer smoke tests on TLER and TLES in PR CI.
- Scheduled/manual extended fuzz campaign: 100,000 runs per decoder, ASan/UBSan, corpus and crash-artifact upload.
- Dependabot weekly updates for GitHub Actions.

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
The core uses integer ticks and ordered command keys. Results are deterministic for a fixed initial state, fixed command sequence, and deterministic system callbacks. Callbacks must not depend on wall-clock time, external state, unordered iteration, nondeterministic random sources, or external side effects. Cross-platform bit-identical replay remains unproven; a canonical fixture comparison harness is a tracked gap.

## Transactionality
Simulation advances commit state only after the due command batch succeeds. World advances on a working copy; system errors discard the candidate World. Callback side effects outside World cannot be rolled back. Input command batches are staged on a World copy and committed only if every command queues successfully. File save commits by same-directory atomic replacement.

## Performance
World ticks use copy-and-commit; Echo advancement snapshots World for rollback. These trade-offs prioritize correctness. No measured baseline or benchmark regression threshold exists; benchmark harness work remains open.

## Static analysis
GCC 13.3 `-fanalyzer` reports no project-source diagnostics in the recorded run; 93 warnings originate from libstdc++ vector allocator internals. The warnings are not suppressed.

## Residual gaps
- SDL event/focus behavior: no hosted physical-input test. A virtual-display integration runner is not configured.
- ThreadSanitizer: intentionally absent while the core remains single-threaded.
- Cross-platform deterministic replay byte-comparison fixtures.
- Benchmark suite and performance baselines.
- SBOM generation and vulnerability scanning of FetchContent dependencies.
- Filesystem directory-entry durability is best-effort after replacement.
- CRC32 is accidental-corruption detection, not cryptographic authentication.
- Extended fuzz workflow is configured but must run successfully before its result can be claimed.
