# C21 Status — Onboarding & Tutorial

## Implemented
- Main-menu entry **HOW TO PLAY**.
- Five-page optional, replayable tutorial: goal, recording, persistent Echoes, switches/doors, layered planning.
- Keyboard navigation and existing pointer/touch click routing; Previous, Next/Finish, and Menu buttons.
- No auto-launch, save-format, campaign, or simulation changes.
- Updated main menu selection/hit handling from five to six items.

## Static review
- Tutorial remains an independent UI screen.
- Menu actions and page transitions checked in source.
- Button hit regions are aligned to the three tutorial controls.
- Compact panel and responsive text wrapping are used.

## Validation
Build/tests/runtime and manual usability testing are not executed. CI remains untrustworthy: completed failures expose no step metadata/logs; root cause not identified.
