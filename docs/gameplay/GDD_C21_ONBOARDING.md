# C21 — Onboarding & Tutorial

## Goals
Teach the core loop before players encounter the campaign's increasingly layered puzzles, without adding a forced interruption or new gameplay mechanic.

## Entry point
- Add **HOW TO PLAY** to the main menu, directly below Continue.
- Tutorial is optional, replayable, and never auto-opens.
- Page navigation supports keyboard, pointer, and mobile touch through the existing UI event routing.

## Five short lessons
1. **Reach the Exit:** explain objective, walls, doors and the level objective.
2. **Record a Path:** R begins and ends a recording; the Echo replays its commands from its recorded spawn.
3. **Echoes Remain:** completed Echoes persist at their final tile and can hold pressure plates or Echo-only plates.
4. **Switches & Doors:** stand adjacent to a switch and interact; Echoes may interact; mechanisms control linked doors.
5. **Plan in Layers:** short tracks, multiple recordings (up to four), player route, restart.

## Controls explained
- Move: WASD / arrow keys.
- Interact: E / Space / F.
- Record/finish track: R.
- Pause: Escape / P.
- Restart prompt: X.
- Tutorial: Left/Right, A/D, Enter/Space; Escape returns to menu. Touch users can use the on-screen Previous/Next/Menu buttons.

## Acceptance criteria
- Main menu exposes six entries and How to Play opens tutorial page 1.
- Tutorial navigation does not change save/progression or create gameplay state.
- Previous/Next and Menu hitboxes align with rendered controls.
- At final page, Next is labeled Finish and returns to main menu.
- Keyboard navigation works; pointer/touch buttons use existing click/touch routing.
- Menu fits compact and standard viewports; content wraps and navigation remains visible.

## Validation
Source-level review only. No C++ compilation, tests, runtime, device, or human usability testing executed. CI runner incident is unresolved.
