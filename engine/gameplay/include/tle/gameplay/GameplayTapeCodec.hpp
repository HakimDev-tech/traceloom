#pragma once

#include "tle/gameplay/GameplayTape.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace tle::gameplay {

inline constexpr std::size_t kMaxGameplayTapeBytes = 8U * 1024U * 1024U;

enum class GameplayTapeCodecError : std::uint8_t {
    None, InvalidTape, UnsupportedVersion, Truncated, InvalidFile,
    IntegrityFailure, ResourceLimit
};

[[nodiscard]] GameplayTapeCodecError SerializeGameplayTape(
    const GameplayTape& tape, std::vector<std::uint8_t>& output);
[[nodiscard]] GameplayTapeCodecError DeserializeGameplayTape(
    std::span<const std::uint8_t> bytes, GameplayTape& output);

} // namespace tle::gameplay
