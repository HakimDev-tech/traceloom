#include "traceloom/presentation/GameplayLayout.hpp"

#include <algorithm>

namespace traceloom::presentation {
namespace {
constexpr int kHorizontalMargin = 12;
constexpr int kTopBarHeight = 56;
constexpr int kObjectiveTop = 62;
constexpr int kObjectiveHeight = 82;
constexpr int kBoardGap = 8;
constexpr int kBottomMargin = 16;
constexpr int kTouchMinimumReserve = 220;
constexpr int kMaximumCellSize = 42;
constexpr int kMinimumUsefulCellSize = 12;
constexpr int kBoardFramePadding = 12;
} // namespace

GameplayLayout ComputeGameplayLayout(
    int viewportWidth,
    int viewportHeight,
    int gridWidth,
    int gridHeight,
    bool touchControls) noexcept {
    GameplayLayout result{};
    if (viewportWidth <= 0 || viewportHeight <= 0 || gridWidth <= 0 || gridHeight <= 0) {
        return result;
    }

    result.topBar = {0, 0, viewportWidth, kTopBarHeight};
    result.objectivePanel = {
        kHorizontalMargin,
        kObjectiveTop,
        std::max(0, viewportWidth - 2 * kHorizontalMargin),
        kObjectiveHeight
    };

    // Touch controls reserve a proportional lower zone, with a minimum target
    // area. Desktop keeps nearly the full height for the world.
    const int proportionalTouchReserve =
        (viewportHeight / 100) * 41 + ((viewportHeight % 100) * 41 + 99) / 100 + 28;
    result.bottomReserved = touchControls
        ? std::max(kTouchMinimumReserve, proportionalTouchReserve)
        : 20;

    // Keep the complete board frame below the objective HUD; the frame itself
    // extends by kBoardFramePadding above and below the tile area.
    const int boardTop = kObjectiveTop + kObjectiveHeight + kBoardGap + kBoardFramePadding;
    const int availableWidth = viewportWidth - 2 * kHorizontalMargin;
    const int availableHeight = viewportHeight - boardTop - result.bottomReserved - kBottomMargin;
    if (availableWidth <= 0 || availableHeight <= 0) {
        return result;
    }

    const int fitByWidth = availableWidth / gridWidth;
    const int fitByHeight = availableHeight / gridHeight;
    const int cell = std::min({fitByWidth, fitByHeight, kMaximumCellSize});
    if (cell < kMinimumUsefulCellSize) {
        return result;
    }

    result.cellSize = cell;
    const int boardWidth = cell * gridWidth;
    const int boardHeight = cell * gridHeight;
    const int boardX = (viewportWidth - boardWidth) / 2;
    const int boardY = boardTop + std::max(0, (availableHeight - boardHeight) / 2);
    result.board = {boardX, boardY, boardWidth, boardHeight};
    result.boardFrame = {
        boardX - kBoardFramePadding,
        boardY - kBoardFramePadding,
        boardWidth + 2 * kBoardFramePadding,
        boardHeight + 2 * kBoardFramePadding
    };
    result.valid = true;
    return result;
}

} // namespace traceloom::presentation
