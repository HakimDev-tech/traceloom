# C22 — Campaign Balance & Difficulty Audit

## Scope and evidence
Audit of the 12-level campaign as currently authored in the catalog. This is a source-based progression review, not a measured difficulty assessment: C++ build, automated tests, gameplay runtime, and external playtests are unavailable because current CI runs return failed jobs without steps or logs.

## Campaign sequence (source-derived)
| Chapter | Name | Primary skill / mechanic | Intended role |
|---|---|---|---|
| 1 | FIRST THREAD | Persistent Echo holds a pressure plate | Teach recording and plate-gate relationship |
| 2 | DUAL SIGNAL | Plate gate plus switch gate | Add a second mechanism |
| 3 | CONVERGENCE | Two plates and final switch | Teach multi-Echo sequencing |
| 4 | RELAY | Separate plate routes and multiple crossings | Reinforce parallel staging |
| 5 | CROSSFADE | Plate followed by switch | Mixed mechanism order |
| 6 | FOURFOLD | Three gate holds, including Echo-only plate, then switch | Multi-Echo constraint |
| 7 | AFTERIMAGE | Two Echo-only gates and live final switch | Spatially separated Echo staging |
| 8 | SECOND VOICE | Echo-operated switch, then live switch | Teach Echo interaction, not just occupancy |
| 9 | RESONANCE | Plate, Echo-operated switch, live switch | Three-stage interaction chain |
| 10 | CONTRAPASS | Echo switch, Echo-only relay, live switch | Require relay recording beyond first gate |
| 11 | PARALLAX | Pressure plate, Echo-only relay, live switch | Rehearse staged three-crossing cooperation |
| 12 | LAST THREAD | Echo switch, Echo-only relay, live switch | Campaign finale; combine learned mechanics |

## Findings

### B-01 — Mechanic vocabulary appears before campaign finale (positive)
The campaign builds from pressure-plate occupancy into switches, Echo-only plates, and multi-stage gate chains. The optional C21 tutorial covers the core vocabulary and is replayable. Confirm that the first chapter remains playable without reading the tutorial.

### B-02 — Chapters 9–12 have high structural similarity (risk)
RESONANCE, CONTRAPASS, PARALLAX, and LAST THREAD all use three sequential stages ending in a live player-operated gate. Their differentiators are the mechanism/route ordering, but those differences may not be sufficiently perceptible to players. This is a hypothesis from catalog structure, not a verified player reaction.
**Recommendation:** preserve their distinct puzzle logic, but playtest for repeated-feeling; if players report repetition, vary spatial topology or add a meaningful planning constraint rather than adding another mechanism.

### B-03 — Complexity proxy is not a difficulty metric
Counting mechanisms or Echo tapes alone will misrepresent difficulty. Actual difficulty depends on route length, recording order, recording reset/retry cost, interactions, path visibility, dead ends, and whether a route is discoverable from the objective/hint.
**Recommendation:** record per-level playtest observations: attempts, time-to-solve, hint use, misunderstood rule, route errors, and whether the player can explain the solution.

### B-04 — Hint quality needs blind testing
Hints should communicate the next useful inference without revealing an exact command sequence. Current authored objectives/hints are not assessed with players.
**Recommendation:** run one test without the hint, then reveal the hint and ask if it enabled a meaningful next step. Track hint usefulness separately from solve time.

### B-05 — Finale should test mastery, not introduce hidden rules
C20's finale is documented as a consolidation of Echo-operated switch, Echo-only relay, and player-operated switch. Keep it fair: all required mechanisms should have been taught and reinforced, with no unexplained interaction timing or recording constraints.

## Proposed pacing tiers (provisional, subject to playtest)
- **Foundation (1–2):** single mechanic, then a second mechanism; low route complexity.
- **Combination (3–5):** multiple Echoes and mixed mechanisms; moderate planning.
- **Mastery (6–8):** simultaneous holds, Echo-only restrictions, and Echo interaction; demanding but focused.
- **Advanced (9–11):** chained stages and longer routes; vary topology and required action.
- **Finale (12):** synthesis with clear signposting; no new rule.

These are design targets, not claims about current difficulty.

## Playtest protocol (required before difficulty claims)
1. Recruit at least 5 first-time players; do not explain controls beyond the game's onboarding.
2. Playtest chapters 1, 3, 6, 8, 10, 11, and 12 as a sample; if any chapter is a blocker, expand testing to adjacent chapters.
3. Capture per-level: completion, elapsed time, retries, hint use, abandonment, and verbalized misunderstanding (notes only; no recording needed).
4. Flag a chapter if 2+ of 5 testers abandon, if median retries exceed 5, or if 3+ testers misunderstand the same rule. These thresholds are provisional diagnostic triggers, not universal UX benchmarks.
5. Adjust one variable at a time (map topology, hint wording, objective wording, or route length) and retest with a fresh group where feasible.
6. Verify accessibility: keyboard and pointer/touch navigation; readable text; controls not relying on color alone.

## C22 disposition
- No puzzle geometry or mechanism was changed based solely on speculation.
- The audit and test plan are committed as a documentation deliverable.
- The next evidence gate is playable build + blind playtest. Balance tuning should be driven by observed friction and verified route solutions, not assumed difficulty.

## Validation status
Static catalog/PR-history review only. Build, automated tests, gameplay, device and playtesting not run.
