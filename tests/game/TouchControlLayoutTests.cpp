#include "traceloom/TouchControlLayout.hpp"

#include <gtest/gtest.h>

namespace traceloom::ui {
namespace {
bool Overlap(const NormalizedRect& a, const NormalizedRect& b) {
    return a.x < b.x + b.width && b.x < a.x + a.width &&
           a.y < b.y + b.height && b.y < a.y + a.height;
}
void ValidateLayout(const std::array<NormalizedRect, 7>& layout) {
    for (const auto& rect : layout) {
        EXPECT_GE(rect.x, 0.0F);
        EXPECT_GE(rect.y, 0.0F);
        EXPECT_GT(rect.width, 0.0F);
        EXPECT_GT(rect.height, 0.0F);
        EXPECT_LE(rect.x + rect.width, 1.0F);
        EXPECT_LE(rect.y + rect.height, 1.0F);
    }
    for (std::size_t i = 0; i < layout.size(); ++i)
        for (std::size_t j = i + 1; j < layout.size(); ++j)
            EXPECT_FALSE(Overlap(layout[i], layout[j])) << "touch controls overlap: " << i << " and " << j;
}
}

TEST(TouchControlLayout, CompactGameplayBreakpointIsSharedAcrossViewportDimensions) {
    EXPECT_FALSE(IsCompactGameplayViewport(1200, 640));
    EXPECT_TRUE(IsCompactGameplayViewport(1200, 639));
    EXPECT_TRUE(IsCompactGameplayViewport(959, 780));
    EXPECT_FALSE(IsCompactGameplayViewport(960, 640));
}

TEST(TouchControlLayout, StandardControlsRemainInBoundsAndDisjoint) {
    ValidateLayout(TouchControlLayout(false));
}
TEST(TouchControlLayout, CompactControlsRemainInBoundsAndDisjoint) {
    ValidateLayout(TouchControlLayout(true));
}
TEST(TouchControlLayout, HitTestUsesHalfOpenEdgesAndRejectsOutside) {
    const NormalizedRect rect{0.2F, 0.3F, 0.1F, 0.2F};
    EXPECT_TRUE(Contains(rect, 0.2F, 0.3F));
    EXPECT_FALSE(Contains(rect, 0.3F, 0.5F));
    EXPECT_FALSE(Contains(rect, 0.2F, 0.5F));
    EXPECT_FALSE(Contains(rect, 0.3F, 0.3F));
    EXPECT_TRUE(Contains(rect, 0.299F, 0.499F));
    EXPECT_FALSE(Contains(rect, 0.31F, 0.5F));
    EXPECT_FALSE(Contains(rect, 0.3F, 0.51F));
}
} // namespace traceloom::ui
