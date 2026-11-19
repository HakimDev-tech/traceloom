# Validation Matrix

## Baseline evidence
Chantier 5 baseline PR run [44589018107](https://github.com/HakimDev-tech/traceloom/actions/runs/44589018107) passed all nine jobs on commit `8e8c602d3a5a854a5dc492b6906cd62f613943b0`.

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

Coverage excludes `engine/platform`; no threshold is configured.

## New executable quality checks
The following are configured in the quality follow-up workflow and must be marked PASS only after its run is complete.

| Validation | Executable criterion |
|---|---|
| Simulation benchmark | Release benchmark builds, completes five repetitions, final state is correct; output artifact retained |
| Cross-platform determinism | Linux and Windows independently match canonical golden; artifact compare passes byte-for-byte |
| SDL platform smoke | Hidden SDL window + synthetic focus events + keyboard adapter poll passes on Linux and Windows |
| SPDX / OSV | Inventory script produces SPDX 2.3; scanner completes; report and SBOM artifact uploaded |

## CI controls
- Main CI: Windows/MSVC and Ubuntu/GCC Debug and Release, headless, ASan/UBSan, GCC analyzer, coverage, 1,500-run fuzz smoke.
- Extended fuzz: weekly/manual, 100,000 runs per decoder, ASan/UBSan and artifact retention.
- Dependabot: weekly Actions dependency update PRs.

## Open caveats
- Performance report is not an end-to-end game profile; no regression threshold.
- SDL smoke uses synthetic events; no physical keyboard coverage.
- SPDX inventory is limited to pinned Git sources and workflow Actions; it is not a complete final binary/transitive runtime SBOM.
- ThreadSanitizer is not in scope for current single-threaded core.
- CRC32 is not authentication and directory durability remains filesystem-dependent.
