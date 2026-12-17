#pragma once
#include "tle/gameplay/World.hpp"
#include <optional>
#include <string>
#include <vector>
namespace tle::gameplay {
inline constexpr std::size_t kMaxLevelPlacements=2048;
struct LevelPlacement final { EntityDescriptor entity{}; std::optional<std::size_t> linkedPlacement{}; };
struct LevelData final { std::uint32_t id{0}; std::string name{}; std::uint32_t width{0},height{0}; std::vector<Cell> walls{}; std::vector<LevelPlacement> placements{}; };
enum class LevelError : std::uint8_t { None, InvalidMetadata, ResourceLimit, InvalidWall, InvalidPlacement, InvalidLink, WorldCreation };
struct LevelResult final { LevelError error{LevelError::None}; World world{}; [[nodiscard]] bool Succeeded() const noexcept{return error==LevelError::None;} };
[[nodiscard]] LevelError ValidateLevel(const LevelData&) noexcept;
[[nodiscard]] std::uint64_t ComputeLevelFingerprint(const LevelData&) noexcept;
[[nodiscard]] LevelResult InitializeLevel(const LevelData&);
}
