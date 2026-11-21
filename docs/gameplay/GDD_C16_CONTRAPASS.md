# C16 — CONTRAPASS

## Objective
Chapter 10 teaches sequential cooperation, not simultaneous setup: Echo A operates a switch that unlocks the first crossing; Echo B travels through that newly opened route and holds an Echo-only plate; the player then operates the final switch.

## Layout
- Grid 20 × 14, start (2,2), exit (17,12).
- Divider y=4, gate x=5: Echo switch (5,3) opens Door (5,4).
- Divider y=8, gate x=11: EchoPlate (10,7) opens Door (11,8).
- Divider y=11, gate x=16: player switch (15,10) opens Door (16,11).

## Solution sequence
1. Echo A: East ×2, South, Interact east (tick 4). It activates the first switch.
2. Echo B: East ×3, South ×3, East ×5, South ×2. It passes the first gate and holds the second plate at (10,7).
3. Player: East ×3, South ×2, East ×6, South ×4, East ×4, South to (15,9), Interact south, East, South ×2, East, South to the exit.

The first Echo's switch is persistent (toggle); Echo B remains on its Echo-only plate after completion.

## Validation
- Level catalog and deterministic test added.
- Route geometry independently checked.
- Compile, test execution, runtime and visual playtest remain unverified due the CI/local network limitation.
