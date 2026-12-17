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

## M1 increment 2 — authoritative World command outcomes

Implemented after the initial typed-tape scaffold:

- `AdvanceResult::commandResults` now carries one `CommandExecutionResult` for each due command.
- Each result retains the original `GameplayCommand` (actor, target, tick, order, kind and direction) and the exact `WorldError`.
- Outcomes are appended in the same stable order used by World execution.
- Aggregate executed/rejected counters remain available for existing callers.
- Added regression tests for mixed accepted/rejected commands, exact command identity, and stable same-tick order.
- Echo advancement now treats a rejected recorded Echo command as a failed tick: World state is restored and the Echo cursor/replay tick remain unchanged.
- Added a regression test proving a blocked recorded Echo movement rolls back atomically.

### Remaining limitations

- The live `GameplayRecorder` still records legacy scalar actions before the World has confirmed execution.
- Legacy `Interact` still has no exact target in its serialized payload and may use automatic target selection.
- The live Echo controller still wraps `recording::Replay`; it has not yet migrated to `GameplayTape`.
- TLES v2 serialization and level fingerprint integration are not implemented.
- The new command outcome API is the prerequisite for moving player recording after successful execution; that call-site migration is still pending.

### Validation status

Unit tests have been authored but not executed locally. GitHub Actions runs on the latest observed head continue to fail with job records exposing zero steps and no runner/step diagnostics. This is insufficient evidence to classify the failure as a source compilation error or infrastructure failure.
