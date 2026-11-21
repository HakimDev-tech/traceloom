# Stacked PR audit — C17

Audit date: 2026-11-21
Audited head: C16 `feature/chantier-16-contrapass` (`2cf6953`), plus C17 changes.

## Scope and branch topology

- PR #7 (C6) targets `main`.
- PR #8 (C7) targets the C6 branch.
- PR #9 (C8) targets C7.
- PR #10 (C9) targets C8.
- PR #11 (C10) targets C9.
- PR #12 (C11) targets C10.
- PR #13 (C12) targets C11.
- PR #14 (C13) targets C12.
- PR #16 (C14) targets C13.
- PR #17 (C15) targets C14.
- PR #18 (C16) targets C15.
- PR #15 was a temporary validation PR, closed without merge.

This is a deliberately stacked chain, not ten independent PRs. Each child diff is intended to be reviewed relative to its parent branch. GitHub's `mergeable` field is not evidence of tests or runtime validation.

## Findings

### F-01 — CI branch filter prevented validation of stacked PRs (HIGH)

Both `.github/workflows/ci.yml` and `.github/workflows/quality-followup.yml` limited `pull_request` events to base branch `main`. PRs #8–#18 target feature branches, so they were excluded from these configured pull-request workflows.

**Remediation in C17:** remove the PR base-branch filter; add pushes to `feature/**` and manual dispatch for the build/test workflow. Quality follow-up also runs for feature-branch pushes and all PR base branches. The change will only govern PR events after the updated workflow exists in the target branch; the current C17 stacked PR cannot retroactively change the workflow loaded from its base.

### F-02 — README development status was stale (MEDIUM)

The top status claimed C7 was in progress, despite the repository branch carrying C8–C16 changes. Its quality section cited an older 127-test count and treated C6 evidence as current-head CI proof.

**Remediation in C17:** replace this with explicit, evidence-qualified status: C6 local/sandbox validation described in PR #7; C7–C16 source/route review only, not build/test-verified; hosted CI failures have not exposed runner steps/logs.

### F-03 — Profile v1-to-v2 migration has no executable regression test (HIGH)

C15 changes profile serialization (15-byte v1 to 16-byte v2) and reads the legacy format inside SDL-bound `GameApplication.cpp`. Existing headless tests do not exercise that migration path. Source review indicates the conversion, bounds checks and CRC offsets, but that is insufficient for a release-critical persistence migration.

**Remediation in C18:** extracted the codec into a testable, SDL-independent source/header and added fixtures for v1 migration, v2 round-trip and 16-bit masks, CRC failure, malformed lengths, invalid flags/bounds and unchanged output on failure. Tests are authored but not executed yet; validation remains pending CI.

### F-04 — Campaign branch has no verified full-head build/test evidence (HIGH)

C7–C16 add/alter levels, UI, Echo behavior and profile progression. Deterministic route tests exist in source, but the current stacked head has not been compiled or had CTest run. The PR #7 description reports local C6 Linux builds/tests and Android APK builds, while hosted Actions at its current head failed before runner steps; Android runtime remains untested.

**Required integration gate:** run the full desktop Debug/Release, headless, sanitizers, UI automation and campaign tests on the integrated head; investigate actionable failures rather than treating empty-runner failures as project failures.

### F-05 — Human puzzle playtesting and Android runtime are absent (RELEASE BLOCKER)

Route tests can prove the intended deterministic command sequences, but not teaching clarity, alternative/softlock behavior, visual readability, touch ergonomics, Android lifecycle or hardware frame pacing.

**Required release gate:** playtest all ten chapters; Android emulator/device testing including lifecycle, touch, audio and haptics; signed release build and clean-install test.

## C17 remediation completed

- CI triggers widened to `main` and `feature/**` pushes; PR trigger is no longer restricted to `main`.
- Added `workflow_dispatch` to build/test.
- README status corrected to reflect C6 evidence and C7–C16 validation limitations.
- Audit findings and integration gates recorded.

## CI runner incident follow-up (2026-11-21)

- C18 Build-and-test run `44937818953` and Quality follow-up run `44937818932` are reported failed.
- A retry of failed jobs was requested. Retry job records still have no steps (`steps: []`), and job logs are unavailable (404 `BlobNotFound`).
- No compile/test step appears to have started in the accessible job payloads. The same pattern is present in the C6 PR #7 run `44822291078` (nine jobs), so this is not specific to C18. Treat it as an infrastructure/Actions availability issue pending confirmation, not a source-code diagnosis. Root cause remains unknown.
- The workflow file was inspected and its triggers are configured for `feature/**` pushes, all pull-request base branches, and `workflow_dispatch`. This connector has no dispatch action, so an explicit manual run could not be started.
- Next operational action: inspect repository Settings → Actions (workflow permissions, Actions enabled, runner/billing availability) and GitHub Status for Actions incidents; then trigger a fresh run. No source changes should be made solely to address this runner-level failure.

## Recommended integration order (no merges performed)

1. Recover/understand hosted CI runner failures.
2. Run C18 profile codec tests and fix any failures (F-03 remediation is implemented but not yet execution-verified).
3. Integrate PR #7 (C6) to `main` only after owner review and validation.
4. Integrate PRs #8 → #9 → #10 → #11 → #12 → #13 → #14 → #16 → #17 → #18 in dependency order, validating each resulting head.
5. Perform full campaign QA and release gates (F-04/F-05).

Do not merge stacked children out of order or close them as though their changes were already integrated.
