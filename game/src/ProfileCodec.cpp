#include "traceloom/ProfileCodec.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace traceloom::content::profile {
namespace {
constexpr std::array<std::uint8_t,4> kMagic{'T','L','P','R'};
constexpr std::uint8_t kVersion2=2;
constexpr std::size_t kV1Size=15;
constexpr std::size_t kV2Size=16;

std::uint32_t Crc32(std::span<const std::uint8_t> bytes) noexcept {
    std::uint32_t crc=0xffffffffU;
    for(const auto byte:bytes) {
        crc^=byte;
        for(unsigned bit=0;bit<8;++bit)
            crc=(crc>>1U)^(0xedb88320U&(0U-(crc&1U)));
    }
    return ~crc;
}
void Put32(std::vector<std::uint8_t>& out,std::uint32_t value) {
    for(unsigned i=0;i<4;++i)out.push_back(static_cast<std::uint8_t>(value>>(8U*i)));
}
std::uint32_t Get32(std::span<const std::uint8_t> bytes,std::size_t pos) noexcept {
    return static_cast<std::uint32_t>(bytes[pos])|
        (static_cast<std::uint32_t>(bytes[pos+1])<<8U)|
        (static_cast<std::uint32_t>(bytes[pos+2])<<16U)|
        (static_cast<std::uint32_t>(bytes[pos+3])<<24U);
}
bool Valid(const Profile& p,std::uint8_t maxUnlocked,std::uint8_t maxLast) noexcept {
    return p.unlocked>=1&&p.unlocked<=maxUnlocked&&p.lastLevel<=maxLast&&
        p.volume<=100&&p.lastLevel<p.unlocked;
}
} // namespace

CodecError Encode(const Profile& profile,std::vector<std::uint8_t>& output) {
    if(!Valid(profile,16,15))return CodecError::InvalidProfile;
    std::vector<std::uint8_t> bytes;
    bytes.reserve(kV2Size);
    bytes.insert(bytes.end(),kMagic.begin(),kMagic.end());
    bytes.push_back(kVersion2);
    bytes.push_back(profile.unlocked);
    bytes.push_back(profile.lastLevel);
    bytes.push_back(static_cast<std::uint8_t>(profile.completedMask&0xffU));
    bytes.push_back(static_cast<std::uint8_t>(profile.completedMask>>8U));
    bytes.push_back(profile.volume);
    bytes.push_back(static_cast<std::uint8_t>(profile.fullscreen));
    bytes.push_back(static_cast<std::uint8_t>(profile.highContrast));
    Put32(bytes,Crc32(bytes));
    output.swap(bytes);
    return CodecError::None;
}

CodecError Decode(std::span<const std::uint8_t> bytes,Profile& output) {
    if(bytes.size()!=kV1Size&&bytes.size()!=kV2Size)return CodecError::Truncated;
    if(!std::equal(kMagic.begin(),kMagic.end(),bytes.begin()))return CodecError::InvalidFile;
    const auto version=bytes[4];
    if(version==1) {
        if(bytes.size()!=kV1Size)return CodecError::InvalidFile;
        if(Get32(bytes,11)!=Crc32(bytes.first(11)))return CodecError::IntegrityFailure;
        Profile candidate{};
        candidate.unlocked=bytes[5];
        candidate.lastLevel=bytes[6];
        candidate.completedMask=bytes[7];
        candidate.volume=bytes[8];
        if(bytes[9]>1||bytes[10]>1)return CodecError::InvalidFile;
        candidate.fullscreen=bytes[9]!=0;
        candidate.highContrast=bytes[10]!=0;
        if(!Valid(candidate,8,7))return CodecError::InvalidProfile;
        output=candidate;
        return CodecError::None;
    }
    if(version!=kVersion2)return CodecError::UnsupportedVersion;
    if(bytes.size()!=kV2Size)return CodecError::InvalidFile;
    if(Get32(bytes,12)!=Crc32(bytes.first(12)))return CodecError::IntegrityFailure;
    Profile candidate{};
    candidate.unlocked=bytes[5];
    candidate.lastLevel=bytes[6];
    candidate.completedMask=static_cast<std::uint16_t>(bytes[7]|(static_cast<std::uint16_t>(bytes[8])<<8U));
    candidate.volume=bytes[9];
    if(bytes[10]>1||bytes[11]>1)return CodecError::InvalidFile;
    candidate.fullscreen=bytes[10]!=0;
    candidate.highContrast=bytes[11]!=0;
    if(!Valid(candidate,16,15))return CodecError::InvalidProfile;
    output=candidate;
    return CodecError::None;
}
} // namespace traceloom::content::profile
