# TRACELOOM — Reboot Implementation Roadmap

**Branch:** `reboot/creative-product-audit`  
**Baseline:** C26 integration branch  
**Policy:** one independently reviewable milestone at a time; no stacked feature branches.

## Operating rules

1. No feature is retained merely because it exists; it must support the product promise.
2. Every milestone has a source diff, automated tests, evidence and a rollback path.
3. Do not merge C27/C28 into the reboot baseline. Port useful changes only after independent review.
4. The user owns local build, runtime and manual playtest. The implementation owner owns source changes, automated test design and review.
5. Never report a build/test as passing without an actual run.
6. Keep gameplay deterministic and SDL-independent.
7. Windows desktop is the first validation target. Android is deferred until the slice works.
8. Keep PR #33 Draft while any required CI result is red or unclassified.

## M0 — Audit and product/gameplay freeze

**Status: design deliverables complete; runtime certification not applicable.**

Deliverables:
- evidence-based static technical audit;
- product scope and explicit non-goals;
- typed Echo tape decision;
- canonical timeline, command acceptance, conflict and failure semantics;
- three-room vertical-slice target;
- branch/PR governance.

Exit gate:
- Phase 0 findings and Phase 1 rules are documented.
- No unresolved ambiguity remains in the intended player-facing Echo semantics.
- The next implementation work has explicit tests and save-version consequences.

References: `PHASE_0_TECHNICAL_AUDIT.md`, `PHASE_1_GAMEPLAY_SPEC.md`, ADR-0010 and ADR-0011.

## M1 — Typed Echo core and authoritative World outcomes

**Next implementation milestone.**

Deliverables:
- typed gameplay `EchoTape`, action payloads and versioned validation;
- per-command World execution outcomes;
- record live actions only after successful execution;
- resolve and persist exact interaction target IDs;
- deterministic same-tick scheduler with commit-order Echo priority;
- atomic rollback when any Echo action diverges;
- explicit take commit, discard, undo-last-take and restart;
- save schema bound to level ID and baseline fingerprint;
- regression tests for all Phase 1 invariants.

Exit gate:
- no gameplay Echo path uses scalar action-code deltas;
- blocked live commands never enter tapes;
- no rejected Echo command advances a cursor or tick;
- exact target identity survives serialization/replay;
- same baseline and tapes produce identical state at every tick;
- save/load and mismatch behavior are tested;
- headless CTest passes.

## M2 — Graybox vertical slice

Deliverables:
- RESIDUE, HANDOFF and CHORUS implemented using the typed Echo core;
- no final art dependency;
- each room has one distinct temporal planning decision;
- each Echo has a necessary contribution;
- clear blocked, commit, completion and recovery feedback.

Exit gate:
- all three rooms are completable from a clean run;
- no undocumented timing exploit;
- deterministic room-level regression fixtures exist;
- five-player blind test protocol is ready.

## M3 — Input, controller and presentation separation

Deliverables:
- normalized input/focus model;
- shared draw and hit-test geometry;
- responsive layout constraints;
- extracted gameplay HUD and screen composition;
- text shaping/localization service kept separate from game rules;
- real behavior moved out of `GameApplication.cpp`.

The existing `traceloom_presentation` layout module is a starting point only.

Exit gate:
- gameplay libraries have no SDL dependency;
- presentation cannot mutate World directly;
- pointer hit regions match rendered controls;
- keyboard focus and arrow/WASD navigation remain consistent;
- no regressions in pause, options, save/load or localization.

## M4 — Visual identity prototype

Deliverables:
- one fully composed archive room in the new visual language;
- operator and Echo silhouettes;
- distinct mechanism families;
- world materials, lighting and authored environmental feedback;
- menu, gameplay HUD, pause and victory compositions;
- reduced-motion and high-contrast behavior.

Production rule:
- no palette-only reskin of the debug board;
- no mass asset production before one executable reference scene is reviewed;
- logical grid may remain invisible beneath the architectural presentation.

Exit gate:
- grayscale readability;
- actors/mechanisms distinguishable without color;
- screenshots at 1920x1080, 1280x720 and 900x600 show no clipping/overlap.

## M5 — Integrated slice and blind playtest

Deliverables:
- 8–12 minute first-run experience;
- three rooms, transitions, objective feedback, pause and recovery;
- Windows Debug and Release builds;
- CTest and runtime evidence on one SHA.

Blind-test thresholds:
- at least 4/5 understand the Echo loop;
- at least 4/5 complete RESIDUE;
- at least 3/5 complete CHORUS without a hint;
- players can explain each Echo's contribution.

Do not expand the campaign until this gate passes.

## M6 — Campaign and release decision

Only after M5:
- decide whether the concept has sufficient depth for a full campaign;
- design new mechanics only when they create a distinct planning decision;
- rebuild progression and difficulty curve;
- define supported hardware, accessibility and localization;
- complete performance, compatibility, packaging and release QA.

## Branch and PR policy

- Continue on `reboot/creative-product-audit`.
- Keep the branch independent from the C27/C28 stack.
- Do not merge PR #33 while CI is red/unclassified or before the owner completes local build and runtime validation.
- Close/archive obsolete PRs only after unique valuable fixes have been reviewed and selectively ported.
