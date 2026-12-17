#include "tle/gameplay/Echo.hpp"
#include "tle/gameplay/GameplayTapeRecorder.hpp"

#include <gtest/gtest.h>

namespace tle::gameplay {
namespace {

World MakeCanonicalInteractionWorld(EntityId& player, EntityId& target) {
    World world{4, 3};
    EntityDescriptor actor{};
    actor.position = {0, 0};
    actor.actor = ActorKind::Player;
    actor.canInteract = true;
    actor.interactionRange = 1;
    actor.collider = {true, true, false, 1, 0xffffffffU};
    player = world.Spawn(actor).id;

    EntityDescriptor mechanism{};
    mechanism.position = {1, 0};
    mechanism.mechanism = MechanismKind::Switch;
    target = world.Spawn(mechanism).id;
    return world;
}

TEST(TypedGameplayLifecycle, RecordsConfirmedInteractionAndReplaysItAsEcho) {
    constexpr const char* levelId = "campaign/1";
    constexpr std::uint64_t fingerprint = 0x9f72b1a4ULL;
    EntityId originalPlayer{}, originalTarget{};
    World recordingWorld = MakeCanonicalInteractionWorld(originalPlayer, originalTarget);
    ASSERT_TRUE(originalPlayer.IsValid());
    ASSERT_TRUE(originalTarget.IsValid());

    GameplayTapeRecorder recorder;
    ASSERT_EQ(recorder.Start(levelId, fingerprint, recordingWorld.Tick(),
                             originalPlayer, {0, 0}),
              GameplayTapeRecorderError::None);

    GameplayCommand interaction{};
    interaction.targetTick = 1;
    interaction.order = 1;
    interaction.kind = CommandKind::Interact;
    interaction.actor = originalPlayer;
    ASSERT_EQ(recordingWorld.Queue(interaction), WorldError::None);

    const auto recordedStep = recordingWorld.Advance();
    ASSERT_TRUE(recordedStep.Succeeded());
    ASSERT_EQ(recordedStep.commandResults.size(), 1U);
    ASSERT_TRUE(recordedStep.commandResults[0].Accepted());
    ASSERT_EQ(recordedStep.commandResults[0].resolvedTarget, originalTarget);
    ASSERT_EQ(recorder.Record(recordedStep.commandResults[0]),
              GameplayTapeRecorderError::None);
    ASSERT_EQ(recorder.Finalize(recordingWorld.Tick()), GameplayTapeRecorderError::None);
    ASSERT_NE(recorder.GetTape(), nullptr);

    EntityId replayPlayer{}, replayTarget{};
    World replayWorld = MakeCanonicalInteractionWorld(replayPlayer, replayTarget);
    ASSERT_EQ(replayPlayer, originalPlayer);
    ASSERT_EQ(replayTarget, originalTarget);
    TypedEchoSystem echoes;
    const auto spawned = echoes.Spawn(replayWorld, *recorder.GetTape(), {0, 0},
                                      levelId, fingerprint);
    ASSERT_TRUE(spawned.Succeeded());

    AdvanceResult replayStep{};
    ASSERT_EQ(echoes.Advance(replayWorld, &replayStep), WorldError::None);
    EXPECT_TRUE(replayWorld.Get(replayTarget)->active);
    ASSERT_EQ(replayStep.commandResults.size(), 1U);
    EXPECT_EQ(replayStep.commandResults[0].command.actor, spawned.actor);
    EXPECT_EQ(replayStep.commandResults[0].resolvedTarget, replayTarget);
    ASSERT_EQ(echoes.Status().size(), 1U);
    EXPECT_EQ(echoes.Status()[0].state, TypedEchoState::Completed);
}

} // namespace
} // namespace tle::gameplay
