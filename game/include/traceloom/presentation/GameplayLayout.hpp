#pragma once

namespace traceloom::presentation {

struct Rect final {
    int x{};
    int y{};
    int width{};
    int height{};
    [[nodiscard]] constexpr bool operator==(const Rect&) const noexcept = default;
};

struct GameplayLayout final {
    Rect topBar{};
    Rect objectivePanel{};
    Rect boardFrame{};
    Rect board{};
    int cellSize{};
    int bottomReserved{};
    bool valid{false};
};

// Pure viewport layout. No SDL types, renderer state, or wall-clock dependency.
// Drawing and pointer hit-testing must consume the same returned geometry.
[[nodiscard]] GameplayLayout ComputeGameplayLayout(
    int viewportWidth,
    int viewportHeight,
    int gridWidth,
    int gridHeight,
    bool touchControls) noexcept;

} // namespace traceloom::presentation
