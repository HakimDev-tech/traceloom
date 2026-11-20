#include "traceloom/LevelCatalog.hpp"
#include "tle/gameplay/Echo.hpp"
#include "tle/gameplay/Save.hpp"

#include <gtest/gtest.h>
#include <utility>
#include <vector>

namespace {
using namespace tle::gameplay;

using LiveAction = std::pair<CommandKind, Direction>;
void VerifyMultiMechanismSolution(std::size_t levelIndex, const std::vector<LiveAction>& actions) {
    const auto& level=traceloom::content::Campaign()[levelIndex];
    auto initialized=InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world=std::move(initialized.world);
    EntityId player{}, plate{}, plateDoor{}, sw{}, switchDoor{}, goal{};
    for(const auto id:world.Entities()){
        const auto*entity=world.Get(id);
        if(entity->actor==ActorKind::Player)player=id;
        if(entity->mechanism==MechanismKind::PressurePlate){plate=id;plateDoor=entity->linkedEntity;}
        if(entity->mechanism==MechanismKind::Switch){sw=id;switchDoor=entity->linkedEntity;}
        if(entity->mechanism==MechanismKind::Trigger)goal=id;
    }
    ASSERT_TRUE(player.IsValid());ASSERT_TRUE(plate.IsValid());ASSERT_TRUE(plateDoor.IsValid());
    ASSERT_TRUE(sw.IsValid());ASSERT_TRUE(switchDoor.IsValid());ASSERT_TRUE(goal.IsValid());
    tle::recording::RecordingData tape{};
    tape.initialState=tle::simulation::SimulationState{0,0};tape.finalTick=3;
    tape.commands = {
        {{1,1,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{2,2,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{3,3,static_cast<std::int64_t>(EchoAction::MoveSouth)}}
    };
    EchoSystem echoes;
    ASSERT_TRUE(echoes.Spawn(world,tape,level.playerStart).Succeeded());
    for(int echoTick=0;echoTick<3;++echoTick)ASSERT_EQ(echoes.Advance(world),WorldError::None);
    EXPECT_TRUE(world.Get(plate)->active);EXPECT_TRUE(world.Get(plateDoor)->open);
    for(std::size_t tick=0;tick<actions.size();++tick){
        const auto action=actions[tick];
        GameplayCommand command{world.Tick()+1,1,action.first,player,{},action.second};
        ASSERT_EQ(world.Queue(command),WorldError::None);
        ASSERT_EQ(echoes.Advance(world),WorldError::None);
        if(action.first==CommandKind::Interact){EXPECT_TRUE(world.Get(sw)->active);EXPECT_TRUE(world.Get(switchDoor)->open);}
    }
    EXPECT_EQ(world.Get(player)->position,level.goal);
    EXPECT_TRUE(world.Get(goal)->active);
    EXPECT_TRUE(world.Get(plate)->active);
    EXPECT_TRUE(world.Get(plateDoor)->open);
    EXPECT_TRUE(world.Get(sw)->active);
    EXPECT_TRUE(world.Get(switchDoor)->open);
}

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

TEST(Campaign, DualSignalSolutionUsesEchoAndLiveSwitch) {
    std::vector<LiveAction> actions;
    for(int i=0;i<4;++i)actions.push_back({CommandKind::Move,Direction::East});
    actions.push_back({CommandKind::Interact,Direction::North});
    for(int i=0;i<2;++i)actions.push_back({CommandKind::Move,Direction::East});
    for(int i=0;i<4;++i)actions.push_back({CommandKind::Move,Direction::South});
    actions.push_back({CommandKind::Move,Direction::South});
    for(int i=0;i<4;++i)actions.push_back({CommandKind::Move,Direction::East});
    for(int i=0;i<2;++i)actions.push_back({CommandKind::Move,Direction::South});
    for(int i=0;i<3;++i)actions.push_back({CommandKind::Move,Direction::East});
    VerifyMultiMechanismSolution(1,actions);
}

TEST(Campaign, ConvergenceRequiresTwoEchoesAndTheLiveSwitch) {
    const auto& level=traceloom::content::Campaign()[2];
    auto initialized=InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world=std::move(initialized.world);
    EntityId player{},plateOne{},doorOne{},plateTwo{},doorTwo{},sw{},switchDoor{},goal{};
    for(const auto id:world.Entities()){
        const auto*entity=world.Get(id);
        if(entity->actor==ActorKind::Player)player=id;
        if(entity->mechanism==MechanismKind::PressurePlate){
            if(entity->position.x==4){plateOne=id;doorOne=entity->linkedEntity;}
            if(entity->position.x==12){plateTwo=id;doorTwo=entity->linkedEntity;}
        }
        if(entity->mechanism==MechanismKind::Switch){sw=id;switchDoor=entity->linkedEntity;}
        if(entity->mechanism==MechanismKind::Trigger)goal=id;
    }
    ASSERT_TRUE(player.IsValid());ASSERT_TRUE(plateOne.IsValid());ASSERT_TRUE(doorOne.IsValid());
    ASSERT_TRUE(plateTwo.IsValid());ASSERT_TRUE(doorTwo.IsValid());ASSERT_TRUE(sw.IsValid());
    ASSERT_TRUE(switchDoor.IsValid());ASSERT_TRUE(goal.IsValid());

    tle::recording::RecordingData firstTape{};
    firstTape.initialState=tle::simulation::SimulationState{0,0};firstTape.finalTick=3;
    firstTape.commands={
        {{1,1,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{2,2,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{3,3,static_cast<std::int64_t>(EchoAction::MoveSouth)}}
    };
    tle::recording::RecordingData secondTape{};
    secondTape.initialState=tle::simulation::SimulationState{0,0};secondTape.finalTick=11;
    for(std::uint64_t tick=1;tick<=10;++tick)
        secondTape.commands.push_back({{tick,tick,static_cast<std::int64_t>(EchoAction::MoveEast)}});
    secondTape.commands.push_back({{11,11,static_cast<std::int64_t>(EchoAction::MoveSouth)}});

    EchoSystem echoes;
    ASSERT_TRUE(echoes.Spawn(world,firstTape,level.playerStart).Succeeded());
    ASSERT_TRUE(echoes.Spawn(world,secondTape,level.playerStart).Succeeded());
    ASSERT_EQ(echoes.Count(),2U);
    for(int tick=0;tick<11;++tick)ASSERT_EQ(echoes.Advance(world),WorldError::None);
    EXPECT_TRUE(world.Get(plateOne)->active);EXPECT_TRUE(world.Get(doorOne)->open);
    EXPECT_TRUE(world.Get(plateTwo)->active);EXPECT_TRUE(world.Get(doorTwo)->open);
    EXPECT_FALSE(world.Get(switchDoor)->open);

    std::vector<LiveAction> actions;
    for(int i=0;i<3;++i)actions.push_back({CommandKind::Move,Direction::East});
    actions.push_back({CommandKind::Interact,Direction::North});
    for(int i=0;i<2;++i)actions.push_back({CommandKind::Move,Direction::East});
    for(int i=0;i<3;++i)actions.push_back({CommandKind::Move,Direction::South});
    for(int i=0;i<2;++i)actions.push_back({CommandKind::Move,Direction::South});
    for(int i=0;i<7;++i)actions.push_back({CommandKind::Move,Direction::East});
    actions.push_back({CommandKind::Move,Direction::South});
    actions.push_back({CommandKind::Move,Direction::South});
    for(int i=0;i<3;++i)actions.push_back({CommandKind::Move,Direction::East});
    for(int i=0;i<2;++i)actions.push_back({CommandKind::Move,Direction::South});
    actions.push_back({CommandKind::Move,Direction::East});
    for(std::size_t tick=0;tick<actions.size();++tick){
        const auto action=actions[tick];
        GameplayCommand command{world.Tick()+1,1,action.first,player,{},action.second};
        ASSERT_EQ(world.Queue(command),WorldError::None);
        ASSERT_EQ(echoes.Advance(world),WorldError::None);
        if(action.first==CommandKind::Interact){
            EXPECT_TRUE(world.Get(sw)->active);
            EXPECT_TRUE(world.Get(switchDoor)->open);
        }
    }
    EXPECT_EQ(world.Get(player)->position,level.goal);
    EXPECT_TRUE(world.Get(goal)->active);
    EXPECT_TRUE(world.Get(plateOne)->active);EXPECT_TRUE(world.Get(doorOne)->open);
    EXPECT_TRUE(world.Get(plateTwo)->active);EXPECT_TRUE(world.Get(doorTwo)->open);
    EXPECT_TRUE(world.Get(sw)->active);EXPECT_TRUE(world.Get(switchDoor)->open);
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

    tle::recording::RecordingData tape{};
    tape.initialState = tle::simulation::SimulationState{0, 0};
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

TEST(Campaign, FirstThreadFullSolutionKeepsEchoPlateOpenAndReachesGoal) {
    const auto& level=traceloom::content::Campaign().front();
    auto initialized=InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world=std::move(initialized.world);
    EntityId player{},plate{},door{},goal{};
    for(const auto id:world.Entities()){
        const auto*entity=world.Get(id);
        if(entity->actor==ActorKind::Player)player=id;
        if(entity->mechanism==MechanismKind::PressurePlate)plate=id;
        if(entity->mechanism==MechanismKind::Door)door=id;
        if(entity->mechanism==MechanismKind::Trigger)goal=id;
    }
    ASSERT_TRUE(player.IsValid());ASSERT_TRUE(plate.IsValid());ASSERT_TRUE(door.IsValid());ASSERT_TRUE(goal.IsValid());
    tle::recording::RecordingData tape{};
    tape.initialState=tle::simulation::SimulationState{0,0};tape.finalTick=4;
    tape.commands={
        {{1,1,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{2,2,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{3,3,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{4,4,static_cast<std::int64_t>(EchoAction::MoveSouth)}}
    };
    EchoSystem echoes;
    ASSERT_TRUE(echoes.Spawn(world,tape,level.playerStart).Succeeded());
    for(int tick=0;tick<4;++tick)ASSERT_EQ(echoes.Advance(world),WorldError::None);
    ASSERT_TRUE(world.Get(plate)->active);ASSERT_TRUE(world.Get(door)->open);
    std::vector<Direction> solution;
    solution.insert(solution.end(),5,Direction::East);
    solution.insert(solution.end(),2,Direction::South);
    solution.push_back(Direction::East);
    solution.insert(solution.end(),4,Direction::South);
    solution.insert(solution.end(),6,Direction::East);
    for(const auto direction:solution){
        GameplayCommand command{world.Tick()+1,1,CommandKind::Move,player,{},direction};
        ASSERT_EQ(world.Queue(command),WorldError::None);
        ASSERT_EQ(echoes.Advance(world),WorldError::None);
    }
    EXPECT_EQ(world.Get(player)->position,level.goal);
    EXPECT_TRUE(world.Get(goal)->active);
    EXPECT_TRUE(world.Get(plate)->active);
    EXPECT_TRUE(world.Get(door)->open);
}

}