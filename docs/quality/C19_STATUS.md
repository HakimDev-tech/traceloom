# C19 Status — PARALLAX Campaign Expansion

## Outcome
Added campaign chapter 11, PARALLAX, without introducing a new engine mechanic or changing the profile format.

## Changes
- Three sequential crossings using existing PressurePlate, EchoPlate, Switch and Door mechanisms.
- One completed Echo holds the first plate; a second Echo crosses the first gate and holds the Echo-only relay; player operates the final switch.
- Campaign definition count and catalog validation updated from ten to eleven.
- Added deterministic end-to-end route test.
- Made Chapter Select layout and hit testing responsive to viewport dimensions; the list now scrolls its visible window as keyboard selection moves, preventing the 11 chapters from overlapping Back on short viewports.

## Validation
- Reviewed level topology, placement links, and deterministic route sequence; corrected the route to cross each divider only at its gate and moved the exit off the boundary wall.
- Test is authored but not executed. No C++ compilation, CTest, runtime, or human playtest is claimed.
- PR #21's Build-and-test run `44938701499` (9 jobs) and Quality follow-up `44938701421` (5 jobs) failed with no step/log metadata. GitHub Status reported Actions operational at inspection time; this is not enough to establish the repository-specific cause. See C18 status and stacked audit.

## Remaining
- Validate on functioning CI.
- Human playtest chapter 11 for route clarity and potential softlocks.
- Continue campaign finale work only after evidence-based review.
