#pragma once

namespace tle::platform {

class Application final {
public:
    [[nodiscard]] int Run() noexcept;
};

} // namespace tle::platform
