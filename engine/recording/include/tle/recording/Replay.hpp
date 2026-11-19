#pragma once
#include "tle/recording/Recording.hpp"
#include "tle/simulation/Simulation.hpp"
#include <cstddef>

namespace tle::recording {
enum class ReplayState { Idle, Running, Completed, Stopped, Failed };
enum class ReplayError { None, InvalidState, InvalidRecording, SimulationFailure };
struct ReplayStatus final {
    ReplayState state{ReplayState::Idle};
    simulation::Tick initialTick{0};
    simulation::Tick currentTick{0};
    simulation::Tick finalTick{0};
    std::size_t commandCursor{0};
    std::size_t commandCount{0};
    ReplayError error{ReplayError::None};
};
struct ReplayAdvanceResult final {
    ReplayError error{ReplayError::None};
    simulation::AdvanceResult simulationResult{};
    [[nodiscard]] bool Succeeded() const noexcept { return error==ReplayError::None; }
};
class Replay final {
public:
    [[nodiscard]] ReplayError Start(const RecordingData& recording);
    [[nodiscard]] ReplayAdvanceResult Advance();
    [[nodiscard]] ReplayError Stop() noexcept;
    [[nodiscard]] ReplayError Reset();
    [[nodiscard]] ReplayStatus GetStatus() const noexcept;
    [[nodiscard]] const simulation::SimulationState& GetSimulationState() const noexcept { return simulation_.GetState(); }
private:
    RecordingData recording_{};
    simulation::Simulation simulation_{};
    ReplayState state_{ReplayState::Idle};
    ReplayError error_{ReplayError::None};
    std::size_t cursor_{0};
};
} // namespace tle::recording
