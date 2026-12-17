#include "tle/gameplay/GameplayTape.hpp"

#include <gtest/gtest.h>

namespace tle::gameplay {
namespace {
GameplayTape ValidTape() {
    GameplayTape tape{};
    tape.levelId = "archive/residue";
    tape.levelFingerprint = 0x8f31a2ULL;
    tape.initialTick = 0;
    tape.finalTick = 8;
    tape.actorSpawn = {1, 2};
    tape.actions = {
        {1, 1, GameplayActionKind::Move, Direction::East, {}},
        {3, 1, GameplayActionKind::Interact, Direction::North, {7, 2}},
        {3, 2, GameplayActionKind::Move, Direction::North, {}}
    };
    return tape;
}

TEST(GameplayTape, AcceptsCanonicalTypedActions) {
    EXPECT_EQ(ValidateGameplayTape(ValidTape()), GameplayTapeError::None);
}

TEST(GameplayTape, RequiresStableLevelIdentity) {
    auto tape = ValidTape();
    tape.levelFingerprint = 0;
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::MissingLevelIdentity);
}

TEST(GameplayTape, RejectsOutOfRangeTicks) {
    auto tape = ValidTape();
    tape.actions[0].targetTick = tape.initialTick;
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::InvalidTickRange);
    tape = ValidTape();
    tape.finalTick = tape.initialTick + kMaxGameplayTapeTickSpan + 1;
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::InvalidTickRange);
}

TEST(GameplayTape, RequiresExactTargetForInteractions) {
    auto tape = ValidTape();
    tape.actions[1].target = {};
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::MissingTarget);
}

TEST(GameplayTape, MovementCannotCarryAnInteractionTarget) {
    auto tape = ValidTape();
    tape.actions[0].target = {9, 1};
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::UnexpectedTarget);
}

TEST(GameplayTape, RejectsDuplicateOrNonCanonicalOrdering) {
    auto tape = ValidTape();
    tape.actions[2].order = tape.actions[1].order;
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::DuplicateOrder);
    tape = ValidTape();
    std::swap(tape.actions[0], tape.actions[1]);
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::NonCanonicalOrder);
}

TEST(GameplayTape, RejectsUnknownSchemaAndActionKinds) {
    auto tape = ValidTape();
    tape.schemaVersion = 2;
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::UnsupportedSchema);
    tape = ValidTape();
    tape.actions[0].kind = static_cast<GameplayActionKind>(255);
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::InvalidAction);
}

TEST(GameplayTape, EnforcesResourceLimit) {
    auto tape = ValidTape();
    tape.actions.resize(kMaxGameplayTapeCommands + 1);
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::ResourceLimit);
}
} // namespace
} // namespace tle::gameplay
