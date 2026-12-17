#include "tle/gameplay/GameplayTapeCodec.hpp"

#include <algorithm>
#include <bit>
#include <limits>
#include <string>

namespace tle::gameplay {
namespace {
constexpr std::uint8_t kMagic[] = {'T','L','G','T'};
constexpr std::uint16_t kContainerVersion = 1;
constexpr std::size_t kFooterSize = 4;
constexpr std::size_t kFixedHeaderSize = 4 + 2 + 2 + 2 + 8 + 8 + 8 + 4 + 4 + 4;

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
    Put(out, id.index, 4); Put(out, id.generation, 4);
}
bool GetId(std::span<const std::uint8_t> bytes, std::size_t& pos, EntityId& id) {
    std::uint64_t index{}, generation{};
    if (!Get(bytes, pos, 4, index) || !Get(bytes, pos, 4, generation)) return false;
    id = {static_cast<std::uint32_t>(index), static_cast<std::uint32_t>(generation)};
    return true;
}
}

GameplayTapeCodecError SerializeGameplayTape(const GameplayTape& tape, std::vector<std::uint8_t>& output) {
    if (ValidateGameplayTape(tape) != GameplayTapeError::None)
        return GameplayTapeCodecError::InvalidTape;
    if (tape.levelId.size() > 128 || tape.actions.size() > kMaxGameplayTapeCommands)
        return GameplayTapeCodecError::ResourceLimit;

    std::vector<std::uint8_t> bytes;
    bytes.reserve(kFixedHeaderSize + tape.levelId.size() + tape.actions.size() * 34U + kFooterSize);
    bytes.insert(bytes.end(), std::begin(kMagic), std::end(kMagic));
    Put(bytes, kContainerVersion, 2);
    Put(bytes, tape.schemaVersion, 2);
    Put(bytes, tape.levelId.size(), 2);
    Put(bytes, tape.levelFingerprint, 8);
    Put(bytes, tape.initialTick, 8);
    Put(bytes, tape.finalTick, 8);
    PutCell(bytes, tape.actorSpawn);
    Put(bytes, tape.actions.size(), 4);
    bytes.insert(bytes.end(), tape.levelId.begin(), tape.levelId.end());
    for (const auto& action : tape.actions) {
        Put(bytes, action.targetTick, 8);
        Put(bytes, action.order, 8);
        Put(bytes, static_cast<std::uint8_t>(action.kind), 1);
        Put(bytes, static_cast<std::uint8_t>(action.direction), 1);
        PutId(bytes, action.target);
    }
    if (bytes.size() + kFooterSize > kMaxGameplayTapeBytes)
        return GameplayTapeCodecError::ResourceLimit;
    Put(bytes, Crc32(bytes), 4);
    output = std::move(bytes);
    return GameplayTapeCodecError::None;
}

GameplayTapeCodecError DeserializeGameplayTape(std::span<const std::uint8_t> bytes, GameplayTape& output) {
    if (bytes.size() > kMaxGameplayTapeBytes) return GameplayTapeCodecError::ResourceLimit;
    if (bytes.size() < kFixedHeaderSize + kFooterSize) return GameplayTapeCodecError::Truncated;
    if (!std::equal(std::begin(kMagic), std::end(kMagic), bytes.begin()))
        return GameplayTapeCodecError::InvalidFile;

    const auto crcPos = bytes.size() - kFooterSize;
    std::size_t crcRead = crcPos;
    std::uint64_t storedCrc{};
    if (!Get(bytes, crcRead, 4, storedCrc)) return GameplayTapeCodecError::Truncated;
    if (Crc32(bytes.first(crcPos)) != static_cast<std::uint32_t>(storedCrc))
        return GameplayTapeCodecError::IntegrityFailure;

    std::size_t pos = 4;
    std::uint64_t container{}, schema{}, levelLength{}, fingerprint{}, initial{}, final{}, count{};
    if (!Get(bytes, pos, 2, container) || !Get(bytes, pos, 2, schema) ||
        !Get(bytes, pos, 2, levelLength) || !Get(bytes, pos, 8, fingerprint) ||
        !Get(bytes, pos, 8, initial) || !Get(bytes, pos, 8, final))
        return GameplayTapeCodecError::Truncated;
    if (container != kContainerVersion) return GameplayTapeCodecError::UnsupportedVersion;
    if (schema != 1) return GameplayTapeCodecError::InvalidTape;
    if (levelLength == 0 || levelLength > 128 || !GetCell(bytes, pos, *reinterpret_cast<Cell*>(nullptr))) {}
    // Parse the remaining fixed fields without reading beyond the CRC boundary.
    if (pos > crcPos || 8U + 4U + 4U > crcPos - pos) return GameplayTapeCodecError::Truncated;
    GameplayTape candidate{};
    candidate.schemaVersion = static_cast<std::uint16_t>(schema);
    candidate.levelFingerprint = fingerprint;
    candidate.initialTick = initial;
    candidate.finalTick = final;
    if (!GetCell(bytes.first(crcPos), pos, candidate.actorSpawn) ||
        !Get(bytes.first(crcPos), pos, 4, count)) return GameplayTapeCodecError::Truncated;
    if (count > kMaxGameplayTapeCommands) return GameplayTapeCodecError::ResourceLimit;
    if (levelLength > crcPos - pos) return GameplayTapeCodecError::Truncated;
    candidate.levelId.assign(reinterpret_cast<const char*>(bytes.data() + pos), static_cast<std::size_t>(levelLength));
    pos += static_cast<std::size_t>(levelLength);
    constexpr std::size_t actionBytes = 8 + 8 + 1 + 1 + 4 + 4;
    if (count > (crcPos - pos) / actionBytes) return GameplayTapeCodecError::Truncated;
    candidate.actions.reserve(static_cast<std::size_t>(count));
    for (std::uint64_t i = 0; i < count; ++i) {
        GameplayTapeAction action{};
        std::uint64_t kind{}, direction{};
        if (!Get(bytes.first(crcPos), pos, 8, action.targetTick) ||
            !Get(bytes.first(crcPos), pos, 8, action.order) ||
            !Get(bytes.first(crcPos), pos, 1, kind) ||
            !Get(bytes.first(crcPos), pos, 1, direction) ||
            !GetId(bytes.first(crcPos), pos, action.target))
            return GameplayTapeCodecError::Truncated;
        action.kind = static_cast<GameplayActionKind>(kind);
        action.direction = static_cast<Direction>(direction);
        candidate.actions.push_back(action);
    }
    if (pos != crcPos) return GameplayTapeCodecError::InvalidFile;
    if (ValidateGameplayTape(candidate) != GameplayTapeError::None)
        return GameplayTapeCodecError::InvalidTape;
    output = std::move(candidate);
    return GameplayTapeCodecError::None;
}

} // namespace tle::gameplay
