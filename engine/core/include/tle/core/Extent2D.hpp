#pragma once

#include <cstdint>

namespace tle::core {

struct Extent2D final {
    std::uint32_t width{0};
    std::uint32_t height{0};

    [[nodiscard]] bool IsValid() const noexcept;
    [[nodiscard]] std::uint64_t Area() const noexcept;
};

} // namespace tle::core
