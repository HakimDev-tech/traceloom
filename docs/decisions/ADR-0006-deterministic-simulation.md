# ADR-0006 — Deterministic tick-based simulation kernel

- Status: Accepted
- Date: 2026-11-19

## Context
TRACELOOM requires a deterministic simulation foundation independent of SDL and wall-clock timing, without prematurely implementing recording/replay or gameplay.

## Decision
Create standalone static target `tle_simulation`, depending only on `tle_core`. State has a uint64 completed-tick counter and signed int64 sample value. `ValueDeltaCommand` is explicit data with target tick, per-tick unique order key, and delta. Future commands may be queued and cancelled by target/order. Same-tick commands execute in ascending order key.

Each `Advance()` is exactly one logical transition. No wall-clock cadence is defined. Candidate changes are evaluated locally with checked arithmetic, then atomically committed. On transition failure, state and pending queue remain unchanged.

## Consequences
- Headless, no SDL or timing dependency.
- Ordering and reproducibility can be tested.
- Sample datum is intentionally not gameplay.
- Failed due-command batches remain queued until cancelled/fixed.
- Replay, RNG, physics, entities and gameplay are excluded.
