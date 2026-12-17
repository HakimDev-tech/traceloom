#include "tle/gameplay/GameplayTape.hpp"

#include <algorithm>
#include <limits>

namespace tle::gameplay {

GameplayTapeError ValidateGameplayTape(const GameplayTape& tape) noexcept {
    if (tape.schemaVersion != 1) return GameplayTapeError::UnsupportedSchema;
    if (tape.levelId.empty() || tape.levelId.size() > 128 || tape.levelId.find('\\0') != std::string::npos || tape.levelFingerprint == 0)
        return GameplayTapeError::MissingLevelIdentity;
    if (tape.finalTick < tape.initialTick ||
        tape.finalTick - tape.initialTick > kMaxGameplayTapeTickSpan)
        return GameplayTapeError::InvalidTickRange;
    if (tape.actorSpawn.x < 0 || tape.actorSpawn.y < 0)
        return GameplayTapeError::InvalidSpawn;
    if (tape.actions.size() > kMaxGameplayTapeCommands)
        return GameplayTapeError::ResourceLimit;

    std::uint64_t previousTick = 0;
    std::uint64_t previousOrder = 0;
    bool first = true;
    for (const auto& action : tape.actions) {
        if (action.targetTick <= tape.initialTick || action.targetTick > tape.finalTick)
            return GameplayTapeError::InvalidTickRange;
        if (!first) {
            if (action.targetTick < previousTick ||
                (action.targetTick == previousTick && action.order <= previousOrder))
                return action.targetTick == previousTick && action.order == previousOrder
                    ? GameplayTapeError::DuplicateOrder
                    : GameplayTapeError::NonCanonicalOrder;
        }
        if (static_cast<std::uint8_t>(action.direction) > static_cast<std::uint8_t>(Direction::West))\n            return GameplayTapeError::InvalidAction;\n        switch (action.kind) {
            case GameplayActionKind::Move:
                if (static_cast<std::uint8_t>(action.direction) >
                    static_cast<std::uint8_t>(Direction::West))
                    return GameplayTapeError::InvalidAction;
                if (action.target.IsValid() || action.target.index != 0) return GameplayTapeError::UnexpectedTarget;
                break;
            case GameplayActionKind::Interact:
                if (!action.target.IsValid()) return GameplayTapeError::MissingTarget;
                break;
            default:
                return GameplayTapeError::InvalidAction;
        }
        previousTick = action.targetTick;
        previousOrder = action.order;
        first = false;
    }
    return GameplayTapeError::None;
}

} // namespace tle::gameplay
