# C15 — RESONANCE

## Intent
Chapter 9 combines three different responsibilities into one spatial puzzle: an Echo must hold a plate, a second Echo must replay an interaction to activate a relay switch, and the player must activate the final switch. It teaches orchestration rather than another isolated mechanism.

## Layout
- Grid 20 × 14; player start (2,2); goal (17,12).
- Divider y=4 with gate x=4. EchoPlate (3,3) controls Door (4,4).
- Divider y=8 with gate x=10. Echo-operated Switch (9,6) controls Door (10,8).
- Divider y=11 with gate x=16. Live Switch (15,10) controls Door (16,11).

## Intended Echo tapes
- Echo A: East, South. It finishes at (3,3) and holds the EchoPlate.
- Echo B: East ×2, South ×3, East ×5, South ×2, Interact. It crosses the first gate after Echo A activates it, finishes at (9,7), and interacts north with Switch (9,6).

## Player solution
- East ×2, South ×3 to cross gate 1 at x=4.
- East ×6, South ×4 to cross gate 2 at x=10.
- East ×4, South to (14,10), Interact east with live switch (15,10).
- East ×2, South ×2 through gate 3 at (16,11), East to the goal at (17,12).

## Profile persistence C15
Profile format v2 expands completed chapters from one byte to a 16-bit little-endian bitmask. Version-1 15-byte profiles are still accepted and mapped into the new structure; the next save writes v2 (16 bytes). CRC-32 is recalculated over the first 12 bytes of v2. This supports the current nine-chapter campaign and future chapters through 16 without another mask-width migration.

## Chapter select
Chapter-select cards now use a compact, responsive nine-entry layout to avoid overlapping the Back control or clipping the final chapter on common window sizes.
