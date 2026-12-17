# TRACELOOM — Echo Gameplay Contract

**Status:** authoritative technical reference.  
**Full specification:** [Phase 1 Gameplay Specification](PHASE_1_GAMEPLAY_SPEC.md).  
**Decision record:** [ADR-0011 — Typed gameplay Echo tapes](../decisions/ADR-0011-typed-echo-tapes.md).

## Non-negotiable rules

1. Each room has an immutable canonical baseline, identified by level ID and content fingerprint.
2. Every take starts at logical tick 0. Previously committed Echoes replay while the live operator performs a new take in the same World.
3. Every simulation tick advances deterministically, including ticks in which the operator waits.
4. A tape stores finalTick and only successfully executed actions.
5. Gameplay tapes are typed gameplay data; scalar `tle::recording::RecordingData` is not the gameplay contract.
6. Move stores a direction. Interact stores the exact generation-safe target EntityId.
7. Interactions resolve their target once before scheduling. Replay never retargets a nearest mechanism.
8. Queue acceptance is not execution acceptance. The World execution result is authoritative.
9. Same-tick order is live operator first, then Echoes in commit order, then each tape's stored command order.
10. A rejected live action is omitted from the tape and produces blocked feedback.
11. A rejected Echo action is divergence: roll back the World tick and every Echo cursor atomically; pause and expose recovery.
12. Completed Echoes remain at their final cell and continue to affect occupancy.
13. Empty/failed takes are discarded without changing committed tapes.
14. Undo removes only the latest tape and rebuilds from baseline. Restart removes all tapes.
15. Saves include level identity, baseline fingerprint, committed typed tapes and enough state to verify deterministic restoration.

## Tick lifecycle

`Idle → Recording → Finalizing → Committed`

A take is committed only when it contains at least one successfully executed action. Its final tick preserves intentional waiting. Every tape shares the same origin; there are no hidden wall-clock offsets.

## Mechanism semantics

- Pressure receiver: active while an eligible actor occupies it.
- Echo receiver: active only for Echo occupancy.
- Switch: interaction toggles its active state.
- Linked gate: opens when any linked source is active (OR semantics).
- Closed gate blocks movement.
- Archive objective: explicit action, not an implicit exit-cell trigger.

## Replay failure

A replay failure is never skipped or repaired by choosing another target. The current tick is transactional. On failure:
- restore the last valid World snapshot;
- leave every Echo cursor unchanged;
- stop further tick advancement;
- show a visible error and permit inspect, undo-last-take or restart.

## Required regression coverage

- live blocked movement and rejected interaction are not recorded;
- exact target identity survives tape serialization and replay;
- stale target generation causes divergence;
- Echo collision/interaction rejection rolls back World and every cursor;
- deterministic same-tick conflict order;
- waits and finalTick survive commit/rebuild;
- completed Echo occupancy persists;
- undo, restart, save/load and level fingerprint mismatch;
- repeated reconstruction from identical baseline/tapes yields identical per-tick state.
