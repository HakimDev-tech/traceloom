#pragma once
#include "tle/simulation/Tick.hpp"
#include <cstdint>
namespace tle::simulation {
class SimulationState final {
public:
    constexpr SimulationState() noexcept = default;
    constexpr explicit SimulationState(std::int64_t value) noexcept : value_(value) {}
    constexpr SimulationState(Tick completedTick, std::int64_t value) noexcept : tick_(completedTick), value_(value) {}
    [[nodiscard]] constexpr Tick GetTick() const noexcept { return tick_; }
    [[nodiscard]] constexpr std::int64_t GetValue() const noexcept { return value_; }
    [[nodiscard]] constexpr bool operator==(const SimulationState&) const noexcept = default;
private:
    friend class Simulation;
    Tick tick_{kInitialTick};
    std::int64_t value_{0};
};
} // namespace tle::simulation
