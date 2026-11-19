# Simulation microbenchmark

Build with `-DTLE_BUILD_BENCHMARKS=ON`. The benchmark schedules one integer-delta command and advances one tick per iteration, checks final state correctness, and reports five repetitions with elapsed time and throughput.

This is a **microbenchmark of the simulation scheduler**, not a game-level performance claim. Compare only results from the same runner class/compiler/build configuration; hosted-runner timing is noisy. The CI job uploads raw output for historical comparison and intentionally does not enforce a percentage regression threshold until stable baselines exist.
