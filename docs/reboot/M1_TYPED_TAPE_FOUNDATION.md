# M1 — Typed gameplay tape foundation

Status: **in progress — typed tape, recorder, playback, snapshot and TLES v2 codec foundations implemented; live GameApplication integration remains pending**

## Implemented in this increment

- Added `GameplayTape`, a gameplay-specific data model separate from the scalar simulation recording format.
- Actions are discriminated by an explicit action kind.
- Movement stores a typed direction and cannot carry an interaction target.
- Interactions require an exact generation-aware `EntityId`.
- A tape carries a stable level identifier and non-zero level fingerprint.
- Added `ComputeLevelFingerprint`: canonical FNV-1a over the level ID, dimensions, sorted walls and ordered gameplay placements/links in explicit little-endian field order. Presentation names are excluded.
- Validation enforces schema version, tick range, command resource limit, valid spawn coordinates, per-tick order uniqueness and canonical ordering.
- Added unit tests for the validation invariants.
- Added a bounded binary codec (`TLGT`, container version 1) with explicit little-endian fields, exact `EntityId` generations, resource limits, CRC-32 integrity verification, and decode-into-temporary semantics.
- Added codec round-trip, truncation, corruption, unsupported-version, invalid-input and output-preservation tests.
- Registered the codec, implementation and tests in CMake.

## Explicitly not completed

The live Echo path still uses `recording::RecordingData` and scalar `delta` encoding. The new typed tape and codec remain a validated foundation, not the active persisted gameplay format.

## Next required implementation steps

1. Migrate `GameplayRecorder` to produce `GameplayTape` with level identity, fingerprint and spawn metadata.
2. Migrate Echo replay to enqueue the exact typed action and exact target ID.
3. Make each tick atomic across World state and all Echo cursors.
4. Add TLES v2 serialization with level identity and typed tape payloads.
5. Add migration policy tests: v1 is recognized as legacy and never silently interpreted as v2.
6. Add integration tests for player recording, Echo replay, divergence rollback, undo and restart.

## Validation

No local compiler, CTest, or runtime result is claimed in these increments. CI results must be inspected at job-step level before their failures are classified.

## M1 increment 2 — authoritative World command outcomes

Implemented after the initial typed-tape scaffold:

- `AdvanceResult::commandResults` now carries one `CommandExecutionResult` for each due command.
- Each result retains the original `GameplayCommand` (actor, target, tick, order, kind and direction) and the exact `WorldError`.
- Outcomes are appended in the same stable order used by World execution.
- Each outcome also carries the exact resolved interaction target (including the entity generation), while preserving the original queued command separately. Automatic nearest-target selection is resolved once by World; consumers no longer need to retarget during replay.
- Aggregate executed/rejected counters remain available for existing callers.
- Added regression tests for mixed accepted/rejected commands, exact command identity, and stable same-tick order.
- Echo advancement now treats a rejected recorded Echo command as a failed tick: World state is restored and the Echo cursor/replay tick remain unchanged.
- Added a regression test proving a blocked recorded Echo movement rolls back atomically.

### M1 increment 3 — confirmed player recording

- Changed `GameplayRecorder::Record` to consume `CommandExecutionResult` rather than an unconfirmed queued command.
- The live game now records player commands only after `World::Advance` reports that exact command as accepted.
- Rejected player commands are omitted from the recording; commands belonging to other actors are rejected by the recorder.
- Added unit tests for accepted-only recording and actor identity.

### Remaining limitations

- The legacy serialized tape still does not store the resolved interaction target; the new World outcome exposes it, but the typed tape integration remains pending.
- The live Echo controller still wraps `recording::Replay`; it has not yet migrated to `GameplayTape`.
- TLES v2 serialization and level fingerprint integration are not implemented.
- Player recording now consumes confirmed outcomes, but it still serializes into the legacy scalar recording format.

### Validation status

Unit tests have been authored but not executed locally. GitHub Actions is running automatically on pushed commits; the latest run must be inspected after it completes. No passing build or test result is claimed here.


## Typed recording adapter

A new `GameplayTapeRecorder` now records accepted `CommandExecutionResult`
values into the typed `GameplayTape` model. It:

- ignores rejected commands rather than persisting attempted input;
- rejects commands from actors other than the recording actor;
- preserves original tick and order values;
- captures the exact resolved interaction target returned by `World`;
- validates canonical execution order and tick bounds;
- exposes the tape only after successful finalization.

This adapter is deliberately introduced alongside the legacy recorder. The live
game and TLES v1 save path still use `recording::RecordingData`; switching them
before typed Echo replay and TLES v2 migration would break existing saves and
leave the runtime with two incompatible tape representations.



## Typed Echo playback adapter

A separate `TypedEchoSystem` now consumes `GameplayTape` directly while the
legacy `EchoSystem` remains intact for TLES v1 saves. The typed path:

- rejects tapes whose level ID, canonical fingerprint, or initial tick do not
  match the active world;
- queues recorded movement and interactions at their original ticks;
- sends the exact recorded `EntityId` for every interaction;
- verifies the world reports the same resolved interaction target;
- stages all Echo cursors and a candidate World, committing both only after
  every Echo action for the tick is accepted;
- leaves the original World and every cursor unchanged when an action is
  rejected or diverges;
- retains completed Echo actors in the world so they continue to contribute
  to occupancy and mechanisms.

Dedicated tests cover exact-target selection (including a competing nearby
switch), rejected-action rollback, level identity mismatch, and completed Echo
persistence. This typed adapter is not yet connected to `GameApplication` or
the TLES save codec. That integration is intentionally deferred until typed
Echo snapshot serialization and explicit v1/v2 save dispatch exist.



Typed Echo state now also has an in-memory snapshot contract. Restoration
validates the active level identity, actor handles, spawn-cell bounds, cursor
against the global world tick, and Running/Completed state before replacing the
controller collection. The world itself is not mutated by typed Echo restore.
A tampered cursor is rejected without partially restoring controllers.


## TLES v2 typed save codec

A versioned typed save envelope is now implemented in `SaveV2.hpp/.cpp`:

- Outer magic remains `TLES`, with an explicit container version of **2**.
- The envelope stores the stable level ID and canonical 64-bit level fingerprint.
- Typed Echo snapshots store actor handle (including generation), spawn cell, cursor, state and a bounded `TLGT` tape payload.
- The World snapshot is embedded as a separately length-delimited, checksummed v1 World-only payload. It contains no legacy Echo recordings; the outer v2 envelope owns the typed Echo collection.
- The outer envelope has its own CRC-32, strict length/resource checks, reserved-field validation and decode-into-temporary behavior.
- Validation restores a candidate World and validates all typed Echo snapshots against the level identity before accepting the save.
- Restore is transactional: neither caller-owned World nor TypedEchoSystem changes unless both candidate states validate.
- Completed Echoes may remain in the World beyond their tape's final tick and remain serializable.

The existing `DeserializeSave` / `SerializeSave` functions remain the explicit **legacy TLES v1** codec. They continue to reject a v2 envelope as an unsupported version; v1 is not silently reinterpreted as typed data. The v2 API is currently exposed as `SerializeTypedSave`, `DeserializeTypedSave`, `ValidateTypedSave` and `RestoreTypedSave`.

Focused tests cover deterministic round-trip, CRC corruption and output preservation, level-fingerprint mismatch, cursor tampering, transactional restore, completed-Echo persistence, and explicit v1/v2 separation.

**Integration boundary:** this is a codec and restore contract, not yet the active save path used by `GameApplication`. The runtime still uses the legacy recorder/Echo/save lifecycle until the live migration and UI recovery behavior are implemented.
