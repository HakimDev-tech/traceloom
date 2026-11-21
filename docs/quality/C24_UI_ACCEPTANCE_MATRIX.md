# C24 — UI Acceptance Matrix

Run after CI/build recovery, on a real executable.

| Screen / flow | Desktop 1200×780 | Compact 800×600 | Narrow 390×844 | Android landscape | Keyboard | Pointer | Touch |
|---|---|---|---|---|---|---|
| Main menu | layout, focus, buttons | vertical bounds | button width / clipping | safe-area | all actions | every target | every target |
| Chapter Select | all 12 entries | scroll + Back | cards/status legibility | scroll | select + Back | exact hitboxes | scroll/tap |
| Tutorial | page body/buttons | text/button separation | readable + no overlap | portrait/landscape | prev/next/escape | buttons | buttons |
| Options | values not colliding | footer visible | values/labels fit | safe areas | toggle/volume | rows | rows |
| Gameplay | board + sidebar | board/HUD fit | no negative panel or clipped board | HUD + controls | movement/record/interact/pause | n/a | controls non-overlapping |
| Pause | six actions visible | all actions visible | modal/buttons fit | safe-area | navigation/escape | buttons | buttons |
| Confirm | title/actions fit | cancel/confirm fit | button gap | finger targets | cancel/confirm | exact hitboxes | exact hitboxes |
| Victory | progress/actions | content/action spacing | no clipping | safe-area | next/replay/select | buttons | buttons |

## Required assertions
- Visible focus/selection always matches the action that Enter/Space activates.
- Every clickable/tappable visual target's hitbox matches the rendered target.
- No text or buttons overlap at supported viewport sizes.
- Chapter Select selected item remains visible while scrolling; Back remains reachable.
- Touch targets do not overlap and are comfortably tappable.
- Focus loss/minimize pauses and never silently advances ticks.
- High-contrast mode maintains distinct interactive states and readable status.
- Layout changes do not alter deterministic simulation behavior.
- Capture screenshots of each screen at each viewport; record actual SDL logical size and device density.

## Exit criteria
Do not mark UI/UX complete until at least the Desktop, Compact and Android device/emulator columns are run, defects fixed, screenshots reviewed, and regression tests/build pass. CI runner issue currently prevents reliable automated confirmation.
