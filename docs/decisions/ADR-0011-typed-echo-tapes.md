# ADR-0011 — Typed gameplay Echo tapes and authoritative execution

- Status: Accepted for implementation
- Date: 2026-12-17

## Context

The current gameplay Echo adapter encodes actions as integer values inside the scalar `ValueDeltaCommand` recording format. It cannot preserve interaction target identity. The current frontend records a live command after queue acceptance but before execution outcome is known. Echo playback compares the scalar replay's applied command count rather than the authoritative World execution results.

These are correctness defects, not presentation issues.

## Decision

### 1. Separate gameplay tapes from scalar recording

Introduce a gameplay-owned typed tape model under `tle::gameplay`. The model must contain:
- schema version;
- level ID and canonical baseline fingerprint;
- initial tick (zero for a new attempt);
- final tick;
- spawn cell;
- ordered typed actions.

Action payloads:
- Move: direction;
- Interact: exact generation-safe target EntityId.

Do not use integer action codes in `ValueDeltaCommand` as the gameplay contract. Keep `tle_simulation` and `tle_recording` as independent scalar deterministic infrastructure.

### 2. World execution is authoritative

A command enters a live tape only after the World reports that exact command as executed successfully. Queue acceptance alone is insufficient.

The World integration must expose per-command outcomes or an equivalent unambiguous result mapping. Aggregate counts alone are insufficient when a tick contains commands from multiple actors.

### 3. Exact interaction identity

Resolve an interaction target once before scheduling. Persist the resolved EntityId in the action. Replay must address that exact target and must not fall back to nearest-target selection.

Entity generation is part of identity; stale handles are rejected.

### 4. Deterministic tick transaction

The live operator command executes first, followed by Echoes in commit order, with tape order preserved within each Echo. The scheduler assigns unique stable order keys.

A rejected live command is omitted from the tape and produces normal blocked feedback.

A rejected Echo command indicates divergence. The entire World tick and all Echo cursor changes must roll back atomically. The simulation pauses in a visible recovery state; no command is skipped.

### 5. Tape lifecycle

- All tapes share tick origin 0.
- Waiting is represented by elapsed logical ticks.
- A tape records finalTick, including idle ticks.
- Completed Echoes remain at their final cell and continue to affect occupancy.
- Undo removes only the latest committed tape and rebuilds from baseline.
- Restart removes all tapes and restores the canonical baseline.
- Empty/failed takes are discarded without changing committed tapes.

### 6. Save compatibility

The new save schema is TLES v2 and binds the saved state and typed tapes to level ID and canonical baseline fingerprint. The fingerprint is 64-bit FNV-1a over a fixed canonical little-endian serialization of level ID, dimensions, player spawn, goal, sorted walls and ordered static placements; it is a compatibility check, not a security primitive. Localized objective/hint strings are excluded.\n\nTLES v1 is not migrated. It lacks a trustworthy baseline identity, and C26 tapes do not preserve exact interaction targets. Keep v1 files untouched, report a legacy-save notice, and write new saves to a distinct v2 path. Never overwrite the legacy file or silently reinterpret an interaction.

## Alternatives rejected

- Continue encoding actions as integer scalar deltas: rejected because payload identity and validation are implicit.
- Replay nearest mechanism at execution time: rejected because it does not preserve intent.
- Record on queue success: rejected because execution can still fail.
- Silently skip a rejected Echo action: rejected because it corrupts the visible promise of deterministic replay.
- Rewrite the whole engine: rejected because the World and platform-neutral foundations remain useful.

## Consequences

This decision requires changes to:
- `GameplayRecorder` and `EchoSystem`;
- World command outcome reporting and transaction handling;
- TLES save schema and validation;
- GameApplication recording and interaction-target resolution;
- tests for live rejection, Echo divergence, exact target identity, ordering, undo and save compatibility.

It is a Phase 2 implementation task. Phase 1 freezes the contract; it does not claim these code changes are already complete.
