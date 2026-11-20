# Campaign Runtime and Gameplay — C6

## Content library
`traceloom_content` is a static library exposing three immutable campaign LevelDefinitions. Each contains validated TLE LevelData, player start, goal, objective and hint. Convergence uses two independently recorded Echoes to hold two pressure plates while the live player toggles a third gate. ValidateLevel and InitializeLevel remain the engine's authority.

## Input
Keyboard key-down events enqueue Move or Interact commands for the next World tick. Movement is edge-triggered to avoid key-repeat flooding. WASD and arrows are supported; E/F/Space interact. Android touch taps enqueue the same logical commands through directional, interact, record and pause zones. Menu touch controls include explicit Back buttons. The frontend never changes Entity positions directly.

## Rehearsal and Echo tracks
Press R to create a fresh world and start GameplayRecorder with initial simulation tick zero. Commands accepted into the World queue are also recorded. Press R again: the recorder finalizes at the current World tick, a non-empty tape is added to the staged track list, the world is reinitialized from LevelData, and all tapes spawn at their saved start cells. The World returns to tick zero.

Starting another track repeats rehearsal from a clean world without spawning previously staged tracks; all staged tapes are assembled and replayed together after finalization. Maximum tracks: `kMaxEchoes`.

## Mechanism visual mapping
- Door: closed red inset panel; open mint panel.
- Switch: amber lever; mint state when active.
- Pressure plate: cyan outline; mint when active with a pulse.
- Trigger: gold exit tile.
- Player: gold figure.
- Echo: cyan figure with a presentation-only pulse.
- Recording state: blinking indicator.

The renderer reads positions and active/open flags from World. A high-contrast palette option is available. Rejected commands are reported through temporary HUD feedback; the EchoSystem exposes the tick result to the frontend. Presentation animation/audio/haptics do not alter simulation state.

## Save/load
SaveGame serializes `SaveData{WorldSnapshot, EchoSnapshot[]}` through TLES. Gameplay saves use a separate file per campaign level to avoid restoring a snapshot into the wrong LevelData. Load restores World and EchoSystem transactionally, then resolves the live Player EntityId and staged tape list. Profile progression is separate. Saving is rejected while a rehearsal is active because its in-progress recorder is transient frontend state and is not serialized; finalize or restart the track before saving.

## Automated gameplay evidence
`tests/game/LevelCatalogTests.cpp` validates all campaign definitions and deterministic solutions for Dual Signal and Convergence (including both plate-held gates and the final switch); First Thread is tested through Echo plate hold, save/restore and a complete live-player route to the goal. The Android workflow is configured for a touch playthrough and completion log marker, but latest Android runner validation is pending. The normalized touch-control layout is shared between rendering and hit-testing; headless tests assert bounds, non-overlap and half-open boundary behavior. Full softlock analysis and human playtests remain required.
