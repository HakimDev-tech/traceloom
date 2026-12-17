# TRACELOOM — Echo and Timeline Gameplay Contract

**Status:** proposed authoritative contract for the reboot.  
**Purpose:** remove ambiguity between recording, rehearsal, commit, replay and multi-Echo interaction. This document does not claim that the current C26 implementation satisfies every rule.

## 1. Terms

- **Baseline:** immutable initial world snapshot for the current level attempt.
- **Take:** one player-controlled rehearsal recorded from the baseline while previously committed Echo tapes replay.
- **Tape:** immutable sequence of accepted player actions, each assigned an absolute simulation tick and stable order.
- **Committed Echo:** actor created from a committed tape and replayed in the shared world.
- **Rebuild:** restore the baseline, spawn committed Echoes, reset the simulation clock and replay their tapes from the canonical start.
- **Live operator:** player actor controlled during the current take.

## 2. Canonical timeline model

1. A level starts from one canonical baseline at tick 0.
2. The first take starts from that baseline with no committed Echoes.
3. Committing a take stores its tape as immutable attempt data.
4. Starting the next take rebuilds the baseline, spawns every committed Echo at its recorded spawn cell, resets the clock to tick 0 and starts replaying all committed tapes.
5. The live operator is present in the same world and can act while committed Echoes replay.
6. The new take records accepted live actions at their actual absolute ticks in this shared rehearsal.
7. Committing the take adds one tape, then rebuilds the world with the complete tape set.
8. All tapes share one absolute timeline origin. Delays are represented by the absence of actions before a later action; no hidden wall-clock offset exists.
9. The maximum number of committed Echoes is four for the first slice.

This model preserves a useful behavior already present in C26: earlier Echoes are visible and active while the player records the next route. It permits a later take to wait for an earlier Echo to change a mechanism before acting.

## 3. What a tape records

A tape records only simulation-relevant, accepted actions:
- movement direction;
- interaction action with the exact resolved target EntityId;
- absolute target tick;
- deterministic command order.

A tape does not record render frames, wall-clock timestamps, pointer hover, key repeat, UI navigation, rejected commands, sound, particles, camera or visual interpolation.

Waiting is represented by later target ticks. A dedicated Wait command may be introduced only if it improves authoring or inspection; it must not create a second timing model.

## 4. Command acceptance and interaction identity

- A command is accepted only if the authoritative World reports success for the live player's execution.
- Interactions resolve one target deterministically. The resolved EntityId is recorded in the tape.
- Replay uses that exact target. It must not silently retarget to the nearest mechanism.
- If the target no longer exists, is out of range, disabled or rejects the interaction, the Echo enters a visible failure state and the simulation reports divergence.
- Rejected commands are never stored as successful actions.
- Feedback distinguishes blocked geometry, out-of-range interaction, unavailable target and replay divergence whenever the engine can reliably identify the cause.

## 5. Echo execution and failure policy

An Echo is a deterministic actor:
- its command cursor advances only after the command succeeds;
- its replay clock advances only with the authoritative world tick;
- it does not improvise, pathfind or choose substitute actions;
- it can occupy pressure plates and operate supported mechanisms;
- after the final command, it remains at its final position and continues contributing to occupancy mechanisms;
- stopping or deleting an Echo is explicit, never an automatic side effect of tape completion.

If replay fails, stop the affected timeline, preserve the last valid snapshot, expose a development diagnostic and offer a clear player recovery state. Never silently skip a command or advance the cursor. Whether the entire timeline rolls back or enters a paused failure state is an implementation decision requiring atomic tests.

## 6. Mechanism contract

- Pressure plates are occupancy-driven and recomputed from eligible actors each tick.
- Echo-only plates accept Echo actors and reject the live operator by rule, not by color.
- Switches are edge-triggered interactions with explicit toggle semantics in the first slice.
- Doors derive state from linked mechanisms. Multiple independent hold sources use OR semantics.
- Closed doors block movement; open doors do not.
- Exits are explicit objectives, not generic triggers.
- Every mechanism has a distinct shape/icon/state label in addition to color.

## 7. Reset and editing semantics

- Restart clears the current attempt's committed tapes and restores the baseline.
- Undo-last-take removes only the most recently committed tape, then rebuilds from baseline.
- A failed or empty take is discarded and leaves previous committed Echoes unchanged.
- Saving stores baseline identity, committed tapes and enough versioned state to restore deterministically.
- Unfinished takes are not persisted in the first slice.

## 8. Required invariants

1. Same baseline plus same ordered tapes produces the same world state at every tick.
2. A tape's action ticks are monotonic and no action is applied twice.
3. No rejected player command is recorded as accepted.
4. No Echo cursor advances after a rejected action.
5. Exact interaction target is stable across recording and replay.
6. Completed Echoes remain present and continue affecting occupancy.
7. Adding a new take does not mutate prior tapes.
8. Rebuild from baseline produces the same initial state for the same tape set.
9. Presentation frame rate never changes simulation results.
10. Save/load preserves tape order, tick timing and actor identity semantics.

## 9. Minimum regression suite

- accepted move recorded at exact tick;
- rejected move not recorded;
- accepted interaction stores exact target ID;
- rejected interaction not recorded;
- Echo cannot silently retarget another mechanism;
- later take can wait for a prior Echo's switch/door state;
- two Echoes acting on the same tick have deterministic order;
- completed Echo holds a pressure plate;
- Echo reset/removal releases the plate;
- OR-linked pressure sources keep a door open while either is occupied;
- failed replay does not advance cursor or simulation time;
- rebuild with N tapes is state-equivalent across repeated runs;
- save/load preserves replay schedule;
- restart clears all tapes and restores the exact baseline.

## 10. Deferred decisions

Timeline scrubbing, track naming/reordering and a fifth Echo are excluded from the first slice. Recommendation for replay failure: pause the timeline and offer inspect, undo-last-take or restart; never continue in a corrupted state.
