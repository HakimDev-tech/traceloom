# Architecture Review — Quality Engineering

## Module boundaries
- `tle_core`: small platform-neutral utilities and value types.
- `tle_simulation`: scalar deterministic state and ValueDeltaCommand scheduler.
- `tle_recording`: TLER v1 recording codec and replay against the scalar simulation.
- `tle_gameplay`: authoritative spatial World, entity/mechanism state and gameplay command processing.
- `tle_input`: SDL-independent key-to-action and action-to-command mapping.
- `tle_platform`: SDL lifecycle and keyboard sampling adapter.
- `game`: executable wiring.

Gameplay and Simulation are distinct, not competing general-purpose engines: the existing Simulation state is scalar and cannot represent entity grids, collision, mechanisms, or lifecycle. World owns spatial game state and its tick/command queue. Echo uses Replay as its tape clock/cursor and translates action codes into World commands; its tick and command cursor are checked against World advancement. TLER v1's action-code adapter is transitional and intentionally limited to the five documented actions. A future recording schema should represent typed gameplay actions rather than overload scalar deltas.

## Callback safety
World copies the registered system list for a tick. Registration during a callback changes the next tick's list and cannot invalidate the active iteration. Reentrant `World::Advance` and `World::Restore` during an active tick are rejected; `Reset` is ignored during an active tick to prevent tick rewind. World state mutations performed by callbacks are transactional with the World candidate; external side effects through captures remain outside rollback.

Controlled doors resolve all linked switch/plate sources together in the mechanism phase (OR semantics), after command processing; commands do not observe transient source-by-source door toggles.

## Determinism
Stable entity slot IDs, explicit command order keys, stable phase order, sorted collision results and canonical serialization are used. Determinism depends on callback behavior and fixed inputs. There is no thread-safe or cross-platform bitwise guarantee.

## Trade-offs
A generic ECS, unified simulation interface, rendering abstractions, physics engine, threading, and plugin system are not introduced at this stage. The engine is a bounded grid-based puzzle foundation, not a full general-purpose engine.
