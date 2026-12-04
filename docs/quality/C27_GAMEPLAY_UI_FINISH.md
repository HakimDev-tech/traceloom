# C27 — Gameplay, Frontend & Campaign Finish

## Scope

Stabilize the player-facing game after the first Windows distribution test. This chantier addresses reproducible source defects and improves the authored campaign without changing the deterministic simulation model or save format.

## Implemented in source

### Echo timeline and campaign

- Echo spawning rebases a recording's tick range onto the receiving world's current tick. Relative action timing is preserved, allowing recordings created at different simulation offsets to replay on one canonical level timeline.
- Added a regression test for a recording that begins after tick zero.
- Re-authored Chapter 8 — SECOND VOICE as a three-gate sequence:
  1. Echo 1 activates the entry switch.
  2. Echo 2 crosses the first gate and activates the relay switch.
  3. The live player activates the final switch and reaches the exit.
- Added a campaign test that runs both Echo tapes and the live-player route through the actual world simulation.

### Keyboard and options UX

- Confirmation dialog after X now supports Left/Right and A/D focus movement between Cancel and Confirm.
- Language and resolution are opened as dropdown selectors; Up/Down and Left/Right move through entries, Enter confirms, Escape closes.
- Display mode remains a three-state setting and exposes separately clickable previous/next arrows.
- Gameplay HUD removes raw tick/action counters; it shows Echo track count, playing/holding states, and a recording action count only while recording.
- Gameplay controls are shown as individual keycaps with matching bindings: W, A, S, D, E, R, X and ESC.
- Recording status displays the number of recorded actions and a clear start/finalization message.
- Victory-screen compact text spacing is adjusted to avoid overlap.
- Door and Echo-plate glyphs use measured font metrics for centering; Arabic line height now uses the selected Arabic font metrics.

## Campaign pacing intent

Chapter 8 now introduces a sequential two-Echo relay with a final live-player action. It follows Chapter 7's simultaneous Echo-only plate challenge by adding a different planning burden: the second recording must traverse a gate that the first recording has opened. Chapter 9 then introduces the Echo-only plate plus Echo-operated switch combination.

Chapter 12 (LAST THREAD) is now a four-gate capstone that chains three Echoes in order: entry switch, Echo-only relay plate, far switch, then the live player's final switch. This replaces the previous two-Echo, three-gate pattern and gives the finale a distinct dependency chain.

These are source-authored progression targets, not measured difficulty claims. Chapters 9–11 still require a blind playtest for pacing, route clarity and repetition; Chapter 12 also requires a full first-time solve test.

## Known validation limits

- No local C++ build or CTest run has been performed by the assistant.
- The GitHub Quality follow-up and Build and test workflows are failing before runner assignment; the failed jobs report no runner and zero executed steps. This is an infrastructure/runner failure, not evidence of a source compilation failure.
- The brief black interval during fullscreen/resolution changes has not been attributed conclusively to application rendering versus the Windows display-mode transition. It requires a repeatable Windows capture before changing the display transaction path.
- The first Echo's apparent delayed visibility needs a focused runtime reproduction after the new build. The simulation advances at fixed ticks even without player input; the UI now exposes recording action count and Echo track count to make the state observable.

## Windows acceptance checklist

1. Open the X confirmation dialog. Verify Left/Right and A/D move focus; Enter activates the highlighted action.
2. Open Options. Verify language and resolution open dropdowns; select with keyboard and pointer. Verify display mode arrows move both directions.
3. Test windowed, borderless and exclusive fullscreen at several listed resolutions. Record whether the black interval persists and its duration.
4. Test Arabic: menu labels, objectives, hints, settings and victory screen. Check shaping, right alignment and vertical centering.
5. Record a short route. Confirm the REC action counter increments, pressing R finalizes, and the Echo appears and replays without repeating the route manually.
6. Complete Chapter 7, then Chapter 8. Verify the first Echo opens the entry switch, the second Echo reaches and toggles the relay, and the live player can open the final gate.
7. Test the HUD at 1200×780, 800×600 and a narrow window. Confirm no overlap, clipping or debug-only tick display.
8. Blind-play Chapters 9–11 and record solve time, retries, hint usefulness and any perceived difficulty regression. For Chapter 12, verify the three-Echo chain in order before testing the live final switch.

No merge or release approval is implied by this document.
