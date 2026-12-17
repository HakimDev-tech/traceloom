#include "tle/gameplay/GameplayTapeRecorder.hpp"

#include <utility>

namespace tle::gameplay {

GameplayTapeRecorderError GameplayTapeRecorder::Start(
    std::string levelId,
    std::uint64_t levelFingerprint,
    std::uint64_t initialTick,
    EntityId actor,
    Cell actorSpawn) {
    if (recording_ || finalized_) return GameplayTapeRecorderError::InvalidState;
    if (!actor.IsValid()) return GameplayTapeRecorderError::InvalidActor;

    GameplayTape candidate{};
    candidate.levelId = std::move(levelId);
    candidate.levelFingerprint = levelFingerprint;
    candidate.initialTick = initialTick;
    candidate.finalTick = initialTick;
    candidate.actorSpawn = actorSpawn;
    if (ValidateGameplayTape(candidate) != GameplayTapeError::None)
        return GameplayTapeRecorderError::TapeInvalid;

    tape_ = std::move(candidate);
    actor_ = actor;
    previousTick_ = initialTick;
    previousOrder_ = 0;
    hasPreviousAction_ = false;
    recording_ = true;
    finalized_ = false;
    return GameplayTapeRecorderError::None;
}

GameplayTapeRecorderError GameplayTapeRecorder::Record(const CommandExecutionResult& outcome) {
    if (!recording_ || finalized_) return GameplayTapeRecorderError::InvalidState;
    const auto& command = outcome.command;
    if (command.actor != actor_) return GameplayTapeRecorderError::WrongActor;
    if (!outcome.Accepted()) return GameplayTapeRecorderError::None;
    if (command.targetTick <= tape_.initialTick ||
        command.targetTick - tape_.initialTick > kMaxGameplayTapeTickSpan)
        return GameplayTapeRecorderError::InvalidTick;
    if (hasPreviousAction_ &&
        (command.targetTick < previousTick_ ||
         (command.targetTick == previousTick_ && command.order <= previousOrder_)))
        return GameplayTapeRecorderError::InvalidCommand;

    GameplayTapeAction action{};
    action.targetTick = command.targetTick;
    action.order = command.order;
    switch (command.kind) {
        case CommandKind::Move:
            if (static_cast<std::uint8_t>(command.direction) >
                static_cast<std::uint8_t>(Direction::West))
                return GameplayTapeRecorderError::InvalidCommand;
            action.kind = GameplayActionKind::Move;
            action.direction = command.direction;
            break;
        case CommandKind::Interact:
            action.kind = GameplayActionKind::Interact;
            action.target = outcome.resolvedTarget;
            if (!action.target.IsValid()) return GameplayTapeRecorderError::InvalidCommand;
            break;
        default:
            return GameplayTapeRecorderError::InvalidCommand;
    }

    tape_.actions.push_back(action);
    previousTick_ = command.targetTick;
    previousOrder_ = command.order;
    hasPreviousAction_ = true;
    return GameplayTapeRecorderError::None;
}

GameplayTapeRecorderError GameplayTapeRecorder::Finalize(std::uint64_t finalTick) {
    if (!recording_ || finalized_) return GameplayTapeRecorderError::InvalidState;
    if (finalTick < tape_.initialTick ||
        finalTick - tape_.initialTick > kMaxGameplayTapeTickSpan ||
        (hasPreviousAction_ && previousTick_ > finalTick))
        return GameplayTapeRecorderError::InvalidTick;

    tape_.finalTick = finalTick;
    if (ValidateGameplayTape(tape_) != GameplayTapeError::None)
        return GameplayTapeRecorderError::TapeInvalid;
    recording_ = false;
    finalized_ = true;
    return GameplayTapeRecorderError::None;
}

} // namespace tle::gameplay
