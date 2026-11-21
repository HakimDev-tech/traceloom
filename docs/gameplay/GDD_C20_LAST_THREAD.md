# C20 — LAST THREAD (Campaign Finale)

## Intent
The final chapter consolidates three learned skills in a strict sequence: an Echo activates a switch, a second Echo holds an Echo-only relay beyond the first crossing, and the player opens the final gate. It introduces no new rules.

## Layout
- Grid 20 × 15; start (2,2), exit (18,13).
- Divider y=4, gate x=5: Echo-operated Switch (5,3) opens Door (5,4).
- Divider y=8, gate x=11: EchoPlate (10,7) opens Door (11,8).
- Divider y=11, gate x=16: player Switch (16,10) opens Door (16,11).

## Intended solution
1. Echo A: East ×2, South, Interact east (4,3) to activate switch (5,3).
2. Echo B: East ×3, South ×3, East ×5, South ×2; it crosses gate one and holds EchoPlate (10,7).
3. Player: East ×3, South ×3, East ×6, South ×4, East ×4, South, Interact east, East, South, East ×2, South ×2 to exit.

## Acceptance
- Catalog has 12 valid levels.
- Echo A opens gate one, while gate two and three remain closed.
- Echo B can reach and hold the relay only after gate one opens; gate two opens, gate three remains closed.
- Player interaction opens gate three and route reaches the goal.
- Existing Chapter Select/Win flow recognizes chapter 12 as campaign completion.

## Validation status
Level topology and action sequence reviewed statically. Compilation, tests, runtime, visual playtesting and accessibility review are not executed. CI runner issue remains unresolved.
