# C18 Status — Profile Persistence Hardening

## Outcome
C18 resolves the audit's testability gap for the user profile persistence format. No gameplay feature added and no PR merged.

## Changes
- Extracted the profile data model and binary encode/decode into SDL-independent `traceloom::content::profile`.
- Added `ProfileCodec.hpp/.cpp` to `traceloom_content`.
- `ProfileStore` in the SDL app delegates to codec. Valid v1 files are loaded into memory and subsequently written in v2 format.
- Added seven unit cases covering v2 round-trip/full 16-bit mask, v1 migration/re-encode, v1 CRC corruption, v2 CRC corruption, truncated/unexpected lengths, v1/v2 bounds and invalid flags/unknown version.

## Validation status
- Source and test files reviewed via GitHub API.
- Layout/CRC offsets reviewed against legacy v1 (15 bytes) and v2 (16 bytes).
- Independent Python reference calculation confirmed the legacy fixture is 15 bytes (CRC `0xf391f32d`) and the v2 layout is 16 bytes with CRC stored at bytes 12–15 (CRC `0x5ffe0259`). This checks the expected layout, not the C++ implementation. C++ compilation and actual test execution **not performed**.
- CI result not claimed.

## CI runner incident (2026-11-21)
- Build-and-test run `44937818953` and quality-follow-up run `44937818932` were associated with this head.
- Build-and-test retry was requested for the failed jobs. The retry completed with all jobs marked failed, but GitHub exposed no job steps (`steps: []`) and no job log URLs; log download returned `BlobNotFound`/404.
- This is evidence of a runner/workflow execution infrastructure failure before actionable job steps, not evidence that C++ compilation or tests failed. Root cause is not established; check repository Actions availability/billing/runner service before changing source to address the failure.
- Workflow YAML was reviewed; triggers include feature-branch pushes, unrestricted PR targets, and manual dispatch. The connector exposes no workflow-dispatch action, so manual dispatch could not be initiated here.
- The same no-steps/no-log pattern is present in C6 PR #7 run `44822291078` across its nine jobs, indicating the issue predates C18 and is not isolated to the profile-codec change.
- Additional rerun on 2026-11-21: Build-and-test `44938326133` (9 jobs) and Quality follow-up `44938326127` (5 jobs) again failed with no step/log metadata. The official GitHub Status page reported all systems, including Actions, operational at inspection time; this does not explain repository-specific failures. Root cause remains unknown.

## Remaining gates
- Execute the new codec tests and full headless suite on a real CI runner.
- Full C7–C18 build/test; campaign human playtest; Android runtime, signing and clean-install.
