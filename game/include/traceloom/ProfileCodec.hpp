#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace traceloom::content::profile {

struct Profile final {
    std::uint8_t unlocked{1};
    std::uint8_t lastLevel{0};
    std::uint16_t completedMask{0};
    std::uint8_t volume{55};
    bool fullscreen{false};
    bool highContrast{false};
};

enum class CodecError : std::uint8_t {
    None,
    InvalidProfile,
    InvalidFile,
    UnsupportedVersion,
    Truncated,
    IntegrityFailure,
};

[[nodiscard]] CodecError Encode(const Profile& profile, std::vector<std::uint8_t>& output) noexcept;
[[nodiscard]] CodecError Decode(std::span<const std::uint8_t> bytes, Profile& output) noexcept;

} // namespace traceloom::content::profile
