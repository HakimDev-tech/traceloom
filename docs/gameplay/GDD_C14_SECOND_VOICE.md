# C14 — SECOND VOICE

## Design
Chapter 8 introduces a recorded Echo operating a switch. The player must create a tape that reaches a switch and interacts facing it, opening the first gate. The player then traverses that route and operates a second switch to reach the exit.

## Layout
- Grid: 18 × 12; start (2,2), exit (15,10).
- First divider y=5, gate x=6; switch (5,2) controls door (6,5).
- Second divider y=8, gate x=12; live switch (11,6) controls door (12,8).

## Intended solution
1. Record East ×3, South, Interact. The Echo's nearest-target selection picks the adjacent switch north of its final cell. Echo reaches (5,3) and uses its Interact action; automatic target selection chooses the adjacent switch at (5,2).
2. Player crosses the first gate and approaches the second switch from the west.
3. Interact East, cross the second gate, and reach the exit.

## Learning objective
This chapter distinguishes Echo movement replay from Echo interaction. It also requires the player to keep the Echo-operated switch active while completing a separate live interaction.

## Compatibility
No new mechanic, enum, save schema, control, dependency, or asset. Profile validation accepts eight chapters and eight completion bits while preserving the existing byte layout/version.
