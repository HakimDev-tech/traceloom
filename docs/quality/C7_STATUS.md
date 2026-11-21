# C7 — Campaign Expansion Status

**Branch:** `feature/chantier-7-campaign-expansion`  
**Base:** C6 integration branch at `7093906dc0d95f7c20aef308bf3be4d7f591a339`  
**Status:** implementation in progress; validation unavailable/unperformed

## Implemented on this branch

- Profile validation now accepts six unlocked chapters, last-level indices 0–5 and completed mask 0–63. Binary profile layout and version remain unchanged, preserving existing 3-chapter profiles.
- Chapter-select navigation and hit-testing derive chapter count from `Campaign()`; Back uses the campaign-size sentinel.
- Chapter-select spacing/card heights updated for six entries on compact and standard layouts.
- Runtime catalog now includes:
  - **4 — RELAY:** plate-held horizontal gate followed by plate-held vertical gate.
  - **5 — CROSSFADE:** plate gate, middle-corridor live switch and second gate.
  - **6 — FOURFOLD:** three Echo-held gates in sequence plus a final switch-operated gate.
- Added catalog validation expectation for six levels and deterministic solution tests for levels 4–6, including mechanism states and exit activation.
- README and C7 game-design document updated.
- A source-level review caught and corrected the FOURFOLD test route: it now crosses the final divider through the gate at x=17, reaches row 14, then enters the trigger. The compact chapter-select footer hint is hidden to avoid overlapping the Back button at short viewport heights. Both changes remain uncompiled/unexecuted.

## Important validation statement

No build or CTest execution was performed on this branch. Existing hosted CI has repeatedly failed before job steps/logs become available, and the sandbox/local dependency path is not usable. Source changes and authored tests are therefore **not yet verified by compilation or execution**.

## Known implementation risks to validate once a usable build exists

1. Check `ValidateLevel` and initialization for all new wall/door/plate links.
2. Run the deterministic solutions for levels 4, 5 and 6. If any route/action fails, fix the actual layout or test sequence, not the assertion.
3. Confirm level select fits and hitboxes do not overlap at 400px, 480px, 600px, 700px and 780px viewport heights.
4. Verify old profile files load and Chapter 4–6 unlock/completion values persist.
5. Check the new chapter cards, hints and objectives are readable on both desktop and compact mobile layout.
6. Human playtest puzzle clarity and softlock risks; these are not covered by deterministic solution tests.

## Acceptance checklist

- [x] Campaign catalog expanded to six definitions.
- [x] Profile field validation range expanded while preserving format.
- [x] Level-select count/hit-testing/back action campaign-size driven.
- [x] Deterministic solution tests authored for Chapters 4–6.
- [ ] C++ build succeeds.
- [ ] Registered CTest suite passes.
- [ ] Platform/runtime validation.
- [ ] Human playtest and puzzle-balance review.
- [ ] Review PR and merge only after user authorization.
