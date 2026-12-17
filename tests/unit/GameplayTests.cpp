#include "tle/gameplay/World.hpp"
#include "tle/gameplay/Level.hpp"
#include "tle/gameplay/Echo.hpp"
#include "tle/gameplay/Save.hpp"
#include "tle/input/InputMapper.hpp"
#include <gtest/gtest.h>
#include <limits>
#include <vector>
namespace tle::gameplay{namespace{
EntityDescriptor Player(Cell c){EntityDescriptor d{};d.position=c;d.actor=ActorKind::Player;d.canInteract=true;d.collider={true,true,false,1,0xffffffffU};return d;}
EntityDescriptor Solid(Cell c){EntityDescriptor d{};d.position=c;d.collider={true,true,false,1,0xffffffffU};return d;}
TEST(Entity, GenerationProtectsStaleHandlesAndReuseIsDeterministic){World w{5,5};auto a=w.Spawn(Player({0,0}));ASSERT_TRUE(a.id.IsValid());ASSERT_EQ(w.Destroy(a.id),WorldError::None);EXPECT_EQ(w.Get(a.id),nullptr);auto b=w.Spawn(Player({1,0}));EXPECT_EQ(b.id.index,a.id.index);EXPECT_NE(b.id.generation,a.id.generation);EXPECT_EQ(w.Destroy(a.id),WorldError::InvalidEntity);}
TEST(Entity, ResetInvalidatesOldHandles){World w{3,3};auto old=w.Spawn(Player({0,0}));ASSERT_TRUE(old.id.IsValid());w.Reset();EXPECT_EQ(w.Get(old.id),nullptr);auto fresh=w.Spawn(Player({1,1}));ASSERT_TRUE(fresh.id.IsValid());EXPECT_EQ(fresh.id.index,old.id.index);EXPECT_NE(fresh.id.generation,old.id.generation);}
TEST(Entity, InvalidBounds){World bad{0,3};EXPECT_FALSE(bad.IsValid());World w{2,2};EXPECT_EQ(w.Spawn(Player({-1,0})).error,WorldError::OutOfBounds);}
TEST(World, DeterministicSameTickCommandOrder){World a{4,4};World b{4,4};auto pa=a.Spawn(Player({1,1}));auto pb=b.Spawn(Player({1,1}));ASSERT_EQ(a.Queue({1,2,CommandKind::Move,pa.id,{},Direction::East}),WorldError::None);ASSERT_EQ(a.Queue({1,1,CommandKind::Move,pa.id,{},Direction::North}),WorldError::None);ASSERT_EQ(b.Queue({1,1,CommandKind::Move,pb.id,{},Direction::North}),WorldError::None);ASSERT_EQ(b.Queue({1,2,CommandKind::Move,pb.id,{},Direction::East}),WorldError::None);ASSERT_TRUE(a.Advance().Succeeded());ASSERT_TRUE(b.Advance().Succeeded());EXPECT_EQ(a.Snapshot(),b.Snapshot());EXPECT_EQ(a.Get(pa.id)->position,(Cell{2,0}));}
TEST(World, QueueEnforcesHardCommandLimit){World w{2,2};auto actor=w.Spawn(Player({0,0}));ASSERT_TRUE(actor.id.IsValid());for(std::size_t i=0;i<kMaxQueuedCommands;++i)ASSERT_EQ(w.Queue({1,static_cast<std::uint64_t>(i),CommandKind::Move,actor.id,{},Direction::West}),WorldError::None);EXPECT_EQ(w.Queue({1,static_cast<std::uint64_t>(kMaxQueuedCommands),CommandKind::Move,actor.id,{},Direction::West}),WorldError::CommandLimit);auto result=w.Advance();ASSERT_TRUE(result.Succeeded());EXPECT_EQ(result.rejectedCommands,kMaxQueuedCommands);}
TEST(Entity, EnforcesEntitySlotCap){World w{1,1};EntityDescriptor d{};for(std::uint32_t i=0;i<kMaxEntities;++i)ASSERT_TRUE(w.Spawn(d).id.IsValid());EXPECT_EQ(w.Spawn(d).error,WorldError::EntityLimit);}
TEST(World, MovementRespectsBoundsAndSolidCollision){World w{3,2};auto p=w.Spawn(Player({0,0}));ASSERT_TRUE(p.id.IsValid());ASSERT_TRUE(w.Spawn(Solid({1,0})).id.IsValid());ASSERT_EQ(w.Queue({1,1,CommandKind::Move,p.id,{},Direction::East}),WorldError::None);auto r=w.Advance();ASSERT_TRUE(r.Succeeded());EXPECT_EQ(r.rejectedCommands,1U);EXPECT_EQ(w.Get(p.id)->position,(Cell{0,0}));ASSERT_EQ(w.Queue({2,1,CommandKind::Move,p.id,{},Direction::South}),WorldError::None);ASSERT_TRUE(w.Advance().Succeeded());EXPECT_EQ(w.Get(p.id)->position,(Cell{0,1}));}
TEST(Collision, QueriesReturnStableIdOrderAndTriggerFlags){World w{4,4};(void)w.Spawn(Solid({1,1}));EntityDescriptor t{};t.position={1,1};t.collider={true,false,true,2,0xffffffffU};(void)w.Spawn(t);auto hits=w.QueryCollisions({1,1});ASSERT_EQ(hits.size(),2U);EXPECT_LT(hits[0].entity,hits[1].entity);EXPECT_FALSE(hits[0].trigger);EXPECT_TRUE(hits[1].trigger);EXPECT_EQ(w.SetBlocked({3,3},true),WorldError::None);EXPECT_FALSE(w.CanOccupy({3,3}));}
TEST(Interaction, AutoTargetUsesNearestThenStableEntityId){
    World w{4,4};auto actor=w.Spawn(Player({0,0}));EntityDescriptor sw{};sw.mechanism=MechanismKind::Switch;
    sw.position={1,0};auto first=w.Spawn(sw);sw.position={0,1};auto second=w.Spawn(sw);
    ASSERT_TRUE(actor.id.IsValid());ASSERT_TRUE(first.id.IsValid());ASSERT_TRUE(second.id.IsValid());
    ASSERT_EQ(w.Queue({1,1,CommandKind::Interact,actor.id,{},Direction::North}),WorldError::None);
    ASSERT_TRUE(w.Advance().Succeeded());EXPECT_TRUE(w.Get(first.id)->active);EXPECT_FALSE(w.Get(second.id)->active);
}
TEST(Mechanism, SwitchOpensLinkedDoor){World w{5,2};auto actor=w.Spawn(Player({0,0}));EntityDescriptor sw{};sw.position={1,0};sw.mechanism=MechanismKind::Switch;auto switchId=w.Spawn(sw);EntityDescriptor door=Solid({2,0});door.mechanism=MechanismKind::Door;auto doorId=w.Spawn(door);ASSERT_TRUE(actor.id.IsValid());ASSERT_TRUE(switchId.id.IsValid());ASSERT_TRUE(doorId.id.IsValid());w.Get(switchId.id)->linkedEntity=doorId.id;ASSERT_EQ(w.Queue({1,1,CommandKind::Interact,actor.id,switchId.id,{}}),WorldError::None);ASSERT_TRUE(w.Advance().Succeeded());EXPECT_TRUE(w.Get(switchId.id)->active);EXPECT_TRUE(w.Get(doorId.id)->open);EXPECT_TRUE(w.CanOccupy({2,0},actor.id));}
TEST(Mechanism, ControlledDoorRejectsDirectToggle){
    World w{3,2};auto actor=w.Spawn(Player({0,0}));
    EntityDescriptor door=Solid({1,0});door.mechanism=MechanismKind::Door;door.open=true;auto d=w.Spawn(door);
    EntityDescriptor sw{};sw.position={0,1};sw.mechanism=MechanismKind::Switch;sw.active=true;sw.linkedEntity=d.id;auto source=w.Spawn(sw);
    ASSERT_TRUE(actor.id.IsValid());ASSERT_TRUE(d.id.IsValid());ASSERT_TRUE(source.id.IsValid());
    ASSERT_EQ(w.Queue({1,1,CommandKind::Interact,actor.id,d.id,{}}),WorldError::None);
    const auto step=w.Advance();ASSERT_TRUE(step.Succeeded());EXPECT_EQ(step.rejectedCommands,1U);EXPECT_TRUE(w.Get(d.id)->open);
}
TEST(Mechanism, PressurePlateUpdatesDoorAutomatically){World w{3,2};auto actor=w.Spawn(Player({0,0}));EntityDescriptor plate{};plate.position={0,0};plate.mechanism=MechanismKind::PressurePlate;auto p=w.Spawn(plate);EntityDescriptor door=Solid({1,0});door.mechanism=MechanismKind::Door;auto d=w.Spawn(door);w.Get(p.id)->linkedEntity=d.id;ASSERT_TRUE(w.Advance().Succeeded());EXPECT_TRUE(w.Get(p.id)->active);EXPECT_TRUE(w.Get(d.id)->open);ASSERT_EQ(w.Destroy(actor.id),WorldError::None);ASSERT_TRUE(w.Advance().Succeeded());EXPECT_FALSE(w.Get(p.id)->active);EXPECT_FALSE(w.Get(d.id)->open);}
TEST(SystemSchedule, StablePhaseAndRegistrationOrder){World w{2,2};std::vector<int>order;ASSERT_EQ(w.RegisterSystem({SystemPhase::AfterMechanisms,"late",[&](World&){order.push_back(3);return WorldError::None;}}),WorldError::None);ASSERT_EQ(w.RegisterSystem({SystemPhase::AfterCommands,"first",[&](World&){order.push_back(1);return WorldError::None;}}),WorldError::None);ASSERT_EQ(w.RegisterSystem({SystemPhase::AfterCommands,"second",[&](World&){order.push_back(2);return WorldError::None;}}),WorldError::None);EXPECT_EQ(w.RegisterSystem({SystemPhase::AfterCommands,"first",[](World&){return WorldError::None;}}),WorldError::InvalidSystem);ASSERT_TRUE(w.Advance().Succeeded());EXPECT_EQ(order,(std::vector<int>{1,2,3}));}
TEST(World, RejectsSnapshotWithOverlappingSolidColliders){World w{3,3};auto a=w.Spawn(Solid({1,1}));ASSERT_TRUE(a.id.IsValid());auto b=w.Spawn(Solid({2,1}));ASSERT_TRUE(b.id.IsValid());auto snapshot=w.Snapshot();snapshot.slots[1].entity.position={1,1};World target{2,2};EXPECT_EQ(target.Restore(snapshot),WorldError::InvalidSnapshot);}
TEST(World, SpawnRejectsIncompatibleMechanismLink){World w{3,1};auto actor=w.Spawn(Player({0,0}));ASSERT_TRUE(actor.id.IsValid());EntityDescriptor sw{};sw.position={1,0};sw.mechanism=MechanismKind::Switch;sw.linkedEntity=actor.id;EXPECT_EQ(w.Spawn(sw).error,WorldError::InvalidMechanism);}
TEST(World, RestoreRejectsIncompatibleMechanismLink){World w{3,1};auto actor=w.Spawn(Player({0,0}));EntityDescriptor sw{};sw.position={1,0};sw.mechanism=MechanismKind::Switch;auto switchId=w.Spawn(sw);ASSERT_TRUE(actor.id.IsValid());ASSERT_TRUE(switchId.id.IsValid());w.Get(switchId.id)->linkedEntity=actor.id;World target{1,1};EXPECT_EQ(target.Restore(w.Snapshot()),WorldError::InvalidSnapshot);}
TEST(World, ResetAndRestoreAreRejectedDuringSystemTickWithoutTickRewind){
    World w{2,2};auto actor=w.Spawn(Player({0,0}));ASSERT_TRUE(actor.id.IsValid());
    WorldSnapshot replacement=w.Snapshot();replacement.tick=0;
    WorldError restoreError=WorldError::None;
    ASSERT_EQ(w.RegisterSystem({SystemPhase::AfterCommands,"lifecycle-guard",[&](World& current){
        current.Reset();
        restoreError=current.Restore(replacement);
        return WorldError::None;
    }}),WorldError::None);
    const auto step=w.Advance();ASSERT_TRUE(step.Succeeded());EXPECT_EQ(w.Tick(),1U);
    EXPECT_EQ(restoreError,WorldError::InvalidLifecycle);EXPECT_NE(w.Get(actor.id),nullptr);
}
TEST(World, SystemRegisteredDuringTickRunsOnNextTick){
    World w{2,2};std::vector<int>calls;bool registered=false;
    ASSERT_EQ(w.RegisterSystem({SystemPhase::AfterCommands,"register",[&](World& current){
        calls.push_back(1);
        if(!registered){registered=true;return current.RegisterSystem({SystemPhase::AfterCommands,"later",[&](World&){calls.push_back(2);return WorldError::None;}});}
        return WorldError::None;
    }}),WorldError::None);
    ASSERT_TRUE(w.Advance().Succeeded());EXPECT_EQ(calls,(std::vector<int>{1}));
    ASSERT_TRUE(w.Advance().Succeeded());EXPECT_EQ(calls,(std::vector<int>{1,1,2}));
}
TEST(World, RejectsMovementFromOutOfBoundsMutableEntityState){
    World w{2,2};auto actor=w.Spawn(Player({0,0}));ASSERT_TRUE(actor.id.IsValid());
    w.Get(actor.id)->position={std::numeric_limits<std::int32_t>::max(),0};
    ASSERT_EQ(w.Queue({1,1,CommandKind::Move,actor.id,{},Direction::East}),WorldError::None);
    const auto step=w.Advance();ASSERT_TRUE(step.Succeeded());EXPECT_EQ(step.rejectedCommands,1U);
    EXPECT_EQ(w.Get(actor.id)->position,(Cell{std::numeric_limits<std::int32_t>::max(),0}));
}
TEST(Mechanism, LinkedSwitchSourcesResolveOrAfterAllCommands){
    World w{3,2};auto actor=w.Spawn(Player({0,0}));
    EntityDescriptor door=Solid({1,0});door.mechanism=MechanismKind::Door;door.open=true;auto d=w.Spawn(door);
    EntityDescriptor first{};first.position={0,1};first.mechanism=MechanismKind::Switch;first.active=true;first.linkedEntity=d.id;auto a=w.Spawn(first);
    EntityDescriptor second{};second.position={2,1};second.mechanism=MechanismKind::Switch;second.active=true;second.linkedEntity=d.id;auto b=w.Spawn(second);
    ASSERT_TRUE(actor.id.IsValid());ASSERT_TRUE(d.id.IsValid());ASSERT_TRUE(a.id.IsValid());ASSERT_TRUE(b.id.IsValid());
    ASSERT_EQ(w.Queue({1,1,CommandKind::Interact,actor.id,a.id,{}}),WorldError::None);
    ASSERT_EQ(w.Queue({1,2,CommandKind::Move,actor.id,{},Direction::East}),WorldError::None);
    const auto step=w.Advance();ASSERT_TRUE(step.Succeeded());EXPECT_EQ(step.executedCommands,2U);
    EXPECT_FALSE(w.Get(a.id)->active);EXPECT_TRUE(w.Get(b.id)->active);EXPECT_TRUE(w.Get(d.id)->open);
    EXPECT_EQ(w.Get(actor.id)->position,(Cell{1,0}));
}
TEST(World, RestoreRejectsNonCanonicalDeadSlot){
    World source{2,2};auto entity=source.Spawn(EntityDescriptor{});ASSERT_TRUE(entity.id.IsValid());
    ASSERT_EQ(source.Destroy(entity.id),WorldError::None);auto snapshot=source.Snapshot();
    snapshot.slots[0].entity.position={1,0};World target{1,1};
    EXPECT_EQ(target.Restore(snapshot),WorldError::InvalidSnapshot);
}
TEST(World, TickOverflowDoesNotMutateSnapshot){World w{2,2};auto snap=w.Snapshot();snap.tick=std::numeric_limits<std::uint64_t>::max();ASSERT_EQ(w.Restore(snap),WorldError::None);const auto before=w.Snapshot();const auto step=w.Advance();EXPECT_EQ(step.error,WorldError::TickOverflow);EXPECT_EQ(w.Snapshot(),before);}
TEST(World, SystemFailureRollsBackWorldMutations){World w{2,2};auto p=w.Spawn(Player({0,0}));ASSERT_TRUE(p.id.IsValid());ASSERT_EQ(w.RegisterSystem({SystemPhase::AfterCommands,"fail",[](World& world){auto* actor=world.Get({0,1});if(actor)actor->position={1,1};return WorldError::SystemFailure;}}),WorldError::None);const auto before=w.Snapshot();EXPECT_EQ(w.Advance().error,WorldError::SystemFailure);EXPECT_EQ(w.Snapshot(),before);}
TEST(World, SnapshotRestorePreservesTickHandlesAndQueue){World w{4,4};auto actor=w.Spawn(Player({0,0}));ASSERT_EQ(w.Queue({2,7,CommandKind::Move,actor.id,{},Direction::East}),WorldError::None);ASSERT_TRUE(w.Advance().Succeeded());const auto snap=w.Snapshot();World restored{1,1};ASSERT_EQ(restored.Restore(snap),WorldError::None);EXPECT_EQ(restored.Snapshot(),snap);ASSERT_TRUE(restored.Advance().Succeeded());EXPECT_EQ(restored.Get(actor.id)->position,(Cell{1,0}));}
TEST(Level, ValidatesAndInitializesPlacementAndLinks){LevelData l{};l.id=1;l.name="unit";l.width=4;l.height=2;l.walls={{3,1}};l.placements.push_back({Player({0,0}),std::nullopt});EntityDescriptor door=Solid({2,0});door.mechanism=MechanismKind::Door;l.placements.push_back({door,std::nullopt});EntityDescriptor sw{};sw.position={1,0};sw.mechanism=MechanismKind::Switch;l.placements.push_back({sw,1});auto result=InitializeLevel(l);ASSERT_TRUE(result.Succeeded());EXPECT_EQ(result.world.Entities().size(),3U);auto ids=result.world.Entities();EXPECT_EQ(result.world.Get(ids[2])->linkedEntity,ids[1]);EXPECT_TRUE(result.world.IsBlocked({3,1}));}
TEST(Level, FingerprintIsCanonicalAndTracksGameplayStructure) {
    LevelData level{};
    level.id = 17;
    level.name = "Residue";
    level.width = 4;
    level.height = 3;
    level.walls = {{3, 2}};
    level.placements.push_back({Player({0, 0}), std::nullopt});
    EntityDescriptor door = Solid({2, 0});
    door.mechanism = MechanismKind::Door;
    level.placements.push_back({door, std::nullopt});
    EntityDescriptor sw{};
    sw.position = {1, 0};
    sw.mechanism = MechanismKind::Switch;
    level.placements.push_back({sw, 1});

    const auto fingerprint = ComputeLevelFingerprint(level);
    ASSERT_NE(fingerprint, 0U);
    auto presentationOnlyChange = level;
    presentationOnlyChange.name = "Résidu";
    EXPECT_EQ(ComputeLevelFingerprint(presentationOnlyChange), fingerprint);

    auto changedGeometry = level;
    changedGeometry.walls[0] = {3, 1};
    EXPECT_NE(ComputeLevelFingerprint(changedGeometry), fingerprint);
    auto changedPlacement = level;
    changedPlacement.placements[2].entity.position = {1, 1};
    EXPECT_NE(ComputeLevelFingerprint(changedPlacement), fingerprint);
    EXPECT_EQ(ComputeLevelFingerprint(LevelData{}), 0U);
}

TEST(Level, RejectsIncompatibleMechanismLinks){LevelData l{};l.id=1;l.name="links";l.width=3;l.height=1;EntityDescriptor sw{};sw.position={0,0};sw.mechanism=MechanismKind::Switch;l.placements.push_back({sw,1});l.placements.push_back({Player({1,0}),std::nullopt});EXPECT_EQ(ValidateLevel(l),LevelError::InvalidLink);}
TEST(Level, RejectsDuplicateWallsAndInvalidLink){LevelData l{};l.id=1;l.name="bad";l.width=2;l.height=2;l.walls={{0,0},{0,0}};EXPECT_EQ(ValidateLevel(l),LevelError::InvalidWall);l.walls.clear();l.placements.push_back({Player({0,0}),99});EXPECT_EQ(ValidateLevel(l),LevelError::InvalidLink);}
recording::RecordingData EchoTape(){recording::RecordingData r{};r.initialState=simulation::SimulationState{0,0};r.finalTick=2;r.commands.push_back({simulation::ValueDeltaCommand{1,1,static_cast<std::int64_t>(EchoAction::MoveEast)}});r.commands.push_back({simulation::ValueDeltaCommand{2,2,static_cast<std::int64_t>(EchoAction::Interact)}});return r;}
TEST(Echo, SpawnRejectsBlockedCellWithoutMutatingWorld){
    World w{3,3};ASSERT_EQ(w.SetBlocked({1,1},true),WorldError::None);EchoSystem echoes;
    const auto result=echoes.Spawn(w,EchoTape(),{1,1});EXPECT_EQ(result.error,EchoError::WorldFailure);
    EXPECT_EQ(echoes.Count(),0U);EXPECT_TRUE(w.Entities().empty());EXPECT_TRUE(w.IsBlocked({1,1}));
}
TEST(Echo, SpawnRejectsSolidCollisionUsingEchoColliderMasks){
    World w{3,3};EntityDescriptor solid{};solid.position={1,1};solid.collider={true,true,false,1,2};ASSERT_TRUE(w.Spawn(solid).id.IsValid());
    EchoSystem echoes;const auto result=echoes.Spawn(w,EchoTape(),{1,1});EXPECT_EQ(result.error,EchoError::WorldFailure);
    EXPECT_EQ(echoes.Count(),0U);EXPECT_EQ(w.Entities().size(),1U);
}
TEST(Echo, AdvanceRollsBackIfSystemRemovesRunningEcho){
    World w{3,3};EchoSystem echoes;const auto id=echoes.Spawn(w,EchoTape(),{0,0});ASSERT_TRUE(id.Succeeded());
    ASSERT_EQ(w.RegisterSystem({SystemPhase::AfterMechanisms,"destroy-echo",[actor=id.actor](World&current){return current.Destroy(actor);}}),WorldError::None);
    const auto before=w.Snapshot();const auto result=echoes.Advance(w);EXPECT_EQ(result,WorldError::InvalidEntity);EXPECT_EQ(w.Snapshot(),before);
    const auto snapshots=echoes.Snapshot();ASSERT_EQ(snapshots.size(),1U);EXPECT_EQ(snapshots[0].replayTick,0U);EXPECT_EQ(snapshots[0].commandCursor,0U);EXPECT_EQ(snapshots[0].state,EchoState::Running);
}
TEST(Echo, RestoreRejectsDuplicateControllersAndFutureReplayTick){
    World w{3,3};EchoSystem source;auto id=source.Spawn(w,EchoTape(),{0,0});ASSERT_TRUE(id.Succeeded());auto snapshots=source.Snapshot();
    EchoSystem target;auto duplicate=snapshots;duplicate.push_back(snapshots.front());EXPECT_EQ(target.Restore(w,duplicate),EchoError::InvalidSnapshot);
    snapshots[0].replayTick=w.Tick()+1;EXPECT_EQ(target.Restore(w,snapshots),EchoError::InvalidSnapshot);
}
TEST(Echo, ResetRejectsBlockedSpawnCellWithoutMutatingController){
    World w{3,3};EchoSystem echoes;auto id=echoes.Spawn(w,EchoTape(),{0,0});ASSERT_TRUE(id.Succeeded());
    ASSERT_EQ(w.SetBlocked({0,0},true),WorldError::None);const auto before=echoes.Snapshot();
    EXPECT_EQ(echoes.Reset(w,id.actor),EchoError::WorldFailure);EXPECT_EQ(echoes.Snapshot(),before);
    EXPECT_EQ(w.Get(id.actor)->position,(Cell{0,0}));ASSERT_EQ(w.SetBlocked({0,0},false),WorldError::None);
    EXPECT_EQ(echoes.Reset(w,id.actor),EchoError::None);
}
TEST(Echo, ReplayMovesAndInteractsWithSwitch){World w{5,2};EntityDescriptor sw{};sw.position={2,0};sw.mechanism=MechanismKind::Switch;auto s=w.Spawn(sw);EntityDescriptor door=Solid({3,0});door.mechanism=MechanismKind::Door;auto d=w.Spawn(door);w.Get(s.id)->linkedEntity=d.id;EchoSystem echoes;auto created=echoes.Spawn(w,EchoTape(),{0,0});ASSERT_TRUE(created.Succeeded());ASSERT_EQ(echoes.Advance(w),WorldError::None);EXPECT_EQ(w.Get(created.actor)->position,(Cell{1,0}));ASSERT_EQ(echoes.Advance(w),WorldError::None);EXPECT_TRUE(w.Get(s.id)->active);EXPECT_TRUE(w.Get(d.id)->open);EXPECT_EQ(echoes.Snapshot()[0].state,EchoState::Completed);EXPECT_TRUE(w.Get(created.actor)->enabled);}
TEST(Echo, AdvanceExposesRejectedGameplayCommandsForFrontendFeedback){
    World w{3,2};auto player=w.Spawn(Player({0,0}));ASSERT_TRUE(player.id.IsValid());
    ASSERT_TRUE(w.Spawn(Solid({1,0})).id.IsValid());EchoSystem echoes;
    recording::RecordingData empty{};empty.initialState=simulation::SimulationState{0,0};empty.finalTick=1;
    ASSERT_TRUE(echoes.Spawn(w,empty,{2,1}).Succeeded());
    ASSERT_EQ(w.Queue({1,1,CommandKind::Move,player.id,{},Direction::East}),WorldError::None);
    AdvanceResult result{};ASSERT_EQ(echoes.Advance(w,&result),WorldError::None);
    EXPECT_EQ(result.completedTick,1U);EXPECT_EQ(result.rejectedCommands,1U);EXPECT_EQ(result.executedCommands,0U);
    EXPECT_EQ(w.Get(player.id)->position,(Cell{0,0}));
}
TEST(Echo, PlaybackAdvancesAlongsideLivePlayerDuringRecording){
    World w{4,2};
    auto player=w.Spawn(Player({0,0}));ASSERT_TRUE(player.id.IsValid());
    EchoSystem echoes;
    ASSERT_TRUE(echoes.Spawn(w,EchoTape(),{0,1}).Succeeded());
    ASSERT_EQ(w.Queue({1,1,CommandKind::Move,player.id,{},Direction::East}),WorldError::None);
    AdvanceResult result{};
    ASSERT_EQ(echoes.Advance(w,&result),WorldError::None);
    EXPECT_EQ(result.completedTick,1U);
    EXPECT_EQ(w.Get(player.id)->position,(Cell{1,0}));
    const auto snapshots=echoes.Snapshot();
    ASSERT_EQ(snapshots.size(),1U);
    EXPECT_EQ(w.Get(snapshots.front().actor)->position,(Cell{1,1}));
}
TEST(Echo, AllExistingEchoesAdvanceAlongsideLivePlayerDuringRecording){
    World w{5,3};
    auto player=w.Spawn(Player({0,0}));ASSERT_TRUE(player.id.IsValid());
    EchoSystem echoes;
    const auto first=echoes.Spawn(w,EchoTape(),{0,1});
    const auto second=echoes.Spawn(w,EchoTape(),{0,2});
    ASSERT_TRUE(first.Succeeded());ASSERT_TRUE(second.Succeeded());
    ASSERT_EQ(w.Queue({1,1,CommandKind::Move,player.id,{},Direction::East}),WorldError::None);
    AdvanceResult result{};
    ASSERT_EQ(echoes.Advance(w,&result),WorldError::None);
    EXPECT_EQ(result.completedTick,1U);
    EXPECT_EQ(w.Get(player.id)->position,(Cell{1,0}));
    EXPECT_EQ(w.Get(first.actor)->position,(Cell{1,1}));
    EXPECT_EQ(w.Get(second.actor)->position,(Cell{1,2}));
    ASSERT_EQ(echoes.Snapshot().size(),2U);
}
TEST(Echo, CompletedEchoRemainsOnPressurePlateAndHoldsDoor) {
    World w{4,2};
    EntityDescriptor plate{}; plate.position={1,0}; plate.mechanism=MechanismKind::PressurePlate;
    auto plateId=w.Spawn(plate);
    EntityDescriptor door=Solid({2,0}); door.mechanism=MechanismKind::Door;
    auto doorId=w.Spawn(door);
    ASSERT_TRUE(plateId.id.IsValid()); ASSERT_TRUE(doorId.id.IsValid());
    w.Get(plateId.id)->linkedEntity=doorId.id;
    recording::RecordingData tape{}; tape.initialState=simulation::SimulationState{0,0}; tape.finalTick=1;
    tape.commands.push_back({simulation::ValueDeltaCommand{1,1,static_cast<std::int64_t>(EchoAction::MoveEast)}});
    EchoSystem echoes; const auto created=echoes.Spawn(w,tape,{0,0}); ASSERT_TRUE(created.Succeeded());
    ASSERT_EQ(echoes.Advance(w),WorldError::None);
    EXPECT_EQ(echoes.Snapshot()[0].state,EchoState::Completed);
    EXPECT_TRUE(w.Get(created.actor)->enabled);
    EXPECT_TRUE(w.Get(plateId.id)->active);
    EXPECT_TRUE(w.Get(doorId.id)->open);
    ASSERT_EQ(w.Advance().error,WorldError::None);
    EXPECT_TRUE(w.Get(plateId.id)->active);
    EXPECT_TRUE(w.Get(doorId.id)->open);
}
TEST(GameplayRecording, InputActionsRecordIntoEchoCompatibleTape){input::InputMapper mapper;constexpr input::Mapping mapping[]{{input::PhysicalKey::D,input::Action::MoveEast},{input::PhysicalKey::E,input::Action::Interact}};ASSERT_EQ(mapper.SetMappings(mapping),input::InputError::None);constexpr input::PhysicalKey keys[]{input::PhysicalKey::D,input::PhysicalKey::E};const auto frame=mapper.Update(keys);const EntityId actor{5,1};const auto generated=mapper.Commands(frame,actor,1,10);ASSERT_TRUE(generated.Succeeded());const auto&commands=generated.commands;ASSERT_EQ(commands.size(),2U);GameplayRecorder recorder;ASSERT_EQ(recorder.Start(simulation::SimulationState{0,0},actor),recording::RecordingError::None);for(const auto&cmd:commands)ASSERT_EQ(recorder.Record({cmd,WorldError::None}),recording::RecordingError::None);ASSERT_EQ(recorder.Finalize(1),recording::RecordingError::None);const auto*tape=recorder.GetRecording();ASSERT_NE(tape,nullptr);ASSERT_EQ(tape->commands.size(),2U);EXPECT_EQ(tape->commands[0].command.delta,2);EXPECT_EQ(tape->commands[1].command.delta,5);World world{3,2};EntityDescriptor sw{};sw.position={1,0};sw.mechanism=MechanismKind::Switch;auto switchId=world.Spawn(sw);EchoSystem echoes;auto echo=echoes.Spawn(world,*tape,{0,0});ASSERT_TRUE(echo.Succeeded());ASSERT_EQ(echoes.Advance(world),WorldError::None);EXPECT_EQ(world.Get(echo.actor)->position,(Cell{1,0}));EXPECT_TRUE(world.Get(switchId.id)->active);}
TEST(Echo, ReplayFailureRollsBackWorldAndCursor){recording::RecordingData tape{};tape.initialState=simulation::SimulationState{0,std::numeric_limits<std::int64_t>::max()};tape.finalTick=1;tape.commands.push_back({simulation::ValueDeltaCommand{1,1,static_cast<std::int64_t>(EchoAction::MoveNorth)}});World w{3,3};EchoSystem echoes;auto id=echoes.Spawn(w,tape,{1,1});ASSERT_TRUE(id.Succeeded());const auto before=w.Snapshot();const auto result=echoes.Advance(w);EXPECT_EQ(result,WorldError::SystemFailure);EXPECT_EQ(w.Snapshot(),before);const auto state=echoes.Snapshot();ASSERT_EQ(state.size(),1U);EXPECT_EQ(state[0].replayTick,0U);EXPECT_EQ(state[0].commandCursor,0U);EXPECT_EQ(state[0].state,EchoState::Running);}
TEST(Echo, RejectsBadActionAndCapsControllers){World w{5,5};EchoSystem e;auto bad=EchoTape();bad.commands[0].command.delta=42;EXPECT_EQ(e.Spawn(w,bad,{0,0}).error,EchoError::InvalidRecording);auto good=EchoTape();for(std::size_t i=0;i<kMaxEchoes;++i)ASSERT_TRUE(e.Spawn(w,good,{static_cast<std::int32_t>(i),1}).Succeeded());EXPECT_EQ(e.Spawn(w,good,{0,2}).error,EchoError::Limit);}
TEST(Echo, StopAndResetAreExplicit){World w{4,2};EchoSystem e;auto r=EchoTape();auto id=e.Spawn(w,r,{0,0});ASSERT_TRUE(id.Succeeded());ASSERT_EQ(e.Advance(w),WorldError::None);ASSERT_EQ(e.Stop(w,id.actor),EchoError::None);EXPECT_FALSE(w.Get(id.actor)->enabled);World resetWorld{4,2};EchoSystem resetEchoes;auto id2=resetEchoes.Spawn(resetWorld,r,{0,0});ASSERT_TRUE(id2.Succeeded());ASSERT_EQ(resetEchoes.Reset(resetWorld,id2.actor),EchoError::None);EXPECT_EQ(resetWorld.Get(id2.actor)->position,(Cell{0,0}));}
}}

namespace tle::gameplay { namespace {
TEST(Mechanism, EchoPlateOnlyActivatesForEchoAndKeepsLinkedDoorOpen) {
    World w{4,2};
    auto player=w.Spawn(Player({1,0}));
    EntityDescriptor echo{};echo.position={0,0};echo.actor=ActorKind::Echo;echo.collider={true,false,true,2,0xffffffffU};auto echoId=w.Spawn(echo);
    EntityDescriptor plate{};plate.position={1,0};plate.mechanism=MechanismKind::EchoPlate;auto plateId=w.Spawn(plate);
    EntityDescriptor door=Solid({2,0});door.mechanism=MechanismKind::Door;auto doorId=w.Spawn(door);
    ASSERT_TRUE(player.id.IsValid());ASSERT_TRUE(echoId.id.IsValid());ASSERT_TRUE(plateId.id.IsValid());ASSERT_TRUE(doorId.id.IsValid());
    w.Get(plateId.id)->linkedEntity=doorId.id;
    ASSERT_TRUE(w.Advance().Succeeded());EXPECT_FALSE(w.Get(plateId.id)->active);EXPECT_FALSE(w.Get(doorId.id)->open);
    w.Get(echoId.id)->position={1,0};ASSERT_TRUE(w.Advance().Succeeded());EXPECT_TRUE(w.Get(plateId.id)->active);EXPECT_TRUE(w.Get(doorId.id)->open);
    w.Get(echoId.id)->enabled=false;ASSERT_TRUE(w.Advance().Succeeded());EXPECT_FALSE(w.Get(plateId.id)->active);EXPECT_FALSE(w.Get(doorId.id)->open);
    SaveData save{w.Snapshot(),{}};std::vector<std::uint8_t> bytes;ASSERT_EQ(SerializeSave(save,bytes),SaveError::None);SaveData decoded{};ASSERT_EQ(DeserializeSave(bytes,decoded),SaveError::None);EXPECT_EQ(decoded.world,w.Snapshot());
}


TEST(World, AdvanceReturnsPerCommandAcceptanceAndExactCommandIdentity) {
    World world{3, 2};
    const auto player = world.Spawn(Player({0, 0}));
    ASSERT_TRUE(player.id.IsValid());
    ASSERT_TRUE(world.Spawn(Solid({1, 0})).id.IsValid());

    const GameplayCommand rejected{1, 10, CommandKind::Move, player.id, {}, Direction::East};
    const GameplayCommand accepted{1, 20, CommandKind::Move, player.id, {}, Direction::South};
    ASSERT_EQ(world.Queue(rejected), WorldError::None);
    ASSERT_EQ(world.Queue(accepted), WorldError::None);

    const auto result = world.Advance();
    ASSERT_TRUE(result.Succeeded());
    ASSERT_EQ(result.commandResults.size(), 2U);
    EXPECT_EQ(result.commandResults[0].command, rejected);
    EXPECT_EQ(result.commandResults[0].error, WorldError::Collision);
    EXPECT_FALSE(result.commandResults[0].Accepted());
    EXPECT_EQ(result.commandResults[1].command, accepted);
    EXPECT_EQ(result.commandResults[1].error, WorldError::None);
    EXPECT_TRUE(result.commandResults[1].Accepted());
    EXPECT_EQ(result.executedCommands, 1U);
    EXPECT_EQ(result.rejectedCommands, 1U);
    EXPECT_EQ(world.Get(player.id)->position, (Cell{0, 1}));
}

TEST(World, AdvanceOutcomesFollowDeterministicExecutionOrder) {
    World world{3, 3};
    const auto player = world.Spawn(Player({1, 1}));
    ASSERT_TRUE(player.id.IsValid());
    const GameplayCommand laterOrder{1, 9, CommandKind::Move, player.id, {}, Direction::East};
    const GameplayCommand earlierOrder{1, 2, CommandKind::Move, player.id, {}, Direction::North};
    ASSERT_EQ(world.Queue(laterOrder), WorldError::None);
    ASSERT_EQ(world.Queue(earlierOrder), WorldError::None);

    const auto result = world.Advance();
    ASSERT_TRUE(result.Succeeded());
    ASSERT_EQ(result.commandResults.size(), 2U);
    EXPECT_EQ(result.commandResults[0].command, earlierOrder);
    EXPECT_EQ(result.commandResults[1].command, laterOrder);
    EXPECT_EQ(world.Get(player.id)->position, (Cell{2, 0}));
}


TEST(Echo, RejectedRecordedActionRollsBackWorldAndDoesNotAdvanceCursor) {
    World world{3, 2};
    ASSERT_TRUE(world.Spawn(Solid({1, 0})).id.IsValid());
    EchoSystem echoes;
    const auto spawned = echoes.Spawn(world, EchoTape(), {0, 0});
    ASSERT_TRUE(spawned.Succeeded());

    const auto before = world.Snapshot();
    const auto result = echoes.Advance(world);
    EXPECT_EQ(result, WorldError::Collision);
    EXPECT_EQ(world.Snapshot(), before);

    const auto snapshots = echoes.Snapshot();
    ASSERT_EQ(snapshots.size(), 1U);
    EXPECT_EQ(snapshots.front().replayTick, 0U);
    EXPECT_EQ(snapshots.front().commandCursor, 0U);
    EXPECT_EQ(snapshots.front().state, EchoState::Running);
}

TEST(GameplayRecorder, StoresOnlyCommandsConfirmedByWorld) {
    GameplayRecorder recorder;
    const EntityId player{4, 2};
    ASSERT_EQ(recorder.Start(simulation::SimulationState{0, 0}, player),
              recording::RecordingError::None);

    const GameplayCommand blocked{1, 1, CommandKind::Move, player, {}, Direction::East};
    const GameplayCommand moved{1, 2, CommandKind::Move, player, {}, Direction::South};
    ASSERT_EQ(recorder.Record({blocked, WorldError::Collision}),
              recording::RecordingError::None);
    ASSERT_EQ(recorder.Record({moved, WorldError::None}),
              recording::RecordingError::None);
    ASSERT_EQ(recorder.Finalize(1), recording::RecordingError::None);

    const auto* tape = recorder.GetRecording();
    ASSERT_NE(tape, nullptr);
    ASSERT_EQ(tape->commands.size(), 1U);
    EXPECT_EQ(tape->commands.front().command.delta, 3);
    EXPECT_EQ(tape->commands.front().command.targetTick, 1U);
}

TEST(GameplayRecorder, RejectsOutcomeForAnotherActor) {
    GameplayRecorder recorder;
    const EntityId player{4, 2};
    ASSERT_EQ(recorder.Start(simulation::SimulationState{0, 0}, player),
              recording::RecordingError::None);
    const GameplayCommand foreign{1, 1, CommandKind::Move, EntityId{5, 1}, {}, Direction::North};
    EXPECT_EQ(recorder.Record({foreign, WorldError::None}),
              recording::RecordingError::InvalidCommand);
}

TEST(World, CommandOutcomePreservesResolvedInteractionTarget) {
    World world{4, 4};
    const auto actor = world.Spawn(Player({0, 0}));
    EntityDescriptor mechanism{};
    mechanism.mechanism = MechanismKind::Switch;
    mechanism.position = {1, 0};
    const auto nearest = world.Spawn(mechanism);
    mechanism.position = {0, 1};
    const auto other = world.Spawn(mechanism);
    ASSERT_TRUE(actor.id.IsValid());
    ASSERT_TRUE(nearest.id.IsValid());
    ASSERT_TRUE(other.id.IsValid());

    const GameplayCommand automatic{1, 7, CommandKind::Interact, actor.id, {}, Direction::North};
    ASSERT_EQ(world.Queue(automatic), WorldError::None);
    const auto result = world.Advance();
    ASSERT_TRUE(result.Succeeded());
    ASSERT_EQ(result.commandResults.size(), 1U);
    EXPECT_EQ(result.commandResults.front().command, automatic);
    EXPECT_EQ(result.commandResults.front().resolvedTarget, nearest.id);
    EXPECT_TRUE(world.Get(nearest.id)->active);
    EXPECT_FALSE(world.Get(other.id)->active);
}

TEST(World, ExplicitInteractionOutcomeRetainsGenerationAwareTarget) {
    World world{4, 4};
    const auto actor = world.Spawn(Player({0, 0}));
    EntityDescriptor mechanism{};
    mechanism.position = {0, 1};
    mechanism.mechanism = MechanismKind::Switch;
    const auto target = world.Spawn(mechanism);
    ASSERT_TRUE(actor.id.IsValid());
    ASSERT_TRUE(target.id.IsValid());
    ASSERT_EQ(world.Queue({1, 3, CommandKind::Interact, actor.id, target.id, Direction::North}),
              WorldError::None);

    const auto result = world.Advance();
    ASSERT_TRUE(result.Succeeded());
    ASSERT_EQ(result.commandResults.size(), 1U);
    EXPECT_EQ(result.commandResults.front().resolvedTarget, target.id);
}

}}
