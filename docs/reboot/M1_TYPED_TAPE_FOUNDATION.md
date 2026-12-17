# M1 — Typed gameplay tape foundation

Status: **in progress — not integrated into the live Echo lifecycle**

## Implemented in this increment

- Added `GameplayTape`, a gameplay-specific data model separate from the scalar simulation recording format.
- Actions are discriminated by an explicit action kind.
- Movement stores a typed direction and cannot carry an interaction target.
- Interactions require an exact generation-aware `EntityId`.
- A tape carries a stable level identifier and non-zero level fingerprint.
- Validation enforces schema version, tick range, command resource limit, valid spawn coordinates, per-tick order uniqueness and canonical ordering.
- Added unit tests for the validation invariants.
- Registered the new implementation and tests in CMake.

## Explicitly not completed

This increment does **not** yet replace `GameplayRecorder`, `EchoSystem`, or TLES v1. The existing live Echo path still uses `recording::RecordingData` and the scalar `delta` encoding. The new type is an isolated foundation and must not be presented as a completed gameplay migration.

## Next required implementation steps

1. Add per-command execution outcomes to `World::Advance`, preserving the distinction between accepted and rejected commands.
2. Make player recording consume confirmed execution outcomes, not queued intent.
3. Migrate `GameplayRecorder` to produce `GameplayTape`.
4. Migrate Echo replay to enqueue the exact typed action and exact target ID.
5. Make each tick atomic across World state and all Echo cursors.
6. Add TLES v2 serialization with level identity and typed tape payloads.
7. Add migration policy tests: v1 is recognized as legacy and never silently interpreted as v2.
8. Add integration tests for player recording, Echo replay, divergence rollback, undo and restart.

## Validation

No local compiler, CTest, or runtime result is claimed in this increment. CI results must be inspected at job-step level before their failures are classified.
