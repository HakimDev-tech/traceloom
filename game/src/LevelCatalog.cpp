#include "traceloom/LevelCatalog.hpp"

#include <algorithm>
#include <vector>

namespace traceloom::content {
namespace {
using namespace tle::gameplay;

EntityDescriptor Actor(Cell cell, ActorKind kind) {
    EntityDescriptor entity{};
    entity.position = cell;
    entity.actor = kind;
    entity.canInteract = true;
    entity.collider = {true, kind == ActorKind::Player, kind == ActorKind::Echo, 1U, 0xffffffffU};
    return entity;
}
EntityDescriptor Mechanism(Cell cell, MechanismKind kind, bool solid = false) {
    EntityDescriptor entity{};
    entity.position = cell;
    entity.mechanism = kind;
    entity.collider = {true, solid, !solid, 2U, 0xffffffffU};
    return entity;
}
LevelDefinition MakeLevel(std::uint32_t id, const char* name, std::uint32_t width,
                         std::uint32_t height, Cell start, Cell goal, const char* objective,
                         const char* hint, std::vector<Cell> separator, std::vector<LevelPlacement> placements) {
    LevelData data{id, name, width, height, {}, std::move(placements)};
    for (std::uint32_t x = 0; x < width; ++x) {
        data.walls.push_back({static_cast<std::int32_t>(x), 0});
        data.walls.push_back({static_cast<std::int32_t>(x), static_cast<std::int32_t>(height - 1)});
    }
    for (std::uint32_t y = 1; y + 1 < height; ++y) {
        data.walls.push_back({0, static_cast<std::int32_t>(y)});
        data.walls.push_back({static_cast<std::int32_t>(width - 1), static_cast<std::int32_t>(y)});
    }
    data.walls.insert(data.walls.end(), separator.begin(), separator.end());
    std::sort(data.walls.begin(), data.walls.end());
    data.walls.erase(std::unique(data.walls.begin(), data.walls.end()), data.walls.end());
    return {std::move(data), start, goal, objective, hint};
}
std::vector<Cell> Divider(std::uint32_t width, std::uint32_t y, std::span<const std::uint32_t> gates) {
    std::vector<Cell> walls;
    for (std::uint32_t x = 1; x + 1 < width; ++x)
        if (!std::binary_search(gates.begin(), gates.end(), x))
            walls.push_back({static_cast<std::int32_t>(x), static_cast<std::int32_t>(y)});
    return walls;
}
}

std::span<const LevelDefinition> Campaign() noexcept {
    static const std::vector<LevelDefinition> levels = [] {
        std::vector<LevelDefinition> result;
        {
            constexpr std::uint32_t width = 18;
            constexpr std::uint32_t gate = 8;
            const std::uint32_t gates[]{gate};
            std::vector<LevelPlacement> p;
            p.push_back({Actor({2, 2}, ActorKind::Player), {}});
            const auto door = p.size();
            p.push_back({Mechanism({static_cast<std::int32_t>(gate), 5}, MechanismKind::Door, true), {}});
            auto plate = Mechanism({5, 3}, MechanismKind::PressurePlate);
            plate.active = false;
            p.push_back({plate, door});
            auto goal = Mechanism({14, 8}, MechanismKind::Trigger);
            p.push_back({goal, {}});
            result.push_back(MakeLevel(1, "FIRST THREAD", width, 11, {2, 2}, {14, 8},
                "Record an Echo on the pressure plate. Cross the gate while it stays held.",
                "Record: move EAST x3, SOUTH x1. Wait for the Echo to hold the plate, then cross.",
                Divider(width, 5, gates), std::move(p)));
        }
        {
            constexpr std::uint32_t width = 18;
            const std::uint32_t gates[]{8};
            const std::uint32_t secondGate[]{12};
            auto walls=Divider(width,6,gates);
            auto lowerWalls=Divider(width,8,secondGate);
            walls.insert(walls.end(),lowerWalls.begin(),lowerWalls.end());
            std::vector<LevelPlacement> p;
            p.push_back({Actor({2, 2}, ActorKind::Player), {}});
            const auto plateDoor = p.size();
            p.push_back({Mechanism({8, 6}, MechanismKind::Door, true), {}});
            auto plate = Mechanism({4, 3}, MechanismKind::PressurePlate);
            p.push_back({plate, plateDoor});
            const auto switchDoor = p.size();
            p.push_back({Mechanism({12, 8}, MechanismKind::Door, true), {}});
            auto sw = Mechanism({6, 2}, MechanismKind::Switch);
            p.push_back({sw, switchDoor});
            p.push_back({Mechanism({15, 9}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(2, "DUAL SIGNAL", width, 12, {2, 2}, {15, 9},
                "Hold the first gate with an Echo, then switch on the second gate.",
                "Wait for the Echo to hold the plate. Then toggle the switch before crossing.",
                std::move(walls), std::move(p)));
        }
        {
            constexpr std::uint32_t width = 20;
            const std::uint32_t firstGate[]{7};
            const std::uint32_t secondGate[]{14};
            const std::uint32_t thirdGate[]{17};
            auto walls=Divider(width,5,firstGate);
            auto middleWalls=Divider(width,8,secondGate);
            auto finalWalls=Divider(width,10,thirdGate);
            walls.insert(walls.end(),middleWalls.begin(),middleWalls.end());
            walls.insert(walls.end(),finalWalls.begin(),finalWalls.end());
            std::vector<LevelPlacement> p;
            p.push_back({Actor({2, 2}, ActorKind::Player), {}});
            const auto firstPlateDoor = p.size();
            p.push_back({Mechanism({7, 5}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({4, 3}, MechanismKind::PressurePlate), firstPlateDoor});
            const auto secondPlateDoor = p.size();
            p.push_back({Mechanism({14, 8}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({12, 3}, MechanismKind::PressurePlate), secondPlateDoor});
            const auto switchDoor = p.size();
            p.push_back({Mechanism({17, 10}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({5, 2}, MechanismKind::Switch), switchDoor});
            p.push_back({Mechanism({18, 11}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(3, "CONVERGENCE", width, 13, {2, 2}, {18, 11},
                "Hold two gates with separate Echoes, activate the final switch, and reach the exit.",
                "Echo 1: EAST x2, SOUTH x1. Echo 2: EAST x10, SOUTH x1. Then switch the final gate.",
                std::move(walls), std::move(p)));
        }
        {
            constexpr std::uint32_t width = 18;
            const std::uint32_t firstGate[]{6};
            auto walls = Divider(width, 5, firstGate);
            for (std::int32_t y = 1; y < 10; ++y)
                if (y != 7) walls.push_back({10, y});
            std::vector<LevelPlacement> p;
            p.push_back({Actor({2, 2}, ActorKind::Player), {}});
            const auto firstDoor = p.size();
            p.push_back({Mechanism({6, 5}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({4, 3}, MechanismKind::PressurePlate), firstDoor});
            const auto secondDoor = p.size();
            p.push_back({Mechanism({10, 7}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({8, 3}, MechanismKind::PressurePlate), secondDoor});
            p.push_back({Mechanism({15, 9}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(4, "RELAY", width, 12, {2, 2}, {15, 9},
                "Stage two Echoes on separate plates. Cross the horizontal and vertical gates.",
                "Echo 1: EAST x2, SOUTH. Echo 2: EAST x6, SOUTH. Then cross both open gates.",
                std::move(walls), std::move(p)));
        }
        {
            constexpr std::uint32_t width = 18;
            const std::uint32_t firstGate[]{5};
            const std::uint32_t secondGate[]{12};
            auto walls = Divider(width, 5, firstGate);
            auto secondWalls = Divider(width, 8, secondGate);
            walls.insert(walls.end(), secondWalls.begin(), secondWalls.end());
            std::vector<LevelPlacement> p;
            p.push_back({Actor({2, 2}, ActorKind::Player), {}});
            const auto plateDoor = p.size();
            p.push_back({Mechanism({5, 5}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({3, 3}, MechanismKind::PressurePlate), plateDoor});
            const auto switchDoor = p.size();
            p.push_back({Mechanism({12, 8}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({9, 6}, MechanismKind::Switch), switchDoor});
            p.push_back({Mechanism({15, 10}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(5, "CROSSFADE", width, 13, {2, 2}, {15, 10},
                "Hold the first gate with an Echo, then reach the switch in the middle corridor.",
                "Echo: EAST, SOUTH. Cross gate one, move to the middle switch, then open gate two.",
                std::move(walls), std::move(p)));
        }
        {
            constexpr std::uint32_t width = 20;
            auto walls = Divider(width, 5, std::span<const std::uint32_t>{});
            const std::uint32_t gateTwo[]{10};
            const std::uint32_t gateThree[]{15};
            const std::uint32_t finalGate[]{17};
            auto secondWalls = Divider(width, 8, gateTwo);
            auto thirdWalls = Divider(width, 11, gateThree);
            auto finalWalls = Divider(width, 13, finalGate);
            walls.insert(walls.end(), secondWalls.begin(), secondWalls.end());
            walls.insert(walls.end(), thirdWalls.begin(), thirdWalls.end());
            walls.insert(walls.end(), finalWalls.begin(), finalWalls.end());
            // The first divider's gate is at x=5; the empty gate list above is
            // replaced by the opening for its plate-linked door.
            walls.erase(std::remove(walls.begin(), walls.end(), Cell{5, 5}), walls.end());
            std::vector<LevelPlacement> p;
            p.push_back({Actor({10, 2}, ActorKind::Player), {}});
            const auto doorOne = p.size();
            p.push_back({Mechanism({5, 5}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({5, 2}, MechanismKind::PressurePlate), doorOne});
            const auto doorTwo = p.size();
            p.push_back({Mechanism({10, 8}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({10, 3}, MechanismKind::PressurePlate), doorTwo});
            const auto doorThree = p.size();
            p.push_back({Mechanism({15, 11}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({15, 2}, MechanismKind::PressurePlate), doorThree});
            const auto finalDoor = p.size();
            p.push_back({Mechanism({17, 13}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({11, 2}, MechanismKind::Switch), finalDoor});
            p.push_back({Mechanism({18, 14}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(6, "FOURFOLD", width, 16, {10, 2}, {18, 14},
                "Three Echoes hold three gates. Activate the final switch and cross the four barriers.",
                "Echoes: WEST x5; SOUTH; EAST x5. Activate the switch EAST of spawn, then follow the gates.",
                std::move(walls), std::move(p)));
        }
        return result;
    }();
    return levels;
}
} // namespace traceloom::content
