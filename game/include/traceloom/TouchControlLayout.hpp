#pragma once

#include <array>

namespace traceloom::ui {

[[nodiscard]] constexpr bool IsCompactGameplayViewport(int width, int height) noexcept {
    return width < 960 || height < 640;
}

struct NormalizedRect final {
    float x{};
    float y{};
    float width{};
    float height{};
};

enum class TouchAction : unsigned char {
    Left, Right, Up, Down, Interact, Record, Pause
};

// Single source of truth for touch layout: rendering and hit-testing consume
// this same normalized geometry. Rectangles use [0,1] screen coordinates.
[[nodiscard]] constexpr std::array<NormalizedRect, 7> TouchControlLayout(bool compact) noexcept {
    return {{
        {0.04F, compact ? 0.78F : 0.72F, compact ? 0.11F : 0.13F, compact ? 0.15F : 0.16F},
        {compact ? 0.27F : 0.28F, compact ? 0.78F : 0.72F, compact ? 0.15F : 0.13F, compact ? 0.15F : 0.16F},
        {compact ? 0.15F : 0.17F, compact ? 0.62F : 0.60F, compact ? 0.12F : 0.11F, 0.14F},
        {compact ? 0.15F : 0.17F, compact ? 0.85F : 0.86F, compact ? 0.12F : 0.11F, 0.12F},
        {compact ? 0.73F : 0.75F, compact ? 0.77F : 0.76F, compact ? 0.22F : 0.18F, 0.18F},
        {compact ? 0.73F : 0.75F, compact ? 0.59F : 0.55F, compact ? 0.22F : 0.18F, compact ? 0.17F : 0.16F},
        {0.90F, 0.05F, 0.08F, 0.10F}
    }};
}

[[nodiscard]] constexpr bool Contains(const NormalizedRect& rect, float x, float y) noexcept {
    return x >= rect.x && x < rect.x + rect.width &&
           y >= rect.y && y < rect.y + rect.height;
}

} // namespace traceloom::ui
