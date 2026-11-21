# C9 — Campaign Quality Status

**Branch:** `feature/chantier-9-campaign-quality`  
**Status:** authored source change; validation pending

## Completed
- Six HUD hints converted from exact command scripts to non-spoiler conceptual clues.
- Chapter 3 switch moved to (16,9), in the region reached after its two plate-controlled dividers.
- Chapter 6 final switch moved to (16,12), in the region reached after its three plate-controlled dividers.
- Campaign learning curve and future level-design acceptance standards documented.

## Review notes
The topology suggests that these relocated switches now enforce the intended sequence. This is source-level reasoning only; path reachability and in-game feel are not verified.

## Validation
No build, automated test, or runtime execution was performed. Do not describe C9 as tested or playable on this branch.

## Next validation pass (bounded)
1. Confirm chapter 3: both plate gates must be opened before the player can reach the final switch; switch then opens final door.
2. Confirm chapter 6: three plate gates must be traversed before final switch; switch opens last gate.
3. One full campaign playthrough focused on difficulty curve, hint usefulness, and any softlock or unclear feedback.
4. Record issues, fix concrete defects, and run one targeted recheck.
