#pragma once
#include "tle/gameplay/Echo.hpp"
#include <filesystem>
#include <span>
#include <vector>
namespace tle::gameplay {
inline constexpr std::size_t kMaxSaveSize=32U*1024U*1024U;
enum class SaveError : std::uint8_t { None, InvalidSnapshot, UnsupportedVersion, Truncated, InvalidFile, IntegrityFailure, ResourceLimit, SerializationFailure, FileIo };
struct SaveData final { WorldSnapshot world{}; std::vector<EchoSnapshot> echoes{}; [[nodiscard]] bool operator==(const SaveData&) const noexcept=default; };
[[nodiscard]] SaveError ValidateSave(const SaveData&) noexcept;
[[nodiscard]] SaveError SerializeSave(const SaveData&,std::vector<std::uint8_t>&);
[[nodiscard]] SaveError DeserializeSave(std::span<const std::uint8_t>,SaveData&);
[[nodiscard]] SaveError SaveFile(const SaveData&,const std::filesystem::path&);
[[nodiscard]] SaveError LoadFile(const std::filesystem::path&,SaveData&);
[[nodiscard]] SaveError RestoreSave(World&,EchoSystem&,const SaveData&);
}
