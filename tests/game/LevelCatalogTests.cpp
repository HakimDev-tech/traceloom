#include "traceloom/LevelCatalog.hpp"
#include "tle/gameplay/Echo.hpp"
#include "tle/gameplay/Save.hpp"
#include <array>
#include <cstdint>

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

using TestAction = std::pair<CommandKind, Direction>;
tle::recording::RecordingData TapeFromDirections(const std::vector<Direction>& directions,
                                                       std::uint64_t startTick = 0) {
    tle::recording::RecordingData tape{};
    tape.initialState = tle::simulation::SimulationState{startTick, 0};
    tape.finalTick = startTick + directions.size();
    for (std::size_t i = 0; i < directions.size(); ++i) {
        EchoAction action = EchoAction::MoveNorth;
        switch (directions[i]) {
        case Direction::North: action = EchoAction::MoveNorth; break;
        case Direction::East: action = EchoAction::MoveEast; break;
        case Direction::South: action = EchoAction::MoveSouth; break;
        case Direction::West: action = EchoAction::MoveWest; break;
        }
        const auto tick = startTick + static_cast<std::uint64_t>(i + 1);
        tape.commands.push_back({{tick, tick, static_cast<std::int64_t>(action)}});
    }
    return tape;
}
void RunLiveSolution(World& world, EchoSystem& echoes, EntityId player, const std::vector<TestAction>& actions, EntityId interactionTarget = {}) {
    for (const auto& [kind, direction] : actions) {
        const auto* beforeActor=world.Get(player);
        ASSERT_NE(beforeActor,nullptr);
        const Cell before=beforeActor->position;
        GameplayCommand command{world.Tick() + 1, 1, kind, player,
                                kind == CommandKind::Interact ? interactionTarget : EntityId{}, direction};
        ASSERT_EQ(world.Queue(command), WorldError::None);
        ASSERT_EQ(echoes.Advance(world), WorldError::None);
        const auto* afterActor=world.Get(player);
        ASSERT_NE(afterActor,nullptr);
        if(kind==CommandKind::Move){
            EXPECT_NE(afterActor->position,before)
                << "Live solution movement was blocked at tick " << command.targetTick
                << " (direction=" << static_cast<int>(direction) << ")";
        }else if(interactionTarget.IsValid()){
            const auto* target=world.Get(interactionTarget);
            ASSERT_NE(target,nullptr);
            EXPECT_TRUE(target->active)
                << "Interaction failed at tick " << command.targetTick
                << "; actor=(" << afterActor->position.x << "," << afterActor->position.y << ")"
                << " target=(" << target->position.x << "," << target->position.y << ")"
                << " mechanism=" << static_cast<int>(target->mechanism);
            if(target->linkedEntity.IsValid()){
                const auto* linked=world.Get(target->linkedEntity);
                ASSERT_NE(linked,nullptr);
                EXPECT_TRUE(linked->open) << "Switch interaction did not open linked door";
            }
        }
    }
}
TEST(Campaign, AllDefinitionsValidateAndInitialize) {
    const auto levels = traceloom::content::Campaign();
    ASSERT_EQ(levels.size(), 12U);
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

TEST(Campaign, FirstThreadLivePlayerHoldsPressureDoorWhileOccupyingPlate) {
    const auto& level=traceloom::content::Campaign()[0];
    auto initialized=InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world=std::move(initialized.world);
    EntityId player{},plate{},door{};
    for(const auto id:world.Entities())if(const auto*entity=world.Get(id)){
        if(entity->actor==ActorKind::Player)player=id;
        if(entity->mechanism==MechanismKind::PressurePlate){plate=id;door=entity->linkedEntity;}
    }
    ASSERT_TRUE(player.IsValid());ASSERT_TRUE(plate.IsValid());ASSERT_TRUE(door.IsValid());
    EXPECT_FALSE(world.Get(plate)->active);
    EXPECT_FALSE(world.Get(door)->open);

    constexpr std::array route{Direction::East,Direction::East,Direction::East,Direction::South};
    for(const auto direction:route){
        GameplayCommand command{world.Tick()+1,1,CommandKind::Move,player,{},direction};
        ASSERT_EQ(world.Queue(command),WorldError::None);
        ASSERT_TRUE(world.Advance().Succeeded());
    }
    EXPECT_EQ(world.Get(player)->position,(Cell{5,3}));
    EXPECT_TRUE(world.Get(plate)->active);
    EXPECT_TRUE(world.Get(door)->open);

    ASSERT_TRUE(world.Advance().Succeeded());
    EXPECT_TRUE(world.Get(plate)->active);
    EXPECT_TRUE(world.Get(door)->open);

    GameplayCommand leavePlate{world.Tick()+1,1,CommandKind::Move,player,{},Direction::North};
    ASSERT_EQ(world.Queue(leavePlate),WorldError::None);
    ASSERT_TRUE(world.Advance().Succeeded());
    EXPECT_FALSE(world.Get(plate)->active);
    EXPECT_FALSE(world.Get(door)->open);
}

TEST(Campaign, FirstThreadCompletedEchoKeepsPressureDoorOpen) {
    const auto& level=traceloom::content::Campaign()[0];
    auto initialized=InitializeLevel(level.data);ASSERT_TRUE(initialized.Succeeded());
    auto world=std::move(initialized.world);
    EntityId player{},plate{},door{};
    for(const auto id:world.Entities())if(const auto*entity=world.Get(id)){
        if(entity->actor==ActorKind::Player)player=id;
        if(entity->mechanism==MechanismKind::PressurePlate){plate=id;door=entity->linkedEntity;}
    }
    ASSERT_TRUE(player.IsValid());ASSERT_TRUE(plate.IsValid());ASSERT_TRUE(door.IsValid());
    EchoSystem echoes;
    const auto spawned=echoes.Spawn(world,TapeFromDirections({Direction::East,Direction::East,Direction::East,Direction::South}),level.playerStart);
    ASSERT_TRUE(spawned.Succeeded());
    for(int tick=0;tick<4;++tick)ASSERT_EQ(echoes.Advance(world),WorldError::None);
    ASSERT_EQ(echoes.Snapshot().size(),1U);
    EXPECT_EQ(echoes.Snapshot()[0].state,EchoState::Completed);
    EXPECT_EQ(world.Get(plate)->position,(Cell{5,3}));
    EXPECT_TRUE(world.Get(plate)->active);
    EXPECT_TRUE(world.Get(door)->open);

    GameplayCommand liveMove{world.Tick()+1,1,CommandKind::Move,player,{},Direction::East};
    ASSERT_EQ(world.Queue(liveMove),WorldError::None);
    ASSERT_EQ(echoes.Advance(world),WorldError::None);
    EXPECT_TRUE(world.Get(plate)->active);
    EXPECT_TRUE(world.Get(door)->open);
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
    // Reach the first gate at x=7, cross it, then use the second gate at x=14.
    actions.insert(actions.end(),5,{CommandKind::Move,Direction::East});
    actions.insert(actions.end(),5,{CommandKind::Move,Direction::South}); // cross gate one at x=7
    actions.insert(actions.end(),7,{CommandKind::Move,Direction::East});
    actions.insert(actions.end(),2,{CommandKind::Move,Direction::South}); // cross gate two at x=14
    actions.push_back({CommandKind::Move,Direction::East}); // x=15,9
    actions.push_back({CommandKind::Interact,Direction::East}); // live switch at x=16,9
    actions.insert(actions.end(),2,{CommandKind::Move,Direction::East});
    actions.insert(actions.end(),2,{CommandKind::Move,Direction::South}); // cross final gate and reach row 11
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

TEST(Campaign, RelaySolutionStagesTwoEchoesAndTraversesBothGates) {
    const auto& level = traceloom::content::Campaign()[3];
    auto initialized = InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world = std::move(initialized.world);
    EntityId player{}, plateA{}, doorA{}, plateB{}, doorB{}, goal{};
    for (const auto id : world.Entities()) {
        const auto* entity = world.Get(id);
        if (entity->actor == ActorKind::Player) player = id;
        if (entity->mechanism == MechanismKind::PressurePlate) {
            if (entity->position.x == 4) { plateA = id; doorA = entity->linkedEntity; }
            if (entity->position.x == 8) { plateB = id; doorB = entity->linkedEntity; }
        }
        if (entity->mechanism == MechanismKind::Trigger) goal = id;
    }
    ASSERT_TRUE(player.IsValid()); ASSERT_TRUE(plateA.IsValid()); ASSERT_TRUE(doorA.IsValid());
    ASSERT_TRUE(plateB.IsValid()); ASSERT_TRUE(doorB.IsValid()); ASSERT_TRUE(goal.IsValid());
    EchoSystem echoes;
    ASSERT_TRUE(echoes.Spawn(world, TapeFromDirections({Direction::East,Direction::East,Direction::South}), level.playerStart).Succeeded());
    ASSERT_TRUE(echoes.Spawn(world, TapeFromDirections({Direction::East,Direction::East,Direction::East,Direction::East,Direction::East,Direction::East,Direction::South}), level.playerStart).Succeeded());
    for (int i = 0; i < 7; ++i) ASSERT_EQ(echoes.Advance(world), WorldError::None);
    ASSERT_TRUE(world.Get(plateA)->active); ASSERT_TRUE(world.Get(doorA)->open);
    ASSERT_TRUE(world.Get(plateB)->active); ASSERT_TRUE(world.Get(doorB)->open);
    std::vector<TestAction> actions;
    actions.insert(actions.end(),4,{CommandKind::Move,Direction::East});
    actions.insert(actions.end(),4,{CommandKind::Move,Direction::South});
    actions.insert(actions.end(),3,{CommandKind::Move,Direction::East});
    actions.push_back({CommandKind::Move,Direction::South});
    actions.insert(actions.end(),2,{CommandKind::Move,Direction::East});
    actions.insert(actions.end(),2,{CommandKind::Move,Direction::South});
    actions.insert(actions.end(),4,{CommandKind::Move,Direction::East});
    RunLiveSolution(world,echoes,player,actions);
    EXPECT_EQ(world.Get(player)->position,level.goal);
    EXPECT_TRUE(world.Get(goal)->active);
    EXPECT_TRUE(world.Get(plateA)->active); EXPECT_TRUE(world.Get(doorA)->open);
    EXPECT_TRUE(world.Get(plateB)->active); EXPECT_TRUE(world.Get(doorB)->open);
}

TEST(Campaign, CrossfadeSolutionUsesPlateAndMiddleSwitch) {
    const auto& level = traceloom::content::Campaign()[4];
    auto initialized = InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world = std::move(initialized.world);
    EntityId player{}, plate{}, plateDoor{}, sw{}, switchDoor{}, goal{};
    for (const auto id : world.Entities()) {
        const auto* entity = world.Get(id);
        if (entity->actor == ActorKind::Player) player = id;
        if (entity->mechanism == MechanismKind::PressurePlate) { plate = id; plateDoor = entity->linkedEntity; }
        if (entity->mechanism == MechanismKind::Switch) { sw = id; switchDoor = entity->linkedEntity; }
        if (entity->mechanism == MechanismKind::Trigger) goal = id;
    }
    ASSERT_TRUE(player.IsValid()); ASSERT_TRUE(plate.IsValid()); ASSERT_TRUE(plateDoor.IsValid());
    ASSERT_TRUE(sw.IsValid()); ASSERT_TRUE(switchDoor.IsValid()); ASSERT_TRUE(goal.IsValid());
    EchoSystem echoes;
    ASSERT_TRUE(echoes.Spawn(world,TapeFromDirections({Direction::East,Direction::South}),level.playerStart).Succeeded());
    for(int i=0;i<2;++i)ASSERT_EQ(echoes.Advance(world),WorldError::None);
    ASSERT_TRUE(world.Get(plate)->active); ASSERT_TRUE(world.Get(plateDoor)->open);
    EXPECT_FALSE(world.Get(switchDoor)->open);
    std::vector<TestAction> actions;
    actions.insert(actions.end(),3,{CommandKind::Move,Direction::East});
    actions.insert(actions.end(),4,{CommandKind::Move,Direction::South});
    actions.insert(actions.end(),4,{CommandKind::Move,Direction::East});
    actions.push_back({CommandKind::Interact,Direction::East});
    actions.insert(actions.end(),3,{CommandKind::Move,Direction::East});
    actions.insert(actions.end(),4,{CommandKind::Move,Direction::South});
    actions.insert(actions.end(),3,{CommandKind::Move,Direction::East});
    RunLiveSolution(world,echoes,player,actions,sw);
    EXPECT_TRUE(world.Get(sw)->active); EXPECT_TRUE(world.Get(switchDoor)->open);
    EXPECT_TRUE(world.Get(plate)->active); EXPECT_TRUE(world.Get(plateDoor)->open);
    EXPECT_EQ(world.Get(player)->position,level.goal); EXPECT_TRUE(world.Get(goal)->active);
}

TEST(Campaign, FourfoldSolutionUsesThreeEchoesAndFinalSwitch) {
    const auto& level = traceloom::content::Campaign()[5];
    auto initialized = InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world = std::move(initialized.world);
    EntityId player{}, plates[3]{}, doors[3]{}, sw{}, finalDoor{}, goal{};
    for (const auto id : world.Entities()) {
        const auto* entity = world.Get(id);
        if (entity->actor == ActorKind::Player) player = id;
        if (entity->mechanism == MechanismKind::PressurePlate || entity->mechanism == MechanismKind::EchoPlate) {
            if (entity->position.x == 5) { plates[0]=id;doors[0]=entity->linkedEntity; }
            if (entity->position.x == 10) { plates[1]=id;doors[1]=entity->linkedEntity; }
            if (entity->position.x == 15) { plates[2]=id;doors[2]=entity->linkedEntity; }
        }
        if (entity->mechanism == MechanismKind::Switch) { sw=id;finalDoor=entity->linkedEntity; }
        if (entity->mechanism == MechanismKind::Trigger) goal=id;
    }
    ASSERT_TRUE(player.IsValid()); ASSERT_TRUE(sw.IsValid()); ASSERT_TRUE(finalDoor.IsValid()); ASSERT_TRUE(goal.IsValid());
    for (int i=0;i<3;++i) { ASSERT_TRUE(plates[i].IsValid()); ASSERT_TRUE(doors[i].IsValid()); }
    EXPECT_EQ(world.Get(plates[1])->mechanism,MechanismKind::EchoPlate);
    EchoSystem echoes;
    ASSERT_TRUE(echoes.Spawn(world,TapeFromDirections({Direction::West,Direction::West,Direction::West,Direction::West,Direction::West}),level.playerStart).Succeeded());
    ASSERT_TRUE(echoes.Spawn(world,TapeFromDirections({Direction::South}),level.playerStart).Succeeded());
    ASSERT_TRUE(echoes.Spawn(world,TapeFromDirections({Direction::East,Direction::East,Direction::East,Direction::East,Direction::East}),level.playerStart).Succeeded());
    for(int i=0;i<5;++i)ASSERT_EQ(echoes.Advance(world),WorldError::None);
    for(int i=0;i<3;++i){ASSERT_TRUE(world.Get(plates[i])->active);ASSERT_TRUE(world.Get(doors[i])->open);}
    EXPECT_FALSE(world.Get(finalDoor)->open);
    std::vector<TestAction> actions;
    // Cross the first gate at x=5, the Echo relay gate at x=10, and the third
    // gate at x=15. Approach the final switch from its west side.
    actions.insert(actions.end(),5,{CommandKind::Move,Direction::West});
    actions.insert(actions.end(),3,{CommandKind::Move,Direction::South}); // reach first gate at x=5
    actions.insert(actions.end(),2,{CommandKind::Move,Direction::South}); // cross it to y=7
    actions.insert(actions.end(),5,{CommandKind::Move,Direction::East}); // line up with Echo gate x=10
    actions.push_back({CommandKind::Move,Direction::South}); // cross second gate
    actions.insert(actions.end(),2,{CommandKind::Move,Direction::South}); // stop before divider three
    actions.insert(actions.end(),5,{CommandKind::Move,Direction::East}); // line up with gate x=15
    actions.insert(actions.end(),2,{CommandKind::Move,Direction::South}); // cross gate to y=12
    actions.push_back({CommandKind::Interact,Direction::East}); // switch at 16,12
    actions.insert(actions.end(),2,{CommandKind::Move,Direction::East});
    actions.insert(actions.end(),2,{CommandKind::Move,Direction::South});
    actions.push_back({CommandKind::Move,Direction::East});
    RunLiveSolution(world,echoes,player,actions,sw);
    EXPECT_TRUE(world.Get(sw)->active); EXPECT_TRUE(world.Get(finalDoor)->open);
    for(int i=0;i<3;++i){EXPECT_TRUE(world.Get(plates[i])->active);EXPECT_TRUE(world.Get(doors[i])->open);}
    EXPECT_EQ(world.Get(player)->position,level.goal); EXPECT_TRUE(world.Get(goal)->active);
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
TEST(Campaign, AfterimageSolutionUsesTwoEchoOnlyPlatesAndFinalSwitch) {
    const auto& level = traceloom::content::Campaign()[6];
    auto initialized = InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world = std::move(initialized.world);
    EntityId player{}, echoPlateOne{}, doorOne{}, echoPlateTwo{}, doorTwo{}, sw{}, finalDoor{}, goal{};
    for (const auto id : world.Entities()) {
        const auto* entity = world.Get(id);
        if (entity->actor == ActorKind::Player) player = id;
        if (entity->mechanism == MechanismKind::EchoPlate) {
            if (entity->position.x == 4) { echoPlateOne = id; doorOne = entity->linkedEntity; }
            if (entity->position.x == 8) { echoPlateTwo = id; doorTwo = entity->linkedEntity; }
        }
        if (entity->mechanism == MechanismKind::Switch) { sw = id; finalDoor = entity->linkedEntity; }
        if (entity->mechanism == MechanismKind::Trigger) goal = id;
    }
    ASSERT_TRUE(player.IsValid()); ASSERT_TRUE(echoPlateOne.IsValid()); ASSERT_TRUE(doorOne.IsValid());
    ASSERT_TRUE(echoPlateTwo.IsValid()); ASSERT_TRUE(doorTwo.IsValid());
    ASSERT_TRUE(sw.IsValid()); ASSERT_TRUE(finalDoor.IsValid()); ASSERT_TRUE(goal.IsValid());
    EXPECT_EQ(world.Get(echoPlateOne)->mechanism, MechanismKind::EchoPlate);
    EXPECT_EQ(world.Get(echoPlateTwo)->mechanism, MechanismKind::EchoPlate);

    EchoSystem echoes;
    ASSERT_TRUE(echoes.Spawn(world, TapeFromDirections({Direction::East, Direction::East, Direction::South}), level.playerStart).Succeeded());
    ASSERT_TRUE(echoes.Spawn(world, TapeFromDirections({Direction::East, Direction::East, Direction::East, Direction::East, Direction::East, Direction::East, Direction::South}), level.playerStart).Succeeded());
    for (int tick = 0; tick < 7; ++tick) ASSERT_EQ(echoes.Advance(world), WorldError::None);
    EXPECT_TRUE(world.Get(echoPlateOne)->active); EXPECT_TRUE(world.Get(doorOne)->open);
    EXPECT_TRUE(world.Get(echoPlateTwo)->active); EXPECT_TRUE(world.Get(doorTwo)->open);
    EXPECT_FALSE(world.Get(finalDoor)->open);

    std::vector<TestAction> actions;
    actions.insert(actions.end(), 3, {CommandKind::Move, Direction::East});
    actions.insert(actions.end(), 4, {CommandKind::Move, Direction::South});
    actions.insert(actions.end(), 3, {CommandKind::Move, Direction::East});
    actions.insert(actions.end(), 2, {CommandKind::Move, Direction::South});
    actions.insert(actions.end(), 2, {CommandKind::Move, Direction::East});
    actions.insert(actions.end(), 2, {CommandKind::Move, Direction::South});
    actions.insert(actions.end(), 5, {CommandKind::Move, Direction::East});
    actions.push_back({CommandKind::Interact, Direction::East});
    actions.insert(actions.end(), 2, {CommandKind::Move, Direction::East});
    actions.insert(actions.end(), 4, {CommandKind::Move, Direction::South});
    actions.push_back({CommandKind::Move, Direction::East});
    RunLiveSolution(world, echoes, player, actions, sw);

    EXPECT_TRUE(world.Get(sw)->active); EXPECT_TRUE(world.Get(finalDoor)->open);
    EXPECT_TRUE(world.Get(echoPlateOne)->active); EXPECT_TRUE(world.Get(doorOne)->open);
    EXPECT_TRUE(world.Get(echoPlateTwo)->active); EXPECT_TRUE(world.Get(doorTwo)->open);
    EXPECT_EQ(world.Get(player)->position, level.goal);
    EXPECT_TRUE(world.Get(goal)->active);
}
TEST(Campaign, SecondVoiceStagesTwoEchoSwitchesBeforeLiveFinalGate) {
    const auto& level = traceloom::content::Campaign()[7];
    auto initialized = InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world = std::move(initialized.world);
    EntityId player{}, firstSwitch{}, firstDoor{}, relaySwitch{}, relayDoor{}, finalSwitch{}, finalDoor{}, goal{};
    for (const auto id : world.Entities()) {
        const auto* entity = world.Get(id);
        if (entity->actor == ActorKind::Player) player = id;
        if (entity->mechanism == MechanismKind::Switch) {
            if (entity->position == (Cell{4,3})) { firstSwitch = id; firstDoor = entity->linkedEntity; }
            if (entity->position == (Cell{10,7})) { relaySwitch = id; relayDoor = entity->linkedEntity; }
            if (entity->position == (Cell{15,10})) { finalSwitch = id; finalDoor = entity->linkedEntity; }
        }
        if (entity->mechanism == MechanismKind::Trigger) goal = id;
    }
    ASSERT_TRUE(player.IsValid()); ASSERT_TRUE(firstSwitch.IsValid()); ASSERT_TRUE(firstDoor.IsValid());
    ASSERT_TRUE(relaySwitch.IsValid()); ASSERT_TRUE(relayDoor.IsValid());
    ASSERT_TRUE(finalSwitch.IsValid()); ASSERT_TRUE(finalDoor.IsValid()); ASSERT_TRUE(goal.IsValid());

    tle::recording::RecordingData firstTape{};
    firstTape.initialState = tle::simulation::SimulationState{0,0};
    firstTape.finalTick = 3;
    firstTape.commands = {
        {{1,1,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{2,2,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{3,3,static_cast<std::int64_t>(EchoAction::Interact)}}
    };
    tle::recording::RecordingData relayTape{};
    relayTape.initialState = tle::simulation::SimulationState{0,0};
    relayTape.finalTick = 15;
    relayTape.commands = {
        {{1,1,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{2,2,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{3,3,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{4,4,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{5,5,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{6,6,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{7,7,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{8,8,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{9,9,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{10,10,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{11,11,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{12,12,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{13,13,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{14,14,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{15,15,static_cast<std::int64_t>(EchoAction::Interact)}}
    };
    EchoSystem echoes;
    const auto first = echoes.Spawn(world,firstTape,level.playerStart);
    const auto relay = echoes.Spawn(world,relayTape,level.playerStart);
    ASSERT_TRUE(first.Succeeded()); ASSERT_TRUE(relay.Succeeded());
    for(int tick=0;tick<15;++tick)ASSERT_EQ(echoes.Advance(world),WorldError::None);
    EXPECT_EQ(world.Get(first.actor)->position,(Cell{4,2}));
    EXPECT_EQ(world.Get(relay.actor)->position,(Cell{11,7}));
    EXPECT_EQ(echoes.Snapshot()[0].state,EchoState::Completed);
    EXPECT_EQ(echoes.Snapshot()[1].state,EchoState::Completed);
    EXPECT_TRUE(world.Get(firstSwitch)->active); EXPECT_TRUE(world.Get(firstDoor)->open);
    EXPECT_TRUE(world.Get(relaySwitch)->active); EXPECT_TRUE(world.Get(relayDoor)->open);
    EXPECT_FALSE(world.Get(finalDoor)->open);

    std::vector<TestAction> route;
    route.insert(route.end(),3,{CommandKind::Move,Direction::East});
    route.insert(route.end(),3,{CommandKind::Move,Direction::South});
    route.insert(route.end(),6,{CommandKind::Move,Direction::East});
    route.insert(route.end(),5,{CommandKind::Move,Direction::South});
    route.insert(route.end(),5,{CommandKind::Move,Direction::East});
    route.push_back({CommandKind::Interact,Direction::East});
    route.insert(route.end(),2,{CommandKind::Move,Direction::South});
    route.insert(route.end(),2,{CommandKind::Move,Direction::East});
    RunLiveSolution(world,echoes,player,route,finalSwitch);
    EXPECT_TRUE(world.Get(finalSwitch)->active); EXPECT_TRUE(world.Get(finalDoor)->open);
    EXPECT_TRUE(world.Get(firstSwitch)->active); EXPECT_TRUE(world.Get(firstDoor)->open);
    EXPECT_TRUE(world.Get(relaySwitch)->active); EXPECT_TRUE(world.Get(relayDoor)->open);
    EXPECT_EQ(world.Get(player)->position,level.goal);
    EXPECT_TRUE(world.Get(goal)->active);
}
TEST(Campaign, ResonanceTwoEchoesAndLiveSwitchCompleteNine) {
    const auto& level = traceloom::content::Campaign()[8];
    auto initialized = InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world = std::move(initialized.world);
    EntityId player{}, plate{}, plateDoor{}, echoSwitch{}, echoSwitchDoor{}, liveSwitch{}, liveDoor{}, goal{};
    for (const auto id : world.Entities()) {
        const auto* entity = world.Get(id);
        if (entity->actor == ActorKind::Player) player = id;
        if (entity->mechanism == MechanismKind::EchoPlate) { plate = id; plateDoor = entity->linkedEntity; }
        if (entity->mechanism == MechanismKind::Switch) {
            if (entity->position == (Cell{9,6})) { echoSwitch = id; echoSwitchDoor = entity->linkedEntity; }
            if (entity->position == (Cell{15,10})) { liveSwitch = id; liveDoor = entity->linkedEntity; }
        }
        if (entity->mechanism == MechanismKind::Trigger) goal = id;
    }
    ASSERT_TRUE(player.IsValid()); ASSERT_TRUE(plate.IsValid()); ASSERT_TRUE(plateDoor.IsValid());
    ASSERT_TRUE(echoSwitch.IsValid()); ASSERT_TRUE(echoSwitchDoor.IsValid());
    ASSERT_TRUE(liveSwitch.IsValid()); ASSERT_TRUE(liveDoor.IsValid()); ASSERT_TRUE(goal.IsValid());

    EchoSystem echoes;
    const auto tapeA = TapeFromDirections({Direction::East, Direction::South});
    const auto tapeB = TapeFromDirections({
        Direction::East,Direction::East,Direction::South,Direction::South,Direction::South,
        Direction::East,Direction::East,Direction::East,Direction::East,Direction::East,
        Direction::South,Direction::South
    });
    ASSERT_TRUE(echoes.Spawn(world,tapeA,level.playerStart).Succeeded());
    auto tapeBInteract = tapeB;
    tapeBInteract.finalTick = 13;
    tapeBInteract.commands.push_back({{13,13,static_cast<std::int64_t>(EchoAction::Interact)}});
    ASSERT_TRUE(echoes.Spawn(world,tapeBInteract,level.playerStart).Succeeded());
    for(int tick=0;tick<13;++tick) ASSERT_EQ(echoes.Advance(world),WorldError::None);
    EXPECT_EQ(world.Get(plate)->position,(Cell{3,3}));
    EXPECT_TRUE(world.Get(plate)->active);
    EXPECT_TRUE(world.Get(plateDoor)->open);
    EXPECT_TRUE(world.Get(echoSwitch)->active);
    EXPECT_TRUE(world.Get(echoSwitchDoor)->open);
    EXPECT_FALSE(world.Get(liveDoor)->open);

    const std::vector<TestAction> actions = {
        {CommandKind::Move,Direction::East},{CommandKind::Move,Direction::East},
        {CommandKind::Move,Direction::South},{CommandKind::Move,Direction::South},{CommandKind::Move,Direction::South},
        {CommandKind::Move,Direction::East},{CommandKind::Move,Direction::East},{CommandKind::Move,Direction::East},
        {CommandKind::Move,Direction::East},{CommandKind::Move,Direction::East},{CommandKind::Move,Direction::East},
        {CommandKind::Move,Direction::South},{CommandKind::Move,Direction::South},{CommandKind::Move,Direction::South},{CommandKind::Move,Direction::South},
        {CommandKind::Move,Direction::East},{CommandKind::Move,Direction::East},{CommandKind::Move,Direction::East},{CommandKind::Move,Direction::East},
        {CommandKind::Move,Direction::South},{CommandKind::Interact,Direction::East},
        {CommandKind::Move,Direction::East},{CommandKind::Move,Direction::East},
        {CommandKind::Move,Direction::South},{CommandKind::Move,Direction::South},{CommandKind::Move,Direction::East}
    };
    RunLiveSolution(world,echoes,player,actions,liveSwitch);
    EXPECT_TRUE(world.Get(liveSwitch)->active);
    EXPECT_TRUE(world.Get(liveDoor)->open);
    EXPECT_TRUE(world.Get(plate)->active);
    EXPECT_TRUE(world.Get(plateDoor)->open);
    EXPECT_TRUE(world.Get(echoSwitch)->active);
    EXPECT_TRUE(world.Get(echoSwitchDoor)->open);
    EXPECT_EQ(world.Get(player)->position,level.goal);
    EXPECT_TRUE(world.Get(goal)->active);
}

TEST(Campaign, ContrapassSequentialEchoRelayAndPlate) {
    const auto& level = traceloom::content::Campaign()[9];
    auto initialized = InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world = std::move(initialized.world);
    EntityId player{}, echoSwitch{}, switchDoor{}, echoPlate{}, plateDoor{}, liveSwitch{}, liveDoor{}, goal{};
    for (const auto id : world.Entities()) {
        const auto* entity = world.Get(id);
        if (entity->actor == ActorKind::Player) player = id;
        if (entity->mechanism == MechanismKind::Switch) {
            if (entity->position == (Cell{5,3})) { echoSwitch = id; switchDoor = entity->linkedEntity; }
            if (entity->position == (Cell{15,10})) { liveSwitch = id; liveDoor = entity->linkedEntity; }
        }
        if (entity->mechanism == MechanismKind::EchoPlate) { echoPlate = id; plateDoor = entity->linkedEntity; }
        if (entity->mechanism == MechanismKind::Trigger) goal = id;
    }
    ASSERT_TRUE(player.IsValid()); ASSERT_TRUE(echoSwitch.IsValid()); ASSERT_TRUE(switchDoor.IsValid());
    ASSERT_TRUE(echoPlate.IsValid()); ASSERT_TRUE(plateDoor.IsValid()); ASSERT_TRUE(liveSwitch.IsValid());
    ASSERT_TRUE(liveDoor.IsValid()); ASSERT_TRUE(goal.IsValid());

    auto firstTape = TapeFromDirections({Direction::East,Direction::East,Direction::South});
    firstTape.finalTick = 4;
    firstTape.commands.push_back({{4,4,static_cast<std::int64_t>(EchoAction::Interact)}});
    EchoSystem echoes;
    ASSERT_TRUE(echoes.Spawn(world, firstTape, level.playerStart).Succeeded());
    for (int tick=0; tick<4; ++tick) ASSERT_EQ(echoes.Advance(world),WorldError::None);
    EXPECT_TRUE(world.Get(echoSwitch)->active);
    EXPECT_TRUE(world.Get(switchDoor)->open);
    EXPECT_FALSE(world.Get(plateDoor)->open);

    const auto secondTape = TapeFromDirections({
        Direction::East,Direction::East,Direction::East,
        Direction::South,Direction::South,Direction::South,
        Direction::East,Direction::East,Direction::East,Direction::East,Direction::East,
        Direction::South,Direction::South
    }, world.Tick());
    ASSERT_TRUE(echoes.Spawn(world,secondTape,level.playerStart).Succeeded());
    for (int tick=0; tick<13; ++tick) ASSERT_EQ(echoes.Advance(world),WorldError::None);
    EXPECT_EQ(world.Get(echoPlate)->position,(Cell{10,7}));
    EXPECT_TRUE(world.Get(echoPlate)->active);
    EXPECT_TRUE(world.Get(plateDoor)->open);
    EXPECT_FALSE(world.Get(liveDoor)->open);

    std::vector<TestAction> route;
    route.insert(route.end(),3,{CommandKind::Move,Direction::East});
    route.insert(route.end(),3,{CommandKind::Move,Direction::South}); // cross first gate at x=5
    route.insert(route.end(),6,{CommandKind::Move,Direction::East});
    route.insert(route.end(),4,{CommandKind::Move,Direction::South}); // cross relay gate at x=11
    route.insert(route.end(),4,{CommandKind::Move,Direction::East});
    route.push_back({CommandKind::Move,Direction::South});
    route.push_back({CommandKind::Interact,Direction::South}); // live switch at 15,10
    route.push_back({CommandKind::Move,Direction::East});
    route.insert(route.end(),2,{CommandKind::Move,Direction::South}); // cross final gate at x=16
    route.push_back({CommandKind::Move,Direction::East});
    RunLiveSolution(world,echoes,player,route,liveSwitch);
    EXPECT_TRUE(world.Get(liveSwitch)->active);
    EXPECT_TRUE(world.Get(liveDoor)->open);
    EXPECT_TRUE(world.Get(echoSwitch)->active);
    EXPECT_TRUE(world.Get(switchDoor)->open);
    EXPECT_TRUE(world.Get(echoPlate)->active);
    EXPECT_TRUE(world.Get(plateDoor)->open);
    EXPECT_EQ(world.Get(player)->position,level.goal);
    EXPECT_TRUE(world.Get(goal)->active);
}

TEST(Campaign, ParallaxStagesPlateAndEchoOnlyRelayBeforeLiveFinalSwitch) {
    const auto& level = traceloom::content::Campaign()[10];
    auto initialized = InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world = std::move(initialized.world);
    EntityId player{}, firstPlate{}, firstDoor{}, relay{}, relayDoor{}, finalSwitch{}, finalDoor{}, goal{};
    for (const auto id : world.Entities()) {
        const auto* entity = world.Get(id);
        if (entity->actor == ActorKind::Player) player = id;
        if (entity->mechanism == MechanismKind::PressurePlate) { firstPlate = id; firstDoor = entity->linkedEntity; }
        if (entity->mechanism == MechanismKind::EchoPlate) { relay = id; relayDoor = entity->linkedEntity; }
        if (entity->mechanism == MechanismKind::Switch) { finalSwitch = id; finalDoor = entity->linkedEntity; }
        if (entity->mechanism == MechanismKind::Trigger) goal = id;
    }
    ASSERT_TRUE(player.IsValid()); ASSERT_TRUE(firstPlate.IsValid()); ASSERT_TRUE(firstDoor.IsValid());
    ASSERT_TRUE(relay.IsValid()); ASSERT_TRUE(relayDoor.IsValid()); ASSERT_TRUE(finalSwitch.IsValid());
    ASSERT_TRUE(finalDoor.IsValid()); ASSERT_TRUE(goal.IsValid());
    EXPECT_EQ(world.Get(firstPlate)->position, (Cell{4,3}));
    EXPECT_EQ(world.Get(relay)->position, (Cell{11,7}));
    EXPECT_EQ(world.Get(relay)->mechanism, MechanismKind::EchoPlate);

    EchoSystem echoes;
    ASSERT_TRUE(echoes.Spawn(world, TapeFromDirections({Direction::East,Direction::East,Direction::South}), level.playerStart).Succeeded());
    ASSERT_TRUE(echoes.Spawn(world, TapeFromDirections({
        Direction::East,Direction::East,Direction::East,
        Direction::South,Direction::South,Direction::South,Direction::South,
        Direction::East,Direction::East,Direction::East,Direction::East,Direction::East,Direction::East,
        Direction::South
    }), level.playerStart).Succeeded());
    for (int tick=0; tick<14; ++tick) ASSERT_EQ(echoes.Advance(world),WorldError::None);
    EXPECT_TRUE(world.Get(firstPlate)->active); EXPECT_TRUE(world.Get(firstDoor)->open);
    EXPECT_TRUE(world.Get(relay)->active); EXPECT_TRUE(world.Get(relayDoor)->open);
    EXPECT_FALSE(world.Get(finalDoor)->open);

    std::vector<TestAction> route;
    route.insert(route.end(),3,{CommandKind::Move,Direction::East});
    route.insert(route.end(),4,{CommandKind::Move,Direction::South});
    route.insert(route.end(),7,{CommandKind::Move,Direction::East});
    route.insert(route.end(),4,{CommandKind::Move,Direction::South});
    route.insert(route.end(),4,{CommandKind::Move,Direction::East});
    route.push_back({CommandKind::Interact,Direction::South});
    route.insert(route.end(),3,{CommandKind::Move,Direction::South});
    route.insert(route.end(),2,{CommandKind::Move,Direction::East});
    route.push_back({CommandKind::Move,Direction::South});
    RunLiveSolution(world,echoes,player,route,finalSwitch);
    EXPECT_TRUE(world.Get(finalSwitch)->active); EXPECT_TRUE(world.Get(finalDoor)->open);
    EXPECT_TRUE(world.Get(firstPlate)->active); EXPECT_TRUE(world.Get(firstDoor)->open);
    EXPECT_TRUE(world.Get(relay)->active); EXPECT_TRUE(world.Get(relayDoor)->open);
    EXPECT_EQ(world.Get(player)->position,level.goal);
    EXPECT_TRUE(world.Get(goal)->active);
}

TEST(Campaign, LastThreadChainsThreeEchoesAndPlayerForFourGates) {
    const auto& level = traceloom::content::Campaign()[11];
    auto initialized = InitializeLevel(level.data);
    ASSERT_TRUE(initialized.Succeeded());
    auto world = std::move(initialized.world);
    EntityId player{}, entrySwitch{}, entryDoor{}, relayPlate{}, relayDoor{}, thirdSwitch{}, thirdDoor{}, finalSwitch{}, finalDoor{}, goal{};
    for (const auto id : world.Entities()) {
        const auto* entity = world.Get(id);
        if (entity->actor == ActorKind::Player) player = id;
        if (entity->mechanism == MechanismKind::Switch) {
            if (entity->position == (Cell{4,3})) { entrySwitch = id; entryDoor = entity->linkedEntity; }
            if (entity->position == (Cell{14,11})) { thirdSwitch = id; thirdDoor = entity->linkedEntity; }
            if (entity->position == (Cell{18,14})) { finalSwitch = id; finalDoor = entity->linkedEntity; }
        }
        if (entity->mechanism == MechanismKind::EchoPlate) { relayPlate = id; relayDoor = entity->linkedEntity; }
        if (entity->mechanism == MechanismKind::Trigger) goal = id;
    }
    ASSERT_TRUE(player.IsValid()); ASSERT_TRUE(entrySwitch.IsValid()); ASSERT_TRUE(entryDoor.IsValid());
    ASSERT_TRUE(relayPlate.IsValid()); ASSERT_TRUE(relayDoor.IsValid());
    ASSERT_TRUE(thirdSwitch.IsValid()); ASSERT_TRUE(thirdDoor.IsValid());
    ASSERT_TRUE(finalSwitch.IsValid()); ASSERT_TRUE(finalDoor.IsValid()); ASSERT_TRUE(goal.IsValid());

    tle::recording::RecordingData entryTape{};
    entryTape.initialState = tle::simulation::SimulationState{0,0};
    entryTape.finalTick = 3;
    entryTape.commands = {
        {{1,1,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{2,2,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{3,3,static_cast<std::int64_t>(EchoAction::Interact)}}
    };
    tle::recording::RecordingData relayTape{};
    relayTape.initialState = tle::simulation::SimulationState{0,0};
    relayTape.finalTick = 13;
    relayTape.commands = {
        {{1,1,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{2,2,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{3,3,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{4,4,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{5,5,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{6,6,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{7,7,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{8,8,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{9,9,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{10,10,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{11,11,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{12,12,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{13,13,static_cast<std::int64_t>(EchoAction::MoveSouth)}}
    };
    tle::recording::RecordingData thirdTape{};
    thirdTape.initialState = tle::simulation::SimulationState{0,0};
    thirdTape.finalTick = 23;
    thirdTape.commands = {
        {{1,1,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{2,2,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{3,3,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{4,4,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{5,5,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{6,6,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{7,7,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{8,8,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{9,9,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{10,10,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{11,11,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{12,12,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{13,13,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{14,14,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{15,15,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{16,16,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{17,17,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{18,18,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{19,19,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{20,20,static_cast<std::int64_t>(EchoAction::MoveEast)}},
        {{21,21,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{22,22,static_cast<std::int64_t>(EchoAction::MoveSouth)}},
        {{23,23,static_cast<std::int64_t>(EchoAction::Interact)}}
    };

    EchoSystem echoes;
    const auto entry = echoes.Spawn(world,entryTape,level.playerStart);
    const auto relay = echoes.Spawn(world,relayTape,level.playerStart);
    const auto third = echoes.Spawn(world,thirdTape,level.playerStart);
    ASSERT_TRUE(entry.Succeeded()); ASSERT_TRUE(relay.Succeeded()); ASSERT_TRUE(third.Succeeded());
    for(int tick=0;tick<23;++tick)ASSERT_EQ(echoes.Advance(world),WorldError::None);
    EXPECT_EQ(world.Get(entry.actor)->position,(Cell{4,2}));
    EXPECT_EQ(world.Get(relay.actor)->position,(Cell{10,7}));
    EXPECT_EQ(world.Get(third.actor)->position,(Cell{15,11}));
    for(const auto& echo:echoes.Snapshot())EXPECT_EQ(echo.state,EchoState::Completed);
    EXPECT_TRUE(world.Get(entrySwitch)->active); EXPECT_TRUE(world.Get(entryDoor)->open);
    EXPECT_TRUE(world.Get(relayPlate)->active); EXPECT_TRUE(world.Get(relayDoor)->open);
    EXPECT_TRUE(world.Get(thirdSwitch)->active); EXPECT_TRUE(world.Get(thirdDoor)->open);
    EXPECT_FALSE(world.Get(finalDoor)->open);

    std::vector<TestAction> route;
    route.insert(route.end(),3,{CommandKind::Move,Direction::East});
    route.insert(route.end(),3,{CommandKind::Move,Direction::South});
    route.insert(route.end(),5,{CommandKind::Move,Direction::East});
    route.insert(route.end(),4,{CommandKind::Move,Direction::South});
    route.insert(route.end(),5,{CommandKind::Move,Direction::East});
    route.insert(route.end(),4,{CommandKind::Move,Direction::South});
    route.insert(route.end(),4,{CommandKind::Move,Direction::East});
    route.push_back({CommandKind::Move,Direction::South});
    route.push_back({CommandKind::Interact,Direction::East});
    route.insert(route.end(),2,{CommandKind::Move,Direction::South});
    route.push_back({CommandKind::Move,Direction::East});
    RunLiveSolution(world,echoes,player,route,finalSwitch);
    EXPECT_TRUE(world.Get(finalSwitch)->active); EXPECT_TRUE(world.Get(finalDoor)->open);
    EXPECT_EQ(world.Get(player)->position,level.goal);
    EXPECT_TRUE(world.Get(goal)->active);
}

