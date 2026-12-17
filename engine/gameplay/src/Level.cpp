#include "tle/gameplay/Level.hpp"
#include <algorithm>
#include <utility>

namespace tle::gameplay {
LevelError ValidateLevel(const LevelData& level) noexcept {
    if (level.id == 0 || level.name.empty() || level.name.size() > 128 ||
        level.width == 0 || level.height == 0 || level.width > kMaxWorldDimension ||
        level.height > kMaxWorldDimension)
        return LevelError::InvalidMetadata;
    if (level.walls.size() > static_cast<std::size_t>(level.width) * level.height ||
        level.placements.size() > kMaxLevelPlacements)
        return LevelError::ResourceLimit;
    if (!std::is_sorted(level.walls.begin(), level.walls.end()) ||
        std::adjacent_find(level.walls.begin(), level.walls.end()) != level.walls.end())
        return LevelError::InvalidWall;
    for (const Cell cell : level.walls)
        if (cell.x < 0 || cell.y < 0 || static_cast<std::uint32_t>(cell.x) >= level.width ||
            static_cast<std::uint32_t>(cell.y) >= level.height)
            return LevelError::InvalidWall;

    for (std::size_t i = 0; i < level.placements.size(); ++i) {
        const auto& placement = level.placements[i];
        const auto& entity = placement.entity;
        if (entity.position.x < 0 || entity.position.y < 0 ||
            static_cast<std::uint32_t>(entity.position.x) >= level.width ||
            static_cast<std::uint32_t>(entity.position.y) >= level.height ||
            static_cast<std::uint8_t>(entity.actor) > static_cast<std::uint8_t>(ActorKind::Neutral) ||
            static_cast<std::uint8_t>(entity.mechanism) > static_cast<std::uint8_t>(MechanismKind::EchoPlate) ||
            entity.interactionRange > kMaxWorldDimension ||
            (entity.collider.enabled && (entity.collider.category == 0 || entity.collider.mask == 0)) ||
            (entity.mechanism == MechanismKind::Door &&
             (!entity.collider.enabled || !entity.collider.solid || entity.collider.trigger)))
            return LevelError::InvalidPlacement;
        if (std::binary_search(level.walls.begin(), level.walls.end(), entity.position))
            return LevelError::InvalidPlacement;
        if (placement.linkedPlacement) {
            const auto targetIndex = *placement.linkedPlacement;
            if (targetIndex >= level.placements.size() || targetIndex == i ||
                (entity.mechanism != MechanismKind::Switch &&
                 entity.mechanism != MechanismKind::PressurePlate &&
                 entity.mechanism != MechanismKind::EchoPlate) ||
                level.placements[targetIndex].entity.mechanism != MechanismKind::Door)
                return LevelError::InvalidLink;
        }
    }
    return LevelError::None;
}

std::uint64_t ComputeLevelFingerprint(const LevelData& level) noexcept {
    if (ValidateLevel(level) != LevelError::None) return 0;
    std::uint64_t hash = 14695981039346656037ULL;
    const auto byte = [&hash](std::uint8_t value) {
        hash ^= value;
        hash *= 1099511628211ULL;
    };
    const auto integer = [&byte](std::uint64_t value, unsigned count) {
        for (unsigned i = 0; i < count; ++i)
            byte(static_cast<std::uint8_t>((value >> (i * 8U)) & 0xffU));
    };
    const auto cell = [&integer](Cell value) {
        integer(static_cast<std::uint32_t>(value.x), 4);
        integer(static_cast<std::uint32_t>(value.y), 4);
    };

    // Canonical little-endian encoding. Names/localized text are intentionally
    // excluded: the fingerprint identifies gameplay structure, not presentation.
    integer(level.id, 4);
    integer(level.width, 4);
    integer(level.height, 4);
    integer(level.walls.size(), 4);
    for (const auto wall : level.walls) cell(wall);
    integer(level.placements.size(), 4);
    for (const auto& placement : level.placements) {
        const auto& entity = placement.entity;
        cell(entity.position);
        integer(static_cast<std::uint8_t>(entity.actor), 1);
        integer(entity.canInteract ? 1U : 0U, 1);
        integer(entity.interactionRange, 4);
        integer(entity.collider.enabled ? 1U : 0U, 1);
        integer(entity.collider.solid ? 1U : 0U, 1);
        integer(entity.collider.trigger ? 1U : 0U, 1);
        integer(entity.collider.category, 4);
        integer(entity.collider.mask, 4);
        integer(static_cast<std::uint8_t>(entity.mechanism), 1);
        integer(entity.active ? 1U : 0U, 1);
        integer(entity.open ? 1U : 0U, 1);
        integer(entity.enabled ? 1U : 0U, 1);
        integer(placement.linkedPlacement.has_value() ? 1U : 0U, 1);
        integer(placement.linkedPlacement.value_or(0), 4);
    }
    return hash == 0 ? 1 : hash;
}

LevelResult InitializeLevel(const LevelData& level) {
    const auto validation = ValidateLevel(level);
    if (validation != LevelError::None) return {validation, {}};
    World world{level.width, level.height};
    for (const Cell cell : level.walls)
        if (world.SetBlocked(cell, true) != WorldError::None) return {LevelError::WorldCreation, {}};
    std::vector<EntityId> ids;
    ids.reserve(level.placements.size());
    for (const auto& placement : level.placements) {
        auto descriptor = placement.entity;
        descriptor.linkedEntity = {};
        const auto spawned = world.Spawn(descriptor);
        if (spawned.error != WorldError::None) return {LevelError::WorldCreation, {}};
        ids.push_back(spawned.id);
    }
    for (std::size_t i = 0; i < level.placements.size(); ++i)
        if (level.placements[i].linkedPlacement) {
            auto* entity = world.Get(ids[i]);
            if (!entity) return {LevelError::WorldCreation, {}};
            entity->linkedEntity = ids[*level.placements[i].linkedPlacement];
        }
    return {LevelError::None, std::move(world)};
}
} // namespace tle::gameplay
