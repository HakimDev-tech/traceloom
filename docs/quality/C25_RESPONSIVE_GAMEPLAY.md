# C25 — Responsive Gameplay Layout

## Implementation
- Gameplay layout now enters compact mode when the viewport is under 960 px wide OR under 640 px high.
- Compact HUD is a full-width strip below the game header; it contains chapter/title, objective, hint/message and mechanism summary. It avoids rendering the wide sidebar outside the viewport.
- Board cell size is calculated from both the usable width and height; compact mode centers the board within the available area.
- Compact board positioning reserves space at the bottom for Android touch controls; desktop reserves a small margin.
- Android touch-control layout uses the same compact breakpoint for rendering and finger hit-testing (width OR height).
- Wide layout retains the sidebar, but board size is now fit against available width/height rather than relying on a fixed cell minimum that could force overflow.

## Constraints
- Simulation, command scheduling, tick cadence, recording, Echo behavior, save/profile formats and level geometry are unchanged.
- Compact HUD prioritizes objective and transient feedback; hints are intentionally single-line and may be truncated by the text wrapper.
- The compact HUD omits the detailed Echo track list; players can still see track count indirectly? **Note:** the compact HUD currently shows mechanism summary and recording indicator, but not a track count. Consider adding it if space permits after runtime review.

## Validation
- Source diff and geometry logic reviewed.
- No C++ build, unit tests, SDL screenshots, window-resize testing or Android device/emulator validation yet.
- CI status not confirmed; repository CI runner/logging issue persists.

## Manual review required
Test 1200×780, 960×640 boundary, 800×600, 390×844 portrait, 844×390 landscape, and Android touch targets. Verify board not clipped, HUD readable, no control overlap and board cell remains visually legible.
