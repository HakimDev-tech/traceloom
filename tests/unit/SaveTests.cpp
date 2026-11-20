#include "tle/gameplay/Save.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace tle::gameplay {
namespace {
recording::RecordingData Tape() {
    recording::RecordingData r{};
    r.initialState = simulation::SimulationState{0, 0};
    r.finalTick = 1;
    r.commands.push_back({simulation::ValueDeltaCommand{1, 1, static_cast<std::int64_t>(EchoAction::MoveEast)}});
    return r;
}
SaveData MakeData() {
    World w{5, 3};
    EntityDescriptor p{};
    p.position = {0, 0};
    p.actor = ActorKind::Player;
    p.collider = {true, true, false, 1, 0xffffffffU};
    (void)w.Spawn(p);
    EchoSystem es;
    (void)es.Spawn(w, Tape(), {1, 1});
    return {w.Snapshot(), es.Snapshot()};
}
std::uint32_t Crc(const std::vector<std::uint8_t>& b) {
    std::uint32_t c = 0xffffffffU;
    for (auto x : b) { c ^= x; for (int i = 0; i < 8; ++i) c = (c >> 1U) ^ (0xedb88320U & (0U - (c & 1U))); }
    return ~c;
}
void FixCrc(std::vector<std::uint8_t>& b) {
    const auto c = Crc(std::vector<std::uint8_t>(b.begin(), b.end() - 4));
    for (unsigned i = 0; i < 4; ++i) b[b.size() - 4 + i] = static_cast<std::uint8_t>(c >> (8U * i));
}

TEST(SaveCodec, CanonicalRoundTripAndStableBytes) {
    auto data = MakeData(); std::vector<std::uint8_t> a, b;
    ASSERT_EQ(SerializeSave(data, a), SaveError::None); ASSERT_EQ(SerializeSave(data, b), SaveError::None);
    EXPECT_EQ(a, b); SaveData loaded{}; ASSERT_EQ(DeserializeSave(a, loaded), SaveError::None); EXPECT_EQ(loaded, data);
}
TEST(SaveCodec, RejectsCorruptionAndPreservesOutput) {
    auto data = MakeData(); std::vector<std::uint8_t> b; ASSERT_EQ(SerializeSave(data, b), SaveError::None);
    SaveData out = MakeData(); const auto original = out; b[12] ^= 0x10;
    EXPECT_EQ(DeserializeSave(b, out), SaveError::IntegrityFailure); EXPECT_EQ(out, original);
}
TEST(SaveCodec, RejectsTruncationUnsupportedVersionAndOversize) {
    auto data = MakeData(); std::vector<std::uint8_t> b; ASSERT_EQ(SerializeSave(data, b), SaveError::None);
    SaveData out{}; auto shortBytes = b; shortBytes.resize(20); EXPECT_EQ(DeserializeSave(shortBytes, out), SaveError::Truncated);
    b[4] = 2; FixCrc(b); EXPECT_EQ(DeserializeSave(b, out), SaveError::UnsupportedVersion);
    std::vector<std::uint8_t> huge(kMaxSaveSize + 1); EXPECT_EQ(DeserializeSave(huge, out), SaveError::ResourceLimit);
}
TEST(SaveCodec, RejectsIncompatibleMechanismLink) {
    World w{3,1}; auto actor=w.Spawn(EntityDescriptor{}); EntityDescriptor sw{}; sw.position={1,0}; sw.mechanism=MechanismKind::Switch; auto switchId=w.Spawn(sw);
    ASSERT_TRUE(actor.id.IsValid()); ASSERT_TRUE(switchId.id.IsValid()); w.Get(switchId.id)->linkedEntity=actor.id;
    SaveData data{w.Snapshot(),{}}; std::vector<std::uint8_t> bytes;
    EXPECT_EQ(SerializeSave(data,bytes),SaveError::InvalidSnapshot);
}
TEST(SaveCodec, RejectsEchoRuntimeStateMismatch) {
    auto data = MakeData(); ASSERT_EQ(data.echoes.size(), 1U);
    data.world.slots[data.echoes[0].actor.index].entity.enabled = false;
    EXPECT_EQ(ValidateSave(data), SaveError::InvalidSnapshot);
    data = MakeData(); data.echoes[0].replayTick = data.world.tick + 1;
    EXPECT_EQ(ValidateSave(data), SaveError::InvalidSnapshot);
}
TEST(SaveCodec, RejectsNonCanonicalDeadSlotsAndInvalidHandleSentinels) {
    auto data = MakeData();
    data.world.slots[0].entity.linkedEntity = {9, 0};
    EXPECT_EQ(ValidateSave(data), SaveError::InvalidSnapshot);
    data = MakeData();
    ASSERT_EQ(data.world.queuedCommands.size(), 0U);
    World queued{3, 2}; EntityDescriptor player{}; player.actor=ActorKind::Player; auto actor=queued.Spawn(player);
    ASSERT_TRUE(actor.id.IsValid()); ASSERT_EQ(queued.Queue({1,1,CommandKind::Move,actor.id,{},Direction::East}),WorldError::None);
    data=SaveData{queued.Snapshot(),{}};data.world.queuedCommands[0].target={7,0};
    EXPECT_EQ(ValidateSave(data),SaveError::InvalidSnapshot);
    World dead{2,2};auto entity=dead.Spawn(EntityDescriptor{});ASSERT_TRUE(entity.id.IsValid());
    ASSERT_EQ(dead.Destroy(entity.id),WorldError::None);data=SaveData{dead.Snapshot(),{}};
    data.world.slots[0].entity.position={1,0};
    EXPECT_EQ(ValidateSave(data),SaveError::InvalidSnapshot);
}
TEST(SaveCodec, RejectsBlockedEchoResetLocation) {
    auto data = MakeData(); ASSERT_EQ(data.echoes.size(), 1U);
    data.world.blockedCells.push_back(data.echoes[0].spawnCell);
    EXPECT_EQ(ValidateSave(data), SaveError::InvalidSnapshot);
}
TEST(SaveCodec, RejectsSolidColliderAtEchoResetLocation) {
    auto data = MakeData(); ASSERT_EQ(data.echoes.size(), 1U);
    World world{5,3}; ASSERT_EQ(world.Restore(data.world),WorldError::None);
    EntityDescriptor solid{};solid.position=data.echoes[0].spawnCell;solid.collider={true,true,false,1,2};
    ASSERT_TRUE(world.Spawn(solid).id.IsValid());data.world=world.Snapshot();
    EXPECT_EQ(ValidateSave(data),SaveError::InvalidSnapshot);
}
TEST(SaveCodec, InvalidEntityGenerationIsRejected) {
    auto data = MakeData(); data.world.slots[0].generation = 7; std::vector<std::uint8_t> b;
    EXPECT_EQ(SerializeSave(data, b), SaveError::InvalidSnapshot);
}
TEST(SaveFile, ReplacesExistingSaveFile) {
    auto first = MakeData(); const auto path = std::filesystem::temp_directory_path() / "traceloom_save_replace.tles";
    ASSERT_EQ(SaveFile(first, path), SaveError::None);
    World other{7, 4}; EntityDescriptor player{}; player.position = {2, 1}; player.actor = ActorKind::Player; (void)other.Spawn(player);
    SaveData second{other.Snapshot(), {}}; ASSERT_EQ(SaveFile(second, path), SaveError::None);
    SaveData loaded{}; ASSERT_EQ(LoadFile(path, loaded), SaveError::None); EXPECT_EQ(loaded, second);
    std::error_code ec; std::filesystem::remove(path, ec);
}
TEST(SaveFile, FailurePreservesDirectoryTarget) {
    const auto path = std::filesystem::temp_directory_path() / "traceloom_save_failure_target";
    std::error_code ec; std::filesystem::remove_all(path, ec); ASSERT_TRUE(std::filesystem::create_directory(path));
    const auto sentinel = path / "sentinel"; { std::ofstream file(sentinel); file << "keep"; }
    EXPECT_EQ(SaveFile(MakeData(), path), SaveError::FileIo); EXPECT_TRUE(std::filesystem::is_directory(path));
    std::ifstream file(sentinel); std::string value; file >> value; EXPECT_EQ(value, "keep");
    std::filesystem::remove_all(path, ec);
}
TEST(SaveFile, OversizedFileIsRejectedBeforeParsing) {
    const auto path = std::filesystem::temp_directory_path() / "traceloom_save_oversize.tles";
    std::vector<std::uint8_t> oversized(kMaxSaveSize + 1U);
    { std::ofstream file(path, std::ios::binary); ASSERT_TRUE(file); file.write(reinterpret_cast<const char*>(oversized.data()), static_cast<std::streamsize>(oversized.size())); ASSERT_TRUE(file); }
    SaveData output = MakeData();
    EXPECT_EQ(LoadFile(path, output), SaveError::ResourceLimit);
    std::error_code ec; std::filesystem::remove(path, ec);
}
TEST(SaveFile, SaveLoadAndRestoreEchoes) {
    auto data = MakeData(); const auto path = std::filesystem::temp_directory_path() / "traceloom_gameplay_save.tles";
    ASSERT_EQ(SaveFile(data, path), SaveError::None); SaveData loaded{}; ASSERT_EQ(LoadFile(path, loaded), SaveError::None);
    EXPECT_EQ(loaded, data); World world{2, 2}; EchoSystem echoes; ASSERT_EQ(RestoreSave(world, echoes, loaded), SaveError::None);
    EXPECT_EQ(world.Snapshot(), loaded.world); EXPECT_EQ(echoes.Snapshot(), loaded.echoes);
    std::error_code ec; std::filesystem::remove(path, ec);
}

TEST(SaveRestore, InvalidSnapshotDoesNotPartiallyReplaceExistingState) {
    World existingWorld{7, 5};
    EntityDescriptor player{};
    player.position = {4, 2};
    player.actor = ActorKind::Player;
    player.collider = {true, true, false, 1, 0xffffffffU};
    ASSERT_TRUE(existingWorld.Spawn(player).id.IsValid());

    EchoSystem existingEchoes;
    ASSERT_TRUE(existingEchoes.Spawn(existingWorld, Tape(), {1, 1}).Succeeded());
    const auto originalWorld = existingWorld.Snapshot();
    const auto originalEchoes = existingEchoes.Snapshot();

    auto invalid = MakeData();
    ASSERT_FALSE(invalid.world.slots.empty());
    invalid.world.slots[0].generation = 0;

    EXPECT_EQ(RestoreSave(existingWorld, existingEchoes, invalid), SaveError::InvalidSnapshot);
    EXPECT_EQ(existingWorld.Snapshot(), originalWorld);
    EXPECT_EQ(existingEchoes.Snapshot(), originalEchoes);
}

TEST(SaveRestore, RepeatedRestoreIsIdempotent) {
    const auto data = MakeData();
    World world{2, 2};
    EchoSystem echoes;

    ASSERT_EQ(RestoreSave(world, echoes, data), SaveError::None);
    const auto firstWorld = world.Snapshot();
    const auto firstEchoes = echoes.Snapshot();

    ASSERT_EQ(RestoreSave(world, echoes, data), SaveError::None);
    EXPECT_EQ(world.Snapshot(), firstWorld);
    EXPECT_EQ(echoes.Snapshot(), firstEchoes);
}

} // namespace
} // namespace tle::gameplay
