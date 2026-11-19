# Security and Data-Integrity Review

## Binary formats
TLER and TLES parsing use explicit little-endian reads, bounded spans, format/version checks, limits on command/entity/world/echo counts, and CRC32 validation before accepting decoded structures. Decode functions build temporary candidates and only replace caller output after validation.

CRC32 detects accidental corruption. It is not a MAC, signature, encryption, or authenticity guarantee.

## Mechanism-link validation
World snapshots, save validation and level validation require links to point from Switches or PressurePlates to live Door entities. Incompatible link types are rejected.

## File writes
Save and recording writes use unique same-directory temporary files, exclusive creation, complete write, file flush, and atomic replace. POSIX file fsync is used before rename and directory fsync is best-effort. Windows uses FlushFileBuffers and MoveFileEx replacement/write-through flags. Durability varies by filesystem/platform.

Temporary files use restrictive POSIX mode 0600 and are cleaned after failed operations. Destination is not deleted as a fallback to force replacement.

## Resource limits
- TLER: documented maximum file size, command count and tick span.
- TLES: 32 MiB save size, bounded world dimensions/entities/commands/echoes, nested TLER bounds.
- Gameplay World: bounded dimensions, entity slots, queued commands and systems.

## CI supply chain
Actions have read-only repository contents permissions. Checkout is pinned to immutable commit and does not persist credentials. SDL3 and GoogleTest are fetched at pinned commits. Dependabot weekly Action updates are reviewed and CI-tested. SPDX inventory of pinned FetchContent and SHA-pinned Actions is generated; OSV-Scanner scans it and report artifacts are retained.

The SBOM scope is direct pinned source refs and Actions; it is not a complete transitive SBOM of runtime system libraries or all compiled artifacts. Findings are not suppressed by default.

## Static-analysis note
GCC `-fanalyzer` completed without project-source diagnostics in the recorded run; it emits 93 warnings in libstdc++ vector allocator internals. These warnings are not suppressed.

## Residual risks
- Save files/recordings are not authenticated; treat them as untrusted.
- Filesystem directory durability after atomic replace is best-effort.
- CMake FetchContent dependencies are pinned manually; Dependabot only updates Actions.
- Synthetic SDL smoke does not exercise physical hardware or rendering.
- Cross-platform replay fixture validates one canonical recording, not all gameplay states.
- Performance benchmark is narrow and has no regression threshold.
- No dedicated threat model for hostile mods/network content exists.
- Callback side effects outside World are not rollback-safe.
