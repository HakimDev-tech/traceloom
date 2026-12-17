# TRACELOOM — Phase 0 Technical and Product Audit

**Audit date:** 17 December 2026  
**Audited revision:** `8e828ddcdbe36a16f0bf0bb613f65673fe234d8a`  
**Baseline:** `feature/chantier-26-final-ci` at `3d9ce2afd8e37a73c418e5f8b617978d7ea8e2c1`  
**Scope:** static source inspection, architecture review, test inventory, CI metadata and product-document consistency.  
**Execution status:** no local build or CTest run was performed by the implementation owner during this audit. GitHub Actions runs associated with the audited PR head are reported failed; their job logs were not retrievable, so the failure cause is unclassified.

## 1. Executive verdict

**Decision: retain the C++20 / SDL3 foundation; do not retain the current frontend/gameplay integration as an accepted design.**

The repository has a meaningful amount of reusable engineering: a bounded deterministic World, generation-safe entity handles, deterministic command ordering, collision queries, mechanism resolution, explicit save codecs, input mapping, localization and automated tests. Replacing the engine wholesale would discard useful work without solving the product problem.

The principal risks are not language or engine selection. They are:
1. gameplay Echoes are built on a scalar recording abstraction that cannot represent complete gameplay intent;
2. live and Echo command acceptance is not consistently tied to successful World execution;
3. the single SDL application source owns too many unrelated responsibilities;
4. the current visual layer still presents the game as a debug-style grid rather than a distinct place;
5. the current campaign has not been demonstrated to teach a sufficiently deep temporal-cooperation mechanic.

The existing implementation is therefore a **prototype foundation**, not a release candidate.

## 2. Evidence-based findings

Severity definitions: **P0** blocks trustworthy core gameplay; **P1** creates significant architecture/product risk; **P2** should be addressed before content expansion; **P3** is deferred polish.

### F-01 — Echo replay can advance after a gameplay action is rejected

**Severity: P0 · Confirmed by source inspection**

Evidence:
- `engine/gameplay/src/Echo.cpp`, `EchoSystem::Advance`: queues due Echo commands into `World`, then advances the World.
- `World::AdvanceImpl` increments the tick and counts failed gameplay commands in `AdvanceResult::rejectedCommands`; a rejected command does not make the whole World tick fail.
- `EchoSystem::Advance` compares the scalar replay's `appliedCommands` with the number of tape entries due. It does not compare that number with the World commands actually executed for the Echo actors.
- The scalar `Replay` can therefore report successful application while the corresponding World action was rejected by collision or interaction rules. The Echo cursor can move past an action that did not occur in the game world.

Impact: a tape can silently diverge from its visible Echo. The player can no longer trust that an Echo is performing the action it recorded.

Required correction: per-command World execution outcomes; Echo-specific rejection must abort the tick transaction and preserve the previous World snapshot and all Echo cursors.

### F-02 — Recorded interactions do not preserve their resolved target

**Severity: P0 · Confirmed by source inspection**

Evidence:
- `GameplayCommand` already contains an `EntityId target`.
- `GameplayRecorder::Record` rejects a valid explicit target as `UnsupportedCommand`.
- The current action adapter stores only a numeric action code in `ValueDeltaCommand::delta`.
- The frontend's `Pending` structure stores only command kind and direction. Its interaction command is queued with an empty target.
- `World::Interact` resolves an empty target to the nearest eligible mechanism using Manhattan distance and then EntityId as a tie-break.

Impact: the tape records “interact”, not “interact with this exact mechanism”. A changed world can cause the same action to select a different target. The present nearest-target rule is deterministic for a given state, but it does not preserve player intent.

Required correction: resolve the interaction target before queuing; persist the exact generation-safe EntityId in the typed gameplay action; replay must never retarget.

### F-03 — Live recording occurs before command execution is known

**Severity: P0 · Confirmed by source inspection**

Evidence:
- `Game::Step` queues the live player's command.
- It calls `recorder_.Record` immediately after `World::Queue` succeeds.
- The World executes the command later in the same step and may reject it (for example, a blocked movement).
- The frontend reports `rejectedCommands` after the tape has already captured the command.

Impact: a blocked player action can enter the tape even though the live operator did not perform it.

Required correction: capture only the commands whose execution outcome is successful. Queue acceptance and gameplay execution acceptance are separate states.

### F-04 — Gameplay recording is coupled to a scalar demonstration kernel

**Severity: P1 · Confirmed by source and architecture documents**

Evidence:
- `tle::recording::RecordingData` stores `SimulationState`, a final tick and `ValueDeltaCommand` records.
- Gameplay action types are encoded into integer deltas 1–5.
- `EchoSystem` delegates its timeline/cursor to `recording::Replay`, then translates those integers back into gameplay commands.
- `docs/architecture/ARCHITECTURE_REVIEW.md` and `FOUNDATION.md` already describe this as a transitional adapter.

Impact: the scalar kernel is not the authoritative gameplay tape model. Adding target identity, actor intent, schema evolution and replay failure semantics through integer codes would deepen the wrong abstraction.

Required correction: introduce a typed gameplay-specific tape and recorder in `tle_gameplay`. Keep `tle_simulation` / `tle_recording` as separate deterministic scalar infrastructure; do not overload them with World semantics.

### F-05 — Frontend orchestration and presentation are concentrated in one translation unit

**Severity: P1 · Confirmed by source inspection**

Evidence:
- `game/src/GameApplication.cpp` is 1,321 lines on the audited reboot base.
- The `Game` class coordinates level loading, profile persistence, save/load, recording, Echo reconstruction, input, fixed-step gameplay, audio feedback, animation state, menus, text rendering, HUD, layout and hit testing.

Impact: gameplay changes can affect screen navigation, text layout or rendering. UI geometry and interaction behavior are difficult to validate independently.

Required correction: extract by behavior, not by creating empty classes. First separate gameplay orchestration and input/focus state from rendering; share the same computed geometry between drawing and hit testing.

### F-06 — Save data is not bound to a canonical level identity

**Severity: P1 · Confirmed by source inspection**

Evidence:
- `SaveData` currently contains a `WorldSnapshot` and Echo snapshots.
- TLES v1 serializes the current World and nested TLER v1 tapes.
- The serialized payload does not contain a level ID/content revision or canonical baseline fingerprint.
- The frontend chooses the save path by current profile level index, but the payload itself cannot prove it belongs to the current level definition.

Impact: after level data changes, a structurally valid save can be restored against a different level definition.

Required correction: include a stable level identity and content revision/fingerprint in the new save schema. Reject mismatched saves without overwriting the original file.

### F-07 — Existing tests cover useful foundations but not the core Echo failure cases

**Severity: P0/P1 · Confirmed by test inventory**

Existing coverage includes:
- scalar recording validation, deterministic serialization, replay ticks and corruption handling;
- World movement, collision, mechanism state, command ordering and snapshots;
- Echo spawn, happy-path movement/interact, simultaneous live-player/Echo advancement, completed-Echo occupancy and rollback on scalar replay failure;
- save validation and serialization;
- pure layout profiles and SDL gameplay automation.

Important gaps:
- an Echo move rejected by World collision must not advance its cursor;
- an Echo interaction rejected by World must not advance its cursor;
- a live blocked command must not be recorded;
- interaction replay must address the same exact EntityId;
- two Echoes issuing conflicting same-tick commands must have a specified and tested outcome;
- undo-last-take and rebuild from the canonical baseline need integration coverage;
- a level revision mismatch must reject a save.

The existing test `Echo.AdvanceExposesRejectedGameplayCommandsForFrontendFeedback` verifies reporting of a rejected **live-player** command; it does not prove that a rejected Echo command causes replay divergence.

### F-08 — The presentation extraction is only a layout foundation

**Severity: P2 · Confirmed by diff**

The new `traceloom_presentation` target currently contains `GameplayLayout`. It does not yet own theme tokens, input focus, widgets, screen composition, world rendering or text shaping. `GameApplication.cpp` still owns those behaviors.

Decision: keep the extraction, but do not describe the frontend as refactored or the new art direction as implemented.

### F-09 — CI status is not green on the audited PR head

**Severity: P0 for merge readiness · Confirmed by GitHub Actions metadata**

The two workflow runs associated with the audited PR head were completed with failure conclusions:
- Build and test: run 726;
- Quality follow-up: run 654.

The workflow job summaries also report failed jobs. The log-download endpoint returned an unavailable artifact response, so this audit cannot attribute the failures to source compilation, infrastructure, workflow configuration or dependency fetching.

Decision: PR #33 must remain Draft. No build/test success is claimed.

## 3. Existing assets and systems: retain / replace / defer

| Area | Decision | Rationale |
|---|---|---|
| C++20 | Retain | Existing codebase and toolchain contracts are established. |
| SDL3 | Retain for the Windows slice | No evidence justifies an engine migration. |
| CMake and pinned dependencies | Retain | Reproducible dependency revisions and existing CI matrix. |
| World, EntityId, collision and mechanisms | Retain, then test against the new contract | Useful deterministic foundation. |
| Scalar Simulation / TLER | Retain as independent infrastructure | Valid for scalar deterministic tests; not a gameplay tape. |
| GameplayRecorder / Echo adapter | Replace | Integer action encoding loses target identity and execution acceptance. |
| TLES save format | Evolve with explicit schema/version policy | Must bind tapes to a level baseline. |
| Level catalog | Retain as data source; redesign the slice content | Current campaign has not proven distinct puzzle decisions. |
| SDL frontend | Refactor incrementally | Responsibilities are too concentrated. |
| Existing visual primitives/HUD | Treat as prototype-only | They do not establish the target product identity. |
| Android | Defer | Windows desktop is the first validation platform. |

## 4. Branch and delivery governance

- Reboot branch: `reboot/creative-product-audit`.
- Draft PR: [#33](https://github.com/HakimDev-tech/traceloom/pull/33).
- Base: C26 integration branch.
- C27 PR #31 and C28 PR #32 are not merged into this reboot.
- Useful changes from the old branches may be ported only after their source and tests are independently reviewed.
- Never merge a red or unverified PR merely to consolidate branches.

## 5. Phase 0 exit decision

**Phase 0 is complete as an evidence-based static audit, not as runtime certification.**

Accepted decisions:
1. Keep C++20, SDL3, CMake and the deterministic World foundation.
2. Replace the gameplay recording adapter with typed gameplay tapes.
3. Treat live execution and Echo execution outcomes as authoritative.
4. Bind every tape/save to a canonical level identity.
5. Keep Windows desktop as the first slice target.
6. Keep the current frontend and visuals provisional.
7. Keep PR #33 Draft until CI causes are understood and local build/runtime validation is supplied.

## 6. Handoff to Phase 1

Phase 1 freezes the product scope and gameplay rules that the next implementation milestone must satisfy. The authoritative gameplay decisions are recorded in:
- `docs/reboot/PHASE_1_GAMEPLAY_SPEC.md`;
- `docs/decisions/ADR-0010-product-scope.md`;
- `docs/decisions/ADR-0011-typed-echo-tapes.md`.

No new campaign levels or final asset production are authorized before the three-room slice passes its technical and blind-playtest gates.


## 7. Review of the unmerged C27/C28 work

The two stacked branches were inspected selectively; neither was merged.

### C27 — `feature/chantier-27-gameplay-ui-finish` / PR #31

Useful work:
- preserves absolute action timing when rebuilding tracks;
- adds full-route tests for the redesigned Chapter 8 and Chapter 12;
- improves keyboard focus, confirmation navigation, dropdown interaction and HUD feedback.

Limitations confirmed in its Echo adapter:
- gameplay actions remain encoded as integer values in `ValueDeltaCommand`;
- `GameplayRecorder::Record` still rejects commands carrying an explicit interaction target;
- the adapter therefore does not preserve exact interaction identity.

Decision: do not port C27 wholesale. Review the timeline regression tests and individual UI fixes only when their behavior remains relevant to the reboot.

### C28 — `feature/chantier-28-recording-ui-save-rework` / PR #32

C28 contains several valuable corrections verified in source and tests:
- `World::AdvanceResult` exposes per-command `CommandExecution` results and a resolved interaction target;
- the frontend records a live action only after finding the matching successful execution result;
- interaction target identity is encoded into the recording payload and decoded for Echo replay;
- an Echo command rejected by World causes rollback without advancing its replay cursor;
- tests cover exact target replay and rejected Echo movement rollback;
- the frontend clears queued commands when Echo replay fails.

These improvements directly address F-01, F-02 and F-03 in part. They are not a complete architectural solution:
- the exact target is packed into an integer `ValueDeltaCommand::delta`, rather than represented as a typed gameplay action;
- the index/generation bit packing is an adapter convention, not a self-describing gameplay schema;
- TLES remains version 1 and `SaveData` still stores only World and Echo snapshots, without level ID or baseline fingerprint;
- the branch is stacked on C27 and its PR remains Draft; no successful local build/runtime validation is claimed.

Decision: **selectively port the semantics and regression cases, not the implementation wholesale.** Preserve per-command execution outcomes, exact-target behavior, rejection rollback and clear-on-failure handling. Reimplement them on the typed tape contract. Do not port the packed integer payload.

### C27/C28 disposition

Neither PR is merged. Their unique useful changes remain available for targeted review. The reboot branch remains based directly on C26 to avoid inheriting unrelated campaign and frontend churn.


## 8. CI recheck on the completed Phase 0/1 head

The final documentation head reviewed for Phase 0/1 is `8168fcee4fa67adf51c0158d7e3a55086e6f6dcd`.

GitHub Actions metadata reports:
- Build and test, run 731: failed;
- Quality follow-up, run 659: failed.

All listed jobs have failure conclusions, but the job-step details and downloadable logs were unavailable through the connected GitHub interface. The cause remains **unclassified**; this audit does not attribute it to source code or runner infrastructure.

The PR remains Draft. A successful local Windows build and CTest run are still required before the code-bearing presentation change can be accepted.
