# TRACELOOM — C9 Campaign Quality & Puzzle Progression

**Status:** implemented in source; compile/runtime validation pending  
**Branch:** `feature/chantier-9-campaign-quality`  
**Base:** C8 readability branch

## Objective
Move the six-chapter campaign from a sequence of mechanism demonstrations toward a deliberate learning curve. C9 changes authored level content and in-HUD hint text only; it does not change engine rules.

## Findings addressed
- HUD hints previously exposed literal directional command sequences, spoiling the puzzle before experimentation.
- Chapter 3's final switch was available in the starting area, allowing the final barrier to be toggled before the two plate-gate challenges.
- Chapter 6's final switch was beside the spawn and could be activated before the three Echo-gate sequence, weakening the capstone's intended dependency.

## Implemented
- Replaced all six explicit command-script hints with conceptual, non-spoiler guidance.
- Moved Chapter 3's final switch from the starting area to cell (16,9), after both plate-gated regions and before the final divider at y=10.
- Moved Chapter 6's final switch from the spawn area to cell (16,12), after the third plate gate at y=11 and before the final divider at y=13.
- Objectives continue to communicate the primary goal; hints encourage observation, sequencing and experimentation rather than prescribing exact commands.

## Campaign learning curve (design intent)
| Chapter | Skill taught / reinforced | Intended player insight |
|---|---|---|
| 1 FIRST THREAD | Record one Echo; persistent plate | A finished Echo can remain a spatial helper |
| 2 DUAL SIGNAL | Echo + switch | Not every gate uses the same mechanism |
| 3 CONVERGENCE | Two Echo-held gates + late switch | Divide the route into dependencies and stage tracks |
| 4 RELAY | Two plate gates across distinct route segments | A track must be designed for its own starting conditions |
| 5 CROSSFADE | Plate gate, middle-corridor switch, offset route | Record to solve access, then traverse and interact in the live timeline |
| 6 FOURFOLD | Three Echo gates + late final switch | Plan in phases; reserve live traversal for the final route |

This is a progression target, not a claim that all chapters have been independently playtested or balanced.

## Experience standards for future campaign content
- Teach a mechanic through a safe, readable first encounter before combining it.
- Avoid hints that provide full move-by-move solutions by default.
- Every mechanism should have visible state and a clear causal relationship to its gate.
- A level's intended dependency should be enforced by topology, not only by prose.
- Use one new cognitive burden at a time; avoid difficulty via arbitrary command counts.
- Avoid softlocks: every puzzle should be restartable and its intended tapes should be recordable from the defined spawn.
- Completion should be clearly signaled; the next chapter should feel like a reward, not a menu chore.
- No repeated QA loops: test once in a usable environment, record concrete failures, fix them, then run focused regression.

## C9 validation status
- Source change reviewed against catalog topology and intended dependency locations.
- **Not compiled, executed, or playtested.** The hosted environment limitation documented by C7/C8 remains.
- Next meaningful validation: run Chapters 3 and 6 in-game to confirm the relocated switches are reachable only after their plate-gate progression; then play the six-level campaign as a single progression pass and assess clue clarity and difficulty.
