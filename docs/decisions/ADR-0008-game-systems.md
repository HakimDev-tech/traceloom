# ADR-0008 — Grid Gameplay Systems, Echo adapter and TLES saves

- Status: Proposed
- Date: 2026-11-19

## Context
The engine has deterministic tick simulation and TLER v1 with ValueDeltaCommand only. Gameplay should remain SDL-free and support grid puzzles without speculative ECS or continuous physics.

## Decisions
- Bounded grid, generation-safe slot EntityId, ascending iteration/reuse; retire generation-overflow slots.
- Compact explicit entity data and World ownership rather than generic archetypes.
- Grid occupancy collision, static walls and category/mask colliders; triggers non-solid.
- Future tick/order gameplay commands, deterministic execution. World advances by candidate-copy commit; callback side effects outside World prohibited.
- Generic Switch/Door/PressurePlate/Trigger and deterministic level initialization.
- SDL-independent logical input plus thin platform adapter.
- Echo uses existing Replay timeline and maps restricted action codes encoded in current ValueDelta payload. Compatibility bridge only; typed gameplay recordings should replace it.
- TLES v1 explicit LE, embedded TLER tapes, CRC, bounds and transactional restore.

## Alternatives
Full ECS/physics rejected as premature; SDL dependency in gameplay rejected; second replay engine rejected; JSON rejected for deterministic encoding; cryptographic integrity unnecessary for local corruption detection (CRC is not authentication).

## Consequences
Reusable, headless and deterministic grid systems, not general physics. Callbacks must avoid external side effects. Saves omit callback/input/render/external state. Echo supports five actions through legacy payload.

## Determinism
Same initial World snapshot, commands, callback registration/order and compatible build yields same world state. Entity order by slot, commands by tick/order, level placement by source order, collision results by EntityId. No cross-version guarantee or external callback effects.

## Security
Save bounded; CRC checked before parse; explicit field decoding, handle/range/enum validation, nested TLER validation, and temporary-state commit. CRC not authenticity.
