#include "tle/recording/Replay.hpp"
#include <utility>
namespace tle::recording {
ReplayError Replay::Start(const RecordingData& recording) {
    if(state_==ReplayState::Running)return ReplayError::InvalidState;
    const auto valid=Validate(recording);
    if(valid!=RecordingError::None){state_=ReplayState::Failed;error_=ReplayError::InvalidRecording;return error_;}
    auto candidateRecording=recording;
    simulation::Simulation candidateSimulation{candidateRecording.initialState};
    for(const auto& entry:candidateRecording.commands) {
        if(candidateSimulation.Schedule(entry.command)!=simulation::SimulationError::None) {
            state_=ReplayState::Failed;error_=ReplayError::InvalidRecording;return error_;
        }
    }
    recording_=std::move(candidateRecording);simulation_=std::move(candidateSimulation);cursor_=0;error_=ReplayError::None;
    state_=recording_.finalTick==recording_.initialState.GetTick()?ReplayState::Completed:ReplayState::Running;
    return ReplayError::None;
}
ReplayAdvanceResult Replay::Advance() {
    if(state_!=ReplayState::Running)return {ReplayError::InvalidState,{}};
    const auto result=simulation_.Advance();
    if(!result.Succeeded()){state_=ReplayState::Failed;error_=ReplayError::SimulationFailure;return {error_,result};}
    cursor_+=result.appliedCommands;
    if(result.completedTick==recording_.finalTick)state_=ReplayState::Completed;
    return {ReplayError::None,result};
}
ReplayError Replay::Stop() noexcept {
    if(state_!=ReplayState::Running)return ReplayError::InvalidState;
    state_=ReplayState::Stopped;return ReplayError::None;
}
ReplayError Replay::Reset() {
    if(state_==ReplayState::Idle)return ReplayError::InvalidState;
    auto copy=recording_;state_=ReplayState::Idle;return Start(copy);
}
ReplayStatus Replay::GetStatus() const noexcept {
    return {state_,recording_.initialState.GetTick(),simulation_.GetState().GetTick(),
            recording_.finalTick,cursor_,recording_.commands.size(),error_};
}
} // namespace tle::recording
