#pragma once

#include "tle/gameplay/GameplayTape.hpp"

namespace tle::gameplay {

enum class GameplayTapeRecorderError : std::uint8_t {
    None,
    InvalidState,
    InvalidActor,
    WrongActor,
    InvalidCommand,
    InvalidTick,
    TapeInvalid
};

// Records only commands accepted by World::Advance. Interaction targets are
// captured from the resolved execution result, never inferred from proximity.
class GameplayTapeRecorder final {
public:
    [[nodiscard]] GameplayTapeRecorderError Start(
        std::string levelId,
        std::uint64_t levelFingerprint,
        std::uint64_t initialTick,
        EntityId actor,
        Cell actorSpawn);

    [[nodiscard]] GameplayTapeRecorderError Record(const CommandExecutionResult& outcome);
    [[nodiscard]] GameplayTapeRecorderError Finalize(std::uint64_t finalTick);

    [[nodiscard]] const GameplayTape* GetTape() const noexcept {
        return finalized_ ? &tape_ : nullptr;
    }
    [[nodiscard]] bool IsRecording() const noexcept { return recording_; }
    [[nodiscard]] bool IsFinalized() const noexcept { return finalized_; }

private:
    GameplayTape tape_{};
    EntityId actor_{};
    std::uint64_t previousTick_{0};
    std::uint64_t previousOrder_{0};
    bool hasPreviousAction_{false};
    bool recording_{false};
    bool finalized_{false};
};

} // namespace tle::gameplay
