#include "tle/core/Extent2D.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>

namespace tle::core {
namespace {

TEST(Extent2DTests, DefaultExtentIsInvalidAndHasNoArea) {
    const Extent2D extent{};

    EXPECT_FALSE(extent.IsValid());
    EXPECT_EQ(extent.Area(), 0U);
}

TEST(Extent2DTests, PositiveDimensionsAreValid) {
    const Extent2D extent{960U, 540U};

    EXPECT_TRUE(extent.IsValid());
    EXPECT_EQ(extent.Area(), 518400U);
}

TEST(Extent2DTests, EitherZeroDimensionMakesExtentInvalid) {
    EXPECT_FALSE((Extent2D{0U, 10U}).IsValid());
    EXPECT_FALSE((Extent2D{10U, 0U}).IsValid());
}

TEST(Extent2DTests, AreaUsesATypeWideEnoughForMaximumDimensions) {
    const Extent2D extent{
        std::numeric_limits<std::uint32_t>::max(),
        std::numeric_limits<std::uint32_t>::max()
    };

    const std::uint64_t expected =
        static_cast<std::uint64_t>(std::numeric_limits<std::uint32_t>::max()) *
        static_cast<std::uint64_t>(std::numeric_limits<std::uint32_t>::max());

    EXPECT_EQ(extent.Area(), expected);
}

} // namespace
} // namespace tle::core
