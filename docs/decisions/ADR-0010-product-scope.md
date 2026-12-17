# ADR-0010 — Product scope and first playable target

- Status: Accepted for prototype implementation
- Date: 2026-12-17
- Owners: TRACELOOM reboot

## Context

The previous direction emphasized a twelve-level campaign and incremental UI/gameplay fixes before the core temporal-cooperation experience had been demonstrated. The product's distinctive asset is the ability to coordinate physical recordings of the player's own past actions.

The repository already has a useful C++20 / SDL3 deterministic World foundation. A full engine rewrite is not justified by the available evidence.

## Decision

1. Keep the product name **TRACELOOM**.
2. Use **The Echo Protocol** as the subtitle for the first slice/campaign, not as a replacement brand.
3. Define the product promise as **“Build a team out of your past actions.”**
4. Position the game as a deliberate, deterministic temporal-cooperation puzzle game.
5. Deliver a Windows desktop vertical slice before expanding the campaign.
6. The slice contains three authored rooms: RESIDUE, HANDOFF and CHORUS; target first-run duration is 8–12 minutes.
7. Support a maximum of four committed Echoes at engine level, while keeping authored slice puzzles to no more than two Echoes.
8. Retain C++20, SDL3, CMake and the deterministic World foundation unless a measured technical reason requires change.
9. Defer Android, controllers, online features, combat, economy and campaign expansion until the slice passes its technical and blind-playtest gates.
10. Do not produce final campaign-scale art or marketing assets before the slice proves the mechanic and visual language.

## Consequences

- The old twelve-level target is suspended, not incrementally extended.
- The current menu, HUD and world rendering are prototype-only.
- Product success is measured by comprehension, necessity of each Echo, puzzle variety and reliable replay—not number of levels.
- A failed blind test triggers revision of the mechanic or room design before content expansion.

## Acceptance evidence

See `docs/reboot/PHASE_1_GAMEPLAY_SPEC.md` and `docs/reboot/VERTICAL_SLICE_SPEC.md`.
