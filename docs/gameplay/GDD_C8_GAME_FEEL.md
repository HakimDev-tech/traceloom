# TRACELOOM — C8: Puzzle Readability & Gameplay Feedback

**Status:** Implemented in source; build/runtime validation pending  
**Branch:** `feature/chantier-8-game-feel`  
**Base:** C7 campaign expansion

## Problem
The game exposes plate, door and switch visuals on the board, but players have to inspect each mechanism individually to understand overall puzzle state. This is especially cumbersome when several Echoes hold separate gates.

## Change
The gameplay sidebar now displays a live summary of mechanism state:
- `PLT active/total`: pressure plates currently active
- `DR open/total`: doors currently open
- `SW active/total`: switches currently active

The values are calculated directly from the World entities each frame. The HUD does not maintain a parallel state and cannot become stale independently from simulation.

The compact layout displays the summary and moves the Echo-state list below it, keeping both readable in the reduced panel.

## Scope
- No changes to simulation rules, persistence, recording, level data, or mechanism behavior.
- No new assets or external dependencies.
- Source-only implementation. Compilation and runtime verification have not been completed.

## Acceptance criteria
1. Counts match the actual world entities, including mechanisms with inactive state.
2. Counts update immediately after a simulation tick changes mechanism state.
3. Standard and compact layouts display the summary without colliding with the Echo list.
4. Existing game behavior remains unchanged apart from additional HUD information.

## Validation plan
One build/test pass when a usable environment is available; then a short in-game check on one plate/door puzzle and one switch puzzle. No repeated runs without a concrete failure.
