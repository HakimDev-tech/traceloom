# TLE — Deterministic Simulation (Chantier 2)

## Scope
The `tle_simulation` library is a minimal deterministic tick state machine, independent of SDL, wall-clock time, rendering, input devices, persistence, and side effects. Its sample state is an integer updated by scheduled value-delta commands. This is not gameplay.

## Target
- CMake target: `tle_simulation`
- Public headers: `engine/simulation/include/tle/simulation/`
- Implementation: `engine/simulation/src/`
- Dependency: `tle_core` only
- Strict C++20; headless GoogleTest coverage in `tle_tests`

The game links this target but the current SDL application does not drive it.

## Tick semantics
State tick counts completed transitions. Initial tick is 0. `Advance()` computes tick current+1, applies commands targeted exactly at that tick, and commits the new tick only on success. Tick is not wall-clock time and defines no cadence. Tick is uint64; advancing from its maximum returns `TickOverflow` without mutation.

## State
State holds completed tick and signed int64 sample value. It is equality comparable and observable through const access. The value is a neutral demonstration datum, not gameplay. The constructor accepting tick/value permits explicit state initialization and boundary testing.

## Scheduling
`ValueDeltaCommand` carries target tick, order key, and signed delta:
- target tick must be strictly greater than the completed tick;
- zero deltas are rejected;
- order key is unique within one target tick;
- due commands execute in ascending order key, regardless of insertion order;
- order keys can be reused on other ticks;
- future commands remain queued;
- past/current commands are rejected;
- `Cancel(tick, order)` removes the matching pending command.

## Atomic transition
`Advance()` evaluates due commands against a local candidate value. Checked signed arithmetic prevents overflow. Only after all commands succeed are state/tick committed and due commands removed. Failure preserves the observable state and pending queue; caller may cancel a command and retry. An empty transition increments tick and leaves the value unchanged.

## Result fields

On success, `AdvanceResult.completedTick` is the tick just committed and `appliedCommands` is the number of due commands processed. On failure, `completedTick` reports the unchanged current tick and `appliedCommands` is zero.

## Errors
`SimulationError`: None, TickOverflow, CommandTargetsCurrentOrPastTick, ZeroDeltaCommand, DuplicateCommandOrder, CommandNotFound, ValueOverflow. Errors are returned, not thrown. Failed schedule/cancel operations do not mutate the queue. Failed transitions do not mutate state or queue.

## Threading

A `Simulation` instance is not internally synchronized. Callers must serialize scheduling, cancellation, state inspection and advancement; concurrent access without external synchronization is not supported.

## Determinism
Given identical initial state and accepted command data (target, order, delta), results and state sequence are identical regardless of insertion order. The implementation uses integer operations and explicit ordering; no wall-clock, random, global, SDL or external state. This guarantee applies across conforming supported C++20 toolchains for this implementation; no serialized replay, cross-version or network compatibility contract is defined.

## Example
```cpp
#include "tle/simulation/Simulation.hpp"
tle::simulation::Simulation simulation{};
simulation.Schedule({1, 10, 5});
simulation.Schedule({1, 20, -2});
const auto result = simulation.Advance();
// On success: tick 1, value 3.
```
Check every result in actual caller code; the sample is abbreviated.

## Headless build
```sh
cmake --preset core-tests
cmake --build --preset core-tests --parallel
ctest --preset core-tests
```
This preset disables the game, avoiding SDL3 configuration. Tests cover scheduling, order, cancellation, overflow atomicity, tick boundaries and deterministic repeated runs.

## Out of scope
Recording/replay, echoes, gameplay entities, physics, levels, persistence, RNG, network, rollback, wall-clock cadence and Android.
