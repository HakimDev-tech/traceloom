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
                "The gate stays open only while the plate is occupied. Record an Echo there, then leave it holding the plate as you cross.",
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
                "The plate opens the first route. Look for a second mechanism beyond it.",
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
            p.push_back({Mechanism({16, 9}, MechanismKind::Switch), switchDoor});
            p.push_back({Mechanism({18, 11}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(3, "CONVERGENCE", width, 13, {2, 2}, {18, 11},
                "Hold two gates with separate Echoes, activate the final switch, and reach the exit.",
                "Each plate controls a different crossing. The final switch is beyond both plate gates.",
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
                "The two plates are on different sides of the route. Stage one Echo at each before crossing.",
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
                "The switch is in the middle corridor. First create a safe way through the opening barrier.",
                std::move(walls), std::move(p)));
        }
        {
            constexpr std::uint32_t width = 20;
            const std::uint32_t firstGate[]{5};
            auto walls = Divider(width, 5, firstGate);
            const std::uint32_t gateTwo[]{10};
            const std::uint32_t gateThree[]{15};
            const std::uint32_t finalGate[]{17};
            auto secondWalls = Divider(width, 8, gateTwo);
            auto thirdWalls = Divider(width, 11, gateThree);
            auto finalWalls = Divider(width, 13, finalGate);
            walls.insert(walls.end(), secondWalls.begin(), secondWalls.end());
            walls.insert(walls.end(), thirdWalls.begin(), thirdWalls.end());
            walls.insert(walls.end(), finalWalls.begin(), finalWalls.end());
            std::vector<LevelPlacement> p;
            p.push_back({Actor({10, 2}, ActorKind::Player), {}});
            const auto doorOne = p.size();
            p.push_back({Mechanism({5, 5}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({5, 2}, MechanismKind::PressurePlate), doorOne});
            const auto doorTwo = p.size();
            p.push_back({Mechanism({10, 8}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({10, 3}, MechanismKind::EchoPlate), doorTwo});
            const auto doorThree = p.size();
            p.push_back({Mechanism({15, 11}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({15, 2}, MechanismKind::PressurePlate), doorThree});
            const auto finalDoor = p.size();
            p.push_back({Mechanism({17, 13}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({16, 12}, MechanismKind::Switch), finalDoor});
            p.push_back({Mechanism({18, 14}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(6, "FOURFOLD", width, 16, {10, 2}, {18, 14},
                "Hold three gates; the center plate needs an Echo. Then activate the final switch.",
                "The player cannot hold the center plate. Record an Echo there.",
                std::move(walls), std::move(p)));
        }
        {
            constexpr std::uint32_t width = 20;
            const std::uint32_t horizontalGate[]{5};
            auto walls = Divider(width, 5, horizontalGate);
            for (std::int32_t y = 6; y <= 10; ++y)
                if (y != 8) walls.push_back({9, y});
            const std::uint32_t finalGate[]{17};
            auto finalWalls = Divider(width, 11, finalGate);
            walls.insert(walls.end(), finalWalls.begin(), finalWalls.end());
            std::vector<LevelPlacement> p;
            p.push_back({Actor({2, 2}, ActorKind::Player), {}});
            const auto firstDoor = p.size();
            p.push_back({Mechanism({5, 5}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({4, 3}, MechanismKind::EchoPlate), firstDoor});
            const auto secondDoor = p.size();
            p.push_back({Mechanism({9, 8}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({8, 3}, MechanismKind::EchoPlate), secondDoor});
            const auto finalDoor = p.size();
            p.push_back({Mechanism({17, 11}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({15, 10}, MechanismKind::Switch), finalDoor});
            p.push_back({Mechanism({18, 14}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(7, "AFTERIMAGE", width, 16, {2, 2}, {18, 14},
                "Keep two Echo-only gates open, then operate the final switch from the lower corridor.",
                "Two Echoes must hold different plates at once. Their routes are short; the exit route is not.",
                std::move(walls), std::move(p)));
        }
        {
            constexpr std::uint32_t width = 20;
            const std::uint32_t firstGate[]{5};
            const std::uint32_t relayGate[]{11};
            const std::uint32_t finalGate[]{16};
            auto walls = Divider(width, 4, firstGate);
            auto relayWalls = Divider(width, 8, relayGate);
            auto finalWalls = Divider(width, 11, finalGate);
            walls.insert(walls.end(), relayWalls.begin(), relayWalls.end());
            walls.insert(walls.end(), finalWalls.begin(), finalWalls.end());
            std::vector<LevelPlacement> p;
            p.push_back({Actor({2, 2}, ActorKind::Player), {}});
            const auto firstDoor = p.size();
            p.push_back({Mechanism({5, 4}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({4, 3}, MechanismKind::Switch), firstDoor});
            const auto relayDoor = p.size();
            p.push_back({Mechanism({11, 8}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({10, 7}, MechanismKind::Switch), relayDoor});
            const auto finalDoor = p.size();
            p.push_back({Mechanism({16, 11}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({16, 10}, MechanismKind::Switch), finalDoor});
            p.push_back({Mechanism({18, 12}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(8, "SECOND VOICE", width, 14, {2, 2}, {18, 12},
                "Stage two Echoes in sequence: the first activates the entry switch; the second crosses the opened gate and activates the relay. Open the final gate yourself.",
                "The relay is beyond the first gate. Record the first Echo's interaction before the second Echo reaches that gate.",
                std::move(walls), std::move(p)));
        }
        {
            constexpr std::uint32_t width = 20;
            const std::uint32_t plateGate[]{4};
            const std::uint32_t echoSwitchGate[]{10};
            const std::uint32_t liveGate[]{16};
            auto walls = Divider(width, 4, plateGate);
            auto secondWalls = Divider(width, 8, echoSwitchGate);
            auto thirdWalls = Divider(width, 11, liveGate);
            walls.insert(walls.end(), secondWalls.begin(), secondWalls.end());
            walls.insert(walls.end(), thirdWalls.begin(), thirdWalls.end());
            std::vector<LevelPlacement> p;
            p.push_back({Actor({2, 2}, ActorKind::Player), {}});
            const auto plateDoor = p.size();
            p.push_back({Mechanism({4, 4}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({3, 3}, MechanismKind::EchoPlate), plateDoor});
            const auto echoSwitchDoor = p.size();
            p.push_back({Mechanism({10, 8}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({9, 6}, MechanismKind::Switch), echoSwitchDoor});
            const auto liveDoor = p.size();
            p.push_back({Mechanism({16, 11}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({15, 10}, MechanismKind::Switch), liveDoor});
            p.push_back({Mechanism({17, 12}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(9, "RESONANCE", width, 14, {2, 2}, {17, 12},
                "Hold the first gate with an Echo, let a second Echo activate the relay, then open the final gate yourself.",
                "The first Echo only needs to reach the plate. The second must pass through that gate before interacting north of its final tile.",
                std::move(walls), std::move(p)));
        }
        {
            constexpr std::uint32_t width = 20;
            const std::uint32_t firstGate[]{5};
            const std::uint32_t secondGate[]{11};
            const std::uint32_t finalGate[]{16};
            auto walls = Divider(width, 4, firstGate);
            auto secondWalls = Divider(width, 8, secondGate);
            auto finalWalls = Divider(width, 11, finalGate);
            walls.insert(walls.end(), secondWalls.begin(), secondWalls.end());
            walls.insert(walls.end(), finalWalls.begin(), finalWalls.end());
            std::vector<LevelPlacement> p;
            p.push_back({Actor({2, 2}, ActorKind::Player), {}});
            const auto echoSwitchDoor = p.size();
            p.push_back({Mechanism({5, 4}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({5, 3}, MechanismKind::Switch), echoSwitchDoor});
            const auto echoPlateDoor = p.size();
            p.push_back({Mechanism({11, 8}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({10, 7}, MechanismKind::EchoPlate), echoPlateDoor});
            const auto liveDoor = p.size();
            p.push_back({Mechanism({16, 11}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({15, 10}, MechanismKind::Switch), liveDoor});
            p.push_back({Mechanism({17, 12}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(10, "CONTRAPASS", width, 14, {2, 2}, {17, 12},
                "Echo one unlocks the first crossing. Echo two holds the next gate. You open the final route.",
                "Record the first Echo beside the switch and interact east. Then record the second Echo through the open gate to the plate.",
                std::move(walls), std::move(p)));
        }
        {
            constexpr std::uint32_t width = 20;
            const std::uint32_t firstGate[]{5};
            const std::uint32_t secondGate[]{12};
            const std::uint32_t finalGate[]{16};
            auto walls = Divider(width, 5, firstGate);
            auto secondWalls = Divider(width, 9, secondGate);
            auto finalWalls = Divider(width, 12, finalGate);
            walls.insert(walls.end(), secondWalls.begin(), secondWalls.end());
            walls.insert(walls.end(), finalWalls.begin(), finalWalls.end());
            std::vector<LevelPlacement> p;
            p.push_back({Actor({2, 2}, ActorKind::Player), {}});
            const auto firstDoor = p.size();
            p.push_back({Mechanism({5, 5}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({4, 3}, MechanismKind::PressurePlate), firstDoor});
            const auto secondDoor = p.size();
            p.push_back({Mechanism({12, 9}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({11, 7}, MechanismKind::EchoPlate), secondDoor});
            const auto finalDoor = p.size();
            p.push_back({Mechanism({16, 12}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({16, 11}, MechanismKind::Switch), finalDoor});
            p.push_back({Mechanism({18, 14}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(11, "PARALLAX", width, 16, {2, 2}, {18, 14},
                "Keep the first crossing held, stage an Echo-only relay beyond it, then open the final route yourself.",
                "The second relay cannot be held by the player. The first Echo opens the way for a longer recording.",
                std::move(walls), std::move(p)));
        }
        {
            constexpr std::uint32_t width = 22;
            const std::uint32_t firstGate[]{5};
            const std::uint32_t relayGate[]{10};
            const std::uint32_t thirdGate[]{15};
            const std::uint32_t finalGate[]{19};
            auto walls = Divider(width, 4, firstGate);
            auto relayWalls = Divider(width, 8, relayGate);
            auto thirdWalls = Divider(width, 12, thirdGate);
            auto finalWalls = Divider(width, 15, finalGate);
            walls.insert(walls.end(), relayWalls.begin(), relayWalls.end());
            walls.insert(walls.end(), thirdWalls.begin(), thirdWalls.end());
            walls.insert(walls.end(), finalWalls.begin(), finalWalls.end());
            std::vector<LevelPlacement> p;
            p.push_back({Actor({2, 2}, ActorKind::Player), {}});
            const auto entryDoor = p.size();
            p.push_back({Mechanism({5, 4}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({4, 3}, MechanismKind::Switch), entryDoor});
            const auto relayDoor = p.size();
            p.push_back({Mechanism({10, 8}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({10, 7}, MechanismKind::EchoPlate), relayDoor});
            const auto thirdDoor = p.size();
            p.push_back({Mechanism({15, 12}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({14, 11}, MechanismKind::Switch), thirdDoor});
            const auto finalDoor = p.size();
            p.push_back({Mechanism({19, 15}, MechanismKind::Door, true), {}});
            p.push_back({Mechanism({18, 14}, MechanismKind::Switch), finalDoor});
            p.push_back({Mechanism({20, 16}, MechanismKind::Trigger), {}});
            result.push_back(MakeLevel(12, "LAST THREAD", width, 18, {2, 2}, {20, 16},
                "Chain three Echoes: open the entry switch, hold the relay plate, then activate the far switch. Open the final gate yourself.",
                "Each Echo must reach its mechanism in sequence. The relay Echo cannot cross until the previous Echo is holding the plate.",
                std::move(walls), std::move(p)));
        }
        return result;
    }();
    return levels;
}
} // namespace traceloom::content
