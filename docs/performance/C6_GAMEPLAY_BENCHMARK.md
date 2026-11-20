# C6 gameplay performance benchmark

The optional benchmark builds a headless Level 3 World, spawns the maximum four Echoes with a 64-tick tape, then advances the gameplay World for 100,000 ticks.

Run:
```sh
cmake -S . -B build/benchmark -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DTLE_BUILD_GAME=OFF -DTLE_BUILD_TESTS=OFF -DTLE_BUILD_BENCHMARKS=ON
cmake --build build/benchmark --target tle_gameplay_benchmark --parallel
./build/benchmark/tle_gameplay_benchmark
```

The CI workflow archives raw measurements. It reports elapsed time, ticks/second and average microseconds/tick. This isolates simulation/Echo overhead; it does not measure SDL rendering, input latency, audio, frame pacing or Android device performance. No universal pass threshold is enforced because runner hardware varies. A baseline should be compared on the same runner/image and compiler.
