# Hardening Follow-up

## Purpose
This follow-up automates higher-duration parser fuzzing and dependency-maintenance visibility without representing scheduled checks as already completed.

## Extended fuzzing
- Weekly schedule: Mondays at 03:23 UTC.
- Manual trigger: workflow_dispatch.
- 100,000 runs per parser target (TLER and TLES), with ASan/UBSan.
- Each target uses the checked-in seed corpus copied to a disposable campaign corpus.
- Crash artifacts and evolved corpora are retained for 30 days when the workflow reaches artifact upload.

The regular pull-request fuzz smoke test remains a fast gate. The extended campaign is a scheduled/manual signal and does not block ordinary PRs.

## Post-merge validation
The main CI workflow already runs on pushes to `main`; a merge therefore triggers the full nine-job matrix. The PR workflow run is not a substitute for that post-merge run. The validation matrix must record the merge-commit run separately.

## Dependency updates
Dependabot checks GitHub Actions weekly and opens update PRs. CMake FetchContent dependencies (SDL3 and GoogleTest) are pinned to commit hashes in `CMakeLists.txt`; their updates remain reviewed manually because the ecosystem does not provide a dependable automatic CMake FetchContent update path here.

## Still requires engineering follow-up
- A reproducible benchmark harness and baseline across supported compilers/platforms.
- Cross-platform replay equivalence using canonical fixture files and byte-level comparison (not just same-platform deterministic tests).
- SDL event/focus integration testing under a virtual display or dedicated platform runner.
- SBOM generation and vulnerability scanning for the fetched CMake dependencies.
- Explicitly document callback contracts or provide deferred side-effect/event-outbox APIs if rollback-safe external effects become a requirement.

These are not marked complete merely because the workflows and notes exist.
