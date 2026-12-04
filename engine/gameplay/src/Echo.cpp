#include "tle/gameplay/Echo.hpp"
#include <algorithm>
#include <limits>
#include <utility>
namespace tle::gameplay{
namespace {
bool EchoCellAllowed(const World& world, Cell cell, EntityId ignore) {
    if (cell.x < 0 || cell.y < 0 || static_cast<std::uint32_t>(cell.x) >= world.Width() ||
        static_cast<std::uint32_t>(cell.y) >= world.Height() || world.IsBlocked(cell)) return false;
    for (const auto hit : world.QueryCollisions(cell, ignore)) {
        const auto* other = world.Get(hit.entity);
        if (other && other->collider.solid && other->actor != ActorKind::Player &&
            !(other->mechanism == MechanismKind::Door && other->open)) return false;
    }
    return true;
}
}
recording::RecordingError GameplayRecorder::Start(simulation::SimulationState initial,EntityId actor){if(!actor.IsValid())return recording::RecordingError::InvalidCommand;const auto error=session_.Start(initial);if(error==recording::RecordingError::None)actor_=actor;return error;}
recording::RecordingError GameplayRecorder::Record(const GameplayCommand&command,simulation::Tick current){if(!actor_.IsValid()||command.actor!=actor_)return recording::RecordingError::InvalidCommand;if(command.kind==CommandKind::Interact&&command.target.IsValid())return recording::RecordingError::UnsupportedCommand;std::int64_t action=0;switch(command.kind){case CommandKind::Move:switch(command.direction){case Direction::North:action=1;break;case Direction::East:action=2;break;case Direction::South:action=3;break;case Direction::West:action=4;break;}break;case CommandKind::Interact:action=5;break;default:return recording::RecordingError::InvalidCommand;}return session_.Record({command.targetTick,command.order,action},current);}
recording::RecordingError GameplayRecorder::Finalize(simulation::Tick finalTick){if(!actor_.IsValid())return recording::RecordingError::InvalidState;return session_.Finalize(finalTick);}
bool EchoSystem::ValidTape(const recording::RecordingData&t)noexcept{if(recording::Validate(t)!=recording::RecordingError::None)return false;for(const auto&c:t.commands)if(c.command.delta<1||c.command.delta>5)return false;return true;}
EchoResult EchoSystem::Spawn(World& w,const recording::RecordingData& tape,Cell cell) {
    if(!ValidTape(tape))return{EchoError::InvalidRecording,{}};
    if(echoes_.size()>=kMaxEchoes)return{EchoError::Limit,{}};

    // Every rehearsal is rebuilt from the level's canonical tick zero. A tape
    // recorded after another Echo has advanced therefore needs its timeline
    // rebased, while preserving every relative delay between player actions.
    recording::RecordingData normalized=tape;
    const auto sourceStart=normalized.initialState.GetTick();
    const auto targetStart=w.Tick();
    if(sourceStart>normalized.finalTick)return{EchoError::InvalidRecording,{}};
    const auto shift=[sourceStart,targetStart](std::uint64_t tick,std::uint64_t& out) {
        if(tick<sourceStart)return false;
        const auto relative=tick-sourceStart;
        if(relative>std::numeric_limits<std::uint64_t>::max()-targetStart)return false;
        out=targetStart+relative;
        return true;
    };
    std::uint64_t rebasedFinal{};
    if(!shift(normalized.finalTick,rebasedFinal))return{EchoError::InvalidRecording,{}};
    for(auto& entry:normalized.commands) {
        std::uint64_t rebasedTick{};
        if(!shift(entry.command.targetTick,rebasedTick))return{EchoError::InvalidRecording,{}};
        entry.command.targetTick=rebasedTick;
    }
    normalized.finalTick=rebasedFinal;
    normalized.initialState=simulation::SimulationState{targetStart,tape.initialState.GetValue()};
    if(!ValidTape(normalized))return{EchoError::InvalidRecording,{}};

    World candidateWorld=w;
    EchoSystem candidate=*this;
    EntityDescriptor descriptor{};
    descriptor.position=cell;
    descriptor.actor=ActorKind::Echo;
    descriptor.canInteract=true;
    descriptor.interactionRange=1;
    descriptor.collider={true,false,true,2,0xffffffffU};
    const auto spawn=candidateWorld.Spawn(descriptor);
    if(spawn.error!=WorldError::None)return{EchoError::WorldFailure,{}};
    if(!EchoCellAllowed(candidateWorld,cell,spawn.id))return{EchoError::WorldFailure,{}};

    Controller controller{};
    controller.actor=spawn.id;
    controller.spawnCell=cell;
    controller.tape=std::move(normalized);
    if(controller.replay.Start(controller.tape)!=recording::ReplayError::None) {
        (void)candidateWorld.Destroy(controller.actor);
        return{EchoError::ReplayFailure,{}};
    }
    if(controller.replay.GetStatus().state==recording::ReplayState::Completed)
        controller.state=EchoState::Completed;
    candidate.echoes_.push_back(std::move(controller));
    std::sort(candidate.echoes_.begin(),candidate.echoes_.end(),
        [](const auto& a,const auto& b){return a.actor<b.actor;});
    w=std::move(candidateWorld);
    *this=std::move(candidate);
    return{EchoError::None,spawn.id};
}
WorldError EchoSystem::Advance(World& world,AdvanceResult* result) {
    if(result)*result={};
    if (world.Tick() == std::numeric_limits<std::uint64_t>::max()) return WorldError::TickOverflow;
    const auto before = world.Snapshot();
    const auto previousTick = world.Tick();
    const auto nextTick = previousTick + 1;
    std::vector<std::size_t> nextCursors(echoes_.size());
    std::uint64_t order = 0x8000000000000000ULL;

    for (std::size_t index = 0; index < echoes_.size(); ++index) {
        const auto& echo = echoes_[index];
        nextCursors[index] = echo.cursor;
        if (echo.state != EchoState::Running) continue;
        if (echo.replay.GetStatus().currentTick != previousTick) return WorldError::InvalidSnapshot;
        while (nextCursors[index] < echo.tape.commands.size() &&
               echo.tape.commands[nextCursors[index]].command.targetTick == nextTick) {
            const auto action = static_cast<EchoAction>(echo.tape.commands[nextCursors[index]].command.delta);
            GameplayCommand command{};
            command.targetTick = nextTick;
            command.order = order++;
            command.actor = echo.actor;
            command.kind = CommandKind::Interact;
            switch (action) {
                case EchoAction::MoveNorth: command.kind = CommandKind::Move; command.direction = Direction::North; break;
                case EchoAction::MoveEast: command.kind = CommandKind::Move; command.direction = Direction::East; break;
                case EchoAction::MoveSouth: command.kind = CommandKind::Move; command.direction = Direction::South; break;
                case EchoAction::MoveWest: command.kind = CommandKind::Move; command.direction = Direction::West; break;
                case EchoAction::Interact: break;
                default: return WorldError::InvalidCommand;
            }
            const auto queued = world.Queue(command);
            if (queued != WorldError::None) {
                (void)world.Restore(before);
                return queued;
            }
            ++nextCursors[index];
        }
        if (nextCursors[index] < echo.tape.commands.size() &&
            echo.tape.commands[nextCursors[index]].command.targetTick < nextTick) {
            (void)world.Restore(before);
            return WorldError::InvalidSnapshot;
        }
    }

    const auto worldStep = world.Advance();
    if(result)*result=worldStep;
    if (!worldStep.Succeeded()) {
        (void)world.Restore(before);
        return worldStep.error;
    }
    for (const auto& echo : echoes_) {
        if (echo.state != EchoState::Running) continue;
        const auto* actor = world.Get(echo.actor);
        if (!actor || actor->actor != ActorKind::Echo || !actor->enabled) {
            (void)world.Restore(before);
            return actor ? WorldError::InvalidSnapshot : WorldError::InvalidEntity;
        }
    }
    const auto rollback = [&]() {
        if (world.Restore(before) != WorldError::None) return false;
        for (auto& echo : echoes_) {
            if (echo.state != EchoState::Running) continue;
            if (echo.replay.Reset() != recording::ReplayError::None) return false;
            while (echo.replay.GetStatus().currentTick < previousTick)
                if (!echo.replay.Advance().Succeeded()) return false;
        }
        return true;
    };

    for (std::size_t index = 0; index < echoes_.size(); ++index) {
        auto& echo = echoes_[index];
        if (echo.state != EchoState::Running) continue;
        const auto expectedCommands = nextCursors[index] - echo.cursor;
        const auto replayStep = echo.replay.Advance();
        if (!replayStep.Succeeded() || replayStep.simulationResult.completedTick != nextTick ||
            replayStep.simulationResult.appliedCommands != expectedCommands) {
            (void)rollback();
            return WorldError::SystemFailure;
        }
    }
    for (std::size_t index = 0; index < echoes_.size(); ++index) {
        auto& echo = echoes_[index];
        if (echo.state != EchoState::Running) continue;
        echo.cursor = nextCursors[index];
        if (echo.replay.GetStatus().state == recording::ReplayState::Completed)
            echo.state = EchoState::Completed;
        if (echo.state == EchoState::Stopped) {
            auto* actor = world.Get(echo.actor);
            if (actor) actor->enabled = false;
        }
    }
    return WorldError::None;
}
EchoError EchoSystem::Stop(World&w,EntityId id)noexcept{auto it=std::find_if(echoes_.begin(),echoes_.end(),[id](const auto&e){return e.actor==id;});if(it==echoes_.end()||it->state!=EchoState::Running)return EchoError::InvalidState;auto*a=w.Get(id);if(!a)return EchoError::InvalidSnapshot;if(it->replay.Stop()!=recording::ReplayError::None)return EchoError::ReplayFailure;it->state=EchoState::Stopped;a->enabled=false;return EchoError::None;}
EchoError EchoSystem::Reset(World&w,EntityId id){auto it=std::find_if(echoes_.begin(),echoes_.end(),[id](const auto&e){return e.actor==id;});if(it==echoes_.end()||w.Tick()!=it->tape.initialState.GetTick())return EchoError::InvalidState;auto*a=w.Get(id);if(!a)return EchoError::InvalidSnapshot;if(!EchoCellAllowed(w,it->spawnCell,id))return EchoError::WorldFailure;if(it->replay.Reset()!=recording::ReplayError::None)return EchoError::ReplayFailure;it->cursor=0;a->position=it->spawnCell;it->state=it->replay.GetStatus().state==recording::ReplayState::Completed?EchoState::Completed:EchoState::Running;a->enabled=it->state==EchoState::Running||it->state==EchoState::Completed;return EchoError::None;}
std::vector<EchoSnapshot>EchoSystem::Snapshot()const{std::vector<EchoSnapshot>v;v.reserve(echoes_.size());for(const auto&e:echoes_)v.push_back({e.actor,e.spawnCell,e.tape,e.replay.GetStatus().currentTick,e.cursor,e.state});return v;}
EchoError EchoSystem::Restore(World&w,const std::vector<EchoSnapshot>&s){if(s.size()>kMaxEchoes)return EchoError::Limit;std::vector<Controller>c;c.reserve(s.size());for(const auto&x:s){const auto*a=w.Get(x.actor);if(!a||a->actor!=ActorKind::Echo||!ValidTape(x.tape)||x.spawnCell.x<0||x.spawnCell.y<0||static_cast<std::uint32_t>(x.spawnCell.x)>=w.Width()||static_cast<std::uint32_t>(x.spawnCell.y)>=w.Height()||x.replayTick<x.tape.initialState.GetTick()||x.replayTick>x.tape.finalTick||x.replayTick>w.Tick()||x.commandCursor>x.tape.commands.size()||!EchoCellAllowed(w,x.spawnCell,x.actor)||static_cast<std::uint8_t>(x.state)>static_cast<std::uint8_t>(EchoState::Failed)||(x.state==EchoState::Running&&x.replayTick!=w.Tick()))return EchoError::InvalidSnapshot;const auto expected=static_cast<std::size_t>(std::count_if(x.tape.commands.begin(),x.tape.commands.end(),[&x](const auto&cmd){return cmd.command.targetTick<=x.replayTick;}));if(expected!=x.commandCursor)return EchoError::InvalidSnapshot;if(std::any_of(c.begin(),c.end(),[&x](const auto&existing){return existing.actor==x.actor;}))return EchoError::InvalidSnapshot;Controller e{};e.actor=x.actor;e.spawnCell=x.spawnCell;e.tape=x.tape;if(e.replay.Start(e.tape)!=recording::ReplayError::None)return EchoError::ReplayFailure;while(e.replay.GetStatus().currentTick<x.replayTick)if(!e.replay.Advance().Succeeded())return EchoError::ReplayFailure;if(e.replay.GetStatus().commandCursor!=x.commandCursor)return EchoError::InvalidSnapshot;if(x.state==EchoState::Stopped&&e.replay.GetStatus().state==recording::ReplayState::Running)(void)e.replay.Stop();if(x.state==EchoState::Completed&&e.replay.GetStatus().state!=recording::ReplayState::Completed)return EchoError::InvalidSnapshot;if(x.state==EchoState::Running&&e.replay.GetStatus().state!=recording::ReplayState::Running)return EchoError::InvalidSnapshot;e.cursor=x.commandCursor;e.state=x.state;c.push_back(std::move(e));}std::sort(c.begin(),c.end(),[](const auto&a,const auto&b){return a.actor<b.actor;});for(const auto&x:s){auto*a=w.Get(x.actor);if(a)a->enabled=x.state==EchoState::Running||x.state==EchoState::Completed;}echoes_=std::move(c);return EchoError::None;}
}
