#include "traceloom/ProfileCodec.hpp"

#include <gtest/gtest.h>

#include <cstdint>
#include <span>
#include <vector>

namespace {
using traceloom::content::profile::CodecError;
using traceloom::content::profile::Decode;
using traceloom::content::profile::Encode;
using traceloom::content::profile::Profile;

std::uint32_t TestCrc32(std::span<const std::uint8_t> bytes) {
    std::uint32_t crc=0xffffffffU;
    for(const auto byte:bytes) {
        crc^=byte;
        for(unsigned bit=0;bit<8;++bit)
            crc=(crc>>1U)^(0xedb88320U&(0U-(crc&1U)));
    }
    return ~crc;
}
void AppendCrc(std::vector<std::uint8_t>& bytes) {
    const auto crc=TestCrc32(bytes);
    for(unsigned i=0;i<4;++i)bytes.push_back(static_cast<std::uint8_t>(crc>>(8U*i)));
}
std::vector<std::uint8_t> LegacyV1Fixture() {
    std::vector<std::uint8_t> bytes{'T','L','P','R',1,6,4,0x2d,73,1,0};
    AppendCrc(bytes);return bytes;
}
std::vector<std::uint8_t> LegacyV2Fixture() {
    std::vector<std::uint8_t> bytes{'T','L','P','R',2,6,4,0x2d,0x00,73,1,0};
    AppendCrc(bytes);return bytes;
}
Profile ExpectedLegacy() {
    Profile p{};
    p.unlocked=6;p.lastLevel=4;p.completedMask=0x2d;p.volume=73;
    p.fullscreen=true;p.highContrast=false;
    return p;
}
} // namespace

TEST(ProfileCodec, V3RoundTripPreservesAllFieldsAnd16BitCompletionMask) {
    Profile expected{};
    expected.unlocked=16;expected.lastLevel=15;expected.completedMask=0xa51f;
    expected.volume=0;expected.sfxVolume=67;expected.language=0;expected.displayMode=2;
    expected.resolutionWidth=1920;expected.resolutionHeight=1080;
    expected.fullscreen=true;expected.highContrast=true;expected.reducedMotion=true;
    std::vector<std::uint8_t> bytes;
    ASSERT_EQ(Encode(expected,bytes),CodecError::None);
    ASSERT_EQ(bytes.size(),23U);
    EXPECT_EQ(bytes[4],3U);
    Profile actual{};
    ASSERT_EQ(Decode(bytes,actual),CodecError::None);
    EXPECT_EQ(actual.unlocked,expected.unlocked);
    EXPECT_EQ(actual.lastLevel,expected.lastLevel);
    EXPECT_EQ(actual.completedMask,expected.completedMask);
    EXPECT_EQ(actual.volume,expected.volume);
    EXPECT_EQ(actual.sfxVolume,expected.sfxVolume);
    EXPECT_EQ(actual.language,expected.language);
    EXPECT_EQ(actual.displayMode,expected.displayMode);
    EXPECT_EQ(actual.resolutionWidth,expected.resolutionWidth);
    EXPECT_EQ(actual.resolutionHeight,expected.resolutionHeight);
    EXPECT_EQ(actual.fullscreen,expected.fullscreen);
    EXPECT_EQ(actual.highContrast,expected.highContrast);
    EXPECT_EQ(actual.reducedMotion,expected.reducedMotion);
}

TEST(ProfileCodec, LegacyV1DecodesAndCanBeReencodedAsV3) {
    const auto fixture=LegacyV1Fixture();
    Profile migrated{};
    ASSERT_EQ(Decode(fixture,migrated),CodecError::None);
    EXPECT_EQ(migrated.unlocked,ExpectedLegacy().unlocked);
    EXPECT_EQ(migrated.lastLevel,ExpectedLegacy().lastLevel);
    EXPECT_EQ(migrated.completedMask,ExpectedLegacy().completedMask);
    EXPECT_EQ(migrated.volume,ExpectedLegacy().volume);
    EXPECT_EQ(migrated.fullscreen,ExpectedLegacy().fullscreen);
    EXPECT_EQ(migrated.highContrast,ExpectedLegacy().highContrast);
    std::vector<std::uint8_t> upgraded;
    ASSERT_EQ(Encode(migrated,upgraded),CodecError::None);
    EXPECT_EQ(upgraded[4],3U);
    EXPECT_EQ(upgraded.size(),23U);
}

TEST(ProfileCodec, LegacyV2DecodesAndMigratesToV3) {
    const auto fixture=LegacyV2Fixture();Profile migrated{};
    ASSERT_EQ(Decode(fixture,migrated),CodecError::None);
    EXPECT_EQ(migrated.unlocked,6U);EXPECT_EQ(migrated.lastLevel,4U);
    EXPECT_EQ(migrated.completedMask,0x2dU);EXPECT_EQ(migrated.volume,73U);
    EXPECT_EQ(migrated.displayMode,2U);EXPECT_TRUE(migrated.fullscreen);
    std::vector<std::uint8_t> upgraded;ASSERT_EQ(Encode(migrated,upgraded),CodecError::None);
    EXPECT_EQ(upgraded[4],3U);EXPECT_EQ(upgraded.size(),23U);
}

TEST(ProfileCodec, RejectsBadChecksumWithoutChangingOutput) {
    auto bytes=LegacyV1Fixture();
    bytes[7]^=0x80U;
    Profile unchanged{};
    unchanged.unlocked=3;unchanged.completedMask=0x1234;
    EXPECT_EQ(Decode(bytes,unchanged),CodecError::IntegrityFailure);
    EXPECT_EQ(unchanged.unlocked,3U);
    EXPECT_EQ(unchanged.completedMask,0x1234U);
}

TEST(ProfileCodec, RejectsTruncatedAndUnexpectedLengths) {
    const std::vector<std::uint8_t> shortBytes{'T','L','P','R',2};
    Profile decoded{};
    EXPECT_EQ(Decode(shortBytes,decoded),CodecError::Truncated);
    auto v1=LegacyV1Fixture();v1.push_back(0);
    EXPECT_EQ(Decode(v1,decoded),CodecError::InvalidFile);
}

TEST(ProfileCodec, RejectsInvalidV1AndV2Bounds) {
    Profile decoded{};
    auto legacy=LegacyV1Fixture();
    legacy[5]=9;legacy.resize(11);AppendCrc(legacy);
    EXPECT_EQ(Decode(legacy,decoded),CodecError::InvalidProfile);

    auto v2=LegacyV2Fixture();v2.resize(12);v2[5]=0;AppendCrc(v2);
    EXPECT_EQ(Decode(v2,decoded),CodecError::InvalidProfile);

    Profile invalid{};invalid.unlocked=0;
    std::vector<std::uint8_t> out{0xaa,0xbb};
    EXPECT_EQ(Encode(invalid,out),CodecError::InvalidProfile);
    EXPECT_EQ(out,(std::vector<std::uint8_t>{0xaa,0xbb}));
}

TEST(ProfileCodec, RejectsInvalidBooleanAndUnknownVersion) {
    Profile decoded{};
    auto legacy=LegacyV1Fixture();legacy[9]=2;legacy.resize(11);AppendCrc(legacy);
    EXPECT_EQ(Decode(legacy,decoded),CodecError::InvalidFile);
    auto v2=std::vector<std::uint8_t>{'T','L','P','R',9,1,0,0,0,55,0,0};
    AppendCrc(v2);
    EXPECT_EQ(Decode(v2,decoded),CodecError::UnsupportedVersion);
}

TEST(ProfileCodec, RejectsInvalidV3SettingsWithoutMutatingOutput) {
    Profile invalid{};std::vector<std::uint8_t> bytes{0xaa,0xbb};
    invalid.language=6;EXPECT_EQ(Encode(invalid,bytes),CodecError::InvalidProfile);
    EXPECT_EQ(bytes,(std::vector<std::uint8_t>{0xaa,0xbb}));
    invalid=Profile{};invalid.displayMode=3;
    EXPECT_EQ(Encode(invalid,bytes),CodecError::InvalidProfile);
    invalid=Profile{};invalid.resolutionWidth=0;invalid.resolutionHeight=720;
    EXPECT_EQ(Encode(invalid,bytes),CodecError::InvalidProfile);
}

TEST(ProfileCodec, V3ChecksumFailureLeavesOutputUntouched) {
    Profile valid{};
    valid.unlocked=4;valid.lastLevel=3;valid.completedMask=0x8001;
    std::vector<std::uint8_t> bytes;
    ASSERT_EQ(Encode(valid,bytes),CodecError::None);
    bytes[8]^=0x01U;
    Profile output{};
    output.volume=17;output.completedMask=0x4567;
    EXPECT_EQ(Decode(bytes,output),CodecError::IntegrityFailure);
    EXPECT_EQ(output.volume,17U);
    EXPECT_EQ(output.completedMask,0x4567U);
}
