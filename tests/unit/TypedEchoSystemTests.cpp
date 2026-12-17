#include "tle/gameplay/Echo.hpp"

#include <gtest/gtest.h>
#include <utility>

namespace tle::gameplay {
namespace {

EntityDescriptor MakePlayer(Cell cell) {
    EntityDescriptor descriptor{};
    descriptor.position = cell;
    descriptor.actor = ActorKind::Player;
    descriptor.canInteract = true;
    descriptor.collider = {true, true, false, 1, 0xffffffffU};
    return descriptor;
}

EntityDescriptor MakeSwitch(Cell cell) {
    EntityDescriptor descriptor{};
    descriptor.position = cell;
    descriptor.mechanism = MechanismKind::Switch;
    return descriptor;
}

GameplayTape MakeTape(std::uint64_t finalTick, std::vector<GameplayTapeAction> actions = {}) {
    GameplayTape tape{};
    tape.levelId = "archive/residue";
    tape.levelFingerprint = 0x8f31a2ULL;
    tape.initialTick = 0;
    tape.finalTick = finalTick;
    tape.actorSpawn = {0, 0};
    tape.actions = std::move(actions);
    return tape;
}

TEST(TypedEchoSystem, ReplaysTheExactRecordedInteractionTarget) {
    World world{4, 4};
    ASSERT_TRUE(world.Spawn(MakePlayer({3, 2})).id.IsValid());
    const auto first = world.Spawn(MakeSwitch({1, 0}));
    const auto recordedTarget = world.Spawn(MakeSwitch({0, 1}));
    ASSERT_TRUE(first.id.IsValid());
    ASSERT_TRUE(recordedTarget.id.IsValid());

    GameplayTape tape = MakeTape(1, {
        {1, 1, GameplayActionKind::Interact, Direction::North, recordedTarget.id}
    });
    TypedEchoSystem echoes;
    const auto spawned = echoes.Spawn(world, tape, {0, 0}, tape.levelId, tape.levelFingerprint);
    ASSERT_TRUE(spawned.Succeeded());

    AdvanceResult result{};
    ASSERT_EQ(echoes.Advance(world, &result), WorldError::None);
    ASSERT_EQ(world.Tick(), 1U);
    EXPECT_FALSE(world.Get(first.id)->active);
    EXPECT_TRUE(world.Get(recordedTarget.id)->active);
    ASSERT_EQ(echoes.Status().size(), 1U);
    EXPECT_EQ(echoes.Status()[0].cursor, 1U);
    EXPECT_EQ(echoes.Status()[0].state, TypedEchoState::Completed);
}

TEST(TypedEchoSystem, RejectedActionRollsBackWorldAndEveryCursor) {
    World world{5, 5};
    ASSERT_TRUE(world.Spawn(MakePlayer({4, 4})).id.IsValid());
    const auto distantTarget = world.Spawn(MakeSwitch({4, 3}));
    ASSERT_TRUE(distantTarget.id.IsValid());

    GameplayTape tape = MakeTape(1, {
        {1, 1, GameplayActionKind::Interact, Direction::North, distantTarget.id}
    });
    TypedEchoSystem echoes;
    ASSERT_TRUE(echoes.Spawn(world, tape, {0, 0}, tape.levelId, tape.levelFingerprint).Succeeded());
    const auto before = world.Snapshot();

    EXPECT_EQ(echoes.Advance(world), WorldError::InteractionRejected);
    EXPECT_EQ(world.Snapshot(), before);
    ASSERT_EQ(echoes.Status().size(), 1U);
    EXPECT_EQ(echoes.Status()[0].cursor, 0U);
    EXPECT_EQ(echoes.Status()[0].state, TypedEchoState::Running);
}

TEST(TypedEchoSystem, RejectsTapeFromAnotherLevelBeforeMutatingWorld) {
    World world{3, 3};
    ASSERT_TRUE(world.Spawn(MakePlayer({2, 2})).id.IsValid());
    const auto before = world.Snapshot();
    auto tape = MakeTape(0);
    TypedEchoSystem echoes;

    EXPECT_EQ(echoes.Spawn(world, tape, {0, 0}, "archive/handoff", tape.levelFingerprint).error,
              EchoError::InvalidRecording);
    EXPECT_EQ(world.Snapshot(), before);
    EXPECT_EQ(echoes.Count(), 0U);
}

TEST(TypedEchoSystem, AdvancesEmptyTapeUntilItsFinalTickWithoutDroppingTheEcho) {
    World world{3, 3};
    ASSERT_TRUE(world.Spawn(MakePlayer({2, 2})).id.IsValid());
    auto tape = MakeTape(2);
    TypedEchoSystem echoes;
    const auto spawned = echoes.Spawn(world, tape, {0, 0}, tape.levelId, tape.levelFingerprint);
    ASSERT_TRUE(spawned.Succeeded());

    ASSERT_EQ(echoes.Advance(world), WorldError::None);
    ASSERT_EQ(echoes.Status()[0].state, TypedEchoState::Running);
    ASSERT_EQ(echoes.Advance(world), WorldError::None);
    EXPECT_EQ(echoes.Status()[0].state, TypedEchoState::Completed);
    ASSERT_NE(world.Get(spawned.actor), nullptr);
    EXPECT_TRUE(world.Get(spawned.actor)->enabled);
}

TEST(TypedEchoSystem, ReplaysNewestTakeBeforeEarlierEchoesAtTheSameTick) {
    World world{4, 4};
    ASSERT_TRUE(world.Spawn(MakePlayer({3, 3})).id.IsValid());
    const auto target = world.Spawn(MakeSwitch({0, 1}));
    ASSERT_TRUE(target.id.IsValid());

    const auto makeInteractionTape = [&target]() {
        return MakeTape(1, {
            {1, 1, GameplayActionKind::Interact, Direction::North, target.id}
        });
    };

    TypedEchoSystem echoes;
    const auto older = echoes.Spawn(world, makeInteractionTape(), {0, 0},
                                    "archive/residue", 0x8f31a2ULL);
    ASSERT_TRUE(older.Succeeded());
    const auto newer = echoes.Spawn(world, makeInteractionTape(), {0, 0},
                                    "archive/residue", 0x8f31a2ULL);
    ASSERT_TRUE(newer.Succeeded());

    const auto snapshots = echoes.Snapshot();
    ASSERT_EQ(snapshots.size(), 2U);
    EXPECT_EQ(snapshots[0].actor, older.actor);
    EXPECT_EQ(snapshots[1].actor, newer.actor);

    TypedEchoSystem restored;
    ASSERT_EQ(restored.Restore(world, snapshots, "archive/residue", 0x8f31a2ULL),
              EchoError::None);
    AdvanceResult result{};
    ASSERT_EQ(restored.Advance(world, &result), WorldError::None);
    ASSERT_EQ(result.commandResults.size(), 2U);
    EXPECT_EQ(result.commandResults[0].command.actor, newer.actor);
    EXPECT_EQ(result.commandResults[1].command.actor, older.actor);
}

} // namespace
} // namespace tle::gameplay
