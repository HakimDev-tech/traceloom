# TRACELOOM — C10 Premium Game Feel & Feedback

**Status:** implemented in source; compile/runtime validation pending  
**Branch:** `feature/chantier-10-premium-game-feel`

## Experience goal
Improve moment-to-moment readability and the emotional reward of completion without adding simulation complexity or asset dependencies. Feedback should be subtle, coherent, and reinforce the player's understanding of state.

## Implemented
### Board feedback
- Goal/trigger tiles now use a slow breathing outline beacon to draw the eye toward the destination without flashing aggressively.
- Activated switches use a cyan pulse outline; inactive switches remain gold and visually quieter.
- Existing active pressure plate and Echo pulses are retained, creating a consistent feedback language: cyan means active/synchronized, gold means objective/interaction, red means blocked/closed.

### Chapter completion
- Victory screen now shows chapter index / campaign length.
- Completion progress bar reflects the persistent completed-chapter mask.
- Next chapter name is displayed when unlocked.
- Final chapter displays a campaign-complete label rather than a next chapter.
- Existing sound, haptic, replay, next-level and level-select actions are retained.

## Design principles
- Animation should communicate state, not distract from solving.
- Pulse frequencies are slow enough to avoid aggressive flashing.
- Visual state must remain understandable with high contrast enabled.
- Completion screen should acknowledge progress and orient the player toward the next step.
- Avoid adding UI clutter or forced delays between levels.

## Scope exclusions
No external assets, shader, new dependencies, simulation behavior, save-format changes, localization, or new input actions.

## Validation status
Source reviewed after edits. **No compile, runtime, screenshot, accessibility, or mobile validation performed.** In particular, victory-screen layout needs a run at compact and normal window heights, and high-contrast mode should be checked.
