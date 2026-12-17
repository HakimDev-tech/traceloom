# TRACELOOM Reboot

**Current branch:** `reboot/creative-product-audit`  
**Baseline:** C26 integration branch  
**Current decision status:** Phase 0 and Phase 1 design deliverables completed; implementation remains unverified.

## Read in this order

1. [Phase 0 technical audit](PHASE_0_TECHNICAL_AUDIT.md) — source evidence, severity, reusable systems and blockers.
2. [Phase 1 gameplay specification](PHASE_1_GAMEPLAY_SPEC.md) — authoritative product and gameplay contract.
3. [ADR-0010: Product scope](../decisions/ADR-0010-product-scope.md) — platform, genre, vertical-slice scope and explicit non-goals.
4. [ADR-0011: Typed Echo tapes](../decisions/ADR-0011-typed-echo-tapes.md) — authoritative command capture, replay and transaction rules.
5. [Product vision](PRODUCT_VISION.md) — promise, fantasy, design pillars and audience.
6. [Echo gameplay contract](ECHO_GAMEPLAY_CONTRACT.md) — compact technical reference to the Phase 1 specification.
7. [Presentation architecture](PRESENTATION_ARCHITECTURE.md) — visual thesis, HUD, UI and SDL boundaries.
8. [Vertical slice specification](VERTICAL_SLICE_SPEC.md) — RESIDUE, HANDOFF, CHORUS and blind-test gates.
9. [Implementation roadmap](IMPLEMENTATION_ROADMAP.md) — next implementation milestones and exit criteria.
10. [Original product reboot audit](../quality/PRODUCT_REBOOT_AUDIT.md) — initial creative diagnosis and supplemental source findings.

## Phase 0 / Phase 1 result

- C++20, SDL3, CMake and the deterministic World foundation are retained.
- The current gameplay Echo adapter is not accepted as correct.
- Gameplay must move to typed tapes; scalar TLER remains separate infrastructure.
- A live action is recorded only after successful World execution.
- Echo replay must preserve exact interaction target identity.
- Echo divergence must roll back the entire tick and all cursors.
- Save data must identify the canonical level baseline.
- Windows desktop is the first target; Android and campaign expansion are deferred.
- The first slice contains three rooms and targets 8–12 minutes.

## Existing implementation status

The branch contains an SDL-independent `traceloom_presentation` layout module and tests. This is a limited geometry extraction, not a completed UI refactor or visual redesign.

**Validation:** the audited PR head has failed GitHub Actions workflow conclusions. Logs were unavailable during the audit; the failure cause is not classified. No local build, CTest or manual playtest is claimed. Keep PR #33 Draft.
