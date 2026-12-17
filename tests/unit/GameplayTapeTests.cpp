#include "tle/gameplay/GameplayTape.hpp"
#include "tle/gameplay/GameplayTapeCodec.hpp"

#include <gtest/gtest.h>

namespace tle::gameplay {
namespace {
GameplayTape ValidTape() {
    GameplayTape tape{};
    tape.levelId = "archive/residue";
    tape.levelFingerprint = 0x8f31a2ULL;
    tape.initialTick = 0;
    tape.finalTick = 8;
    tape.actorSpawn = {1, 2};
    tape.actions = {
        {1, 1, GameplayActionKind::Move, Direction::East, {}},
        {3, 1, GameplayActionKind::Interact, Direction::North, {7, 2}},
        {3, 2, GameplayActionKind::Move, Direction::North, {}}
    };
    return tape;
}

TEST(GameplayTape, AcceptsCanonicalTypedActions) {
    EXPECT_EQ(ValidateGameplayTape(ValidTape()), GameplayTapeError::None);
}

TEST(GameplayTape, RequiresStableLevelIdentity) {
    auto tape = ValidTape();
    tape.levelFingerprint = 0;
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::MissingLevelIdentity);
}

TEST(GameplayTape, RejectsOutOfRangeTicks) {
    auto tape = ValidTape();
    tape.actions[0].targetTick = tape.initialTick;
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::InvalidTickRange);
    tape = ValidTape();
    tape.finalTick = tape.initialTick + kMaxGameplayTapeTickSpan + 1;
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::InvalidTickRange);
}

TEST(GameplayTape, RequiresExactTargetForInteractions) {
    auto tape = ValidTape();
    tape.actions[1].target = {};
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::MissingTarget);
}

TEST(GameplayTape, MovementCannotCarryAnInteractionTarget) {
    auto tape = ValidTape();
    tape.actions[0].target = {9, 1};
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::UnexpectedTarget);
}

TEST(GameplayTape, RejectsDuplicateOrNonCanonicalOrdering) {
    auto tape = ValidTape();
    tape.actions[2].order = tape.actions[1].order;
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::DuplicateOrder);
    tape = ValidTape();
    std::swap(tape.actions[0], tape.actions[1]);
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::NonCanonicalOrder);
}

TEST(GameplayTape, RejectsUnknownSchemaAndActionKinds) {
    auto tape = ValidTape();
    tape.schemaVersion = 2;
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::UnsupportedSchema);
    tape = ValidTape();
    tape.actions[0].kind = static_cast<GameplayActionKind>(255);
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::InvalidAction);
}

TEST(GameplayTape, RejectsMalformedEntityHandlesAndDirectionValues) {
    auto tape = ValidTape();
    tape.actions[0].target = {4, 0};
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::UnexpectedTarget);
    tape = ValidTape();
    tape.actions[1].target = {7, 0};
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::MissingTarget);
    tape = ValidTape();
    tape.actions[0].direction = static_cast<Direction>(255);
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::InvalidAction);
}

TEST(GameplayTape, EnforcesResourceLimit) {
    auto tape = ValidTape();
    tape.actions.resize(kMaxGameplayTapeCommands + 1);
    EXPECT_EQ(ValidateGameplayTape(tape), GameplayTapeError::ResourceLimit);
}
TEST(GameplayTapeCodec, RoundTripsTypedActionsAndExactGenerationAwareTargets) {
    const auto source = ValidTape();
    std::vector<std::uint8_t> bytes;
    ASSERT_EQ(SerializeGameplayTape(source, bytes), GameplayTapeCodecError::None);
    ASSERT_FALSE(bytes.empty());
    GameplayTape decoded{};
    ASSERT_EQ(DeserializeGameplayTape(bytes, decoded), GameplayTapeCodecError::None);
    EXPECT_EQ(decoded, source);
    ASSERT_EQ(decoded.actions.size(), 3U);
    EXPECT_EQ(decoded.actions[1].target, (EntityId{7, 2}));
}

TEST(GameplayTapeCodec, RejectsTruncatedAndCorruptedPayloadsWithoutMutatingOutput) {
    const auto source = ValidTape();
    std::vector<std::uint8_t> bytes;
    ASSERT_EQ(SerializeGameplayTape(source, bytes), GameplayTapeCodecError::None);
    GameplayTape output = ValidTape();
    const auto original = output;
    EXPECT_EQ(DeserializeGameplayTape(std::span<const std::uint8_t>{bytes.data(), bytes.size() - 1}, output),
              GameplayTapeCodecError::Truncated);
    EXPECT_EQ(output, original);
    bytes[bytes.size() / 2] ^= 0x40U;
    EXPECT_EQ(DeserializeGameplayTape(bytes, output), GameplayTapeCodecError::IntegrityFailure);
    EXPECT_EQ(output, original);
}

TEST(GameplayTapeCodec, RejectsUnsupportedContainerVersion) {
    std::vector<std::uint8_t> bytes;
    ASSERT_EQ(SerializeGameplayTape(ValidTape(), bytes), GameplayTapeCodecError::None);
    bytes[4] = 2;
    bytes[5] = 0;
    const std::uint32_t crc = [] (const std::vector<std::uint8_t>& data) {
        std::uint32_t value = 0xffffffffU;
        for (std::size_t i = 0; i + 4 < data.size(); ++i) {
            value ^= data[i];
            for (unsigned bit = 0; bit < 8; ++bit)
                value = (value >> 1U) ^ (0xedb88320U & (0U - (value & 1U)));
        }
        return ~value;
    }(bytes);
    for (unsigned i = 0; i < 4; ++i) bytes[bytes.size() - 4 + i] = static_cast<std::uint8_t>(crc >> (8U * i));
    GameplayTape output{};
    EXPECT_EQ(DeserializeGameplayTape(bytes, output), GameplayTapeCodecError::UnsupportedVersion);
}

TEST(GameplayTapeCodec, SerializationLeavesOutputUntouchedForInvalidTape) {
    auto invalid = ValidTape();
    invalid.actions[1].target = {};
    std::vector<std::uint8_t> output{1, 2, 3};
    EXPECT_EQ(SerializeGameplayTape(invalid, output), GameplayTapeCodecError::InvalidTape);
    EXPECT_EQ(output, (std::vector<std::uint8_t>{1, 2, 3}));
}

} // namespace
} // namespace tle::gameplay
