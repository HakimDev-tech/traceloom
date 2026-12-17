#pragma once

#include <algorithm>
#include <cmath>

namespace traceloom::presentation {

// Pure presentation-layer easing and interpolation helpers.
// Never call from or feed back into deterministic World simulation state.
[[nodiscard]] inline float Clamp01(float t) noexcept {
    return std::clamp(t, 0.0F, 1.0F);
}

[[nodiscard]] inline float EaseOutCubic(float t) noexcept {
    const float u = 1.0F - Clamp01(t);
    return 1.0F - u * u * u;
}

[[nodiscard]] inline float EaseInOutCubic(float t) noexcept {
    const float x = Clamp01(t);
    return x < 0.5F
        ? 4.0F * x * x * x
        : 1.0F - std::pow(-2.0F * x + 2.0F, 3.0F) * 0.5F;
}

[[nodiscard]] inline float Lerp(float from, float to, float t) noexcept {
    return from + (to - from) * Clamp01(t);
}

struct SpringValue final {
    float current{0.0F};
    float target{0.0F};
    float speed{12.0F};

    void Snap(float value) noexcept {
        current = value;
        target = value;
    }

    void Update(float dtSeconds, bool reducedMotion) noexcept {
        if (reducedMotion || dtSeconds <= 0.0F) {
            current = target;
            return;
        }
        const float alpha = 1.0F - std::exp(-speed * dtSeconds);
        current = Lerp(current, target, alpha);
        if (std::fabs(target - current) < 0.001F) {
            current = target;
        }
    }
};

} // namespace traceloom::presentation
