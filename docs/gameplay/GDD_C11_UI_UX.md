# C11 — UI/UX Polish

## Goals
- Make campaign status legible at a glance in Chapter Select.
- Distinguish chapters that are available, completed, or locked without relying on color alone.
- Ensure the Victory screen highlights only the currently selected action.

## Changes
- Chapter cards now show a textual status: `CLEARED`, `AVAILABLE`, or `LOCKED`.
- The chapter objective text is constrained to leave a dedicated status column and avoid overlapping the status label.
- Victory menu button selection now uses the loop index, so keyboard navigation highlights exactly one button.

## Constraints
No new assets, dependencies, gameplay rules, save format changes, or input mappings.
