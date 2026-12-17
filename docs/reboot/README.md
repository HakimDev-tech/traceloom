# TRACELOOM Reboot

This branch is the product and presentation reboot proposal, based on the C26 integration baseline.

## Read in this order

1. [Product vision](PRODUCT_VISION.md) — what game we are making and why.
2. [Echo gameplay contract](ECHO_GAMEPLAY_CONTRACT.md) — canonical recording and replay semantics.
3. [Presentation architecture](PRESENTATION_ARCHITECTURE.md) — art direction, UI/HUD and SDL boundaries.
4. [Vertical slice specification](VERTICAL_SLICE_SPEC.md) — the first three rooms and validation gates.
5. [Implementation roadmap](IMPLEMENTATION_ROADMAP.md) — milestones, exit criteria and branch policy.
6. [Product reboot audit](../quality/PRODUCT_REBOOT_AUDIT.md) — evidence and diagnosis.

## First implementation in this branch

A pure SDL-independent gameplay layout module now computes the board, top bar, objective panel and touch-safe vertical reserve. The SDL renderer consumes that geometry. Unit tests cover desktop viewports, portrait/touch layout, invalid sizes and maximum cell size.

The tests are authored but have not been run. This branch is not build-verified.
