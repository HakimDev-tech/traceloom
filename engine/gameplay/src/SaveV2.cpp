#include "tle/gameplay/SaveV2.hpp"
#include "tle/core/AtomicFile.hpp"

#include <algorithm>
#include <bit>
#include <fstream>
#include <limits>
#include <iterator>
#include <utility>

namespace tle::gameplay {
namespace {
constexpr std::uint8_t kMagic[] = {'T', 'L', 'E', 'S'};
constexpr std::uint16_t kVersion = 2;
constexpr std::size_t kFooterSize = 4;

void Put(std::vector<std::uint8_t>& out, std::uint64_t value, unsigned count) {
    for (unsigned i = 0; i < count; ++i)
        out.push_back(static_cast<std::uint8_t>((value >> (i * 8U)) & 0xffU));
}
bool Get(std::span<const std::uint8_t> bytes, std::size_t& pos, unsigned count, std::uint64_t& value) {
    if (pos > bytes.size() || count > bytes.size() - pos) return false;
    value = 0;
    for (unsigned i = 0; i < count; ++i)
        value |= static_cast<std::uint64_t>(bytes[pos++]) << (i * 8U);
    return true;
}
std::uint32_t Crc32(std::span<const std::uint8_t> bytes) {
    std::uint32_t crc = 0xffffffffU;
    for (const auto byte : bytes) {
        crc ^= byte;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1U) ^ (0xedb88320U & (0U - (crc & 1U)));
    }
    return ~crc;
}
void PutCell(std::vector<std::uint8_t>& out, Cell cell) {
    Put(out, std::bit_cast<std::uint32_t>(cell.x), 4);
    Put(out, std::bit_cast<std::uint32_t>(cell.y), 4);
}
bool GetCell(std::span<const std::uint8_t> bytes, std::size_t& pos, Cell& cell) {
    std::uint64_t x{}, y{};
    if (!Get(bytes, pos, 4, x) || !Get(bytes, pos, 4, y)) return false;
    cell = {std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(x)),
            std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(y))};
    return true;
}
void PutId(std::vector<std::uint8_t>& out, EntityId id) {
    Put(out, id.index, 4);
    Put(out, id.generation, 4);
}
bool GetId(std::span<const std::uint8_t> bytes, std::size_t& pos, EntityId& id) {
    std::uint64_t index{}, generation{};
    if (!Get(bytes, pos, 4, index) || !Get(bytes, pos, 4, generation)) return false;
    id = {static_cast<std::uint32_t>(index), static_cast<std::uint32_t>(generation)};
    return true;
}
} // namespace

SaveError ValidateTypedSave(const TypedSaveData& save) {
    if (save.levelId.empty() || save.levelId.size() > 128 || save.levelFingerprint == 0 ||
        save.echoes.size() > kMaxEchoes)
        return SaveError::InvalidSnapshot;

    std::vector<std::uint8_t> worldBytes;
    if (SerializeSave(SaveData{save.world, {}}, worldBytes) != SaveError::None)
        return SaveError::InvalidSnapshot;

    World candidateWorld;
    if (candidateWorld.Restore(save.world) != WorldError::None)
        return SaveError::InvalidSnapshot;

    TypedEchoSystem candidateEchoes;
    if (candidateEchoes.Restore(candidateWorld, save.echoes, save.levelId,
                                save.levelFingerprint) != EchoError::None)
        return SaveError::InvalidSnapshot;
    return SaveError::None;
}

SaveError SerializeTypedSave(const TypedSaveData& save, std::vector<std::uint8_t>& output) {
    if (ValidateTypedSave(save) != SaveError::None) return SaveError::InvalidSnapshot;

    std::vector<std::uint8_t> worldBytes;
    if (SerializeSave(SaveData{save.world, {}}, worldBytes) != SaveError::None)
        return SaveError::SerializationFailure;

    std::vector<std::uint8_t> bytes;
    bytes.insert(bytes.end(), std::begin(kMagic), std::end(kMagic));
    Put(bytes, kVersion, 2);
    Put(bytes, 0, 2);
    Put(bytes, save.levelId.size(), 2);
    Put(bytes, save.echoes.size(), 2);
    Put(bytes, save.levelFingerprint, 8);
    Put(bytes, worldBytes.size(), 4);
    bytes.insert(bytes.end(), save.levelId.begin(), save.levelId.end());
    bytes.insert(bytes.end(), worldBytes.begin(), worldBytes.end());

    for (const auto& echo : save.echoes) {
        std::vector<std::uint8_t> tapeBytes;
        if (SerializeGameplayTape(echo.tape, tapeBytes) != GameplayTapeCodecError::None)
            return SaveError::SerializationFailure;
        if (tapeBytes.size() > std::numeric_limits<std::uint32_t>::max())
            return SaveError::ResourceLimit;
        PutId(bytes, echo.actor);
        PutCell(bytes, echo.spawnCell);
        Put(bytes, echo.cursor, 8);
        Put(bytes, static_cast<std::uint8_t>(echo.state), 1);
        Put(bytes, tapeBytes.size(), 4);
        bytes.insert(bytes.end(), tapeBytes.begin(), tapeBytes.end());
        if (bytes.size() > kMaxSaveSize - kFooterSize) return SaveError::ResourceLimit;
    }

    if (bytes.size() > kMaxSaveSize - kFooterSize) return SaveError::ResourceLimit;
    Put(bytes, Crc32(bytes), 4);
    output = std::move(bytes);
    return SaveError::None;
}

SaveError DeserializeTypedSave(std::span<const std::uint8_t> bytes, TypedSaveData& output) {
    if (bytes.size() > kMaxSaveSize) return SaveError::ResourceLimit;
    constexpr std::size_t minimumHeader = 4 + 2 + 2 + 2 + 2 + 8 + 4;
    if (bytes.size() < minimumHeader + kFooterSize) return SaveError::Truncated;
    if (!std::equal(std::begin(kMagic), std::end(kMagic), bytes.begin()))
        return SaveError::InvalidFile;

    const std::size_t crcPosition = bytes.size() - kFooterSize;
    std::size_t crcPos = crcPosition;
    std::uint64_t storedCrc{};
    if (!Get(bytes, crcPos, 4, storedCrc)) return SaveError::Truncated;
    if (Crc32(bytes.first(crcPosition)) != static_cast<std::uint32_t>(storedCrc))
        return SaveError::IntegrityFailure;

    std::size_t pos = 4;
    std::uint64_t version{}, flags{}, levelLength{}, echoCount{}, fingerprint{}, worldLength{};
    if (!Get(bytes, pos, 2, version) || !Get(bytes, pos, 2, flags) ||
        !Get(bytes, pos, 2, levelLength) || !Get(bytes, pos, 2, echoCount) ||
        !Get(bytes, pos, 8, fingerprint) || !Get(bytes, pos, 4, worldLength))
        return SaveError::Truncated;
    if (version != kVersion) return SaveError::UnsupportedVersion;
    if (flags != 0) return SaveError::InvalidFile;
    if (levelLength == 0 || levelLength > 128 || echoCount > kMaxEchoes)
        return SaveError::ResourceLimit;
    if (pos > crcPosition || levelLength > crcPosition - pos)
        return SaveError::Truncated;

    TypedSaveData candidate{};
    candidate.levelFingerprint = fingerprint;
    candidate.levelId.assign(reinterpret_cast<const char*>(bytes.data() + pos),
                              static_cast<std::size_t>(levelLength));
    pos += static_cast<std::size_t>(levelLength);
    if (worldLength > crcPosition - pos) return SaveError::Truncated;
    SaveData worldData{};
    const auto worldSpan = bytes.subspan(pos, static_cast<std::size_t>(worldLength));
    const auto worldError = DeserializeSave(worldSpan, worldData);
    if (worldError != SaveError::None) return worldError;
    if (!worldData.echoes.empty()) return SaveError::InvalidFile;
    candidate.world = std::move(worldData.world);
    pos += static_cast<std::size_t>(worldLength);

    candidate.echoes.reserve(static_cast<std::size_t>(echoCount));
    for (std::uint64_t i = 0; i < echoCount; ++i) {
        TypedEchoSnapshot echo{};
        std::uint64_t cursor{}, state{}, tapeLength{};
        if (!GetId(bytes.first(crcPosition), pos, echo.actor) ||
            !GetCell(bytes.first(crcPosition), pos, echo.spawnCell) ||
            !Get(bytes.first(crcPosition), pos, 8, cursor) ||
            !Get(bytes.first(crcPosition), pos, 1, state) ||
            !Get(bytes.first(crcPosition), pos, 4, tapeLength))
            return SaveError::Truncated;
        if (cursor > std::numeric_limits<std::size_t>::max() ||
            state > static_cast<std::uint8_t>(TypedEchoState::Completed))
            return SaveError::InvalidFile;
        if (pos > crcPosition || tapeLength > crcPosition - pos)
            return SaveError::Truncated;
        echo.cursor = static_cast<std::size_t>(cursor);
        echo.state = static_cast<TypedEchoState>(state);
        const auto tapeError = DeserializeGameplayTape(
            bytes.subspan(pos, static_cast<std::size_t>(tapeLength)), echo.tape);
        if (tapeError != GameplayTapeCodecError::None)
            return tapeError == GameplayTapeCodecError::ResourceLimit
                ? SaveError::ResourceLimit : SaveError::InvalidFile;
        pos += static_cast<std::size_t>(tapeLength);
        candidate.echoes.push_back(std::move(echo));
    }
    if (pos != crcPosition) return SaveError::InvalidFile;
    if (ValidateTypedSave(candidate) != SaveError::None) return SaveError::InvalidSnapshot;
    output = std::move(candidate);
    return SaveError::None;
}

SaveError RestoreTypedSave(World& world, TypedEchoSystem& echoes, const TypedSaveData& save) {
    if (ValidateTypedSave(save) != SaveError::None) return SaveError::InvalidSnapshot;
    World candidateWorld;
    if (candidateWorld.Restore(save.world) != WorldError::None)
        return SaveError::InvalidSnapshot;
    TypedEchoSystem candidateEchoes;
    if (candidateEchoes.Restore(candidateWorld, save.echoes, save.levelId,
                                save.levelFingerprint) != EchoError::None)
        return SaveError::InvalidSnapshot;
    world = std::move(candidateWorld);
    echoes = std::move(candidateEchoes);
    return SaveError::None;
}


SaveError SaveTypedFile(const TypedSaveData& save, const std::filesystem::path& path) {
    std::vector<std::uint8_t> bytes;
    const auto encoded = SerializeTypedSave(save, bytes);
    if (encoded != SaveError::None) return encoded;
    return core::AtomicWriteFile(path, bytes) == core::AtomicFileError::None
        ? SaveError::None : SaveError::FileIo;
}

SaveError LoadTypedFile(const std::filesystem::path& path, TypedSaveData& output) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return SaveError::FileIo;
    file.seekg(0, std::ios::end);
    const auto end = file.tellg();
    if (end < 0) return SaveError::FileIo;
    const auto size = static_cast<std::uint64_t>(static_cast<std::streamoff>(end));
    if (size > kMaxSaveSize) return SaveError::ResourceLimit;
    file.seekg(0, std::ios::beg);
    if (!file) return SaveError::FileIo;
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    if (size != 0 && !file.read(reinterpret_cast<char*>(bytes.data()),
                                static_cast<std::streamsize>(size)))
        return SaveError::Truncated;
    char extra{};
    if (file.read(&extra, 1)) return SaveError::InvalidFile;
    if (file.bad() || !file.eof()) return SaveError::FileIo;
    return DeserializeTypedSave(bytes, output);
}

} // namespace tle::gameplay
