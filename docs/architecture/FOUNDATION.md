# TLE Architecture — Chantiers 1–4
## Targets and boundaries
| Target | Responsibility | Dependencies |
|---|---|---|
| tle_core | platform-independent primitives | standard library |
| tle_simulation | deterministic tick kernel | tle_core |
| tle_recording | TLER recording, validation, replay | tle_simulation |
| tle_gameplay | World, entities, grid collision, mechanisms, levels, Echo and saves | tle_recording |
| tle_input | logical mapping and gameplay command conversion | tle_gameplay |
| tle_platform | SDL3 application and keyboard adapter | tle_core, tle_input, SDL3 |
| traceloom_game | executable composition | tle_platform, gameplay, input, simulation, SDL3 |
| tle_tests | headless unit/integration tests | engine targets, GoogleTest |

Gameplay, simulation, recording, input mapping and save codecs remain SDL-free. SDL adapter is isolated to platform.

## Graph
```
tle_core <- tle_simulation <- tle_recording <- tle_gameplay <- tle_input <- tle_platform
                                                                    \
                                                                     -> traceloom_game
```
The executable also links the simulation target for its foundational kernel. No engine target depends on game content.

## Gameplay
Bounded grid, generation-safe handles, stable iteration, tick/order commands, occupancy collision, interaction mechanisms, deterministic system callbacks, level initialization, Echo timeline adapter and TLES persistence. Not a general ECS or continuous physics engine.

## Ticks and schedule
World advances one logical tick per Advance. Commands execute by order key. Mechanisms update between phases; callback order is stable. Registered systems are snapshotted per tick; callback registration takes effect next tick and reentrant Advance is rejected. No wall-clock delta affects the state transition. Callback external side effects cannot be rolled back and are prohibited.

## Gameplay recording adapter
GameplayRecorder maps logical actor commands into restricted Echo action IDs using existing RecordingSession; explicit target interactions are rejected because TLER v1 cannot persist a target. This adapter preserves the Recording/Replay contract and is transitional.

## Echo
Uses existing recording::Replay as timeline. Current TLER v1 only records ValueDeltaCommand; Echo maps restricted codes 1–5 into gameplay commands. Compatibility adapter documented for replacement by typed action recording.

## Save
TLES v1 explicit LE snapshots with nested TLER tapes, CRC and validation. System callbacks, platform input, renderer and external state omitted.

## Platform
Application initializes SDL and resources via RAII. Keyboard adapter maps SDL physical state to pure input vocabulary. Demo runs a headless World tick and input scheduling while retaining foundation rendering; no gameplay entity renderer yet.

See engine docs and ADR 0006–0008.
