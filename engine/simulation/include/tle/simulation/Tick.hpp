#pragma once
#include <cstdint>
#include <limits>
namespace tle::simulation {
using Tick = std::uint64_t;
inline constexpr Tick kInitialTick = 0;
inline constexpr Tick kMaxTick = std::numeric_limits<Tick>::max();
} // namespace tle::simulation
