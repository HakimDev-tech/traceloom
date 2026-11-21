# C12 — Echo-only Pressure Plate

## Mechanic
An Echo-only plate activates only while an enabled Echo actor occupies its cell. A Player or Neutral actor cannot activate it. It is momentary and follows occupancy; when the Echo leaves or is disabled, the plate deactivates and its linked door closes unless another linked source remains active.

## Rules
- Mechanism enum value is appended to preserve existing serialized enum values.
- It can be linked to a Door, like Switch and PressurePlate.
- It is not interactable; automatic target selection excludes it.
- Linked door control remains OR-combined across enabled linked sources.
- Existing PressurePlate semantics are unchanged.

## Campaign use
FOURFOLD's central plate at (10,3) is now Echo-only. The Echo recorded from the chapter start moves south onto it. The player must distinguish ordinary occupancy plates from the Echo-specific plate before solving the remaining route.

## UI
Echo-only plates use a violet tile with an E marker and active pulse. The HUD adds a separate ECHO plate counter.

## Compatibility
The enum value is appended after Trigger; old serialized mechanism values remain numerically unchanged. No save-format version bump is required for this additive enum value.

## Validation status
Unit test added for player rejection, Echo activation, deactivation, linked-door behavior, and save round-trip. Campaign test asserts the new plate type and keeps the Fourfold solution. Source-only; test/build execution pending.
