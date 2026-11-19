# Validation Matrix

Validation is recorded against a commit SHA and CI run, not against a local developer configuration.

| Validation | Configured | Evidence |
|---|---:|---|
| Windows MSVC Debug build + CTest | Yes | CI job |
| Ubuntu GCC Debug build + CTest | Yes | CI job |
| Headless GCC build + CTest | Yes | CI job |
| Ubuntu GCC Release build + CTest | Yes | CI job |
| Windows MSVC Release build + CTest | Yes | CI job |
| Clang ASan + UBSan headless tests | Yes | CI job |
| GCC `-fanalyzer` headless compile | Yes | CI job |
| GCC engine coverage summary | Yes | CI job; no threshold set |
| TLER libFuzzer smoke | Yes | CI job |
| TLES libFuzzer smoke | Yes | CI job |
| Live SDL keyboard/focus test | No | Not run in hosted CI |
| Long-duration fuzz campaign | No | Smoke only |
| Performance benchmarks | No | No baseline measured |
| Cross-platform deterministic replay comparison | No | Not yet demonstrated |

The final chantier report must fill in run URLs, exact job conclusions, test counts, and commit IDs after PR and post-merge runs complete.
