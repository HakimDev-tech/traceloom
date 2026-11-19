# Validation Matrix

## Recorded validation

Code/test commit: `8e8c602d3a5a854a5dc492b6906cd62f613943b0`

PR CI run: [44589018107](https://github.com/HakimDev-tech/traceloom/actions/runs/44589018107)

All nine jobs on that commit completed successfully.

| Validation | Status | Result |
|---|---|---|
| Windows MSVC Debug build + CTest | PASS | 119/119 |
| Windows MSVC Release build + CTest | PASS | 119/119 |
| Ubuntu GCC Debug build + CTest | PASS | 119/119 |
| Ubuntu GCC Release build + CTest | PASS | 119/119 |
| Headless GCC build + CTest | PASS | 119/119 |
| Clang ASan + UBSan headless tests | PASS | 119/119 |
| GCC `-fanalyzer` headless compile | PASS | Build completed; 93 libstdc++ allocator warnings |
| GCC engine coverage summary | PASS | 91.0% lines; 94.3% functions; 59.2% branches |
| TLER libFuzzer smoke | PASS | 1,500 runs |
| TLES libFuzzer smoke | PASS | 1,500 runs |

Coverage applies to engine modules and excludes `engine/platform`; no threshold is configured.

## New automated controls (not yet evidenced by a run on this branch)
- Weekly/manual extended fuzz: 100,000 runs each for TLER and TLES, timeout bounds, ASan/UBSan, artifact retention 30 days.
- Dependabot weekly GitHub Actions dependency update PRs.
- Main CI is configured for `push` to `main`, so merges should trigger post-merge validation. Record that run separately after merge.

## Open validation work

| Validation | Status | Evidence / closure criterion |
|---|---|---|
| SDL event/focus integration | OPEN | Run tests with virtual display or dedicated interactive runner |
| Extended fuzz | CONFIGURED / NOT RUN | Successful scheduled or manual workflow run for both parsers |
| Performance | OPEN | Repeatable benchmark, baseline, and regression threshold |
| Cross-platform replay comparison | OPEN | Canonical fixtures compared byte-for-byte across Linux and Windows |
| ThreadSanitizer | NOT IN SCOPE | Core currently single-threaded |
| SBOM and dependency vulnerability scan | OPEN | Generate SBOM, scan pinned dependencies, review findings |

This document distinguishes previous evidence from newly configured controls. No scheduled campaign or post-merge run is claimed successful until the Actions result is recorded.
