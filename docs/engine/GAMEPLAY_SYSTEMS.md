# TLE Game Systems — Chantier 4

## Targets and boundaries
`tle_gameplay` is SDL-free and depends on `tle_recording`; `tle_input` is a pure mapping library. `tle_platform` contains the SDL keyboard adapter. Headless tests do not initialize SDL.

## World/entity model
Bounded grid (dimensions <= 1024). EntityId is slot/generation; generation zero is invalid. Destroy increments generation; dead slots reuse ascending index. Generation-overflow slots are retired. Entity iteration is ascending index. Entity stores position, actor type, interaction permission/range, collider category/mask, mechanism and state flags/link.

## Tick/commands
World tick begins at zero and `Advance()` executes one logical tick. Commands target future ticks and order by unique order key. Move is orthogonal grid movement; collision/out-of-bounds rejects the command and increments rejected count. Interact supports explicit target or deterministic nearest target (Manhattan distance, then EntityId). Rejected commands are consumed. Tick transitions use a candidate copy and commit only on successful system callbacks. Callback side effects outside the provided World cannot be rolled back and are forbidden. Tick overflow is an error. Reentrant Advance and Restore from an active system callback are rejected; Reset is ignored during an active tick to avoid tick rewind.

## Collision
Static walls plus enabled solid, non-trigger entity colliders. Category/mask filtering. Open doors do not block; closed doors block when collider is solid. Collision queries return entity colliders sorted by ID, including triggers. Discrete grid occupancy only; no continuous physics or swept collision.

## Puzzle mechanisms
Switch toggles active; linked Doors are controlled by the logical OR of linked Switches and PressurePlates. A standalone Door can be toggled manually; direct interaction with a Door controlled by linked sources is rejected. PressurePlate activates when an enabled actor is on its cell; multiple linked plates are combined so one inactive plate cannot close a Door while another remains active. Trigger activates permanently on actor occupancy. Interaction range uses Manhattan distance; pressure plates are not manually interactable.

## System schedule
Unique named callbacks, max 64, stable registration within phases: AfterCommands, built-in mechanism refresh, AfterCollision, AfterMechanisms. The system list is copied for the active tick, so registration inside a callback is deferred until the next tick and cannot invalidate active iteration. Reentrant Advance is rejected. Collision is synchronous during movement; there is no separate collision phase. Callbacks must be deterministic and World-only.

## Level
LevelData includes ID, name <=128 bytes, dimensions, canonical sorted walls, <=2048 placements and optional placement-index links. Validation checks metadata, bounds and links. Initialization creates fresh World, applies walls, spawns in declaration order, resolves links. No editor, scripting or campaign.

## Input
InputMapper has one physical key per action, rejects invalid/duplicate mappings transactionally, and emits held/pressed/released state. Command conversion emits pressed-edge actions with caller tick/order; command batches stage on a World copy and commit atomically. SDL adapter defaults to W/A/S/D + E, polls keyboard state after event pumping. Application currently feeds the mapper and advances the world one tick per loop; rendered output remains the foundation rectangle, not entity visualization. Wall time only controls loop cadence, not tick delta.

## Gameplay recording adapter
GameplayRecorder binds one actor and converts its logical Move/Interact commands into the documented EchoAction payloads using the existing RecordingSession. It preserves tick and order key. Successful Interact commands persist the exact resolved EntityId in the ValueDelta payload, so playback targets the same mechanism instead of re-running nearest-target selection. Legacy action value 5 remains readable for older untargeted tapes. The finalized tape is compatible with EchoSystem.

## Echo
Echo accepts TLER recording at matching world initial tick and restricts ValueDelta payload codes to 1 North, 2 East, 3 South, 4 West, 5 Interact. Existing Replay is the authoritative timeline; action translation consumes its command cursor, schedules World commands and advances World once. Replay cursors advance only after the World tick commits; on replay failure the World snapshot is restored and running cursors are reset to the previous tick. Echo is a non-solid trigger actor and can use interaction mechanisms. Spawn and reset cells must be occupiable; restore rejects duplicate controllers and future replay ticks. Four retained Echo controllers maximum; completed/stopped are retained and count toward limit. Stop disables actor. Reset requires World at tape initial tick. Snapshot records actor, spawn cell, tape, replay tick, cursor and state. This is a compatibility adapter because TLER v1 command model is only ValueDeltaCommand; typed game-action recordings should supersede it.

## Persistence
TLES v1 saves world slots/generations, walls, queued commands and Echo snapshots with embedded TLER tape bytes. Does not persist system callbacks, SDL input, rendering or external resources. CRC, bounds, enums, handles, cursor/tick consistency and nested recording are validated; RestoreSave uses temporary World/EchoSystem. Format: SAVE_FORMAT.md.

## Bounds
World 1024x1024 max; 4096 slots; 10,000 queued commands; 64 callbacks; 2048 level placements; four retained Echoes; save <=32 MiB; TLER tape <=16 MiB/100,000 commands/10,000,000 tick span.

## Errors
Scoped enums. Rejected gameplay commands differ from tick/system failure. Deserialization leaves output unchanged. STL allocation failures may propagate; no failure injection.

## Headless validation
`cmake --preset core-tests`, `cmake --build --preset core-tests --parallel`, `ctest --preset core-tests`. Tests cover entities, collision, mechanisms, callback ordering, snapshots, level validation, Echo movement/interactions, mapping and save codec.
