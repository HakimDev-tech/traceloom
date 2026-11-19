#pragma once

#include <cstdint>
#include <filesystem>
#include <span>

namespace tle::core {

enum class AtomicFileError : std::uint8_t {
    None,
    InvalidPath,
    TemporaryFile,
    Write,
    Flush,
    Replace
};

// Writes into a unique temporary file in the target directory, then atomically
// replaces the target. Any failure before replacement leaves the target intact.
// The rename is the commit point; directory-entry durability is best-effort.
[[nodiscard]] AtomicFileError AtomicWriteFile(
    const std::filesystem::path& target,
    std::span<const std::uint8_t> bytes);

} // namespace tle::core
