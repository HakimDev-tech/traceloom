#include "tle/core/AtomicFile.hpp"

#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace tle::core {
namespace {
std::vector<std::uint8_t> Read(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>{file}, std::istreambuf_iterator<char>{}};
}

TEST(AtomicFile, ReplacesExistingFileWithCompleteNewContents) {
    const auto path = std::filesystem::temp_directory_path() / "traceloom_atomic_file_test.bin";
    const std::vector<std::uint8_t> first{1, 2, 3, 4};
    const std::vector<std::uint8_t> second{9, 8, 7, 6, 5};
    ASSERT_EQ(AtomicWriteFile(path, first), AtomicFileError::None);
    ASSERT_EQ(AtomicWriteFile(path, second), AtomicFileError::None);
    EXPECT_EQ(Read(path), second);
    std::error_code ec;
    std::filesystem::remove(path, ec);
}

TEST(AtomicFile, FailedReplacementPreservesTargetAndCleansTemporaryFiles) {
    const auto path = std::filesystem::temp_directory_path() / "traceloom_atomic_target_directory";
    std::error_code ec;
    std::filesystem::remove_all(path, ec);
    ASSERT_TRUE(std::filesystem::create_directory(path));
    const auto sentinel = path / "sentinel.txt";
    { std::ofstream file(sentinel); file << "preserve"; }
    const std::vector<std::uint8_t> data{1, 2, 3};
    EXPECT_NE(AtomicWriteFile(path, data), AtomicFileError::None);
    EXPECT_TRUE(std::filesystem::is_directory(path));
    const auto sentinelBytes = Read(sentinel);
    EXPECT_EQ(std::string(sentinelBytes.begin(), sentinelBytes.end()), "preserve");
    for (const auto& entry : std::filesystem::directory_iterator(path.parent_path()))
        EXPECT_FALSE(entry.path().filename().string().starts_with(path.filename().string() + ".tmp-"));
    std::filesystem::remove_all(path, ec);
}

TEST(AtomicFile, InvalidPathIsRejected) {
    EXPECT_EQ(AtomicWriteFile({}, {}), AtomicFileError::InvalidPath);
}
} // namespace
} // namespace tle::core
