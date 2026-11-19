# Security and Data-Integrity Review

## Binary formats
TLER and TLES parsing use explicit little-endian reads, bounded spans, format/version checks, limits on command/entity/world/echo counts, and CRC32 validation before accepting the decoded structure. Decode functions build temporary candidates and only replace the caller's output after validation.

CRC32 is an accidental-corruption check. It is not a MAC, signature, encryption, or authenticity guarantee; maliciously modified data can have a recomputed checksum.

## Mechanism-link validation

World snapshots, save validation and level validation require links to point from Switches or PressurePlates to live Door entities. Incompatible link types are rejected.

## File writes
Save and recording writes use a unique temporary file in the target directory, exclusive creation, complete write, file flush, and atomic replace. A failure before rename leaves the destination unchanged. On POSIX the file is fsynced before rename and directory fsync is best-effort. Windows uses FlushFileBuffers and MoveFileEx with replacement/write-through flags. Durability varies by filesystem and platform.

Temporary files use restrictive POSIX mode 0600 and are cleaned up after failed operations. The destination is never deleted as a fallback to force replacement.

## Resource limits
- TLER: documented maximum file size, command count and tick span.
- TLES: 32 MiB save size, bounded world dimensions/entities/commands/echoes, nested TLER bounds.
- Gameplay World: bounded dimensions, entity slots, queued commands and systems.

## CI supply chain
GitHub Actions has repository contents read-only permissions. Checkout is pinned to an immutable action commit and configured not to persist the token in the local Git configuration. SDL and GoogleTest are fetched at pinned commits. Workflow commands use fixed project paths and do not interpolate untrusted PR text.

## Static-analysis note
GCC 13.3 `-fanalyzer` completed without TRACELOOM source diagnostics after a nullable interaction-ordering path was removed. It still emits 93 warnings in libstdc++ vector allocator internals (`-Wanalyzer-use-of-uninitialized-value`); this known diagnostic noise is not suppressed.

## Residual risks
- Save files and recordings are not authenticated; treat them as untrusted.
- Filesystem durability after directory rename is best-effort.
- No dependency vulnerability scanner or SBOM generation is configured.
- No dedicated threat model for hostile mods or network-delivered content exists.
- Fuzz smoke coverage is limited by runtime and is not a security certification.
