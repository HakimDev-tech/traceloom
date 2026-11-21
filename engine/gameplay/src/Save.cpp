#include "tle/gameplay/Save.hpp"
#include "tle/core/AtomicFile.hpp"
#include <algorithm>
#include <bit>
#include <fstream>
#include <limits>
#include <utility>

namespace tle::gameplay {
namespace {
constexpr std::uint8_t kMagic[] = {'T','L','E','S'};
constexpr std::uint16_t kVersion = 1;
constexpr std::size_t kHeaderSize = 40;
constexpr std::size_t kFooterSize = 4;

void Put(std::vector<std::uint8_t>& bytes, std::uint64_t value, unsigned count) {
    for (unsigned i = 0; i < count; ++i)
        bytes.push_back(static_cast<std::uint8_t>((value >> (8U * i)) & 0xffU));
}
bool Get(std::span<const std::uint8_t> bytes, std::size_t& position, unsigned count, std::uint64_t& value) {
    if (position > bytes.size() || count > bytes.size() - position) return false;
    value = 0;
    for (unsigned i = 0; i < count; ++i)
        value |= static_cast<std::uint64_t>(bytes[position++]) << (8U * i);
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
bool GetI32(std::span<const std::uint8_t> bytes, std::size_t& position, std::int32_t& value) {
    std::uint64_t raw{};
    if (!Get(bytes, position, 4, raw)) return false;
    value = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(raw));
    return true;
}
void PutCell(std::vector<std::uint8_t>& bytes, Cell cell) {
    Put(bytes, std::bit_cast<std::uint32_t>(cell.x), 4);
    Put(bytes, std::bit_cast<std::uint32_t>(cell.y), 4);
}
bool GetCell(std::span<const std::uint8_t> bytes, std::size_t& position, Cell& cell) {
    return GetI32(bytes, position, cell.x) && GetI32(bytes, position, cell.y);
}
void PutId(std::vector<std::uint8_t>& bytes, EntityId id) {
    Put(bytes, id.index, 4);
    Put(bytes, id.generation, 4);
}
bool GetId(std::span<const std::uint8_t> bytes, std::size_t& position, EntityId& id) {
    std::uint64_t index{}, generation{};
    if (!Get(bytes, position, 4, index) || !Get(bytes, position, 4, generation)) return false;
    id = {static_cast<std::uint32_t>(index), static_cast<std::uint32_t>(generation)};
    return true;
}
void PutCommand(std::vector<std::uint8_t>& bytes, const GameplayCommand& command) {
    Put(bytes, command.targetTick, 8);
    Put(bytes, command.order, 8);
    Put(bytes, static_cast<std::uint8_t>(command.kind), 1);
    PutId(bytes, command.actor);
    PutId(bytes, command.target);
    Put(bytes, static_cast<std::uint8_t>(command.direction), 1);
}
bool GetCommand(std::span<const std::uint8_t> bytes, std::size_t& position, GameplayCommand& command) {
    std::uint64_t raw{};
    if (!Get(bytes, position, 8, command.targetTick) || !Get(bytes, position, 8, command.order) ||
        !Get(bytes, position, 1, raw)) return false;
    command.kind = static_cast<CommandKind>(raw);
    if (!GetId(bytes, position, command.actor) || !GetId(bytes, position, command.target) ||
        !Get(bytes, position, 1, raw)) return false;
    command.direction = static_cast<Direction>(raw);
    return true;
}
bool IsSolid(const Entity& entity) {
    return entity.enabled && entity.collider.enabled && entity.collider.solid && !entity.collider.trigger &&
           !(entity.mechanism == MechanismKind::Door && entity.open);
}
bool MasksOverlap(const Collider& a, const Collider& b) {
    return (a.mask & b.category) != 0U && (b.mask & a.category) != 0U;
}
}

SaveError ValidateSave(const SaveData& save) noexcept {
    const auto& world = save.world;
    if (world.width == 0 || world.height == 0 || world.width > kMaxWorldDimension ||
        world.height > kMaxWorldDimension || world.slots.size() > kMaxEntities ||
        world.blockedCells.size() > static_cast<std::size_t>(world.width) * world.height ||
        world.queuedCommands.size() > kMaxQueuedCommands || save.echoes.size() > kMaxEchoes)
        return SaveError::InvalidSnapshot;
    if (!std::is_sorted(world.blockedCells.begin(), world.blockedCells.end()) ||
        std::adjacent_find(world.blockedCells.begin(), world.blockedCells.end()) != world.blockedCells.end())
        return SaveError::InvalidSnapshot;
    for (const Cell cell : world.blockedCells)
        if (cell.x < 0 || cell.y < 0 || static_cast<std::uint32_t>(cell.x) >= world.width ||
            static_cast<std::uint32_t>(cell.y) >= world.height) return SaveError::InvalidSnapshot;

    for (std::size_t i = 0; i < world.slots.size(); ++i) {
        const auto& slot = world.slots[i];
        if (slot.generation == 0) return SaveError::InvalidSnapshot;
        if (!slot.alive) {
            if (slot.entity != Entity{}) return SaveError::InvalidSnapshot;
            continue;
        }
        const auto& entity = slot.entity;
        if (entity.id.index != i || entity.id.generation != slot.generation ||
            entity.interactionRange > kMaxWorldDimension || entity.position.x < 0 || entity.position.y < 0 ||
            static_cast<std::uint32_t>(entity.position.x) >= world.width ||
            static_cast<std::uint32_t>(entity.position.y) >= world.height ||
            static_cast<std::uint8_t>(entity.actor) > static_cast<std::uint8_t>(ActorKind::Neutral) ||
            static_cast<std::uint8_t>(entity.mechanism) > static_cast<std::uint8_t>(MechanismKind::EchoPlate) ||
            (entity.collider.enabled && (entity.collider.category == 0 || entity.collider.mask == 0)) ||
            (entity.mechanism == MechanismKind::Door &&
             (!entity.collider.enabled || !entity.collider.solid || entity.collider.trigger)) ||
            (!entity.linkedEntity.IsValid() && entity.linkedEntity.index != 0))
            return SaveError::InvalidSnapshot;
        if (entity.linkedEntity.IsValid()) {
            if (entity.linkedEntity.index >= world.slots.size() ||
                !world.slots[entity.linkedEntity.index].alive ||
                world.slots[entity.linkedEntity.index].generation != entity.linkedEntity.generation ||
                (entity.mechanism != MechanismKind::Switch &&
                 entity.mechanism != MechanismKind::PressurePlate &&
                 entity.mechanism != MechanismKind::EchoPlate) ||
                world.slots[entity.linkedEntity.index].entity.mechanism != MechanismKind::Door)
                return SaveError::InvalidSnapshot;
        }
    }
    for (const auto& slot : world.slots) {
        if (!slot.alive || !IsSolid(slot.entity)) continue;
        if (std::binary_search(world.blockedCells.begin(), world.blockedCells.end(), slot.entity.position))
            return SaveError::InvalidSnapshot;
        for (const auto& otherSlot : world.slots) {
            if (!otherSlot.alive || otherSlot.entity.id == slot.entity.id || !IsSolid(otherSlot.entity) ||
                otherSlot.entity.position != slot.entity.position) continue;
            if (MasksOverlap(slot.entity.collider, otherSlot.entity.collider)) return SaveError::InvalidSnapshot;
        }
    }
    for (std::size_t i = 0; i < world.queuedCommands.size(); ++i) {
        const auto& command = world.queuedCommands[i];
        if (command.targetTick <= world.tick || command.actor.index >= world.slots.size() ||
            !world.slots[command.actor.index].alive ||
            world.slots[command.actor.index].generation != command.actor.generation ||
            world.slots[command.actor.index].entity.actor == ActorKind::None ||
            !world.slots[command.actor.index].entity.enabled ||
            (command.kind == CommandKind::Interact && !world.slots[command.actor.index].entity.canInteract) ||
            static_cast<std::uint8_t>(command.kind) > static_cast<std::uint8_t>(CommandKind::Interact) ||
            static_cast<std::uint8_t>(command.direction) > static_cast<std::uint8_t>(Direction::West) ||
            (!command.target.IsValid() && command.target.index != 0) ||
            (command.target.IsValid() && (command.target.index >= world.slots.size() ||
             !world.slots[command.target.index].alive ||
             world.slots[command.target.index].generation != command.target.generation)))
            return SaveError::InvalidSnapshot;
        for (std::size_t j = 0; j < i; ++j)
            if (world.queuedCommands[j].targetTick == command.targetTick &&
                world.queuedCommands[j].order == command.order) return SaveError::InvalidSnapshot;
    }
    for (std::size_t i = 0; i < save.echoes.size(); ++i) {
        const auto& echo = save.echoes[i];
        if (echo.actor.index >= world.slots.size() || !world.slots[echo.actor.index].alive ||
            world.slots[echo.actor.index].generation != echo.actor.generation ||
            world.slots[echo.actor.index].entity.actor != ActorKind::Echo ||
            (echo.state == EchoState::Running && !world.slots[echo.actor.index].entity.enabled) ||
            (echo.state == EchoState::Stopped && world.slots[echo.actor.index].entity.enabled) ||
            echo.replayTick > world.tick ||
            echo.spawnCell.x < 0 || echo.spawnCell.y < 0 ||
            static_cast<std::uint32_t>(echo.spawnCell.x) >= world.width ||
            static_cast<std::uint32_t>(echo.spawnCell.y) >= world.height ||
            std::binary_search(world.blockedCells.begin(), world.blockedCells.end(), echo.spawnCell) ||
            recording::Validate(echo.tape) != recording::RecordingError::None ||
            echo.replayTick < echo.tape.initialState.GetTick() || echo.replayTick > echo.tape.finalTick ||
            echo.commandCursor > echo.tape.commands.size() ||
            static_cast<std::uint8_t>(echo.state) > static_cast<std::uint8_t>(EchoState::Failed))
            return SaveError::InvalidSnapshot;
        const Collider echoCollider{true, false, true, 2, 0xffffffffU};
        for (const auto& slot : world.slots)
            if (slot.alive && IsSolid(slot.entity) && slot.entity.actor != ActorKind::Player &&
                slot.entity.position == echo.spawnCell && MasksOverlap(echoCollider, slot.entity.collider)) return SaveError::InvalidSnapshot;
        const auto cursor = static_cast<std::size_t>(std::count_if(echo.tape.commands.begin(), echo.tape.commands.end(),
            [&echo](const auto& command) { return command.command.targetTick <= echo.replayTick; }));
        if (cursor != echo.commandCursor || (echo.state == EchoState::Running && echo.replayTick != world.tick) ||
            (echo.state == EchoState::Completed && echo.replayTick != echo.tape.finalTick))
            return SaveError::InvalidSnapshot;
        for (const auto& command : echo.tape.commands)
            if (command.command.delta < 1 || command.command.delta > 5) return SaveError::InvalidSnapshot;
        for (std::size_t j = 0; j < i; ++j)
            if (save.echoes[j].actor == echo.actor) return SaveError::InvalidSnapshot;
    }
    return SaveError::None;
}

SaveError SerializeSave(const SaveData& save, std::vector<std::uint8_t>& output) {
    if (ValidateSave(save) != SaveError::None) return SaveError::InvalidSnapshot;
    std::vector<std::uint8_t> bytes;
    bytes.reserve(1024);
    bytes.insert(bytes.end(), std::begin(kMagic), std::end(kMagic));
    Put(bytes, kVersion, 2);
    Put(bytes, 0, 2);
    const auto& world = save.world;
    Put(bytes, world.width, 4);
    Put(bytes, world.height, 4);
    Put(bytes, world.tick, 8);
    Put(bytes, world.slots.size(), 4);
    Put(bytes, world.blockedCells.size(), 4);
    Put(bytes, world.queuedCommands.size(), 4);
    Put(bytes, save.echoes.size(), 4);
    for (const auto& slot : world.slots) {
        Put(bytes, slot.generation, 4);
        Put(bytes, slot.alive ? 1 : 0, 1);
        if (!slot.alive) continue;
        const auto& entity = slot.entity;
        PutCell(bytes, entity.position);
        Put(bytes, static_cast<std::uint8_t>(entity.actor), 1);
        Put(bytes, entity.canInteract ? 1 : 0, 1);
        Put(bytes, entity.interactionRange, 4);
        Put(bytes, entity.collider.enabled ? 1 : 0, 1);
        Put(bytes, entity.collider.solid ? 1 : 0, 1);
        Put(bytes, entity.collider.trigger ? 1 : 0, 1);
        Put(bytes, entity.collider.category, 4);
        Put(bytes, entity.collider.mask, 4);
        Put(bytes, static_cast<std::uint8_t>(entity.mechanism), 1);
        Put(bytes, entity.active ? 1 : 0, 1);
        Put(bytes, entity.open ? 1 : 0, 1);
        Put(bytes, entity.enabled ? 1 : 0, 1);
        PutId(bytes, entity.linkedEntity);
    }
    for (const Cell cell : world.blockedCells) PutCell(bytes, cell);
    auto commands = world.queuedCommands;
    std::sort(commands.begin(), commands.end(), [](const auto& a, const auto& b) {
        return a.targetTick != b.targetTick ? a.targetTick < b.targetTick : a.order < b.order;
    });
    for (const auto& command : commands) PutCommand(bytes, command);
    auto echoes = save.echoes;
    std::sort(echoes.begin(), echoes.end(), [](const auto& a, const auto& b) { return a.actor < b.actor; });
    for (const auto& echo : echoes) {
        PutId(bytes, echo.actor);
        PutCell(bytes, echo.spawnCell);
        Put(bytes, echo.replayTick, 8);
        Put(bytes, echo.commandCursor, 8);
        Put(bytes, static_cast<std::uint8_t>(echo.state), 1);
        std::vector<std::uint8_t> tapeBytes;
        if (recording::Serialize(echo.tape, tapeBytes) != recording::RecordingError::None)
            return SaveError::SerializationFailure;
        if (tapeBytes.size() > kMaxSaveSize ||
            bytes.size() > kMaxSaveSize - kFooterSize - 4 - tapeBytes.size()) return SaveError::ResourceLimit;
        Put(bytes, tapeBytes.size(), 4);
        bytes.insert(bytes.end(), tapeBytes.begin(), tapeBytes.end());
    }
    if (bytes.size() > kMaxSaveSize - kFooterSize) return SaveError::ResourceLimit;
    Put(bytes, Crc32(bytes), 4);
    output.swap(bytes);
    return SaveError::None;
}

SaveError DeserializeSave(std::span<const std::uint8_t> bytes, SaveData& output) {
    if (bytes.size() > kMaxSaveSize) return SaveError::ResourceLimit;
    if (bytes.size() < kHeaderSize + kFooterSize) return SaveError::Truncated;
    if (!std::equal(std::begin(kMagic), std::end(kMagic), bytes.begin())) return SaveError::InvalidFile;
    const std::size_t crcPosition = bytes.size() - kFooterSize;
    const std::uint32_t storedCrc = static_cast<std::uint32_t>(bytes[crcPosition]) |
        (static_cast<std::uint32_t>(bytes[crcPosition + 1]) << 8U) |
        (static_cast<std::uint32_t>(bytes[crcPosition + 2]) << 16U) |
        (static_cast<std::uint32_t>(bytes[crcPosition + 3]) << 24U);
    if (Crc32(bytes.first(crcPosition)) != storedCrc) return SaveError::IntegrityFailure;

    std::size_t position = 4;
    std::uint64_t raw{};
    if (!Get(bytes, position, 2, raw)) return SaveError::Truncated;
    if (raw != kVersion) return SaveError::UnsupportedVersion;
    if (!Get(bytes, position, 2, raw) || raw != 0) return SaveError::InvalidFile;

    SaveData candidate{};
    auto& world = candidate.world;
    if (!Get(bytes, position, 4, raw)) return SaveError::Truncated;
    world.width = static_cast<std::uint32_t>(raw);
    if (!Get(bytes, position, 4, raw)) return SaveError::Truncated;
    world.height = static_cast<std::uint32_t>(raw);
    if (!Get(bytes, position, 8, world.tick)) return SaveError::Truncated;
    std::uint64_t slotCount{}, wallCount{}, commandCount{}, echoCount{};
    if (!Get(bytes, position, 4, slotCount) || !Get(bytes, position, 4, wallCount) ||
        !Get(bytes, position, 4, commandCount) || !Get(bytes, position, 4, echoCount))
        return SaveError::Truncated;
    if (world.width == 0 || world.height == 0 || world.width > kMaxWorldDimension ||
        world.height > kMaxWorldDimension || slotCount > kMaxEntities ||
        wallCount > static_cast<std::uint64_t>(world.width) * world.height ||
        commandCount > kMaxQueuedCommands || echoCount > kMaxEchoes) return SaveError::ResourceLimit;

    world.slots.reserve(static_cast<std::size_t>(slotCount));
    for (std::uint64_t i = 0; i < slotCount; ++i) {
        SlotSnapshot slot{};
        if (!Get(bytes, position, 4, raw)) return SaveError::Truncated;
        slot.generation = static_cast<std::uint32_t>(raw);
        if (!Get(bytes, position, 1, raw) || raw > 1) return SaveError::InvalidFile;
        slot.alive = raw != 0;
        if (slot.alive) {
            auto& entity = slot.entity;
            entity.id = {static_cast<std::uint32_t>(i), slot.generation};
            if (!GetCell(bytes, position, entity.position) || !Get(bytes, position, 1, raw))
                return SaveError::Truncated;
            entity.actor = static_cast<ActorKind>(raw);
            if (!Get(bytes, position, 1, raw) || raw > 1) return SaveError::InvalidFile;
            entity.canInteract = raw != 0;
            if (!Get(bytes, position, 4, raw)) return SaveError::Truncated;
            entity.interactionRange = static_cast<std::uint32_t>(raw);
            if (!Get(bytes, position, 1, raw) || raw > 1) return SaveError::InvalidFile;
            entity.collider.enabled = raw != 0;
            if (!Get(bytes, position, 1, raw) || raw > 1) return SaveError::InvalidFile;
            entity.collider.solid = raw != 0;
            if (!Get(bytes, position, 1, raw) || raw > 1) return SaveError::InvalidFile;
            entity.collider.trigger = raw != 0;
            if (!Get(bytes, position, 4, raw)) return SaveError::Truncated;
            entity.collider.category = static_cast<std::uint32_t>(raw);
            if (!Get(bytes, position, 4, raw)) return SaveError::Truncated;
            entity.collider.mask = static_cast<std::uint32_t>(raw);
            if (!Get(bytes, position, 1, raw)) return SaveError::Truncated;
            entity.mechanism = static_cast<MechanismKind>(raw);
            if (!Get(bytes, position, 1, raw) || raw > 1) return SaveError::InvalidFile;
            entity.active = raw != 0;
            if (!Get(bytes, position, 1, raw) || raw > 1) return SaveError::InvalidFile;
            entity.open = raw != 0;
            if (!Get(bytes, position, 1, raw) || raw > 1) return SaveError::InvalidFile;
            entity.enabled = raw != 0;
            if (!GetId(bytes, position, entity.linkedEntity)) return SaveError::Truncated;
        }
        world.slots.push_back(slot);
    }
    world.blockedCells.reserve(static_cast<std::size_t>(wallCount));
    for (std::uint64_t i = 0; i < wallCount; ++i) {
        Cell cell{};
        if (!GetCell(bytes, position, cell)) return SaveError::Truncated;
        world.blockedCells.push_back(cell);
    }
    world.queuedCommands.reserve(static_cast<std::size_t>(commandCount));
    for (std::uint64_t i = 0; i < commandCount; ++i) {
        GameplayCommand command{};
        if (!GetCommand(bytes, position, command)) return SaveError::Truncated;
        world.queuedCommands.push_back(command);
    }
    candidate.echoes.reserve(static_cast<std::size_t>(echoCount));
    for (std::uint64_t i = 0; i < echoCount; ++i) {
        EchoSnapshot echo{};
        if (!GetId(bytes, position, echo.actor) || !GetCell(bytes, position, echo.spawnCell) ||
            !Get(bytes, position, 8, echo.replayTick) || !Get(bytes, position, 8, raw))
            return SaveError::Truncated;
        if (raw > std::numeric_limits<std::size_t>::max()) return SaveError::ResourceLimit;
        echo.commandCursor = static_cast<std::size_t>(raw);
        if (!Get(bytes, position, 1, raw) || raw > static_cast<std::uint8_t>(EchoState::Failed))
            return SaveError::InvalidFile;
        echo.state = static_cast<EchoState>(raw);
        if (position > crcPosition || !Get(bytes, position, 4, raw)) return SaveError::Truncated;
        const auto tapeLength = static_cast<std::size_t>(raw);
        if (tapeLength > crcPosition - position) return SaveError::Truncated;
        recording::RecordingData tape{};
        if (recording::Deserialize(bytes.subspan(position, tapeLength), tape) != recording::RecordingError::None)
            return SaveError::InvalidFile;
        position += tapeLength;
        echo.tape = std::move(tape);
        candidate.echoes.push_back(std::move(echo));
    }
    if (position != crcPosition) return SaveError::InvalidFile;
    if (ValidateSave(candidate) != SaveError::None) return SaveError::InvalidSnapshot;
    output = std::move(candidate);
    return SaveError::None;
}

SaveError SaveFile(const SaveData& save, const std::filesystem::path& path) {
    std::vector<std::uint8_t> bytes;
    const auto error = SerializeSave(save, bytes);
    if (error != SaveError::None) return error;
    return core::AtomicWriteFile(path, bytes) == core::AtomicFileError::None
        ? SaveError::None : SaveError::FileIo;
}
SaveError LoadFile(const std::filesystem::path& path, SaveData& output) {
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
    if (size != 0 && !file.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size)))
        return SaveError::Truncated;
    char extra{};
    if (file.read(&extra, 1)) return SaveError::InvalidFile;
    if (file.bad() || !file.eof()) return SaveError::FileIo;
    return DeserializeSave(bytes, output);
}
SaveError RestoreSave(World& world, EchoSystem& echoes, const SaveData& save) {
    if (ValidateSave(save) != SaveError::None) return SaveError::InvalidSnapshot;
    World candidateWorld = world;
    if (candidateWorld.Restore(save.world) != WorldError::None) return SaveError::InvalidSnapshot;
    EchoSystem candidateEchoes;
    if (candidateEchoes.Restore(candidateWorld, save.echoes) != EchoError::None) return SaveError::InvalidSnapshot;
    world = std::move(candidateWorld);
    echoes = std::move(candidateEchoes);
    return SaveError::None;
}
} // namespace tle::gameplay
