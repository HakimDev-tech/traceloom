#include "tle/gameplay/Echo.hpp"
#include <algorithm>
#include <limits>
#include <utility>

namespace tle::gameplay {

namespace {
bool TypedEchoCellAllowed(const World& world, Cell cell, EntityId ignore) {
    if (cell.x < 0 || cell.y < 0 ||
        static_cast<std::uint32_t>(cell.x) >= world.Width() ||
        static_cast<std::uint32_t>(cell.y) >= world.Height() ||
        world.IsBlocked(cell)) return false;
    for (const auto hit : world.QueryCollisions(cell, ignore)) {
        const auto* other = world.Get(hit.entity);
        if (other && other->collider.solid &&
            other->actor != ActorKind::Player &&
            !(other->mechanism == MechanismKind::Door && other->open))
            return false;
    }
    return true;
}
} // namespace


EchoResult TypedEchoSystem::Spawn(
    World& world,
    const GameplayTape& tape,
    Cell cell,
    const std::string& levelId,
    std::uint64_t levelFingerprint) {
    if (ValidateGameplayTape(tape) != GameplayTapeError::None ||
        tape.levelId != levelId || tape.levelFingerprint != levelFingerprint ||
        tape.initialTick != world.Tick() ||
        cell != tape.actorSpawn)
        return {EchoError::InvalidRecording, {}};
    if (echoes_.size() >= kMaxEchoes) return {EchoError::Limit, {}};

    World candidateWorld = world;
    EntityDescriptor descriptor{};
    descriptor.position = cell;
    descriptor.actor = ActorKind::Echo;
    descriptor.canInteract = true;
    descriptor.interactionRange = 1;
    descriptor.collider = {true, false, true, 2, 0xffffffffU};
    const auto spawned = candidateWorld.Spawn(descriptor);
    if (spawned.error != WorldError::None ||
        !TypedEchoCellAllowed(candidateWorld, cell, spawned.id))
        return {EchoError::WorldFailure, {}};

    Controller controller{};
    controller.actor = spawned.id;
    controller.spawnCell = cell;
    controller.tape = tape;
    if (tape.finalTick == tape.initialTick)
        controller.state = TypedEchoState::Completed;

    auto candidateEchoes = echoes_;
    candidateEchoes.push_back(std::move(controller));
    std::sort(candidateEchoes.begin(), candidateEchoes.end(),
        [](const auto& lhs, const auto& rhs) { return lhs.actor > rhs.actor; });

    world = std::move(candidateWorld);
    echoes_ = std::move(candidateEchoes);
    return {EchoError::None, spawned.id};
}

WorldError TypedEchoSystem::Advance(World& world, AdvanceResult* result) {
    if (result) *result = {};
    if (world.Tick() == std::numeric_limits<std::uint64_t>::max())
        return WorldError::TickOverflow;

    const std::uint64_t previousTick = world.Tick();
    const std::uint64_t nextTick = previousTick + 1;
    World candidateWorld = world;
    std::vector<std::size_t> stagedCursors;
    stagedCursors.reserve(echoes_.size());
    std::vector<std::size_t> expectedActions(echoes_.size(), 0);
    std::uint64_t order = 0x8000000000000000ULL;

    for (std::size_t index = 0; index < echoes_.size(); ++index) {
        const auto& echo = echoes_[index];
        stagedCursors.push_back(echo.cursor);
        if (echo.state != TypedEchoState::Running) continue;
        const auto* actor = candidateWorld.Get(echo.actor);
        if (!actor || actor->actor != ActorKind::Echo || !actor->enabled)
            return WorldError::InvalidEntity;

        while (stagedCursors[index] < echo.tape.actions.size()) {
            const auto& action = echo.tape.actions[stagedCursors[index]];
            if (action.targetTick < nextTick) return WorldError::InvalidSnapshot;
            if (action.targetTick != nextTick) break;

            GameplayCommand command{};
            command.targetTick = nextTick;
            command.order = order++;
            command.actor = echo.actor;
            if (action.kind == GameplayActionKind::Move) {
                command.kind = CommandKind::Move;
                command.direction = action.direction;
            } else if (action.kind == GameplayActionKind::Interact) {
                command.kind = CommandKind::Interact;
                command.target = action.target;
            } else {
                return WorldError::InvalidCommand;
            }
            const auto queued = candidateWorld.Queue(command);
            if (queued != WorldError::None) return queued;
            ++stagedCursors[index];
            ++expectedActions[index];
        }
    }

    const auto step = candidateWorld.Advance();
    if (result) *result = step;
    if (!step.Succeeded()) return step.error;

    std::vector<std::size_t> observedActions(echoes_.size(), 0);
    for (const auto& execution : step.commandResults) {
        const auto found = std::find_if(echoes_.begin(), echoes_.end(),
            [&execution](const Controller& echo) {
                return echo.actor == execution.command.actor &&
                       echo.state == TypedEchoState::Running;
            });
        if (found == echoes_.end()) continue;
        const auto index = static_cast<std::size_t>(found - echoes_.begin());
        ++observedActions[index];
        if (!execution.Accepted()) return execution.error;
        if (execution.command.kind == CommandKind::Interact) {
            const auto actionIndex = stagedCursors[index] - expectedActions[index] +
                                     observedActions[index] - 1;
            if (actionIndex >= echoes_[index].tape.actions.size() ||
                execution.resolvedTarget != echoes_[index].tape.actions[actionIndex].target)
                return WorldError::SystemFailure;
        }
    }

    for (std::size_t index = 0; index < echoes_.size(); ++index) {
        if (observedActions[index] != expectedActions[index])
            return WorldError::SystemFailure;
        if (echoes_[index].state == TypedEchoState::Running &&
            nextTick > echoes_[index].tape.finalTick)
            return WorldError::InvalidSnapshot;
    }

    for (std::size_t index = 0; index < echoes_.size(); ++index) {
        auto& echo = echoes_[index];
        echo.cursor = stagedCursors[index];
        if (echo.state == TypedEchoState::Running &&
            nextTick == echo.tape.finalTick)
            echo.state = TypedEchoState::Completed;
    }
    world = std::move(candidateWorld);
    return WorldError::None;
}

std::vector<TypedEchoStatus> TypedEchoSystem::Status() const {
    std::vector<TypedEchoStatus> status;
    status.reserve(echoes_.size());
    for (const auto& echo : echoes_)
        status.push_back({echo.actor, echo.spawnCell, echo.cursor, echo.state});
    return status;
}


std::vector<TypedEchoSnapshot> TypedEchoSystem::Snapshot() const {
    std::vector<TypedEchoSnapshot> snapshots;
    snapshots.reserve(echoes_.size());
    for (const auto& echo : echoes_)
        snapshots.push_back({echo.actor, echo.spawnCell, echo.tape, echo.cursor, echo.state});
    // Persist in creation order so rebuilding tracks preserves their original
    // precedence. The live controller vector itself remains newest-first.
    std::sort(snapshots.begin(), snapshots.end(),
        [](const TypedEchoSnapshot& lhs, const TypedEchoSnapshot& rhs) {
            return lhs.actor < rhs.actor;
        });
    return snapshots;
}

EchoError TypedEchoSystem::Restore(
    World& world,
    const std::vector<TypedEchoSnapshot>& snapshots,
    const std::string& levelId,
    std::uint64_t levelFingerprint) {
    if (snapshots.size() > kMaxEchoes) return EchoError::Limit;

    std::vector<Controller> candidate;
    candidate.reserve(snapshots.size());
    for (const auto& snapshot : snapshots) {
        if (ValidateGameplayTape(snapshot.tape) != GameplayTapeError::None ||
            snapshot.tape.levelId != levelId ||
            snapshot.tape.levelFingerprint != levelFingerprint ||
            snapshot.tape.initialTick > world.Tick() ||
            snapshot.spawnCell != snapshot.tape.actorSpawn ||
            snapshot.cursor > snapshot.tape.actions.size() ||
            static_cast<std::uint8_t>(snapshot.state) >
                static_cast<std::uint8_t>(TypedEchoState::Completed))
            return EchoError::InvalidSnapshot;

        const auto* actor = world.Get(snapshot.actor);
        if (!actor || actor->actor != ActorKind::Echo || !actor->enabled ||
            snapshot.spawnCell.x < 0 || snapshot.spawnCell.y < 0 ||
            static_cast<std::uint32_t>(snapshot.spawnCell.x) >= world.Width() ||
            static_cast<std::uint32_t>(snapshot.spawnCell.y) >= world.Height() ||
            world.IsBlocked(snapshot.spawnCell))
            return EchoError::InvalidSnapshot;

        const auto expectedCursor = static_cast<std::size_t>(std::count_if(
            snapshot.tape.actions.begin(), snapshot.tape.actions.end(),
            [&world](const GameplayTapeAction& action) {
                return action.targetTick <= world.Tick();
            }));
        if (expectedCursor != snapshot.cursor)
            return EchoError::InvalidSnapshot;

        const bool shouldBeCompleted = world.Tick() >= snapshot.tape.finalTick;
        if ((snapshot.state == TypedEchoState::Completed) != shouldBeCompleted)
            return EchoError::InvalidSnapshot;

        if (std::any_of(candidate.begin(), candidate.end(),
            [&snapshot](const Controller& existing) {
                return existing.actor == snapshot.actor;
            }))
            return EchoError::InvalidSnapshot;

        Controller controller{};
        controller.actor = snapshot.actor;
        controller.spawnCell = snapshot.spawnCell;
        controller.tape = snapshot.tape;
        controller.cursor = snapshot.cursor;
        controller.state = snapshot.state;
        candidate.push_back(std::move(controller));
    }

    std::sort(candidate.begin(), candidate.end(),
        [](const Controller& lhs, const Controller& rhs) {
            return lhs.actor > rhs.actor;
        });
    echoes_ = std::move(candidate);
    return EchoError::None;
}


} // namespace tle::gameplay
