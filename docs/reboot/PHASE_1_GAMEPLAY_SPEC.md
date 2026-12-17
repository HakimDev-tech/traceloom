# TRACELOOM — Phase 1 Gameplay and Product Specification

**Status:** authoritative design contract for the first playable prototype.  
**Product:** TRACELOOM — *The Echo Protocol* is the first slice subtitle, not a replacement brand.  
**Platform:** Windows desktop first; keyboard and mouse.  
**Slice:** three rooms, target first-run duration 8–12 minutes.  
**Scope ceiling:** four committed Echoes supported by the engine; the authored slice should require no more than two Echoes in any room.

## 1. Product definition

### One-sentence promise

**Build a team out of your past actions.**

TRACELOOM is a deterministic temporal-cooperation puzzle game. The player is an operator inside a silent, abandoned archive facility. They record successful actions, leave physical Echoes in the room, and perform a new sequence while those earlier versions continue their work.

The emotional payoff is not “I solved a maze”; it is “I coordinated several versions of myself to do something one operator could not do alone.”

### Genre and experience

- Genre: deliberate, systems-driven puzzle game.
- Primary verbs: observe, rehearse, commit, wait, coordinate, undo, resolve.
- Session: short focused attempts; no reflex or time-pressure challenge.
- Difficulty: low-cost experimentation, meaningful planning.
- Narrative delivery: room architecture, machine state, light, sound and concise system messages. No exposition wall.

### Explicit non-goals for the first slice

No combat, enemies, health, inventory, crafting, economy, online play, procedural levels, leaderboard, voice acting, cutscenes, campaign-scale collectible lore, or Android release requirement. Do not add a mechanic unless it creates a new temporal-cooperation decision.

## 2. Core player loop

1. **Observe:** identify the room objective, actors, mechanisms and routes.
2. **Rehearse:** start a take from the canonical room baseline. Previously committed Echoes replay while the live operator acts or waits.
3. **Commit:** finalize a non-empty take as an immutable Echo tape.
4. **Rebuild:** reconstruct the room from the canonical baseline and replay every committed tape from the shared tick origin.
5. **Coordinate:** begin another take while earlier Echoes are active.
6. **Inspect:** observe the contribution of each Echo and any mechanism state change.
7. **Revise:** undo only the latest take, or restart the attempt to clear all takes.
8. **Resolve:** perform the room's explicit objective action with the live operator.

The game must make the distinction between an in-progress take and a committed Echo unmistakable.

## 3. Canonical timeline

### 3.1 Baseline

Each room definition produces one immutable canonical baseline:
- level ID;
- content revision;
- a 64-bit FNV-1a fingerprint over a canonical byte stream. The stream begins with a the exact ASCII bytes `TRACELOOM_BASELINE_V1` followed by one zero byte, then level ID, width/height, player spawn, goal cell, wall count and sorted wall coordinates, placement count and placements in declared order. Each placement includes position, actor kind, interaction capability/range, collider flags/category/mask, mechanism kind/state/enabled flag and linked-placement index. Integers are fixed-width little-endian; booleans are one byte (0 or 1). Localized objective/hint strings are excluded. FNV-1a uses offset basis 14695981039346656037 and prime 1099511628211. This is a compatibility check, not a security primitive;
- initial World snapshot;
- player spawn;
- static entity identities;
- blocked-cell geometry.

The first take starts at logical tick 0 with no Echoes. The baseline is never mutated by recording.

### 3.2 Shared-timeline takes

- Every committed tape has the same timeline origin: tick 0.
- Beginning a take reconstructs the baseline, spawns all committed Echoes and resets the World clock to tick 0.
- Existing Echoes and the live operator then advance in the same World, one fixed logical tick at a time.
- A tick advances even if the player performs no action. Waiting is therefore represented by elapsed ticks, not wall-clock timestamps.
- A command issued during tick N is scheduled for tick N+1.
- A tape stores its final tick as well as its actions. The final tick preserves the take's duration and intentional waiting.
- When a tape reaches its final tick, its Echo becomes Completed but remains physically present at its final cell and continues to contribute to occupancy mechanisms.
- Frame rate, animation time, audio, rendering and OS input repeat must never change simulation tick outcomes.

### 3.3 Take lifecycle

`Idle → Recording → Finalizing → Committed`

Failure/empty path:

`Recording → Discarded → Rebuild previous committed set`

Rules:
- A take is committed only if it contains at least one successfully executed gameplay action.
- An empty take is discarded; it does not consume an Echo slot.
- A failed finalization does not mutate previously committed tapes.
- A committed tape is immutable.
- Maximum committed Echo count: four.
- The first slice's authored puzzles must not require more than two Echoes.

## 4. Typed gameplay tape

### 4.1 Decision

Gameplay Echoes must not use scalar `tle::recording::RecordingData` as their authoritative data model. That format records scalar `ValueDeltaCommand` values and cannot preserve full gameplay intent.

The gameplay layer will own a typed `EchoTape` model.

### 4.2 Tape metadata

Each tape contains:
- tape schema version;
- level ID and canonical baseline fingerprint;
- initial tick (must be 0 for a new attempt);
- final tick;
- Echo spawn cell;
- ordered list of accepted gameplay actions.

### 4.3 Action payload

Each action contains:
- absolute target tick;
- stable order within the tick;
- action kind;
- movement direction for Move;
- exact generation-safe target EntityId for Interact.

No pointer coordinates, key-repeat events, render frames, wall-clock timestamps, animation, sound, particles, hover, UI navigation or rejected command is stored.

### 4.4 Command acceptance

Queue acceptance is not execution acceptance.

- The World is authoritative for command execution.
- A live action enters the tape only after the World reports that exact command as successfully executed.
- A blocked move, invalid interaction or unavailable target is feedback to the player, not a tape action.
- The player can continue the take after a rejected live action; the failed action is simply absent from the tape.
- Interactions resolve their target once, before scheduling. The resolved EntityId is stored.
- Replay targets that exact EntityId. It never selects a nearest or substitute mechanism.
- If the exact target is missing, stale, out of range, disabled or rejects the action during Echo replay, the timeline has diverged.

## 5. Deterministic execution and conflict policy

### 5.1 Same-tick ordering

All actions due on a tick execute in a single deterministic order:
1. live operator command;
2. committed Echoes in commit order;
3. commands within each tape in their stored order.

The scheduler assigns a unique order key for this sequence. Entity allocation order alone is not the public contract; commit order is explicit tape metadata.

If two actors compete for the same destination or mechanism, the earlier command in this order is evaluated first. Later commands are evaluated against the resulting World state. This is deliberate, visible and covered by regression tests.

### 5.2 Live command rejection

A rejected live command:
- does not move or interact;
- is not recorded;
- produces concise blocked/unavailable feedback;
- does not stop the timeline or invalidate existing Echoes.

### 5.3 Echo command rejection

A rejected Echo command is not a normal blocked action. The Echo was recorded against the same canonical baseline and same prior tapes, so rejection indicates divergence or invalid data.

On Echo rejection:
- abort the entire current World tick transaction;
- restore the last valid World state;
- do not advance any Echo cursor or tape clock;
- stop further simulation advancement;
- expose a visible, actionable error state;
- allow inspect, undo-last-take or restart.

Never skip the command, retarget it or continue in a corrupted timeline.

## 6. World and mechanism rules

- **Movement:** one orthogonal cell per command; no diagonal movement.
- **Collision:** movement is validated against the authoritative World at execution time.
- **Pressure receiver:** active while at least one eligible actor occupies its cell.
- **Echo receiver:** active only while an Echo occupies its cell; the live operator does not activate it.
- **Switch:** explicit interaction toggles its active state.
- **Gate:** linked source state controls whether it is open. Multiple linked sources combine with OR semantics: any active source keeps the gate open.
- **Unlinked gate:** may be directly interacted with if the level explicitly permits it.
- **Archive objective:** an explicit terminal/mechanism action; not merely reaching an arbitrary exit coordinate.
- **Completed Echo:** remains enabled and contributes to pressure occupancy until the player undoes/removes its tape or restarts the attempt.
- **Stopped/failed Echo:** never silently behaves as a completed Echo. Its visual and simulation state are distinct.

Every mechanism must be identifiable by silhouette, icon/state and spatial feedback, not color alone.

## 7. Editing and recovery semantics

### Undo last take
- Removes only the most recently committed tape.
- Rebuilds the canonical baseline with the remaining tapes.
- Resets the shared timeline to tick 0.
- Does not mutate the content of earlier tapes.

### Restart attempt
- Clears all committed tapes for the current room.
- Rebuilds the exact canonical baseline.
- Resets tick, actor states, mechanisms and transient feedback.

### Failed/empty take
- Discards only the unfinished take.
- Rebuilds the baseline with the previously committed tapes.
- Does not consume an Echo slot.

### Save/load
A save is allowed only at a stable committed state; unfinished takes are not persisted in the first slice.

The new save schema must include:
- level ID;
- level content revision/fingerprint;
- canonical baseline identity;
- current World snapshot/tick;
- committed typed tapes in commit order;
- Echo cursor/state data sufficient to verify deterministic reconstruction.

A save whose level identity or baseline fingerprint does not match must be rejected without overwriting or deleting the source file. TLES v1 cannot be assumed compatible with typed tapes; migration or explicit incompatibility handling must be implemented and tested before save/load is considered complete.

## 8. Slice content contract

### Room 01 — RESIDUE
**Teaches:** recording and persistent occupancy.

- One pressure receiver and one gate.
- First take records the operator moving onto the receiver.
- The committed Echo remains on it.
- The live operator uses the open route to activate the room objective.
- No timing trick is required.

### Room 02 — HANDOFF
**Teaches:** waiting for a previous Echo and exploiting a state it creates.

- One Echo-operated switch and one linked gate.
- The switch is a latched toggle.
- The player observes the prior Echo's activation, then performs a route that was unavailable in the first take.
- The room must make the dependency legible before the player commits.

### Room 03 — CHORUS
**Teaches:** composing two traces with distinct responsibilities.

- Echo A stabilizes subsystem one.
- Echo B reaches/activates subsystem two after the route becomes available.
- The live operator performs the final operator-only action.
- The final resolution visibly restores part of the archive.

Each Echo must be necessary. Removing either tape must make the intended solution impossible.

## 9. UX and player communication requirements

The HUD must answer, in order:
1. What is the current room objective?
2. Which Echoes are active, and what is each one doing?
3. Is the player recording, finalizing, or in normal play?
4. What useful action can the player perform now?

Recording states must be explicit: Ready, Recording, Finalizing, Echo committed, Blocked action, Replay divergence. The permanent HUD must not become a debug console.

The player must be able to distinguish operator and Echo by silhouette/motion/state treatment even in grayscale. The interface must expose undo-last-take and restart without forcing the player to infer destructive behavior.

## 10. Prototype success gates

Blind-test with at least five people who have not read this document. Do not explain the Echo mechanic.

Pass thresholds:
- at least 4/5 understand the record/replay loop without verbal instruction;
- at least 4/5 complete RESIDUE;
- at least 3/5 complete CHORUS without a hint;
- testers can explain the distinct contribution of each Echo in CHORUS;
- no repeated confusion about whether a completed Echo remains active;
- first-run slice duration target: 8–12 minutes, with outliers investigated rather than hidden.

Technical gates:
- typed tape validation and serialization tests pass;
- live rejected commands are absent from tapes;
- exact interaction targets survive replay;
- Echo rejection rolls back World and all cursors atomically;
- same baseline and tape set produce identical state at each tick;
- undo, restart, save/load and level revision mismatch are covered;
- Windows Debug and Release build and CTest pass on the same commit used for manual playtest.

## 11. Explicitly deferred

- Android build/release;
- controller support;
- more than four Echoes;
- timeline editor, scrubbing, track renaming and reordering;
- additional mechanism families beyond those required by the three rooms;
- campaign beyond the vertical slice;
- final store branding and marketing copy.

Any proposal to expand this scope requires evidence from the slice, not enthusiasm or level-count targets.
