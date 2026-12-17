#pragma once

#include "tle/gameplay/Save.hpp"
#include "tle/gameplay/GameplayTapeCodec.hpp"

#include <filesystem>
#include <span>
#include <string>
#include <vector>

namespace tle::gameplay {

struct TypedSaveData final {
    std::string levelId{};
    std::uint64_t levelFingerprint{0};
    WorldSnapshot world{};
    std::vector<TypedEchoSnapshot> echoes{};
    [[nodiscard]] bool operator==(const TypedSaveData&) const noexcept = default;
};

[[nodiscard]] SaveError ValidateTypedSave(const TypedSaveData&);
[[nodiscard]] SaveError SerializeTypedSave(const TypedSaveData&, std::vector<std::uint8_t>&);
[[nodiscard]] SaveError DeserializeTypedSave(std::span<const std::uint8_t>, TypedSaveData&);
[[nodiscard]] SaveError RestoreTypedSave(World&, TypedEchoSystem&, const TypedSaveData&);
[[nodiscard]] SaveError SaveTypedFile(const TypedSaveData&, const std::filesystem::path&);
[[nodiscard]] SaveError LoadTypedFile(const std::filesystem::path&, TypedSaveData&);

} // namespace tle::gameplay
