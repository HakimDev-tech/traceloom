#include "traceloom/LevelCatalog.hpp"
#include "tle/gameplay/Echo.hpp"
#include "tle/gameplay/Save.hpp"

#include <gtest/gtest.h>

namespace {
using namespace tle::gameplay;

TEST(Campaign, AllDefinitionsValidateAndInitialize) {
    const auto levels = traceloom::content::Campaign();
    ASSERT_EQ(levels.size(), 3U);
    for (const auto& level : levels) {
        EXPECT_EQ(ValidateLevel(level.data), LevelError::None) << level.data.name;
        const auto initialized = InitializeLevel(level.data);
        ASSERT_TRUE(initialized.Succeeded()) << level.data.name;
        EntityId player{};
        for(const auto id:initialized.world.Entities()){const auto*entity=initialized.world.Get(id);if(entity&&entity->actor==ActorKind::Player){player=id;break;}}
        ASSERT_TRUE(player.IsValid());
        EXPECT_TRUE(initialized.world.CanOccupy(level.playerStart,player));
        EXPECT_FALSE(initialized.world.IsBlocked(level.goal));
    }
}

TEST(Campaign, FirstPuzzleEchoCanHoldThePressurePlateAfterItsTapeEnds) {
    const auto& level = traceloom::content::Campaign().front();
    auto initialized = InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world = std::move(initialized.world);
    const auto entities = world.Entities();
    EntityId player{};
    EntityId plate{};
    EntityId door{};
    for (const auto id : entities) {
        const auto* entity = world.Get(id);
        if (entity->actor == ActorKind::Player) player = id;
        if (entity->mechanism == MechanismKind::PressurePlate) plate = id;
        if (entity->mechanism == MechanismKind::Door) door = id;
    }
    ASSERT_TRUE(player.IsValid()); ASSERT_TRUE(plate.IsValid()); ASSERT_TRUE(door.IsValid());

    recording::RecordingData tape{};
    tape.initialState = simulation::SimulationState{0, 0};
    tape.finalTick = 4;
    tape.commands = {
        {{1, 1, static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{2, 2, static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{3, 3, static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{4, 4, static_cast<std::int64_t>(EchoAction::MoveSouth)}}
    };
    EchoSystem echoes;
    const auto spawned = echoes.Spawn(world, tape, level.playerStart);
    ASSERT_TRUE(spawned.Succeeded());
    for (int tick = 0; tick < 4; ++tick) ASSERT_EQ(echoes.Advance(world), WorldError::None);
    const auto* echo = world.Get(spawned.actor);
    ASSERT_NE(echo, nullptr);
    EXPECT_EQ(echo->position, (Cell{5, 3}));
    EXPECT_TRUE(echo->enabled);
    EXPECT_EQ(echoes.Snapshot().front().state, EchoState::Completed);
    EXPECT_TRUE(world.Get(plate)->active);
    EXPECT_TRUE(world.Get(door)->open);
    ASSERT_TRUE(world.Advance().Succeeded());
    EXPECT_TRUE(world.Get(plate)->active);
    EXPECT_TRUE(world.Get(door)->open);
    EXPECT_TRUE(world.Get(plate)->active);
    EXPECT_TRUE(world.Get(door)->open);
    SaveData save{world.Snapshot(), echoes.Snapshot()};
    std::vector<std::uint8_t> bytes;
    ASSERT_EQ(SerializeSave(save, bytes), SaveError::None);
    SaveData decoded{};
    ASSERT_EQ(DeserializeSave(bytes, decoded), SaveError::None);
    auto fresh = InitializeLevel(level.data);
    ASSERT_TRUE(fresh.Succeeded());
    EchoSystem restoredEchoes;
    ASSERT_EQ(RestoreSave(fresh.world, restoredEchoes, decoded), SaveError::None);
    EXPECT_TRUE(fresh.world.Get(plate)->active);
    EXPECT_TRUE(fresh.world.Get(door)->open);
    const auto restored = fresh.world.Get(spawned.actor);
    ASSERT_NE(restored, nullptr);
    EXPECT_TRUE(restored->enabled);
    EXPECT_EQ(restoredEchoes.Snapshot().front().state, EchoState::Completed);
}
}
