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
    std::uint8_t sfxVolume{80};
    std::uint8_t language{2}; // Arabic, French, English, Spanish, German, Italian.
    std::uint8_t displayMode{0}; // Windowed, borderless, exclusive fullscreen.
    std::uint16_t resolutionWidth{1200};
    std::uint16_t resolutionHeight{780};
    bool fullscreen{false}; // Kept as a migration mirror for v1/v2 profiles.
    bool highContrast{false};
    bool reducedMotion{false};
};

enum class CodecError : std::uint8_t {
    None,
    InvalidProfile,
    InvalidFile,
    UnsupportedVersion,
    Truncated,
    IntegrityFailure,
};

[[nodiscard]] CodecError Encode(const Profile& profile, std::vector<std::uint8_t>& output);
[[nodiscard]] CodecError Decode(std::span<const std::uint8_t> bytes, Profile& output);

} // namespace traceloom::content::profile
