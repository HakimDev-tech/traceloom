# TLE Recording & Replay — Chantier 3

## Target and dependency

Static CMake target `tle_recording`; public headers in `engine/recording/include/tle/recording`, sources in `engine/recording/src`. Depends only on `tle_simulation`. It is SDL-free and does not depend on game, rendering, frame time, clock, random state or platform APIs.

## Model and lifecycle

`RecordingData` stores format/schema versions, initial `SimulationState`, final tick and an ordered vector of `RecordedCommand` (currently `ValueDeltaCommand` only). The format has no user identifier or personal metadata.

`RecordingSession` transitions Idle → Recording → Finalized, or Failed on invalid finalization. Start captures initial state. Record accepts only nonzero commands targeted after the caller-supplied current tick, within the tick-span limit; duplicate (tick, order) is rejected. Finalize fixes end tick, canonicalizes by (target tick, order), validates all records and freezes the result. Failed Record attempts do not mutate the session; invalid finalization marks it Failed. A finalized value is exposed as const.

The caller must schedule accepted commands into its live Simulation separately and supply the actual current tick. The capture layer deliberately does not own or duplicate a simulation.

## Replay

`Replay::Start` validates data, initializes Simulation from captured initial state and schedules every command through Simulation::Schedule. Start is rejected while already Running. Advance performs exactly one Simulation::Advance, updates cursor by the simulation's applied command count, and transitions to Completed only after committing the final recorded tick. No-op ticks are advanced normally. Stop halts without advancing; Reset reinitializes from the recording. Empty recordings where finalTick equals initialTick complete immediately. Commands cannot be skipped or executed twice because the simulation queue owns execution and the replay cursor reflects successful applied counts.

## TLER v1 binary format

All integers are fixed width and little-endian. Signed int64 fields are encoded as their two's-complement bit representation. No native C++ object layouts are written.

Header (36 bytes):
| Offset | Size | Field |
|---:|---:|---|
| 0 | 4 | ASCII magic `TLER` |
| 4 | 2 | format version = 1 |
| 6 | 2 | simulation schema = 1 |
| 8 | 8 | initial completed tick |
| 16 | 8 | initial signed value |
| 24 | 8 | final completed tick |
| 32 | 4 | command count |

Each command record is 28 bytes:
| Relative offset | Size | Field |
|---:|---:|---|
| 0 | 8 | target tick |
| 8 | 8 | deterministic order key |
| 16 | 4 | command type (1 = ValueDeltaCommand) |
| 20 | 8 | signed delta payload |

Records must be sorted ascending by target tick, then order key. Same-tick keys are unique. Commands may only target ticks after the initial tick and not later than final tick. Type 1 has exactly the fixed delta payload; unknown types are rejected.

Footer: 4-byte CRC-32/ISO-HDLC (polynomial reflected 0xEDB88320, initial/final XOR 0xFFFFFFFF), little-endian, calculated over all preceding file bytes. This detects accidental corruption; it is not cryptographic authentication and does not protect against deliberate tampering.

File size is exactly 36 + 28 × commandCount + 4 bytes. The maximum file is 16 MiB, command count 100,000, and final/command ticks are bounded to 10,000,000 ticks after the initial tick. Bounds and exact length are checked before allocation/record parsing. Decode uses a temporary value and only replaces output after checksum and validation succeed.

## Versioning and compatibility

Format version and simulation schema are independently stored. This implementation accepts only version 1/schema 1. Unknown versions, schemas, command types and invalid canonical order are rejected. No cross-version replay compatibility is promised; compatibility requires identical command semantics and a compatible simulation implementation. A future format should bump the format version for layout changes and the schema version for simulation-command semantic changes.

## Error and exception behavior

Functions return explicit RecordingError/ReplayError values for ordinary invalid data and state. Serialization/deserialization use temporary containers and commit output only on success. Standard allocation exceptions may propagate; no allocation-failure injection contract is provided. File I/O errors are returned. SaveFile uses a shared atomic-file helper: unique same-directory temporary, full write, file flush, then platform-specific atomic replace. Failed replacement preserves the existing destination. Directory-entry durability is best-effort and filesystem-dependent.

Replay simulation transition errors move the replay to Failed and preserve the underlying simulation result. Recording and Replay objects are not internally synchronized; callers must serialize access.

## Usage

```cpp
tle::recording::RecordingSession capture;
capture.Start(simulation.GetState());
const tle::simulation::ValueDeltaCommand cmd{simulation.GetState().GetTick()+1, 10, 5};
if (simulation.Schedule(cmd)==tle::simulation::SimulationError::None)
    capture.Record(cmd, simulation.GetState().GetTick());
simulation.Advance();
capture.Finalize(simulation.GetState().GetTick());

const auto* recording=capture.GetRecording();
if (recording) {
    tle::recording::SaveFile(*recording, "run.tler");
    tle::recording::Replay replay;
    replay.Start(*recording);
    while (replay.GetStatus().state==tle::recording::ReplayState::Running)
        replay.Advance();
}
```

Examples are illustrative: production callers must check every returned result.

## Testing

Recording, codec, file, malformed-data and replay tests use GoogleTest and are run in the SDL-free `core-tests` preset and the normal Windows/Linux CI configurations. Coverage includes lifecycle/state transitions, canonical ordering, duplicate keys, truncation, extra bytes, bad magic, CRC corruption, unsupported format/schema, malformed command payload, limits, file round trip, cursor, tick-by-tick state, stop/reset, no-op ticks and repeated deterministic execution.
