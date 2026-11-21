# C12 Status — Echo-only Pressure Plate

## Implemented
- Added `MechanismKind::EchoPlate`.
- Echo-only occupancy activation: enabled Echo actors activate it; other actors do not.
- Door-link validation, world snapshot restore, save validation and linked-door OR logic accept the new mechanism.
- Auto-interaction target selection ignores plates.
- FOURFOLD central gate now uses an Echo-only plate; objective and hint updated.
- Dedicated tile visualization and separate EPL HUD count.
- Unit coverage includes activation/deactivation, linked door, and save round-trip; campaign test checks the Echo-only placement.

## Scope
No new level, save schema, control, dependency, or actor type.

## Not validated
- Not compiled.
- Tests were authored but not executed.
- No runtime/playtest/screenshots; FOURFOLD timing and clarity require playtesting.
