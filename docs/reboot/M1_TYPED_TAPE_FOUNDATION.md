# M1 — Typed gameplay and persistence migration

Status: **live gameplay migration implemented; CI and owner runtime validation pending**

## Architecture delivered

### Typed tape contract
- `GameplayTape` is separate from scalar simulation recordings.
- Every tape is bound to a stable level identifier and canonical 64-bit gameplay fingerprint.
- Actions are explicitly discriminated as movement or interaction.
- Movement stores a typed direction. Interactions store the exact generation-aware target `EntityId`.
- Validation enforces schema, tick span, action count, spawn metadata, action ordering and target invariants.
- The `TLGT` v1 codec uses explicit little-endian encoding, CRC-32, bounded payloads and decode-into-temporary semantics.

### Authoritative recording
- `World::Advance` returns one `CommandExecutionResult` per due command.
- Each outcome preserves the original command, its execution error and the exact resolved interaction target.
- `GameplayTapeRecorder` records only accepted commands from its designated actor.
- The recorder captures the resolved target from World; it never guesses a target from proximity during replay.
- A tape becomes readable only after successful finalization.

### Typed Echo playback
- `TypedEchoSystem` validates tape identity and initial tick before spawning.
- Playback submits exact typed actions at their recorded ticks.
- All Echo cursors and a candidate World are staged together. A rejected or divergent Echo action prevents both World and cursor commits.
- Completed Echo actors remain enabled in the World and continue participating in occupancy and mechanisms.
- Snapshot restoration validates actor handles, level identity, spawn metadata, cursor/tick consistency and playback state.
- Echoes execute in descending creation order (newest take first). This preserves the original take precedence: while a new take is recorded, the live player acts before already committed Echoes; during replay, that newest take must likewise execute before older Echoes.
- The live player command retains the lower order range, and Echo commands use a deterministic high order range.

## Live GameApplication migration

The active runtime in `game/src/GameApplication.cpp` now uses:
- `GameplayTapeRecorder` instead of the legacy scalar `GameplayRecorder`;
- `GameplayTape` in the active track collection;
- `TypedEchoSystem` for active playback and Echo status;
- the typed level ID and canonical fingerprint when recording and spawning Echoes;
- `TypedEchoSystem::Advance` for every fixed simulation tick, including ticks with no Echoes, so the live player and Echo actions share one deterministic execution path.

The take lifecycle is now:
1. Rebuild the canonical level and spawn committed typed Echoes.
2. Start a typed recording at the current baseline tick and actor spawn.
3. Advance the World; record only accepted player outcomes.
4. Finalize the tape and reject empty/invalid takes.
5. Rebuild the canonical baseline and spawn the new typed Echo alongside prior takes.

## TLES v2 and compatibility policy

- The typed save envelope uses `TLES` version 2 and binds the World and Echo snapshots to the stable level ID and canonical fingerprint.
- Each Echo snapshot stores its generation-aware actor handle, spawn cell, tape, cursor and state.
- The World snapshot is embedded as a length-delimited, checksummed v1 World-only payload; typed Echoes are owned by the outer v2 envelope.
- The outer envelope has CRC-32, bounded lengths/resource checks, reserved-field validation and decode-into-temporary behavior.
- `RestoreTypedSave` validates candidate state before transactionally replacing the caller's World and Echo system.
- `SaveTypedFile` uses atomic file writing. `LoadTypedFile` enforces the maximum file size and strict decoding.
- Runtime saves use a separate `.v2.tles` path. Existing legacy `.tles` files are not overwritten, reinterpreted or auto-converted. The runtime reports that a legacy save is preserved when no v2 save exists.
- The original `SerializeSave` / `DeserializeSave` APIs remain the explicit legacy TLES v1 codec. The game currently does not restore v1 saves into the typed runtime; that requires a deliberate migration path because legacy tapes do not guarantee exact interaction targets.

## Test coverage added

- Tape validation and codec round-trip, corruption, truncation, unsupported versions and output preservation.
- End-to-end typed lifecycle: record a confirmed player interaction, finalize the tape, replay it as an Echo in a fresh canonical World, and verify the exact resolved target.
- Accepted-only typed recording, actor identity, target capture, ordering and finalization.
- Exact-target Echo playback, rejection rollback, level identity, completed Echo persistence and snapshot tampering.
- Deterministic newest-first execution for concurrent Echo actions.
- TLES v2 deterministic round-trip, integrity failures, level fingerprint mismatch, cursor tampering, transactional restore, completed-Echo persistence, v1/v2 separation and atomic file round-trip.

## Remaining gates

- Add a focused end-to-end test that records a player interaction into a typed tape and replays that tape as an Echo in a fresh canonical World.
- Inspect all latest CI jobs, including Windows Release and packaged-game smoke.
- SDL gameplay automation now scripts Echo creation, latest-take undo, re-recording, TLES v2 save/load, and the first-room victory path.
- Owner must run the exact PR head locally and validate the three-room slice, save/load, repeated takes, restart and legacy-save preservation.

No local build, CTest or manual runtime result is claimed by this document. The PR remains Draft until CI is green and owner runtime validation is complete.


## Runtime timeline editing

- `Z` removes the most recently committed Echo.
- Undo rebuilds the canonical level and re-spawns the remaining tapes, resetting the timeline consistently with the existing take lifecycle.
- The removed tape is retained and restored to the track list if rebuilding fails.
- Undo is refused during an unfinished recording or when no committed Echo exists.
- The tutorial now documents the control.
