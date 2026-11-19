#pragma once
#include "tle/simulation/Tick.hpp"
#include <cstdint>
namespace tle::simulation {
struct ValueDeltaCommand final {
    Tick targetTick{0};
    std::uint64_t order{0};
    std::int64_t delta{0};
    [[nodiscard]] constexpr bool operator==(const ValueDeltaCommand&) const noexcept = default;
};
} // namespace tle::simulation
