#include "tle/core/AtomicFile.hpp"

#include <gtest/gtest.h>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <sys/stat.h>
#endif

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

TEST(AtomicFile, FailedWritePreservesExistingFile) {
    const auto directory = std::filesystem::temp_directory_path() / "traceloom_atomic_preserve_directory";
    std::error_code setup;
    std::filesystem::remove_all(directory, setup);
    ASSERT_TRUE(std::filesystem::create_directory(directory));
    const auto path = directory / "existing.bin";
    const std::vector<std::uint8_t> original{2, 4, 6, 8};
    const std::vector<std::uint8_t> replacement{1, 3, 5, 7};
    ASSERT_EQ(AtomicWriteFile(path, original), AtomicFileError::None);
#ifdef _WIN32
    HANDLE lock = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    ASSERT_NE(lock, INVALID_HANDLE_VALUE);
    EXPECT_EQ(AtomicWriteFile(path, replacement), AtomicFileError::Replace);
    (void)CloseHandle(lock);
    EXPECT_EQ(Read(path), original);
#else
    const auto originalPermissions = std::filesystem::status(directory).permissions();
    std::error_code ec;
    std::filesystem::permissions(directory, std::filesystem::perms::owner_read |
        std::filesystem::perms::owner_exec, std::filesystem::perm_options::replace, ec);
    if (ec) {
        std::filesystem::remove_all(directory, ec);
        GTEST_SKIP() << "Cannot restrict test directory permissions in this environment";
    }
    const auto probePath = directory / "permission_probe.tmp";
    {
        std::ofstream probe(probePath);
        if (probe) {
            probe.close();
            std::filesystem::permissions(directory, originalPermissions,
                std::filesystem::perm_options::replace, ec);
            ASSERT_FALSE(ec);
            std::filesystem::remove(probePath, ec);
            std::filesystem::remove_all(directory, ec);
            GTEST_SKIP() << "Filesystem does not enforce directory write permissions";
        }
    }
    const auto result = AtomicWriteFile(path, replacement);
    std::filesystem::permissions(directory, originalPermissions, std::filesystem::perm_options::replace, ec);
    ASSERT_FALSE(ec);
    EXPECT_NE(result, AtomicFileError::None);
    EXPECT_EQ(Read(path), original);
#endif
    std::error_code cleanup;
    std::filesystem::remove_all(directory, cleanup);
}
TEST(AtomicFile, InvalidPathIsRejected){
    EXPECT_EQ(AtomicWriteFile({}, {}), AtomicFileError::InvalidPath);
}
} // namespace
} // namespace tle::core
