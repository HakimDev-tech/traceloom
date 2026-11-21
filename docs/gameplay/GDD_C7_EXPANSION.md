# TRACELOOM — C7 Campaign Expansion & Level Design

**Status:** C7 implementation in progress — Chapters 4–6, profile capacity and dynamic level-select implemented; validation pending  
**Branch:** `feature/chantier-7-campaign-expansion`  
**Target:** extend the playable campaign from 3 to 6 authored puzzles without adding engine mechanics.

## Progress snapshot (2026-11-21)

- C7 branch created from the C6 integration branch.
- Profile validation now accepts up to 6 unlocked chapters, level indices 0–5 and a six-bit completion mask (0–63). The binary profile format and version remain unchanged; existing three-chapter profiles remain valid.
- Level-select keyboard count, pointer hit-testing and Back action now use the campaign size rather than a hard-coded three-item list. Layout spacing/card height was compacted to fit six entries.
- Added Chapters 4–6 (RELAY, CROSSFADE, FOURFOLD) to the runtime catalog and authored deterministic solution tests for all three. Tests are added but **not executed**.\n- Current code is unbuild-verified; hosted CI startup/log access is unavailable. No claim of tested or playable C7 is made.

## C7 goal

Add three distinct, authored puzzle chapters that deepen the core promise—planning a route, recording an Echo, and using multiple timelines as persistent spatial collaborators—rather than simply increasing board size or repeating the same plate-and-door arrangement.

### Scope
- Levels 4–6 and campaign progression/level-select support.
- New puzzle topology and authored hints/objectives.
- Deterministic solution coverage for every new level.
- Human-readable puzzle design and walkthrough.
- No new simulation mechanic, engine refactor, assets dependency, or platform build-system change unless a genuine blocker is found.

### Non-goals
- Typed Echo recording format, level editor, controller support, localization, cloud saves, achievements.
- New mechanism types or timed/physics puzzles.
- Increasing the maximum number of Echo tracks beyond the existing limit.

## Design pillars
1. **Understandable before clever:** every level teaches its constraint in the board layout.
2. **Timeline is the puzzle:** Echoes hold space; the player remains responsible for live traversal and switches.
3. **One new mental burden per chapter:** combinations are introduced only after their individual affordances are established.
4. **No arbitrary precision:** puzzles are deterministic; solutions should not depend on timing a real-time window.
5. **Readable feedback:** active plates, open doors, switches and Echo states remain visually legible.

## Proposed chapter sequence

### Chapter 4 — RELAY
**Theme:** staging two Echoes in order; use the first to open a route to the second staging position.  
**Core challenge:** Echoes start from the same spawn and are rehearsed from the clean world. The board must allow both routes independently; no Echo route may require an earlier Echo to be present during rehearsal.

**Mechanism pattern:** two pressure plates linked to two barriers; one live-player route to the exit through the opened barriers.  
**Skill:** route planning and track order.  
**Target solution length:** 2 Echo tapes, 1 live route, about 20–30 commands total.  
**Design acceptance:** each tape is valid from the same initial state; both plates remain held after completion; the player route is blocked until both tapes are staged.

### Chapter 5 — CROSSFADE
**Theme:** separate the recording space from the live traversal space.  
**Core challenge:** one Echo holds a plate while the player must travel to a switch on the far side of a corridor, toggle a second door, then reach the exit. The player must avoid routing the Echo into a chokepoint that blocks their own movement.

**Mechanism pattern:** one plate gate, one switch gate, at least one corridor turn/offset to force route planning.  
**Skill:** spatial planning, not just straight-line recording.  
**Target solution length:** 1 Echo tape + 1 live route, about 18–25 commands.  
**Design acceptance:** both gate states are necessary; a plate-only route and a switch-only route each fail to reach the exit.

### Chapter 6 — FOURFOLD
**Theme:** coordinated persistent actors; campaign capstone.  
**Core challenge:** use three Echoes on three distinct pressure plates while the live player completes a fourth route. A fourth track remains available but is not required, avoiding a forced max-track grind.

**Mechanism pattern:** three linked plate/barrier pairs arranged as a branching path; one live-player interaction activates a final switch-operated barrier.  
**Skill:** sequence decomposition and route independence.  
**Target solution length:** 3 Echo tapes + 1 live route, about 28–40 commands.  
**Design acceptance:** each Echo is independently recordable from the clean start, plate occupancy persists, all three plate gates must be open, the final switch is required, and the exit is unreachable before all constraints are met.

## Layout constraints for implementation

- Use the existing LevelCatalog builder and TLE LevelData; no renderer-only puzzle state.
- Board bounds: initially target 18–22 columns and 11–15 rows; keep all required objects in visible gameplay bounds.
- Keep the spawn area clear and ensure rehearsal routes never collide with a closed mechanism that must be opened by another staged tape.
- Use simple orthogonal routes with explicit turn points. No decorative walls that create ambiguous/accidental alternate routes.
- Place trigger/goal after all required mechanisms, with a clear route and no collision overlap.
- Ensure linked mechanism references are valid and each gate has exactly the intended controlling mechanism.
- Verify all level starts, goals, actor/mechanism placements, and wall topology via ValidateLevel and InitializeLevel.

## Solution walkthroughs (must be authored and regression-tested)

For each level, commit:
- canonical Echo action tape(s) and tick sequence,
- live-player route after all staged Echoes are assembled,
- assertions that each required plate is active and its door open,
- assertions that each required switch is active and linked door open,
- assertion that the live player reaches and activates the exit,
- negative-state assertions before the last required mechanism is activated,
- campaign progression/unlock test.

The implementation must not claim a puzzle is “solved” based only on a walkthrough document. Tests must execute commands against World/EchoSystem.

## Playtest rubric

Score each chapter from 1–5:
- objective clarity on first read,
- discoverability of the recording affordance,
- satisfying realization of the solution,
- route readability,
- frustration/softlock risk.

Do not accept a chapter if any required route is only discoverable by brute-force recording, if the player can accidentally lock themselves out without a restart affordance, or if the hint reveals the full action tape immediately.

## C7 deliverables

1. Three runtime LevelDefinition additions (IDs 4–6).
2. Level-select and progression support for six chapters; remove hard-coded three-level assumptions where they exist.
3. Authored objective/hint text and board layouts.
4. Deterministic gameplay tests and campaign progression tests.
5. Updated GDD, README, gameplay guide, C6/C7 status and PR description.
6. A bounded validation pass: build + relevant CTest once; no repeated runs absent a failure.
7. Explicit record of unverified platform/human playtest gaps.

## Implementation order

1. Audit all campaign-size assumptions and profile unlock storage; ensure IDs and completed bitmask can represent six levels.
2. Implement levels 4–6 in LevelCatalog and test every full solution, including failed-state gates.
3. Update level-select presentation/navigation and progression to six chapters.
4. Update content docs and UX copy.
5. Run one build/test validation pass, fix only actual regressions, and close C7 implementation.

**Acceptance:** six levels are selectable/unlocked in order, all six authored puzzle solutions are deterministic and tested, save/profile compatibility is preserved, and the campaign can be completed from Chapter 1 through Chapter 6.
