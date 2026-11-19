# Fuzzing Guide

The repository provides two Clang libFuzzer targets for the TLER recording decoder and TLES save decoder. Parser dependencies are compiled with `-fsanitize=fuzzer-no-link` so coverage feedback comes from the decoder/library code, not only the harness. Accepted inputs must satisfy serialization round-trip invariants; TLES accepted inputs are also restored into a temporary World/EchoSystem.

## Build
```sh
CC=clang CXX=clang++ cmake -S . -B build/fuzz -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DTLE_BUILD_GAME=OFF -DTLE_BUILD_TESTS=OFF \
  -DTLE_BUILD_FUZZERS=ON -DTLE_ENABLE_SANITIZERS=ON
cmake --build build/fuzz --parallel
```

## Run
```sh
mkdir -p build/fuzz/corpus-tler && cp -R tests/fuzz/corpus/tler/. build/fuzz/corpus-tler/ && ./build/fuzz/tests/fuzz/tle_fuzz_recording build/fuzz/corpus-tler -runs=1500
mkdir -p build/fuzz/corpus-tles && cp -R tests/fuzz/corpus/tles/. build/fuzz/corpus-tles/ && ./build/fuzz/tests/fuzz/tle_fuzz_save build/fuzz/corpus-tles -runs=1500
```

Seed corpora contain valid empty and non-empty TLER recordings, plus empty and one-player TLES saves, to reach the deeper parser paths. The harnesses round-trip accepted input and exercise replay or save restore. CI runs short smoke campaigns; for longer sessions, use a larger run count and preserve discovered crash artifacts separately from the checked-in seed corpus.
