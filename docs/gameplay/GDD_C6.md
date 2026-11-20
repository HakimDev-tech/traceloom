# TRACELOOM — Game Design Document (C6)

**Version:** 0.1 — integration build  
**Genre:** deterministic grid-based temporal puzzle  
**Target:** Windows desktop and Android arm64. Android build/emulator validation is automated; physical-device and store-release validation remain pending.

## Product promise
TRACELOOM asks players to solve spatial puzzles by recording a path and letting that path become an Echo. Completed Echoes remain at their final cell, so they can hold pressure plates, keep mechanisms active, and cooperate with the live player.

## Core loop
1. Inspect the board, mechanisms, and exit.
2. Press **R** to record a track; move and interact during the rehearsal.
3. Press **R** again to finalize. The world resets to tick zero and all recorded tracks replay from their recorded starting cell.
4. Use the live player to perform a different route or interaction while Echoes replay.
5. Reach the exit tile to complete the level.
6. Add another track if needed (up to four), or restart and experiment.

Tracks are recorded from a clean level simulation and replay concurrently. This is a deliberate track-staging workflow: each track starts from the same initial world/tick, and the player is reset to the start when tracks are assembled.

## Rules
- Movement is orthogonal, one cell per accepted command.
- Movement is queued for the next deterministic TLE tick; wall-clock time only schedules presentation ticks.
- Interact (E, F, or Space) targets the nearest interactable mechanism within range, using TLE's deterministic distance/EntityId ordering.
- Doors block movement while closed.
- Switches toggle their linked door state.
- Pressure plates activate when an enabled actor occupies their cell. Completed Echoes are stationary and remain enabled; stopped Echoes are disabled.
- Exit triggers activate on actor occupancy. The live player must reach the goal.
- A track can contain movement and untargeted interaction actions. TLE TLER v1 retains its existing action encoding.
- Four tracks maximum.

## Controls
| Action | Windows keyboard |
|---|---|
| Move | WASD or arrow keys |
| Interact | E, F, or Space |
| Record / finalize track | R |
| Pause | Esc or P |
| Restart level | X |
| Fullscreen | F11 |
| Confirm destructive pause actions | Select CONFIRM / CANCEL |
| Android | On-screen directional pad, INTERACT, RECORD, PAUSE |
| Menu navigation | Arrow keys/W/S, Enter/Space |
| Volume | Options, left/right or +/- |
| High contrast | Options, C |

## Campaign
### 1 — First Thread
A pressure plate opens a single barrier. Record an Echo moving onto the plate and leave it there; then cross the barrier with the live player.

### 2 — Dual Signal
An Echo holds a pressure-plate gate. The live player toggles a separate switch-operated gate, then traverses the two openings.

### 3 — Convergence
Two pressure plates hold two separate barriers using independently recorded Echoes. The live player activates a third switch-operated gate, then crosses three connected regions. The two Echo routes are recorded from the clean starting world and replay together, making track staging, spatial planning, and multi-step coordination essential.

Campaign completion unlocks the next level and is stored in the profile. The profile and TLES gameplay save are separate files.

## UX flow
Main menu → Continue / Level Select / Options / Credits → Gameplay HUD → Pause → Resume / Confirm Restart / Save / Confirm Load / Options / Confirm Main Menu → Victory → Next / Replay / Level Select.

The HUD shows chapter, objective, track count, recording status, controls, Echo states, current tick, and temporary status messages.

## Art direction
Original procedural SDL vector/primitive art: deep slate board, alternating floor cells, inset wall texture, gold live-player marker, cyan Echo, mint active mechanisms, amber switches, red closed doors, and a warm exit. A compact 5×7 bitmap typeface is used for UI. No third-party image assets are included.

## Audio
The frontend synthesizes original procedural motifs for menu, gameplay, pause and victory themes, alongside a low-volume ambient bed and short UI/action cues. Master volume is configurable. These are generated in real time; there are no recorded music assets or separate audio buses.

## Persistence
- profile.bin: unlock state, last chapter, completed bitmask, volume, fullscreen, contrast; version byte and CRC32; atomically replaced.
- gameplay-level-N.tles: per-level TLE world snapshot and Echo snapshots, using the existing bounded, versioned TLES codec and atomic save path.
- Continue attempts to restore the last gameplay save. A new level clears the active gameplay state but preserves campaign progress.

## Success criteria for this integration build
- Three LevelData definitions validate and initialize.
- Record/finalize/replay works through the actual frontend.
- Completed Echo pressure-plate occupancy is stable across ticks.
- Each chapter can be traversed with the described mechanism sequence.
- Menu, pause, options, save/load, progression and victory paths are implemented.
- Desktop CI builds and headless campaign/Echo tests pass.

## Known scope limits
- Android APK is built in CI; an emulator smoke test is configured, but no physical Android device or Windows clean-machine installation has been tested.
- No authored soundtrack; audio is synthesized.
- No controller support, key remapping, level editor, localization, cloud saves, analytics, or achievements.
- Current campaign is three compact handcrafted puzzles; difficulty and UX require human playtesting.
- Android release APK is not signed with a release keystore.
- Echo recording remains the existing TLER v1 ValueDelta action adapter; a typed gameplay tape format is not part of this change.
