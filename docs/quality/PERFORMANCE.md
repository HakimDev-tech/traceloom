# Performance Notes

## Automated microbenchmark
`tests/performance/SimulationBenchmark.cpp` is an opt-in microbenchmark. It schedules one integer-delta command per tick and advances the simulation for 100,000 ticks (configurable), with five repetitions. It validates final tick/value and reports elapsed seconds and ticks/second.

Build/run:
```sh
cmake -S . -B build/benchmark -G Ninja -DCMAKE_BUILD_TYPE=Release -DTLE_BUILD_GAME=OFF -DTLE_BUILD_TESTS=OFF -DTLE_BUILD_BENCHMARKS=ON
cmake --build build/benchmark --target tle_simulation_benchmark --parallel
./build/benchmark/tle_simulation_benchmark 100000
```

CI records Release output on Ubuntu and uploads the raw report. Compare only similar runner/toolchain configurations. There is no hard regression gate yet; hosted-runner variance and the narrow scheduler workload make a universal threshold misleading. The benchmark does not represent end-to-end gameplay/rendering.

## Algorithmic observations
- Spawn scans alive entities and checks collisions; O(N).
- Entity destruction scans links and queued commands; O(N + Q).
- Collision queries scan slots; O(N), with stable sort of matches.
- Interactions scan candidates and sort by distance then EntityId; O(N log N).
- World advancement copies the complete World into a transactional candidate before each tick; O(world state), then scans queued commands and sorts due commands, O(Q + D log D), plus systems.
- Pressure-plate actor checks scan World slots per plate; worst-case O(N²).
- Snapshot validation checks solid overlaps pairwise; O(N²).
- Echo advancement snapshots World for rollback, adding another bounded state copy per Echo step.
- Save parsing/serialization is linear in encoded bytes and bounded by 32 MiB.

Limits: 4096 entity slots, 10000 queued gameplay commands, 64 systems, and 1024x1024 world dimensions. Profile representative levels and include spawn/restore, collision, mechanisms, command-heavy ticks, and Echo-heavy saves before optimizing.
