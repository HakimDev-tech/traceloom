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
| GCC `-fanalyzer` headless compile | PASS | Build completed; 93 libstdc++ allocator false-positive diagnostics |
| GCC engine coverage summary | PASS | 91.0% lines; 94.3% functions; 59.2% branches |
| TLER libFuzzer smoke | PASS | 1,500 runs |
| TLES libFuzzer smoke | PASS | 1,500 runs |

Coverage applies to engine modules and excludes `engine/platform`; no coverage threshold is configured.

## Not validated / residual

| Validation | Status | Evidence |
|---|---|---|
| Live SDL keyboard/focus test | NOT APPLICABLE to hosted CI / not run | Platform adapter compiles; physical input not exercised |
| Long-duration fuzz campaign | PARTIAL | 1,500-run smoke per parser only |
| Performance benchmarks | PARTIAL | No benchmark suite or measured baseline |
| Cross-platform deterministic replay comparison | PARTIAL | Determinism tests exist; bit-identical replay across platforms not demonstrated |
| ThreadSanitizer | NOT APPLICABLE | Core is currently single-threaded |
| Dependency vulnerability scan / SBOM | PARTIAL | Not configured |

This matrix is tied to the cited code/test commit and CI run. A subsequent documentation-only commit and post-merge main CI run are tracked in the chantier report.
