#include "tle/simulation/Simulation.hpp"
#include <algorithm>
#include <limits>
namespace tle::simulation {
SimulationError Simulation::Schedule(const ValueDeltaCommand& command) {
    if (command.targetTick <= state_.GetTick()) return SimulationError::CommandTargetsCurrentOrPastTick;
    if (command.delta == 0) return SimulationError::ZeroDeltaCommand;
    const auto duplicate = std::find_if(commands_.begin(), commands_.end(), [&command](const ValueDeltaCommand& queued) {
        return queued.targetTick == command.targetTick && queued.order == command.order;
    });
    if (duplicate != commands_.end()) return SimulationError::DuplicateCommandOrder;
    commands_.push_back(command);
    return SimulationError::None;
}
SimulationError Simulation::Cancel(Tick targetTick, std::uint64_t order) {
    const auto command = std::find_if(commands_.begin(), commands_.end(), [targetTick, order](const ValueDeltaCommand& queued) {
        return queued.targetTick == targetTick && queued.order == order;
    });
    if (command == commands_.end()) return SimulationError::CommandNotFound;
    commands_.erase(command);
    return SimulationError::None;
}
AdvanceResult Simulation::Advance() {
    const Tick currentTick = state_.GetTick();
    if (currentTick == kMaxTick) return {SimulationError::TickOverflow, currentTick, 0};
    const Tick nextTick = currentTick + 1;
    std::vector<ValueDeltaCommand> due;
    due.reserve(commands_.size());
    for (const auto& command : commands_) if (command.targetTick == nextTick) due.push_back(command);
    std::sort(due.begin(), due.end(), [](const auto& lhs, const auto& rhs) { return lhs.order < rhs.order; });
    std::int64_t candidate = state_.GetValue();
    constexpr auto minValue = std::numeric_limits<std::int64_t>::min();
    constexpr auto maxValue = std::numeric_limits<std::int64_t>::max();
    for (const auto& command : due) {
        if ((command.delta > 0 && candidate > maxValue - command.delta) ||
            (command.delta < 0 && candidate < minValue - command.delta)) {
            return {SimulationError::ValueOverflow, currentTick, 0};
        }
        candidate += command.delta;
    }
    state_.tick_ = nextTick;
    state_.value_ = candidate;
    commands_.erase(std::remove_if(commands_.begin(), commands_.end(), [nextTick](const auto& command) {
        return command.targetTick == nextTick;
    }), commands_.end());
    return {SimulationError::None, nextTick, due.size()};
}
} // namespace tle::simulation
