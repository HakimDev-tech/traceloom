#include "tle/gameplay/World.hpp"
#include <algorithm>
#include <limits>
#include <utility>

namespace tle::gameplay {
namespace {
std::uint64_t ManhattanDistance(Cell a, Cell b) noexcept {
    const auto x = static_cast<std::int64_t>(a.x) - static_cast<std::int64_t>(b.x);
    const auto y = static_cast<std::int64_t>(a.y) - static_cast<std::int64_t>(b.y);
    const auto dx = static_cast<std::uint64_t>(x < 0 ? -x : x);
    const auto dy = static_cast<std::uint64_t>(y < 0 ? -y : y);
    return dx + dy;
}
Cell Step(Cell cell, Direction direction) noexcept {
    switch (direction) {
        case Direction::North: --cell.y; break;
        case Direction::East: ++cell.x; break;
        case Direction::South: ++cell.y; break;
        case Direction::West: --cell.x; break;
    }
    return cell;
}
bool IsSolid(const Entity& entity) noexcept {
    return entity.enabled && entity.collider.enabled && entity.collider.solid &&
           !entity.collider.trigger && !(entity.mechanism == MechanismKind::Door && entity.open);
}
bool MasksOverlap(const Collider& a, const Collider& b) noexcept {
    return (a.mask & b.category) != 0U && (b.mask & a.category) != 0U;
}
bool DescriptorCollides(const EntityDescriptor& candidate, const Entity& other) noexcept {
    if (!candidate.collider.enabled || !candidate.collider.solid || candidate.collider.trigger ||
        !IsSolid(other) || candidate.position != other.position) return false;
    return MasksOverlap(candidate.collider, other.collider);
}
}

World::World(std::uint32_t width, std::uint32_t height) : width_(width), height_(height) {
    if (width == 0 || height == 0 || width > kMaxWorldDimension || height > kMaxWorldDimension) {
        width_ = 0;
        height_ = 0;
    }
}
bool World::IsValid() const noexcept { return width_ != 0 && height_ != 0; }
bool World::InBounds(Cell cell) const noexcept {
    return cell.x >= 0 && cell.y >= 0 && static_cast<std::uint32_t>(cell.x) < width_ &&
           static_cast<std::uint32_t>(cell.y) < height_;
}

SpawnResult World::Spawn(const EntityDescriptor& descriptor) {
    if (!IsValid()) return {WorldError::InvalidWorld, {}};
    if (!InBounds(descriptor.position)) return {WorldError::OutOfBounds, {}};
    if (descriptor.collider.enabled && (descriptor.collider.category == 0 || descriptor.collider.mask == 0))
        return {WorldError::InvalidCollider, {}};
    if (static_cast<std::uint8_t>(descriptor.actor) > static_cast<std::uint8_t>(ActorKind::Neutral) ||
        static_cast<std::uint8_t>(descriptor.mechanism) > static_cast<std::uint8_t>(MechanismKind::EchoPlate) ||
        descriptor.interactionRange > kMaxWorldDimension)
        return {WorldError::InvalidMechanism, {}};
    if (descriptor.mechanism == MechanismKind::Door &&
        (!descriptor.collider.enabled || !descriptor.collider.solid || descriptor.collider.trigger))
        return {WorldError::InvalidMechanism, {}};
    if (descriptor.linkedEntity.IsValid()) {
        const auto* linked = Get(descriptor.linkedEntity);
        if (!linked || (descriptor.mechanism != MechanismKind::Switch &&
                        descriptor.mechanism != MechanismKind::PressurePlate &&
                        descriptor.mechanism != MechanismKind::EchoPlate) ||
            linked->mechanism != MechanismKind::Door)
            return {WorldError::InvalidMechanism, {}};
    }
    const auto alive = std::count_if(slots_.begin(), slots_.end(), [](const Slot& slot) { return slot.alive; });
    if (alive >= kMaxEntities || (freeIndices_.empty() && slots_.size() >= kMaxEntities)) return {WorldError::EntityLimit, {}};
    if (descriptor.collider.enabled && descriptor.collider.solid && !descriptor.collider.trigger &&
        !(descriptor.mechanism == MechanismKind::Door && descriptor.open)) {
        if (IsBlocked(descriptor.position)) return {WorldError::Collision, {}};
        for (const auto& slot : slots_) if (slot.alive && DescriptorCollides(descriptor, slot.entity))
            return {WorldError::Collision, {}};
    }

    std::uint32_t index = 0;
    if (!freeIndices_.empty()) {
        index = freeIndices_.front();
        freeIndices_.erase(freeIndices_.begin());
    } else {
        index = static_cast<std::uint32_t>(slots_.size());
        slots_.push_back({});
    }
    auto& slot = slots_[index];
    slot.alive = true;
    slot.entity = {EntityId{index, slot.generation}, descriptor.position, descriptor.actor,
                   descriptor.canInteract, descriptor.interactionRange, descriptor.collider,
                   descriptor.mechanism, descriptor.active, descriptor.open, descriptor.enabled,
                   descriptor.linkedEntity};
    return {WorldError::None, slot.entity.id};
}

WorldError World::Destroy(EntityId id) {
    if (!Get(id)) return WorldError::InvalidEntity;
    auto& slot = slots_[id.index];
    for (auto& other : slots_) if (other.alive && other.entity.linkedEntity == id) other.entity.linkedEntity = {};
    slot.alive = false;
    slot.entity = {};
    if (slot.generation != std::numeric_limits<std::uint32_t>::max()) {
        ++slot.generation;
        freeIndices_.insert(freeIndices_.begin(), id.index);
    }
    commands_.erase(std::remove_if(commands_.begin(), commands_.end(),
        [id](const GameplayCommand& command) { return command.actor == id || command.target == id; }), commands_.end());
    return WorldError::None;
}
Entity* World::Get(EntityId id) noexcept {
    if (!id.IsValid() || id.index >= slots_.size()) return nullptr;
    auto& slot = slots_[id.index];
    return slot.alive && slot.generation == id.generation ? &slot.entity : nullptr;
}
const Entity* World::Get(EntityId id) const noexcept {
    if (!id.IsValid() || id.index >= slots_.size()) return nullptr;
    const auto& slot = slots_[id.index];
    return slot.alive && slot.generation == id.generation ? &slot.entity : nullptr;
}
std::vector<EntityId> World::Entities() const {
    std::vector<EntityId> result;
    result.reserve(slots_.size());
    for (std::size_t i = 0; i < slots_.size(); ++i)
        if (slots_[i].alive) result.push_back({static_cast<std::uint32_t>(i), slots_[i].generation});
    return result;
}
WorldError World::SetBlocked(Cell cell, bool blocked) {
    if (!InBounds(cell)) return WorldError::OutOfBounds;
    if (blocked) for (const auto& slot : slots_)
        if (slot.alive && IsSolid(slot.entity) && slot.entity.position == cell) return WorldError::Collision;
    auto it = std::lower_bound(blockedCells_.begin(), blockedCells_.end(), cell);
    if (blocked) {
        if (it == blockedCells_.end() || *it != cell) blockedCells_.insert(it, cell);
    } else if (it != blockedCells_.end() && *it == cell) blockedCells_.erase(it);
    return WorldError::None;
}
bool World::IsBlocked(Cell cell) const noexcept {
    return std::binary_search(blockedCells_.begin(), blockedCells_.end(), cell);
}
bool World::OccupiedBySolid(Cell cell, EntityId ignore) const noexcept {
    const auto* mover = Get(ignore);
    const Collider moverCollider = mover && mover->collider.enabled ? mover->collider : Collider{};
    for (const auto& slot : slots_) {
        const auto& entity = slot.entity;
        if (!slot.alive || entity.id == ignore || entity.position != cell || !IsSolid(entity)) continue;
        if (MasksOverlap(moverCollider, entity.collider)) return true;
    }
    return false;
}
bool World::CanOccupy(Cell cell, EntityId ignore) const noexcept {
    return InBounds(cell) && !IsBlocked(cell) && !OccupiedBySolid(cell, ignore);
}
std::vector<CollisionResult> World::QueryCollisions(Cell cell, EntityId ignore) const {
    std::vector<CollisionResult> results;
    if (!InBounds(cell)) return results;
    const auto* query = Get(ignore);
    const Collider queryCollider = query && query->collider.enabled ? query->collider : Collider{};
    for (const auto& slot : slots_) {
        const auto& entity = slot.entity;
        if (!slot.alive || entity.id == ignore || !entity.enabled || !entity.collider.enabled ||
            entity.position != cell || (entity.mechanism == MechanismKind::Door && entity.open)) continue;
        if (MasksOverlap(queryCollider, entity.collider)) results.push_back({entity.id, cell, entity.collider.trigger});
    }
    std::sort(results.begin(), results.end(), [](const auto& a, const auto& b) { return a.entity < b.entity; });
    return results;
}

WorldError World::Queue(const GameplayCommand& command) {
    if (!IsValid()) return WorldError::InvalidWorld;
    if (command.targetTick <= tick_) return WorldError::CommandInPast;
    if (commands_.size() >= kMaxQueuedCommands) return WorldError::CommandLimit;
    const auto* actor = Get(command.actor);
    if (!actor || actor->actor == ActorKind::None || !actor->enabled) return WorldError::InvalidCommand;
    if (command.kind == CommandKind::Interact && !actor->canInteract) return WorldError::InvalidCommand;
    if (command.kind == CommandKind::Interact && command.target.IsValid() && !Get(command.target))
        return WorldError::InvalidEntity;
    if (static_cast<std::uint8_t>(command.kind) > static_cast<std::uint8_t>(CommandKind::Interact) ||
        static_cast<std::uint8_t>(command.direction) > static_cast<std::uint8_t>(Direction::West))
        return WorldError::InvalidCommand;
    if (std::any_of(commands_.begin(), commands_.end(), [&command](const auto& queued) {
        return queued.targetTick == command.targetTick && queued.order == command.order;
    })) return WorldError::DuplicateOrder;
    commands_.push_back(command);
    return WorldError::None;
}

WorldError World::Interact(EntityId actorId, EntityId targetId, EntityId* resolvedTarget) {
    const auto* actor = Get(actorId);
    if (!actor || !actor->enabled || actor->actor == ActorKind::None || !actor->canInteract)
        return WorldError::InteractionRejected;
    if (!InBounds(actor->position)) return WorldError::InvalidSnapshot;
    Entity* target = Get(targetId);
    if (!targetId.IsValid()) {
        std::vector<std::pair<EntityId, std::uint64_t>> candidates;
        for (const auto id : Entities()) {
            const auto* entity = Get(id);
            if (entity && entity->enabled && entity->mechanism != MechanismKind::None &&
                entity->mechanism != MechanismKind::PressurePlate &&
                entity->mechanism != MechanismKind::EchoPlate && InBounds(entity->position)) {
                const auto distance = ManhattanDistance(actor->position, entity->position);
                if (distance <= actor->interactionRange) candidates.emplace_back(id, distance);
            }
        }
        std::sort(candidates.begin(), candidates.end(), [](const auto& a, const auto& b) {
            return a.second != b.second ? a.second < b.second : a.first < b.first;
        });
        if (candidates.empty()) return WorldError::InteractionRejected;
        targetId = candidates.front().first;
        target = Get(targetId);
    }
    if (!target || !target->enabled || !InBounds(target->position) ||
        ManhattanDistance(actor->position, target->position) > actor->interactionRange ||
        (target->mechanism == MechanismKind::PressurePlate ||
         target->mechanism == MechanismKind::EchoPlate)) return WorldError::InteractionRejected;
    switch (target->mechanism) {
        case MechanismKind::Switch:
            target->active = !target->active;
            // Door state is resolved once in UpdateMechanisms after all commands.
            // This avoids transient, order-dependent changes with multiple sources.
            break;
        case MechanismKind::Door: {
            const bool controlled = std::any_of(slots_.begin(), slots_.end(), [targetId](const Slot& source) {
                return source.alive && source.entity.enabled && source.entity.linkedEntity == targetId &&
                    (source.entity.mechanism == MechanismKind::Switch ||
                     source.entity.mechanism == MechanismKind::PressurePlate ||
                     source.entity.mechanism == MechanismKind::EchoPlate);
            });
            if (controlled) return WorldError::InteractionRejected;
            target->open = !target->open;
            break;
        }
        case MechanismKind::Trigger: target->active = true; break;
        default: return WorldError::InteractionRejected;
    }
    if(resolvedTarget)*resolvedTarget=targetId;
    return WorldError::None;
}
WorldError World::Execute(const GameplayCommand& command,EntityId* resolvedTarget) {
    auto* actor = Get(command.actor);
    if (!actor || actor->actor == ActorKind::None || !actor->enabled) return WorldError::InvalidEntity;
    if (command.kind == CommandKind::Move) {
        if (!InBounds(actor->position)) return WorldError::InvalidSnapshot;
        if (static_cast<std::uint8_t>(command.direction) > static_cast<std::uint8_t>(Direction::West))
            return WorldError::InvalidCommand;
        const Cell destination = Step(actor->position, command.direction);
        if (!CanOccupy(destination, command.actor)) return WorldError::Collision;
        actor->position = destination;
        return WorldError::None;
    }
    return Interact(command.actor, command.target, resolvedTarget);
}
bool World::IsActorAt(Cell cell) const noexcept {
    for (const auto& slot : slots_)
        if (slot.alive && slot.entity.enabled && slot.entity.actor != ActorKind::None && slot.entity.position == cell)
            return true;
    return false;
}
void World::UpdateMechanisms() noexcept {
    for (auto& slot : slots_)
        if (slot.alive && slot.entity.enabled &&
            (slot.entity.mechanism == MechanismKind::PressurePlate ||
             slot.entity.mechanism == MechanismKind::EchoPlate)) {
            slot.entity.active = false;
            for (const auto& actorSlot : slots_) {
                if (!actorSlot.alive || !actorSlot.entity.enabled || actorSlot.entity.actor == ActorKind::None ||
                    actorSlot.entity.position != slot.entity.position) continue;
                if (slot.entity.mechanism == MechanismKind::PressurePlate || actorSlot.entity.actor == ActorKind::Echo) {
                    slot.entity.active = true;
                    break;
                }
            }
        }

    // Multiple linked switches/plates are OR-combined. One inactive plate
    // cannot close a door while another linked source remains active.
    for (auto& doorSlot : slots_) {
        if (!doorSlot.alive || !doorSlot.entity.enabled ||
            doorSlot.entity.mechanism != MechanismKind::Door) continue;
        bool controlled = false;
        bool requestedOpen = false;
        for (const auto& sourceSlot : slots_) {
            if (!sourceSlot.alive || !sourceSlot.entity.enabled ||
                sourceSlot.entity.linkedEntity != doorSlot.entity.id) continue;
            if (sourceSlot.entity.mechanism != MechanismKind::Switch &&
                sourceSlot.entity.mechanism != MechanismKind::PressurePlate &&
                sourceSlot.entity.mechanism != MechanismKind::EchoPlate) continue;
            controlled = true;
            requestedOpen = requestedOpen || sourceSlot.entity.active;
        }
        if (controlled) doorSlot.entity.open = requestedOpen;
    }

    for (auto& slot : slots_) if (slot.alive && slot.entity.enabled &&
        slot.entity.mechanism == MechanismKind::Trigger && IsActorAt(slot.entity.position))
        slot.entity.active = true;
}
WorldError World::RegisterSystem(SystemDescriptor descriptor) {
    if (descriptor.name.empty() || !descriptor.callback ||
        static_cast<std::uint8_t>(descriptor.phase) > static_cast<std::uint8_t>(SystemPhase::AfterMechanisms))
        return WorldError::InvalidSystem;
    if (systems_.size() >= kMaxSystems) return WorldError::SystemLimit;
    if (std::any_of(systems_.begin(), systems_.end(), [&descriptor](const auto& system) {
        return system.name == descriptor.name;
    })) return WorldError::InvalidSystem;
    systems_.push_back(std::move(descriptor));
    std::stable_sort(systems_.begin(), systems_.end(), [](const auto& a, const auto& b) {
        return a.phase < b.phase;
    });
    return WorldError::None;
}
WorldError World::AdvanceImpl(AdvanceResult& result) {
    if (tick_ == std::numeric_limits<std::uint64_t>::max()) return WorldError::TickOverflow;
    const auto nextTick = tick_ + 1;
    std::vector<GameplayCommand> due;
    for (const auto& command : commands_) if (command.targetTick == nextTick) due.push_back(command);
    std::sort(due.begin(), due.end(), [](const auto& a, const auto& b) { return a.order < b.order; });
    result.commandResults.reserve(due.size());
    for (const auto& command : due) {
        EntityId resolvedTarget{};
        const auto executionError=Execute(command,&resolvedTarget);
        result.commandResults.push_back({command,executionError,resolvedTarget});
        if (executionError == WorldError::None) ++result.executedCommands;
        else ++result.rejectedCommands;
    }
    commands_.erase(std::remove_if(commands_.begin(), commands_.end(), [nextTick](const auto& command) {
        return command.targetTick == nextTick;
    }), commands_.end());
    tick_ = nextTick;
    try {
        const auto systemsForTick = systems_;
        for (const auto& system : systemsForTick)
            if (system.phase == SystemPhase::AfterCommands && system.callback(*this) != WorldError::None)
                return WorldError::SystemFailure;
        UpdateMechanisms();
        for (const auto& system : systemsForTick)
            if (system.phase == SystemPhase::AfterCollision && system.callback(*this) != WorldError::None)
                return WorldError::SystemFailure;
        for (const auto& system : systemsForTick)
            if (system.phase == SystemPhase::AfterMechanisms && system.callback(*this) != WorldError::None)
                return WorldError::SystemFailure;
    } catch (...) {
        return WorldError::SystemFailure;
    }
    result.completedTick = tick_;
    return WorldError::None;
}
AdvanceResult World::Advance() {
    if (advancing_) { AdvanceResult failure{}; failure.error=WorldError::InvalidLifecycle; failure.completedTick=tick_; return failure; }
    World candidate = *this;
    candidate.advancing_ = true;
    AdvanceResult result{};
    const auto error = candidate.AdvanceImpl(result);
    if (error != WorldError::None) { AdvanceResult failure{}; failure.error=error; failure.completedTick=tick_; return failure; }
    candidate.advancing_ = false;
    *this = std::move(candidate);
    return result;
}
WorldSnapshot World::Snapshot() const {
    WorldSnapshot snapshot{width_, height_, tick_, {}, blockedCells_, commands_};
    snapshot.slots.reserve(slots_.size());
    for (const auto& slot : slots_) snapshot.slots.push_back({slot.generation, slot.alive, slot.entity});
    return snapshot;
}
WorldError World::Restore(const WorldSnapshot& snapshot) {
    if (advancing_) return WorldError::InvalidLifecycle;
    if (snapshot.width == 0 || snapshot.height == 0 || snapshot.width > kMaxWorldDimension ||
        snapshot.height > kMaxWorldDimension || snapshot.slots.size() > kMaxEntities ||
        snapshot.blockedCells.size() > static_cast<std::size_t>(snapshot.width) * snapshot.height ||
        snapshot.queuedCommands.size() > kMaxQueuedCommands) return WorldError::InvalidSnapshot;
    World candidate{snapshot.width, snapshot.height};
    candidate.tick_ = snapshot.tick;
    candidate.slots_.reserve(snapshot.slots.size());
    for (std::size_t i = 0; i < snapshot.slots.size(); ++i) {
        const auto& saved = snapshot.slots[i];
        const auto& entity = saved.entity;
        if (saved.generation == 0) return WorldError::InvalidSnapshot;
        if (!saved.alive && entity != Entity{}) return WorldError::InvalidSnapshot;
        if (saved.alive && (!entity.linkedEntity.IsValid() && entity.linkedEntity.index != 0))
            return WorldError::InvalidSnapshot;
        if (saved.alive && (entity.id.index != i || entity.id.generation != saved.generation ||
            !candidate.InBounds(entity.position) || entity.interactionRange > kMaxWorldDimension ||
            static_cast<std::uint8_t>(entity.actor) > static_cast<std::uint8_t>(ActorKind::Neutral) ||
            static_cast<std::uint8_t>(entity.mechanism) > static_cast<std::uint8_t>(MechanismKind::EchoPlate) ||
            (entity.collider.enabled && (entity.collider.category == 0 || entity.collider.mask == 0)) ||
            (entity.mechanism == MechanismKind::Door &&
             (!entity.collider.enabled || !entity.collider.solid || entity.collider.trigger))))
            return WorldError::InvalidSnapshot;
        if (!saved.alive && saved.generation != std::numeric_limits<std::uint32_t>::max())
            candidate.freeIndices_.push_back(static_cast<std::uint32_t>(i));
        candidate.slots_.push_back({saved.generation, saved.alive, saved.entity});
    }
    candidate.blockedCells_ = snapshot.blockedCells;
    if (!std::is_sorted(candidate.blockedCells_.begin(), candidate.blockedCells_.end()) ||
        std::adjacent_find(candidate.blockedCells_.begin(), candidate.blockedCells_.end()) != candidate.blockedCells_.end())
        return WorldError::InvalidSnapshot;
    for (const auto cell : candidate.blockedCells_) if (!candidate.InBounds(cell)) return WorldError::InvalidSnapshot;
    for (const auto& slot : candidate.slots_) {
        if (!slot.alive || !slot.entity.linkedEntity.IsValid()) continue;
        const auto* linked = candidate.Get(slot.entity.linkedEntity);
        if (!linked || (slot.entity.mechanism != MechanismKind::Switch &&
                        slot.entity.mechanism != MechanismKind::PressurePlate &&
                        slot.entity.mechanism != MechanismKind::EchoPlate) ||
            linked->mechanism != MechanismKind::Door)
            return WorldError::InvalidSnapshot;
    }
    for (std::size_t i = 0; i < candidate.slots_.size(); ++i) {
        const auto& a = candidate.slots_[i];
        if (!a.alive || !IsSolid(a.entity)) continue;
        if (candidate.IsBlocked(a.entity.position)) return WorldError::InvalidSnapshot;
        for (std::size_t j = 0; j < i; ++j) {
            const auto& b = candidate.slots_[j];
            if (b.alive && IsSolid(b.entity) && a.entity.position == b.entity.position &&
                MasksOverlap(a.entity.collider, b.entity.collider)) return WorldError::InvalidSnapshot;
        }
    }
    for (const auto& command : snapshot.queuedCommands) {
        const auto* actor = candidate.Get(command.actor);
        if (command.targetTick <= candidate.tick_ || !actor || actor->actor == ActorKind::None || !actor->enabled ||
            (!command.target.IsValid() && command.target.index != 0) ||
            (command.kind == CommandKind::Interact && !actor->canInteract) ||
            static_cast<std::uint8_t>(command.kind) > static_cast<std::uint8_t>(CommandKind::Interact) ||
            static_cast<std::uint8_t>(command.direction) > static_cast<std::uint8_t>(Direction::West) ||
            (command.target.IsValid() && !candidate.Get(command.target)) ||
            std::any_of(candidate.commands_.begin(), candidate.commands_.end(), [&command](const auto& queued) {
                return queued.targetTick == command.targetTick && queued.order == command.order;
            })) return WorldError::InvalidSnapshot;
        candidate.commands_.push_back(command);
    }
    std::sort(candidate.commands_.begin(), candidate.commands_.end(), [](const auto& a, const auto& b) {
        return a.targetTick != b.targetTick ? a.targetTick < b.targetTick : a.order < b.order;
    });
    candidate.systems_ = systems_;
    candidate.advancing_ = advancing_;
    *this = std::move(candidate);
    return WorldError::None;
}
void World::Reset() {
    // Resetting from a system callback would rewind an in-flight tick.
    if (advancing_) return;
    tick_ = 0;
    blockedCells_.clear();
    commands_.clear();
    freeIndices_.clear();
    for (std::size_t i = 0; i < slots_.size(); ++i) {
        auto& slot = slots_[i];
        slot.alive = false;
        slot.entity = {};
        if (slot.generation != std::numeric_limits<std::uint32_t>::max()) {
            ++slot.generation;
            freeIndices_.push_back(static_cast<std::uint32_t>(i));
        }
    }
}
} // namespace tle::gameplay
