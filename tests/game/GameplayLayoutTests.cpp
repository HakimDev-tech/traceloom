#include "traceloom/presentation/GameplayLayout.hpp"

#include <gtest/gtest.h>

#include <array>

namespace traceloom::presentation {
namespace {

TEST(GameplayLayout, FitsReferenceDesktopViewports) {
    constexpr std::array viewports{
        std::array{1920, 1080},
        std::array{1600, 900},
        std::array{1280, 720},
        std::array{1024, 768},
        std::array{900, 600}
    };

    for (const auto& viewport : viewports) {
        const auto layout = ComputeGameplayLayout(viewport[0], viewport[1], 18, 11, false);
        ASSERT_TRUE(layout.valid) << viewport[0] << "x" << viewport[1];
        EXPECT_GE(layout.cellSize, 12);
        EXPECT_GE(layout.board.x, 0);
        EXPECT_GE(layout.board.y, layout.objectivePanel.y + layout.objectivePanel.height);
        EXPECT_LE(layout.board.x + layout.board.width, viewport[0]);
        EXPECT_LE(layout.board.y + layout.board.height, viewport[1] - layout.bottomReserved);
        EXPECT_EQ(layout.boardFrame.width, layout.board.width + 24);
        EXPECT_EQ(layout.boardFrame.height, layout.board.height + 24);
    }
}

TEST(GameplayLayout, ReservesTouchControlSpaceOnPortraitViewport) {
    const auto layout = ComputeGameplayLayout(720, 900, 18, 11, true);
    ASSERT_TRUE(layout.valid);
    EXPECT_GE(layout.bottomReserved, 220);
    EXPECT_LE(layout.board.y + layout.board.height, 900 - layout.bottomReserved);
    EXPECT_EQ(layout.board.x, (720 - layout.board.width) / 2);
}

TEST(GameplayLayout, RejectsInvalidOrUnusableViewports) {
    EXPECT_FALSE(ComputeGameplayLayout(0, 900, 18, 11, false).valid);
    EXPECT_FALSE(ComputeGameplayLayout(900, 0, 18, 11, false).valid);
    EXPECT_FALSE(ComputeGameplayLayout(900, 600, 0, 11, false).valid);
    EXPECT_FALSE(ComputeGameplayLayout(320, 240, 18, 11, false).valid);
}

TEST(GameplayLayout, NeverExceedsMaximumCellSize) {
    const auto layout = ComputeGameplayLayout(3840, 2160, 18, 11, false);
    ASSERT_TRUE(layout.valid);
    EXPECT_LE(layout.cellSize, 42);
}

} // namespace
} // namespace traceloom::presentation
