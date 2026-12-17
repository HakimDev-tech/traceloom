# TRACELOOM — Prioritized Defect Register (Phase 0 / Reboot Pass)

**Branch:** `reboot/creative-product-audit`
**Date:** 2026-12-17
**Baseline commit audited:** `a1ecb9ae9677475df12df09c322e58f2198d4e51`

## P0 — Critical (Blockers / Build / Core Correctness)

| ID | Area | Defect | Root Cause | Status |
|---|---|---|---|---|
| D-01 | Presentation / Build | All 9 Build & Test CI jobs failed after commit `11e0aa17` | `game/src/presentation/GameplayLayout.cpp` contained literal `\n` characters inside a single-line `//` comment, commenting out `const int boardTop = ...;`. Follow-up commit `06205091` was empty. | **Fixed** in `39e52874` (CI re-run pending) |
| D-02 | Gameplay / Echo | Echo cursor could advance when World rejected an Echo command | Scalar replay count checked instead of per-command World outcome | Fixed on `reboot/creative-product-audit` via `TypedEchoSystem` (pending green CI) |
| D-03 | Gameplay / Recording | Live actions recorded before World execution outcome | `recorder_.Record` ran on `World::Queue` success | Fixed on `reboot/creative-product-audit` via `GameplayTapeRecorder` (pending green CI) |
| D-04 | Gameplay / Targets | Interactions lost exact generation-aware target `EntityId` | Generic interact action resolved by proximity on replay | Fixed on `reboot/creative-product-audit` via typed `GameplayTape` (pending green CI) |

## P1 — High (Gameplay / UI Failures)

| ID | Area | Defect | Root Cause | Status |
|---|---|---|---|---|
| D-05 | UI / Victory | Compact victory screen progress bar & labels misaligned | Background bar at `compact ? 184 : 340` (h=4), fill bar at `compact ? 174 : 340` (h=6); `NEXT:` at `compact ? 204 : 366` vs `CAMPAIGN COMPLETE` at `compact ? 190 : 366` in `GameApplication.cpp` | **Open** — fix requires full file edit access or local checkout |
| D-06 | Campaign / Level 2 | `DUAL SIGNAL` switch previously unreachable past first gate | Switch moved from `{6,2}` to `{12,7}` in `LevelCatalog.cpp` with regression test `DualSignalSolutionUsesEchoAndLiveSwitch` | Fixed in `ac7ae016` / `9494fd0a` / `a1ecb9ae` (pending green CI) |
| D-07 | Architecture | `GameApplication.cpp` concentrates orchestration, UI, rendering, hit-testing, audio & profile (~1,300+ lines) | Prototype single-file frontend | **Open** — extract `Theme.hpp` / `Motion.hpp` tokens (done), then widgets/renderers/controller incrementally |

## P2 — Medium (Spec Drift / Consistency / UX)

| ID | Area | Defect | Root Cause | Status |
|---|---|---|---|---|
| D-08 | Persistence / Spec | `ComputeLevelFingerprint` in `engine/gameplay/src/Level.cpp` omits `"TRACELOOM_BASELINE_V1\0"` prefix, player spawn, goal cell, and wall sorting specified in ADR-0011 | Implementation drifted from ADR-0011 prose | **Open** — align `ComputeLevelFingerprint` and update `ADR-0011` + tests |
| D-09 | UI / Layout | `GameplayLayout` still uses fixed pixel heights (`kTopBarHeight = 56`, `kObjectiveHeight = 82`) instead of DPI-aware / font-metric layout constraints | Initial extraction preserved C26 geometry | **Open** — integrate `Theme.hpp` spacing/typography tokens |
| D-10 | Campaign | Chapters 1–12 solution audit & onboarding polish (`RESIDUE`, `DUAL SIGNAL`, `CHORUS`) | Only partial route tests audited in this pass | **Open** — run full CTest suite and audit all 12 level geometries |

## P3 — Polish (Visual Identity, Motion & Audio)

| ID | Area | Defect | Status |
|---|---|---|---|
| D-11 | Art Direction | Replace debug-grid primitives with brutalist architectural memory palette, silhouettes, and materials | Token headers added (`Theme.hpp`, `Motion.hpp`); renderer integration pending |
| D-12 | Motion | Smooth interpolation for player/Echo/door/plate transitions respecting `reducedMotion` | Pure easing helpers added (`Motion.hpp`); hook into renderer pending |
| D-13 | UI Screens | Rebuild Main Menu, HUD, Pause, Victory, Level Archive, Settings & Dialogs on shared tokens | **Open** |
