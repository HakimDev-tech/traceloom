# C19 — PARALLAX

## Goal
Chapter 11 tests sequential cooperation over three crossings, combining a standard pressure plate, an Echo-only plate, and a live player switch.

## Geometry
- Grid 20 × 16; start (2,2); exit (18,14).
- Divider y=5, gate x=5; PressurePlate (4,3) opens Door (5,5).
- Divider y=9, gate x=12; EchoPlate (11,7) opens Door (12,9).
- Divider y=12, gate x=16; Switch (16,11) opens Door (16,12).

## Intended recording sequence
1. Echo A: East ×2, South — remains on the first plate.
2. Echo B: East ×3, South ×4, East ×6, South — crosses gate one and holds the Echo-only relay.
3. Player: East ×3, South ×4, East ×7, South ×4, East ×4, Interact south, South ×3, East ×2, South — opens the final switch gate and reaches the exit.

## Acceptance criteria
- All three gates remain closed until their controlling mechanism is active.
- Echo A opens only gate one; Echo B can reach and hold relay two after gate one is held.
- The player cannot activate the Echo-only relay; the final switch remains player-operated.
- The exit is reachable only after the final gate opens.
- Campaign catalog has eleven valid levels and all definitions initialize.
- Chapter Select uses the same responsive dimensions for drawing and touch/click hit regions; on short viewports, selection scrolls the visible chapter window while keeping Back separate.

## Validation status
Source/test implementation and route geometry reviewed. C++ build, GoogleTest/CTest, runtime and playtesting remain unexecuted because CI runners are currently not returning job steps or logs.
