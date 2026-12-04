#pragma once
#include <cstdint>
#include <string>
#include <string_view>

namespace traceloom::content {
enum class Language : std::uint8_t { Arabic, French, English, Spanish, German, Italian };
[[nodiscard]] std::string_view Translate(std::string_view source,Language language) noexcept;
[[nodiscard]] std::string Localize(std::string_view source,Language language);
[[nodiscard]] constexpr bool IsRightToLeft(Language language) noexcept { return language==Language::Arabic; }
} // namespace traceloom::content
