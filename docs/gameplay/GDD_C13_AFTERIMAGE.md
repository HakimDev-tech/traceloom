# C13 — AFTERIMAGE

## Role in the campaign
A seventh chapter / post-campaign challenge that combines two Echo-only plates with a live switch. The challenge emphasizes simultaneous timing and route planning, not introducing a new control.

## Layout
- Grid: 20 × 16; player start (2,2); exit (18,14).
- Horizontal divider at y=5 with gate x=5. Its Echo-only plate is at (4,3).
- Vertical divider x=9, y=6..10, with gate at y=8. Its Echo-only plate is at (8,3).
- Final divider y=11 with gate x=17. Switch at (16,10) controls that door.

## Intended solution
1. Record Echo A: East, East, South; it holds plate (4,3).
2. Record Echo B: six East moves, South; it holds plate (8,3).
3. With both doors open, cross the first divider at x=5 and the vertical gate at x=9,y=8.
4. Reach switch at (16,10), interact east to open the final gate, then cross at x=17 and reach the exit.

## Design goals
- Echo-only plates must be demonstrated in two different spatial gates.
- Both Echoes remain on their plates while the player traverses the rest of the level.
- The switch and final gate are on the far side of both Echo gates.
- No new mechanics, assets, or save-format changes.

## Validation
A deterministic campaign test asserts both Echo plates and their doors are held, the final switch opens its door, and the player reaches the exit. Build/test/playtest status is recorded separately.
