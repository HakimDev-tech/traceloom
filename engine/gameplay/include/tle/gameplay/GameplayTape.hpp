#pragma once

#include "tle/gameplay/World.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace tle::gameplay {

inline constexpr std::size_t kMaxGameplayTapeCommands = 100'000;
inline constexpr std::uint64_t kMaxGameplayTapeTickSpan = 10'000'000;

enum class GameplayActionKind : std::uint8_t { Move = 1, Interact = 2 };

struct GameplayTapeAction final {
    std::uint64_t targetTick{0};
    std::uint64_t order{0};
    GameplayActionKind kind{GameplayActionKind::Move};
    Direction direction{Direction::North};
    EntityId target{};

    [[nodiscard]] constexpr bool operator==(const GameplayTapeAction&) const noexcept = default;
};

struct GameplayTape final {
    std::uint16_t schemaVersion{1};
    std::string levelId{};
    std::uint64_t levelFingerprint{0};
    std::uint64_t initialTick{0};
    std::uint64_t finalTick{0};
    Cell actorSpawn{};
    std::vector<GameplayTapeAction> actions{};

    [[nodiscard]] bool operator==(const GameplayTape&) const noexcept = default;
};

enum class GameplayTapeError : std::uint8_t {
    None,
    UnsupportedSchema,
    MissingLevelIdentity,
    InvalidTickRange,
    InvalidSpawn,
    ResourceLimit,
    InvalidAction,
    MissingTarget,
    UnexpectedTarget,
    DuplicateOrder,
    NonCanonicalOrder
};

[[nodiscard]] GameplayTapeError ValidateGameplayTape(const GameplayTape&) noexcept;

} // namespace tle::gameplay
