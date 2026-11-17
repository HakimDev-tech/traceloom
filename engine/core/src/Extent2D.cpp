#include "tle/core/Extent2D.hpp"

namespace tle::core {

bool Extent2D::IsValid() const noexcept {
    return width > 0U && height > 0U;
}

std::uint64_t Extent2D::Area() const noexcept {
    return static_cast<std::uint64_t>(width) * static_cast<std::uint64_t>(height);
}

} // namespace tle::core
