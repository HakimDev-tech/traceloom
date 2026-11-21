# C14 — SECOND VOICE

## Design
Chapter 8 introduces a recorded Echo operating a switch. The player records an Echo that reaches a switch and uses Interact, opening the first gate. The player then traverses that route and operates a second switch to reach the exit.

## Layout
- Grid: 18 × 12; start (2,2), exit (15,10).
- First divider y=5, gate x=6; switch (5,2) controls door (6,5).
- Second divider y=8, gate x=12; live switch (11,6) controls door (12,8).

## Intended solution
1. Record East ×3, South, Interact. Echo ends at (5,3); nearest-target interaction activates the switch at (5,2).
2. Player crosses the first gate, walks to (10,6), and interacts east with the live switch at (11,6).
3. Cross the second gate at x=12 and reach the exit at (15,10).

## Learning objective
This chapter distinguishes Echo movement replay from Echo interaction. The Echo-operated switch remains active while the player completes a separate live interaction.

## Compatibility
No new mechanic, enum, save schema, control, dependency, or asset. Profile validation accepts eight chapters and eight completion bits while preserving the existing byte layout/version.
