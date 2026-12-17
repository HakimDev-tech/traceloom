#include "tle/gameplay/GameplayTapeRecorder.hpp"

#include <gtest/gtest.h>

namespace tle::gameplay {
namespace {

GameplayTapeRecorder StartRecorder() {
    GameplayTapeRecorder recorder;
    EXPECT_EQ(recorder.Start("archive/residue", 0x8f31a2ULL, 0, {2, 4}, {1, 2}),
              GameplayTapeRecorderError::None);
    return recorder;
}

TEST(GameplayTapeRecorder, RecordsOnlyAcceptedPlayerCommands) {
    auto recorder = StartRecorder();
    GameplayCommand rejected{1, 1, CommandKind::Move, {2, 4}, {}, Direction::East};
    EXPECT_EQ(recorder.Record({rejected, WorldError::Collision, {}}), GameplayTapeRecorderError::None);
    GameplayCommand accepted{2, 1, CommandKind::Move, {2, 4}, {}, Direction::North};
    EXPECT_EQ(recorder.Record({accepted, WorldError::None, {}}), GameplayTapeRecorderError::None);
    ASSERT_EQ(recorder.Finalize(3), GameplayTapeRecorderError::None);
    ASSERT_NE(recorder.GetTape(), nullptr);
    ASSERT_EQ(recorder.GetTape()->actions.size(), 1U);
    EXPECT_EQ(recorder.GetTape()->actions[0].targetTick, 2U);
    EXPECT_EQ(recorder.GetTape()->actions[0].direction, Direction::North);
}

TEST(GameplayTapeRecorder, CapturesTheExactResolvedInteractionTarget) {
    auto recorder = StartRecorder();
    GameplayCommand command{1, 7, CommandKind::Interact, {2, 4}, {}, Direction::North};
    EXPECT_EQ(recorder.Record({command, WorldError::None, {19, 3}}), GameplayTapeRecorderError::None);
    ASSERT_EQ(recorder.Finalize(1), GameplayTapeRecorderError::None);
    ASSERT_EQ(recorder.GetTape()->actions.size(), 1U);
    EXPECT_EQ(recorder.GetTape()->actions[0].kind, GameplayActionKind::Interact);
    EXPECT_EQ(recorder.GetTape()->actions[0].target, (EntityId{19, 3}));
}

TEST(GameplayTapeRecorder, RejectsInteractionsWithoutAResolvedTarget) {
    auto recorder = StartRecorder();
    GameplayCommand command{1, 1, CommandKind::Interact, {2, 4}, {}, Direction::North};
    EXPECT_EQ(recorder.Record({command, WorldError::None, {}}), GameplayTapeRecorderError::InvalidCommand);
    EXPECT_EQ(recorder.GetTape(), nullptr);
}

TEST(GameplayTapeRecorder, RejectsForeignActorsAndNonCanonicalExecutionOrder) {
    auto recorder = StartRecorder();
    GameplayCommand foreign{1, 1, CommandKind::Move, {9, 1}, {}, Direction::East};
    EXPECT_EQ(recorder.Record({foreign, WorldError::None, {}}), GameplayTapeRecorderError::WrongActor);
    GameplayCommand first{2, 4, CommandKind::Move, {2, 4}, {}, Direction::East};
    GameplayCommand second{2, 3, CommandKind::Move, {2, 4}, {}, Direction::West};
    EXPECT_EQ(recorder.Record({first, WorldError::None, {}}), GameplayTapeRecorderError::None);
    EXPECT_EQ(recorder.Record({second, WorldError::None, {}}), GameplayTapeRecorderError::InvalidCommand);
}

TEST(GameplayTapeRecorder, FinalizationIsRequiredBeforeTapeCanBeRead) {
    auto recorder = StartRecorder();
    EXPECT_EQ(recorder.GetTape(), nullptr);
    EXPECT_EQ(recorder.Finalize(0), GameplayTapeRecorderError::None);
    ASSERT_NE(recorder.GetTape(), nullptr);
    EXPECT_EQ(recorder.GetTape()->finalTick, 0U);
    EXPECT_EQ(recorder.Record({}), GameplayTapeRecorderError::InvalidState);
}

} // namespace
} // namespace tle::gameplay
