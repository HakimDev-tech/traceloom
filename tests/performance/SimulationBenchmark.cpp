#include "tle/simulation/Simulation.hpp"
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>

int main(int argc, char** argv) {
    const std::uint64_t ticks = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 100000;
    if (ticks == 0 || ticks > 10000000) {
        std::cerr << "ticks must be in [1, 10000000]\n";
        return 2;
    }
    constexpr int repetitions = 5;
    double totalSeconds = 0.0;
    for (int repetition = 0; repetition < repetitions; ++repetition) {
        tle::simulation::Simulation sim{tle::simulation::SimulationState{0, 0}};
        const auto begin = std::chrono::steady_clock::now();
        for (std::uint64_t tick = 1; tick <= ticks; ++tick) {
            if (sim.Schedule({tick, 1, 1}) != tle::simulation::SimulationError::None) {
                std::cerr << "command scheduling failed\n";
                return 1;
            }
            if (!sim.Advance().Succeeded()) {
                std::cerr << "simulation advance failed\n";
                return 1;
            }
        }
        const auto end = std::chrono::steady_clock::now();
        const double seconds = std::chrono::duration<double>(end - begin).count();
        totalSeconds += seconds;
        if (sim.GetState().GetTick() != ticks || sim.GetState().GetValue() != static_cast<std::int64_t>(ticks)) {
            std::cerr << "benchmark correctness invariant failed\n";
            return 1;
        }
        std::cout << "rep=" << repetition + 1 << " ticks=" << ticks
                  << " elapsed_seconds=" << std::fixed << std::setprecision(6) << seconds
                  << " ticks_per_second=" << std::setprecision(2) << (ticks / seconds) << '\n';
    }
    const double mean = totalSeconds / repetitions;
    std::cout << "summary repetitions=" << repetitions << " mean_seconds=" << std::fixed
              << std::setprecision(6) << mean << " mean_ticks_per_second=" << std::setprecision(2)
              << (ticks / mean) << '\n';
    return 0;
}
