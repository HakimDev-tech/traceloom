#include "tle/gameplay/SaveV2.hpp"

#include <gtest/gtest.h>

#include <vector>
#include <filesystem>

namespace tle::gameplay {
namespace {
constexpr const char* kLevelId = "archive/residue";
constexpr std::uint64_t kFingerprint = 0x7f4a7c159e3779b9ULL;

TypedSaveData MakeTypedSave() {
    World world{5, 3};
    EntityDescriptor player{};
    player.position = {0, 0};
    player.actor = ActorKind::Player;
    player.collider = {true, true, false, 1, 0xffffffffU};
    (void)world.Spawn(player);

    GameplayTape tape{};
    tape.levelId = kLevelId;
    tape.levelFingerprint = kFingerprint;
    tape.initialTick = 0;
    tape.finalTick = 2;
    tape.actorSpawn = {1, 1};

    TypedEchoSystem echoes;
    const auto spawned = echoes.Spawn(world, tape, tape.actorSpawn, kLevelId, kFingerprint);
    if (!spawned.Succeeded()) return {};
    return {kLevelId, kFingerprint, world.Snapshot(), echoes.Snapshot()};
}

std::uint32_t Crc32(const std::vector<std::uint8_t>& bytes) {
    std::uint32_t crc = 0xffffffffU;
    for (const auto byte : bytes) {
        crc ^= byte;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1U) ^ (0xedb88320U & (0U - (crc & 1U)));
    }
    return ~crc;
}
void FixCrc(std::vector<std::uint8_t>& bytes) {
    const auto crc = Crc32(std::vector<std::uint8_t>(bytes.begin(), bytes.end() - 4));
    for (unsigned i = 0; i < 4; ++i)
        bytes[bytes.size() - 4 + i] = static_cast<std::uint8_t>(crc >> (i * 8U));
}

TEST(TypedSaveV2, RoundTripsTypedEchoAndIsByteDeterministic) {
    const auto save = MakeTypedSave();
    ASSERT_EQ(ValidateTypedSave(save), SaveError::None);
    std::vector<std::uint8_t> first, second;
    ASSERT_EQ(SerializeTypedSave(save, first), SaveError::None);
    ASSERT_EQ(SerializeTypedSave(save, second), SaveError::None);
    EXPECT_EQ(first, second);
    ASSERT_GE(first.size(), 6U);
    EXPECT_EQ(first[4], 2U);
    TypedSaveData decoded{};
    ASSERT_EQ(DeserializeTypedSave(first, decoded), SaveError::None);
    EXPECT_EQ(decoded, save);
}

TEST(TypedSaveV2, RejectsCorruptionAndPreservesOutput) {
    auto bytes = std::vector<std::uint8_t>{};
    ASSERT_EQ(SerializeTypedSave(MakeTypedSave(), bytes), SaveError::None);
    auto output = MakeTypedSave();
    const auto original = output;
    bytes[12] ^= 0x20U;
    EXPECT_EQ(DeserializeTypedSave(bytes, output), SaveError::IntegrityFailure);
    EXPECT_EQ(output, original);
}

TEST(TypedSaveV2, RejectsLevelFingerprintMismatchAndInvalidCursor) {
    auto save = MakeTypedSave();
    save.levelFingerprint ^= 1U;
    EXPECT_EQ(ValidateTypedSave(save), SaveError::InvalidSnapshot);

    save = MakeTypedSave();
    ASSERT_EQ(save.echoes.size(), 1U);
    save.echoes[0].cursor = 1;
    EXPECT_EQ(ValidateTypedSave(save), SaveError::InvalidSnapshot);
}

TEST(TypedSaveV2, RestoreIsTransactionalAndPreservesEchoController) {
    const auto save = MakeTypedSave();
    World world{2, 2};
    EntityDescriptor player{};
    player.position = {0, 0};
    player.actor = ActorKind::Player;
    ASSERT_TRUE(world.Spawn(player).id.IsValid());
    TypedEchoSystem echoes;
    ASSERT_EQ(RestoreTypedSave(world, echoes, save), SaveError::None);
    EXPECT_EQ(world.Snapshot(), save.world);
    EXPECT_EQ(echoes.Snapshot(), save.echoes);

    auto invalid = save;
    invalid.levelId = "different-level";
    const auto worldBefore = world.Snapshot();
    const auto echoesBefore = echoes.Snapshot();
    EXPECT_EQ(RestoreTypedSave(world, echoes, invalid), SaveError::InvalidSnapshot);
    EXPECT_EQ(world.Snapshot(), worldBefore);
    EXPECT_EQ(echoes.Snapshot(), echoesBefore);
}

TEST(TypedSaveV2, LegacyV1DeserializerDoesNotAcceptV2AsV1) {
    const auto typed = MakeTypedSave();
    std::vector<std::uint8_t> bytes;
    ASSERT_EQ(SerializeTypedSave(typed, bytes), SaveError::None);
    SaveData legacy{};
    EXPECT_EQ(DeserializeSave(bytes, legacy), SaveError::UnsupportedVersion);
}

TEST(TypedSaveV2, CompletedEchoRemainsSerializableAfterItsFinalTick) {
    auto save = MakeTypedSave();
    World world;
    TypedEchoSystem echoes;
    ASSERT_EQ(RestoreTypedSave(world, echoes, save), SaveError::None);
    ASSERT_EQ(echoes.Advance(world), WorldError::None);
    ASSERT_EQ(echoes.Advance(world), WorldError::None);
    ASSERT_EQ(echoes.Advance(world), WorldError::None);
    ASSERT_EQ(echoes.Status().size(), 1U);
    EXPECT_EQ(echoes.Status()[0].state, TypedEchoState::Completed);

    TypedSaveData completed{kLevelId, kFingerprint, world.Snapshot(), echoes.Snapshot()};
    EXPECT_EQ(ValidateTypedSave(completed), SaveError::None);
    std::vector<std::uint8_t> bytes;
    ASSERT_EQ(SerializeTypedSave(completed, bytes), SaveError::None);
    TypedSaveData decoded{};
    ASSERT_EQ(DeserializeTypedSave(bytes, decoded), SaveError::None);
    EXPECT_EQ(decoded, completed);
}

TEST(TypedSaveV2, AtomicFileRoundTrip) {
    const auto path = std::filesystem::temp_directory_path() / "traceloom_typed_save_v2.tles";
    const auto save = MakeTypedSave();
    ASSERT_EQ(SaveTypedFile(save, path), SaveError::None);
    TypedSaveData loaded{};
    EXPECT_EQ(LoadTypedFile(path, loaded), SaveError::None);
    EXPECT_EQ(loaded, save);
    std::error_code error;
    std::filesystem::remove(path, error);
}

} // namespace
} // namespace tle::gameplay
