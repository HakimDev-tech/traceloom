# TRACELOOM — Game Design Document (C6)

**Version:** 0.2 — integration build  
**Genre:** deterministic grid-based temporal puzzle  
**Target:** Windows desktop and Android arm64. Windows packaging is CI-tested; Android build/emulator and physical-device validation remain pending.

## Product promise
TRACELOOM asks players to solve spatial puzzles by recording a path and letting that path become an Echo. Completed Echoes remain at their final cell, so they can hold pressure plates, keep mechanisms active, and cooperate with the live player.

## Core loop
1. Inspect the board, mechanisms and exit.
2. Press **R** to record a track; move and interact during rehearsal.
3. Press **R** again to finalize. The world resets to tick zero and recorded tracks replay from their recorded starting cell.
4. Use the live player to perform a different route or interaction while Echoes replay.
5. Reach the exit tile to complete the level.
6. Add another track if needed (up to four), or restart and experiment.

Tracks are recorded from a clean level simulation and replay concurrently. Each track starts from the same initial world/tick; the live player is reset to the start when tracks are assembled.

## Rules
- Movement is orthogonal, one cell per accepted command.
- Movement is queued for the next deterministic TLE tick; wall-clock time only schedules presentation ticks.
- Interact (E, F, or Space) targets the nearest interactable mechanism within range, using deterministic distance/EntityId ordering.
- Doors block movement while closed.
- Switches toggle linked door state.
- Pressure plates activate when an enabled actor occupies their cell. Completed Echoes remain enabled and stationary; stopped Echoes are disabled.
- Exit triggers activate on actor occupancy; the live player must reach the goal.
- A track contains movement and untargeted interaction actions. TLE TLER v1 retains its existing action encoding.
- Four tracks maximum.
- Rejected movement/interaction commands display temporary feedback. Echoes and active plates pulse visually; these effects are presentation-only.

## Controls
| Action | Windows keyboard |
|---|---|
| Move | WASD or arrow keys |
| Interact | E, F, or Space |
| Record / finalize track | R |
| Pause | Esc or P |
| Restart level | X |
| Fullscreen | F11 |
| Menu navigation | Arrow keys/W/S, Enter/Space |
| Volume | Options, left/right or +/- |
| High contrast | Options, C |

Android uses an on-screen directional pad, INTERACT, RECORD and PAUSE controls. Menu touch buttons include BACK where needed. Haptics provide short feedback for input, recording, blocked actions and victory; physical-device behavior remains unverified.

## Campaign
### 1 — First Thread
A pressure plate opens a single barrier. Record an Echo moving onto the plate and leave it there; then cross the barrier with the live player.

### 2 — Dual Signal
An Echo holds a pressure-plate gate. The live player toggles a separate switch-operated gate, then traverses the two openings.

### 3 — Convergence
Two pressure plates hold two separate barriers using independently recorded Echoes. The live player activates a third switch-operated gate, then crosses three connected regions. The two Echo routes are recorded from the clean starting world and replay together, making track staging, spatial planning and multi-step coordination essential.

Campaign completion unlocks the next level and is stored in the profile. The profile and TLES gameplay save are separate files.

## UX flow
Main menu → Continue / Level Select / Options / Credits → Gameplay HUD → Pause → Resume / Confirm Restart / Save / Confirm Load / Options / Confirm Main Menu → Victory → Next / Replay / Level Select.

The HUD shows chapter, objective, track count, recording status, controls, Echo states, current tick and temporary status messages. UI navigation is available through keyboard and touch; destructive actions require confirmation.

## Art direction
Original procedural SDL primitive art: deep slate board, alternating floor cells, inset wall texture, gold live-player marker, cyan Echo, mint active mechanisms, amber switches, red closed doors and a warm exit. A compact 5×7 bitmap typeface is used for UI. No third-party image assets are included.

## Audio
Original procedural motifs for menu, gameplay, pause and victory themes are mixed with a quiet ambient bed and short UI/action cues. Master volume is configurable. There are no recorded music assets or separate audio buses.

## Persistence
- `profile.bin`: unlock state, last chapter, completed bitmask, volume, fullscreen, contrast; version byte and CRC32; atomically replaced.
- `gameplay-level-N.tles`: per-level TLE world snapshot and Echo snapshots, using the existing bounded, versioned TLES codec and atomic save path.
- Saving is unavailable during an active recording rehearsal; the unfinished recorder is transient and is not part of TLES.
- Continue attempts to restore the last gameplay save. Starting a level clears active gameplay state but preserves campaign progress.

## Success criteria for this integration build
- Three LevelData definitions validate and initialize.
- Record/finalize/replay works through the frontend.
- Completed Echo pressure-plate occupancy is stable.
- Each chapter has a deterministic tested solution.
- Menu, pause, options, save/load, progression and victory paths are implemented.
- Windows Debug/Release CI and packaged launch smoke pass.
- Android is built and touch-playtested in CI (pending).

## Known scope limits
- Latest Android compile/emulator smoke is not yet verified; physical Android and haptic testing are unavailable.
- No authored soundtrack; audio is synthesized.
- No controller support, key remapping, level editor, localization, cloud saves, analytics or achievements.
- Three compact handcrafted puzzles; difficulty and UX require human playtesting.
- Android release APK is not signed with a release keystore.
- Echo recording remains the existing TLER v1 ValueDelta action adapter; a typed gameplay tape format is not part of this change.
