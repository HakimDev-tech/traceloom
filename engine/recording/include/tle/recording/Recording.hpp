#pragma once
#include "tle/simulation/SimulationState.hpp"
#include "tle/simulation/Command.hpp"
#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

namespace tle::recording {
inline constexpr std::uint16_t kFormatVersion=1;
inline constexpr std::uint16_t kSimulationSchemaVersion=1;
inline constexpr std::uint64_t kMaxTickSpan=10'000'000;
inline constexpr std::uint32_t kMaxCommands=100'000;
inline constexpr std::size_t kMaxFileSize=16U*1024U*1024U;
enum class RecordingError {
    None, InvalidState, InvalidTick, InvalidCommand, DuplicateOrder,
    InvalidRecording, UnsupportedVersion, UnsupportedSchema, UnsupportedCommand,
    InvalidFile, Truncated, IntegrityFailure, ResourceLimit, SerializationFailure,
    DeserializationFailure, FileIo
};
enum class SessionState { Idle, Recording, Finalized, Failed };
struct RecordedCommand final {
    simulation::ValueDeltaCommand command{};
    [[nodiscard]] constexpr bool operator==(const RecordedCommand&) const noexcept=default;
};
struct RecordingData final {
    std::uint16_t formatVersion{kFormatVersion};
    std::uint16_t simulationSchemaVersion{kSimulationSchemaVersion};
    simulation::SimulationState initialState{};
    simulation::Tick finalTick{0};
    std::vector<RecordedCommand> commands{};
    [[nodiscard]] bool operator==(const RecordingData&) const noexcept=default;
};
[[nodiscard]] RecordingError Validate(const RecordingData&) noexcept;
class RecordingSession final {
public:
    [[nodiscard]] RecordingError Start(simulation::SimulationState);
    [[nodiscard]] RecordingError Record(const simulation::ValueDeltaCommand&,simulation::Tick currentTick);
    [[nodiscard]] RecordingError Finalize(simulation::Tick finalTick);
    [[nodiscard]] SessionState GetState() const noexcept { return state_; }
    [[nodiscard]] const RecordingData* GetRecording() const noexcept;
    [[nodiscard]] std::size_t CommandCount() const noexcept { return data_.commands.size(); }
private:
    SessionState state_{SessionState::Idle};
    RecordingData data_{};
};
[[nodiscard]] RecordingError Serialize(const RecordingData&,std::vector<std::uint8_t>&);
[[nodiscard]] RecordingError Deserialize(std::span<const std::uint8_t>,RecordingData&);
[[nodiscard]] RecordingError SaveFile(const RecordingData&,const std::filesystem::path&);
[[nodiscard]] RecordingError LoadFile(const std::filesystem::path&,RecordingData&);
} // namespace tle::recording
