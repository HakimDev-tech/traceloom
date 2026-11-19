#include "tle/core/AtomicFile.hpp"

#include <atomic>
#include <cstdio>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace tle::core {
namespace {
std::atomic<std::uint64_t> gTemporarySequence{0};

#ifdef _WIN32
void RemoveTemporary(const std::filesystem::path& path) noexcept {
    (void)DeleteFileW(path.c_str());
}
#else
void RemoveTemporary(const std::filesystem::path& path) noexcept {
    (void)::unlink(path.c_str());
}
#endif
}

AtomicFileError AtomicWriteFile(const std::filesystem::path& target,
                                std::span<const std::uint8_t> bytes) {
    if (target.empty()) return AtomicFileError::InvalidPath;

#ifdef _WIN32
    std::filesystem::path temporary;
    HANDLE file = INVALID_HANDLE_VALUE;
    for (unsigned attempt = 0; attempt < 64; ++attempt) {
        temporary = target;
        temporary += L".tmp-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
                     std::to_wstring(gTemporarySequence.fetch_add(1, std::memory_order_relaxed));
        file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file != INVALID_HANDLE_VALUE) break;
        const DWORD error = GetLastError();
        if (error != ERROR_FILE_EXISTS && error != ERROR_ALREADY_EXISTS)
            return AtomicFileError::TemporaryFile;
    }
    if (file == INVALID_HANDLE_VALUE) return AtomicFileError::TemporaryFile;

    std::size_t offset = 0;
    while (offset < bytes.size()) {
        const auto remaining = bytes.size() - offset;
        const DWORD chunk = static_cast<DWORD>(remaining > MAXDWORD ? MAXDWORD : remaining);
        DWORD written = 0;
        if (!WriteFile(file, bytes.data() + offset, chunk, &written, nullptr) || written == 0) {
            (void)CloseHandle(file);
            RemoveTemporary(temporary);
            return AtomicFileError::Write;
        }
        offset += written;
    }
    if (!FlushFileBuffers(file)) {
        (void)CloseHandle(file);
        RemoveTemporary(temporary);
        return AtomicFileError::Flush;
    }
    if (!CloseHandle(file)) {
        RemoveTemporary(temporary);
        return AtomicFileError::Flush;
    }
    if (!MoveFileExW(temporary.c_str(), target.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        RemoveTemporary(temporary);
        return AtomicFileError::Replace;
    }
    return AtomicFileError::None;
#else
    std::filesystem::path temporary;
    const auto suffix = ".tmp-" + std::to_string(static_cast<unsigned long long>(::getpid())) + "-";
    int fd = -1;
    for (unsigned attempt = 0; attempt < 64; ++attempt) {
        temporary = target;
        temporary += suffix + std::to_string(gTemporarySequence.fetch_add(1, std::memory_order_relaxed));
        fd = ::open(temporary.c_str(), O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        if (fd >= 0) break;
        if (errno != EEXIST) return AtomicFileError::TemporaryFile;
    }
    if (fd < 0) return AtomicFileError::TemporaryFile;

    std::size_t offset = 0;
    while (offset < bytes.size()) {
        const auto written = ::write(fd, bytes.data() + offset, bytes.size() - offset);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) {
            (void)::close(fd);
            RemoveTemporary(temporary);
            return AtomicFileError::Write;
        }
        offset += static_cast<std::size_t>(written);
    }
    int syncResult;
    do { syncResult = ::fsync(fd); } while (syncResult != 0 && errno == EINTR);
    if (syncResult != 0) {
        (void)::close(fd);
        RemoveTemporary(temporary);
        return AtomicFileError::Flush;
    }
    if (::close(fd) != 0) {
        RemoveTemporary(temporary);
        return AtomicFileError::Flush;
    }
    if (std::rename(temporary.c_str(), target.c_str()) != 0) {
        RemoveTemporary(temporary);
        return AtomicFileError::Replace;
    }

    // Rename is committed. Directory fsync improves durability but cannot undo
    // replacement, so it is best-effort and does not turn success into failure.
    const auto parent = target.has_parent_path() ? target.parent_path() : std::filesystem::path{"."};
#ifdef O_DIRECTORY
    const int directory = ::open(parent.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
#else
    const int directory = ::open(parent.c_str(), O_RDONLY | O_CLOEXEC);
#endif
    if (directory >= 0) {
        (void)::fsync(directory);
        (void)::close(directory);
    }
    return AtomicFileError::None;
#endif
}

} // namespace tle::core
