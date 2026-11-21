# C25 — Responsive Gameplay Layout

## Implementation
- Gameplay layout now enters compact mode when the viewport is under 960 px wide OR under 640 px high.
- Compact HUD is a full-width strip below the game header; it contains chapter/title, objective, hint/message and mechanism summary. It avoids rendering the wide sidebar outside the viewport.
- Board cell size is calculated from both the usable width and height, capped at 42 px and floored at 6 px to avoid negative interior drawing dimensions; compact mode centers the board within the available area. Extremely small windows may still require clipping or a minimum-size policy.
- Compact board positioning reserves space at the bottom for Android touch controls (116 px in portrait/normal height, 88 px in very short landscape); desktop reserves a small margin.
- Android touch-control layout uses the same compact breakpoint for rendering and finger hit-testing (width OR height).
- Wide layout retains the sidebar, but board size is now fit against available width/height rather than relying on a fixed cell minimum that could force overflow.

## Constraints
- Simulation, command scheduling, tick cadence, recording, Echo behavior, save/profile formats and level geometry are unchanged.
- Compact HUD prioritizes objective and transient feedback; hint/message line includes the Echo track count and is intentionally single-line, so long text may be truncated.

## Validation
- Source diff and geometry logic reviewed.
- No C++ build, unit tests, SDL screenshots, window-resize testing or Android device/emulator validation yet.
- CI status not confirmed; repository CI runner/logging issue persists.

## Manual review required
Test 1200×780, 960×640 boundary, 800×600, 390×844 portrait, 844×390 landscape, and Android touch targets. Verify board not clipped, HUD readable, no control overlap and board cell remains visually legible.
