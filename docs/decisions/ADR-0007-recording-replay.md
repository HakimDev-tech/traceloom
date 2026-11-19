# ADR-0007 — Recording & Replay binary format and deterministic execution

- Status: Accepted
- Date: 2026-11-19

## Context

TRACELOOM requires durable capture and repeatable reconstruction of simulation command streams. The current kernel supports only the explicit data command ValueDeltaCommand. The recording subsystem must not create a parallel simulation, depend on SDL/frame timing, or prematurely implement player/Echo gameplay.

## Decision

Add standalone static target tle_recording, depending on tle_simulation. RecordingData stores format/schema version, initial SimulationState, final tick and canonicalized commands. RecordingSession validates capture lifecycle and sorts by target tick then order key.

Replay constructs the existing Simulation from the captured state and schedules commands through its public API. Every replay step calls Simulation::Advance; no-op ticks are retained. Completion is the successful transition of the final recorded tick. Replay supports Stop and Reset.

Use TLER version 1 with a 36-byte little-endian header, fixed 28-byte records containing tick/order/type/payload, and CRC-32/ISO-HDLC footer. Enforce 16 MiB, 100,000 command and 10,000,000 tick-span limits. No native object layouts are serialized. Only command type 1 is supported and unknown identifiers are rejected.

## Alternatives

- JSON: human-readable, but would add parser/dependency complexity and canonical numeric representation requirements.
- Raw struct serialization: rejected due ABI, padding, alignment and host-endian hazards.
- Cryptographic hash: not needed for accidental-corruption detection; CRC is not an authenticity guarantee.
- A separate replay simulation: rejected; it risks divergent logic and duplicate semantics.

## Consequences and tradeoffs

The binary is compact and predictable, but not human-editable. CRC detects accidental corruption, not malicious modification. Schema compatibility is explicit and currently limited to schema 1. The current kernel's ValueDeltaCommand is a test/demo datum, not gameplay input; the recording API must evolve with command types without accepting unknown payloads.

The capture session is not the live simulation owner: integration schedules commands into the simulation and records them using the caller's current tick. This avoids coupling and keeps simulation authoritative.

## Determinism contract

For identical initial state, canonical command data, format/schema, and compatible simulation implementation, replay uses the same Simulation API and tick sequence; repeated runs in the same tested build produce identical state at each tick. Cross-version or cross-platform equivalence is not claimed beyond CI evidence. No time, frame delta, RNG, rendering or OS state enters this subsystem.

## Security

Input is treated as untrusted: bounds, exact file size, magic, version, schema, command type, tick/order consistency and CRC are checked before accepted data is exposed. Deserialize commits output only after complete validation. Resource limits prevent unbounded file/command allocations.

## Follow-up

Future command types must have explicit stable IDs, schema-defined payloads and validators. Schema changes require an intentional compatibility decision and tests. Echo gameplay and player commands remain outside this chantier.
