#pragma once

#include "tle/gameplay/Level.hpp"
#include <span>

namespace traceloom::content {

struct LevelDefinition final {
    tle::gameplay::LevelData data{};
    tle::gameplay::Cell playerStart{};
    tle::gameplay::Cell goal{};
    const char* objective{};
    const char* hint{};
};

[[nodiscard]] std::span<const LevelDefinition> Campaign() noexcept;

} // namespace traceloom::content
