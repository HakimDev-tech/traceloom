# TRACELOOM — Reboot Implementation Roadmap

**Branch:** reboot/creative-product-audit  
**Baseline:** C26 integration branch  
**Policy:** one independently reviewable milestone at a time; no stacked feature branches.

## Operating rules

1. No more feature accumulation without a validated player-facing purpose.
2. Every milestone has a code diff, automated tests, evidence and a rollback path.
3. Do not merge C27/C28 into the reboot baseline. Their useful fixes may be ported selectively after review.
4. The user owns local build, runtime and manual playtest. The implementation owner owns source changes, automated test design and code review.
5. Never report a build/test as passing unless an actual run produced that result.
6. Keep simulation deterministic and SDL-independent.
7. Windows desktop is the first validation target. Android is deferred until the vertical slice works.

## M0 — Product and rules freeze (current)

Deliverables:
- Product vision and design pillars.
- Authoritative Echo/timeline contract.
- Visual and presentation architecture.
- Three-room vertical slice specification.
- Reboot audit and migration roadmap.

Exit gate:
- The product promise, timeline semantics and vertical slice scope are internally consistent.
- No new campaign content is added before this gate.

## M1 — Presentation foundation (in progress)

Deliverables:
- Pure, SDL-independent gameplay layout module.
- Unit tests for reference viewport profiles, portrait/touch reserve, invalid dimensions and minimum usable cell size.
- Game renderer consumes the layout result instead of calculating board geometry inline.
- SDL automation target links the presentation module.

Next implementation:
- Extract semantic theme tokens and shared rectangle/anchor primitives.
- Add a single geometry model for drawing and pointer hit-testing.
- Replace ad hoc screen-specific hit regions with shared widget geometry.
- Separate the gameplay HUD from board rendering.

Exit gate:
- CTest covers pure layout.
- No layout overflow in reference profiles.
- The same layout result drives rendering and hit testing.
- Local Windows build and screenshot review confirm the result.

## M2 — Echo correctness

Deliverables:
- Implement the Echo gameplay contract.
- Replace untyped action encoding with a versioned typed tape format or a strictly validated adapter.
- Record only accepted player commands.
- Persist exact interaction targets.
- Make replay divergence atomic and visible.
- Implement undo-last-take without resetting the whole level.
- Verify completed Echo occupancy and mechanism semantics.

Exit gate:
- All invariants in ECHO_GAMEPLAY_CONTRACT.md have regression tests.
- Repeated runs from the same baseline and tapes produce identical state.
- CTest and manual chapter/slice scenarios pass on one SHA.

## M3 — Game controller and presentation separation

Target modules:
- GameController: orchestrates World, EchoSystem, profile, audio and UI state.
- WorldRenderer: renders only world-space state.
- ScreenRenderer: composes menu, archive, pause, options and victory.
- TextService: owns shaping, measurement, localization and cache.
- InputRouter: normalizes keyboard, mouse and touch once.
- UiModel: owns focus, modal and transient UI state.

Extraction sequence:
1. Extract layout and theme.
2. Extract input/focus model.
3. Extract text service.
4. Extract world rendering.
5. Extract screen rendering.
6. Reduce GameApplication.cpp to application lifecycle and composition.

Do not create empty classes for every target module. Each extraction must move real behavior and include focused tests where pure logic exists.

Exit gate:
- Gameplay library has no SDL dependency.
- Presentation modules have no direct mutation path into World.
- Render and hit-test geometry are shared.
- No regression in input, pause, display mode, localization or save/load.

## M4 — Art direction prototype

Deliverables:
- One complete room scene in the new visual language.
- Operator and Echo silhouettes.
- Four mechanism visual families at most.
- One material/lighting kit.
- Menu composition, HUD, pause and victory composition.
- Reduced-motion and high-contrast variants.

Production rule:
- No mass asset production before one scene is approved in an executable build.
- No palette-only reskin of the existing debug board.
- The logical grid may remain invisible under the architectural presentation.

Exit gate:
- Grayscale readability test passes.
- Player/Echo/mechanism states remain distinguishable without color.
- Screenshot review at 1920x1080, 1280x720 and 900x600 shows no collisions.

## M5 — Three-room vertical slice

Implement RESIDUE, HANDOFF and CHORUS from VERTICAL_SLICE_SPEC.md. Do not expand to twelve levels.

Exit gate:
- Five-player blind test.
- At least 4/5 understand the Echo loop.
- At least 3/5 complete the third room without a hint.
- Technical acceptance and save/replay tests pass.

## M6 — Campaign and release decision

Only after M5:
- Decide whether the concept has enough depth for a full campaign.
- Design new mechanics only when they create a new planning decision.
- Rebuild chapter progression and difficulty curve.
- Define supported hardware, accessibility, localization and release packaging.
- Perform security, performance and compatibility review.

## Branch and PR policy

- This branch is the reboot proposal and first presentation-foundation implementation.
- Keep it independent from the C27/C28 stack.
- Open a draft PR against feature/chantier-26-final-ci for review.
- Do not merge until the user has built and tested the exact head locally.
- After the reboot is accepted, close or archive obsolete stacked PRs only after extracting any unique valuable fixes.

## Current known limitation

The current branch has not been compiled or run by the implementation owner. New layout tests are authored but unexecuted. The next required evidence is a clean Windows configure/build/CTest run on the exact branch head, followed by screenshots at reference viewport sizes.
