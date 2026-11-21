# C11 Status — UI/UX Polish

## Implemented
- Chapter Select cards expose explicit progress labels (CLEARED / AVAILABLE / LOCKED).
- Objective text width reserves space for the progress label.
- Victory action highlight follows the selected index instead of highlighting all actions with a shared selection value.

## Review
- Changes are limited to two rendering expressions in `game/src/GameApplication.cpp`.
- Status derives from existing `unlocked` and `completedMask` profile fields.
- Source-only review.

## Not validated
- Not compiled.
- No unit tests or runtime checks executed.
- Compact/resizable layouts, pointer hit-testing, contrast, and Victory keyboard navigation still require in-game verification.
