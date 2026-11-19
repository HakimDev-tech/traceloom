#pragma once
#include "tle/simulation/Command.hpp"
#include "tle/simulation/SimulationState.hpp"
#include <cstddef>
#include <vector>
namespace tle::simulation {
enum class SimulationError { None, TickOverflow, CommandTargetsCurrentOrPastTick, ZeroDeltaCommand, DuplicateCommandOrder, CommandNotFound, ValueOverflow };
struct AdvanceResult final {
    SimulationError error{SimulationError::None};
    Tick completedTick{0};
    std::size_t appliedCommands{0};
    [[nodiscard]] constexpr bool Succeeded() const noexcept { return error == SimulationError::None; }
    [[nodiscard]] constexpr bool operator==(const AdvanceResult&) const noexcept = default;
};
class Simulation final {
public:
    constexpr Simulation() noexcept = default;
    constexpr explicit Simulation(SimulationState initialState) noexcept : state_(initialState) {}
    [[nodiscard]] const SimulationState& GetState() const noexcept { return state_; }
    [[nodiscard]] std::size_t PendingCommandCount() const noexcept { return commands_.size(); }
    [[nodiscard]] SimulationError Schedule(const ValueDeltaCommand& command);
    [[nodiscard]] SimulationError Cancel(Tick targetTick, std::uint64_t order);
    [[nodiscard]] AdvanceResult Advance();
private:
    SimulationState state_{};
    std::vector<ValueDeltaCommand> commands_{};
};
} // namespace tle::simulation
