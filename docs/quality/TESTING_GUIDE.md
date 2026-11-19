# Testing Guide

## Test suite
Tests use GoogleTest and are discovered by CTest. Headless tests deliberately do not require SDL3.

## Clean headless run
```sh
cmake --preset core-tests
cmake --build --preset core-tests --parallel
ctest --preset core-tests
```

## Sanitizers
Run the `core-sanitizers` preset with Clang to instrument engine and tests with ASan/UBSan. The CI sanitizer job is Linux-only; Windows native runtime behavior is separately covered by MSVC builds.

## Test categories
- Unit: core geometry, simulation, recording, input mapping.
- Integration: World command processing, mechanisms, Echo + Replay, save/restore.
- Regression: generation-safe entity reuse at capacity, callback system registration, failed atomic file replacement, input batch rollback.
- Boundary/negative: tick overflow, malformed binary formats, command/entity/resource limits, unsupported versions, corrupted checksums, invalid snapshots.
- Determinism: canonical serialization, ordered same-tick commands, repeated identical World inputs.

## Fuzzing invariants
Fuzz targets treat accepted parser data as properties: TLER must serialize/deserialize canonically and initialize Replay; TLES must serialize, deserialize and re-serialize to identical canonical bytes, and `RestoreSave` must succeed for accepted data. Property violations abort the harness for sanitizer/libFuzzer reporting.

## Test authoring rules
Tests should assert observable state and error results, not implementation details. Use deterministic fixtures, explicit cleanup, and regression tests for discovered defects. Avoid external services and real SDL input in headless tests.
