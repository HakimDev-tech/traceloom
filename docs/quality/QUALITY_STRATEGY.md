# TRACELOOM Quality Strategy

## Scope
Validation claims are tied to executable CI or recorded evidence. A workflow definition is not a pass result.

## Quality layers
- Unit/headless integration: deterministic state transitions, entity lifecycle, gameplay, input, codecs, save/restore.
- Windows/MSVC and Ubuntu/GCC Debug and Release.
- Headless build without SDL3.
- Clang ASan/UBSan, GCC `-fanalyzer`, GCC coverage.
- PR libFuzzer smoke and scheduled/manual 100,000-run parser campaigns.
- Canonical recording/replay golden bytes checked on Windows and Linux, with cross-platform output comparison.
- SDL hidden-window/event lifecycle smoke on Windows and Linux (synthetic events only).
- Release simulation microbenchmark with archived runner-specific results.
- SPDX 2.3 inventory of pinned Git dependencies/Actions and OSV scan.
- Dependabot weekly updates for GitHub Actions.

## Determinism
Core uses integer ticks and ordered command keys. Results are deterministic for a fixed initial state and command sequence. Cross-platform validation compares a canonical serialized recording and its replay final state on Linux and Windows. This fixture is targeted evidence, not proof that all arbitrary gameplay worlds are bit-identical across all platforms.

## Transactionality
Simulation advances commit state only after due command batch succeeds. World advances on a working copy; system errors discard the candidate World. Callback side effects outside World cannot be rolled back. Input command batches are staged on a World copy and committed only if every command queues successfully. File save commits by same-directory atomic replacement.

## Performance
A release microbenchmark measures the simulation scheduler and archives raw output. It is not a game benchmark and does not enforce a regression threshold. World tick/Echo rollback copies and O(N²) pressure plate/snapshot paths are documented as scale risks.

## Security and supply chain
Pinned FetchContent and workflow action references are inventoried in SPDX 2.3. OSV-Scanner checks the generated SBOM and uploads the report. Scope does not include every system runtime library or final binary's full transitive closure.

## Residual gaps
- SDL synthetic events do not test physical keyboard hardware or rendering quality.
- Benchmark thresholds need stable runner-specific historical baselines.
- ThreadSanitizer remains out of scope while the core is single-threaded.
- Filesystem directory-entry durability is best-effort after replacement.
- CRC32 is accidental-corruption detection, not cryptographic authentication.
- Callback side effects outside World cannot rollback.
- Hostile mods/network-delivered content have no dedicated threat model.
