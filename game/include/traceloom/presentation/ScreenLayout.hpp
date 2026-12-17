#pragma once

#include "traceloom/presentation/GameplayLayout.hpp"
#include "traceloom/presentation/Theme.hpp"

#include <algorithm>
#include <array>
#include <cstddef>

namespace traceloom::presentation {

// Pure, SDL-independent screen layout geometry built on Theme Spacing tokens.
// Drawing and pointer hit-testing must consume the exact same Rect values.

struct VictoryLayout final {
    Rect panel{};
    int titleY{};
    int levelNameY{};
    int chapterY{};
    int statusY{};
    int metricsY{};
    Rect progressBarBg{};
    Rect progressBarFill{};
    int nextLabelY{};
    std::array<Rect, 3> buttons{}; // Next Level, Replay, Level Select
    bool compact{false};
    bool valid{false};
};

[[nodiscard]] inline VictoryLayout ComputeVictoryLayout(
    int viewportWidth,
    int viewportHeight,
    std::size_t completedCount,
    std::size_t totalCount) noexcept {
    VictoryLayout out{};
    if (viewportWidth <= 0 || viewportHeight <= 0) {
        return out;
    }

    const bool compact = viewportHeight < 640;
    out.compact = compact;

    const int panelW = std::min(viewportWidth - 2 * Spacing::kXl, 520);
    const int btnH = compact ? Spacing::kMinHitTarget : 48;
    const int btnGap = compact ? Spacing::kSm : Spacing::kMd;
    const int btnW = std::min(panelW - 2 * Spacing::kXl, 380);
    const int padY = compact ? Spacing::kLg : Spacing::kXxl;

    const int titleStep = compact ? 34 : 46;
    const int nameStep = compact ? 26 : 36;
    const int chapterStep = compact ? 22 : 28;
    const int statusStep = compact ? 20 : 26;
    const int metricsStep = compact ? 20 : 26;
    const int barH = 6;
    const int barGap = compact ? 14 : 20;
    const int nextStep = compact ? 22 : 30;
    const int buttonsH = 3 * btnH + 2 * btnGap;

    const int contentH = padY + titleStep + nameStep + chapterStep + statusStep
        + metricsStep + barH + barGap + nextStep + Spacing::kMd + buttonsH + padY;

    const int panelX = (viewportWidth - panelW) / 2;
    const int panelY = std::max(Spacing::kMd, (viewportHeight - contentH) / 2);
    out.panel = {panelX, panelY, panelW, contentH};

    int y = panelY + padY;
    out.titleY = y;
    y += titleStep;
    out.levelNameY = y;
    y += nameStep;
    out.chapterY = y;
    y += chapterStep;
    out.statusY = y;
    y += statusStep;
    out.metricsY = y;
    y += metricsStep;

    const int barW = std::min(220, btnW);
    const int barX = (viewportWidth - barW) / 2;
    out.progressBarBg = {barX, y, barW, barH};

    const float ratio = totalCount == 0
        ? 0.0F
        : std::clamp(static_cast<float>(completedCount) / static_cast<float>(totalCount), 0.0F, 1.0F);
    out.progressBarFill = {barX, y, static_cast<int>(static_cast<float>(barW) * ratio), barH};
    y += barH + barGap;

    out.nextLabelY = y;
    y += nextStep + Spacing::kMd;

    const int btnX = (viewportWidth - btnW) / 2;
    for (std::size_t i = 0; i < out.buttons.size(); ++i) {
        out.buttons[i] = {btnX, y + static_cast<int>(i) * (btnH + btnGap), btnW, btnH};
    }

    out.valid = true;
    return out;
}

struct PauseLayout final {
    Rect panel{};
    int titleY{};
    int subtitleY{};
    std::array<Rect, 6> buttons{}; // Resume, Save, Load, Restart, Options, Main Menu
    bool valid{false};
};

[[nodiscard]] inline PauseLayout ComputePauseLayout(
    int viewportWidth,
    int viewportHeight,
    int buttonCount = 6) noexcept {
    PauseLayout out{};
    if (viewportWidth <= 0 || viewportHeight <= 0 || buttonCount <= 0) {
        return out;
    }

    const int clampedCount = std::clamp(buttonCount, 1, static_cast<int>(out.buttons.size()));
    const bool compact = viewportHeight < 640;
    const int panelW = std::min(viewportWidth - 2 * Spacing::kXl, 440);
    const int btnH = compact ? Spacing::kMinHitTarget : 46;
    const int btnGap = compact ? Spacing::kSm : Spacing::kMd;
    const int padY = compact ? Spacing::kLg : Spacing::kXxl;
    const int headerH = compact ? 64 : 84;
    const int totalH = padY + headerH + clampedCount * btnH + (clampedCount - 1) * btnGap + padY;

    const int panelX = (viewportWidth - panelW) / 2;
    const int panelY = std::max(Spacing::kMd, (viewportHeight - totalH) / 2);
    out.panel = {panelX, panelY, panelW, totalH};
    out.titleY = panelY + padY;
    out.subtitleY = out.titleY + (compact ? 30 : 38);

    const int btnW = panelW - 2 * Spacing::kXl;
    const int btnX = panelX + Spacing::kXl;
    const int buttonsTop = panelY + padY + headerH;
    for (int i = 0; i < clampedCount; ++i) {
        out.buttons[static_cast<std::size_t>(i)] = {
            btnX,
            buttonsTop + i * (btnH + btnGap),
            btnW,
            btnH
        };
    }

    out.valid = true;
    return out;
}

} // namespace traceloom::presentation
