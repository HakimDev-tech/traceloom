#pragma once

#include <cstdint>

namespace traceloom::presentation {

struct ColorToken final {
    std::uint8_t r{};
    std::uint8_t g{};
    std::uint8_t b{};
    std::uint8_t a{255};
};

// ARCHITECTURAL MEMORY — visual identity tokens.
// Brutalist graphite archive, pale ceramic, weathered metal, restrained copper
// for the live operator, pale spectral teal for Echoes. No neon/glassmorphism.
struct Palette final {
    // World materials
    ColorToken voidBg{11, 16, 21, 255};          // #0B1015
    ColorToken structure{23, 33, 42, 255};       // #17212A walls & slabs
    ColorToken structureEdge{40, 52, 62, 255};   // #28343E beveled rim
    ColorToken floorPrimary{39, 51, 58, 255};    // #27333A matte graphite tile
    ColorToken floorAlt{48, 61, 67, 255};        // #303D43 alternating stone
    ColorToken ceramicInset{214, 209, 196, 255}; // #D6D1C4 recessed trim
    ColorToken smokedGlass{21, 30, 37, 224};     // #151E25 translucent panel

    // Semantic actors & mechanisms (always paired with distinct silhouettes)
    ColorToken present{211, 154, 87, 255};       // #D39A57 copper / live operator
    ColorToken echo{139, 203, 208, 255};         // #8BCBD0 pale temporal teal
    ColorToken echoInner{192, 232, 234, 255};    // #C0E8EA core silhouette
    ColorToken active{184, 201, 164, 255};       // #B8C9A4 sage active signal
    ColorToken blocked{200, 121, 104, 255};      // #C87968 terracotta error

    // UI surfaces & typography
    ColorToken surface{21, 30, 37, 245};         // #151E25 instrument panel
    ColorToken surfaceRaised{29, 41, 49, 255};   // #1D2931 hovered/selected row
    ColorToken border{64, 78, 88, 255};          // #404E58 hairline rule
    ColorToken textPrimary{232, 228, 217, 255};  // #E8E4D9 warm ivory
    ColorToken textMuted{164, 176, 178, 255};    // #A4B0B2 secondary label
    ColorToken textDisabled{102, 114, 118, 255}; // #667276 locked/inactive
};

// Reusable spacing scale (logical pixels, 4 px base unit).
struct Spacing final {
    static constexpr int kXs = 4;
    static constexpr int kSm = 8;
    static constexpr int kMd = 12;
    static constexpr int kLg = 16;
    static constexpr int kXl = 24;
    static constexpr int kXxl = 32;
    static constexpr int kSection = 48;
    static constexpr int kMinHitTarget = 44; // accessibility floor
};

struct Typography final {
    static constexpr int kDisplayPx = 40;
    static constexpr int kTitlePx = 28;
    static constexpr int kHeadingPx = 20;
    static constexpr int kBodyPx = 15;
    static constexpr int kLabelPx = 13;
    static constexpr int kCaptionPx = 12;
    static constexpr float kLineHeightBody = 1.4F;
    static constexpr float kLineHeightHeading = 1.2F;
};

struct MotionTokens final {
    static constexpr float kHoverSeconds = 0.12F;
    static constexpr float kScreenFadeSeconds = 0.18F;
    static constexpr float kActorStepSeconds = 0.14F;
    static constexpr float kDoorSlideSeconds = 0.22F;
    static constexpr float kPlatePressSeconds = 0.10F;
    static constexpr float kEchoPulseHz = 0.65F;
};

[[nodiscard]] constexpr Palette DefaultPalette() noexcept {
    return Palette{};
}

[[nodiscard]] constexpr Palette HighContrastPalette() noexcept {
    Palette p{};
    p.voidBg = {6, 8, 10, 255};
    p.structure = {18, 24, 30, 255};
    p.floorPrimary = {32, 40, 46, 255};
    p.floorAlt = {44, 54, 60, 255};
    p.surface = {10, 14, 18, 255};
    p.border = {196, 206, 210, 255};
    p.textPrimary = {255, 252, 244, 255};
    p.textMuted = {214, 222, 224, 255};
    p.present = {255, 190, 92, 255};
    p.echo = {132, 232, 242, 255};
    p.active = {188, 240, 156, 255};
    p.blocked = {245, 128, 106, 255};
    return p;
}

} // namespace traceloom::presentation
