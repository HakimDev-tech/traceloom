#pragma once
#include "tle/gameplay/World.hpp"
#include "tle/gameplay/GameplayTape.hpp"
#include "tle/recording/Replay.hpp"
#include <vector>
namespace tle::gameplay {
inline constexpr std::size_t kMaxEchoes=4;
enum class EchoAction:std::int64_t{MoveNorth=1,MoveEast=2,MoveSouth=3,MoveWest=4,Interact=5};
enum class EchoState:std::uint8_t{Running,Completed,Stopped,Failed};
enum class EchoError:std::uint8_t{None,InvalidRecording,UnsupportedAction,Limit,WorldFailure,ReplayFailure,InvalidState,InvalidSnapshot};
struct EchoSnapshot final{EntityId actor{};Cell spawnCell{};recording::RecordingData tape{};std::uint64_t replayTick{0};std::size_t commandCursor{0};EchoState state{EchoState::Running};[[nodiscard]]bool operator==(const EchoSnapshot&)const noexcept=default;};
struct EchoResult final{EchoError error{EchoError::None};EntityId actor{};[[nodiscard]]bool Succeeded()const noexcept{return error==EchoError::None;}};
class GameplayRecorder final{
public:[[nodiscard]]recording::RecordingError Start(simulation::SimulationState initialState,EntityId actor);[[nodiscard]]recording::RecordingError Record(const CommandExecutionResult& outcome);[[nodiscard]]recording::RecordingError Finalize(simulation::Tick finalTick);[[nodiscard]]const recording::RecordingData*GetRecording()const noexcept{return session_.GetRecording();}[[nodiscard]]recording::SessionState GetState()const noexcept{return session_.GetState();}
private:recording::RecordingSession session_{};EntityId actor_{};
};
// Typed playback path introduced beside the legacy save-compatible EchoSystem.
enum class TypedEchoState : std::uint8_t { Running, Completed };
struct TypedEchoStatus final {
    EntityId actor{};
    Cell spawnCell{};
    std::size_t cursor{0};
    TypedEchoState state{TypedEchoState::Running};
};
struct TypedEchoSnapshot final {
    EntityId actor{};
    Cell spawnCell{};
    GameplayTape tape{};
    std::size_t cursor{0};
    TypedEchoState state{TypedEchoState::Running};
    [[nodiscard]] bool operator==(const TypedEchoSnapshot&) const noexcept = default;
};
class TypedEchoSystem final {
public:
    [[nodiscard]] EchoResult Spawn(World&, const GameplayTape&, Cell,
                                   const std::string& levelId,
                                   std::uint64_t levelFingerprint);
    [[nodiscard]] WorldError Advance(World&, AdvanceResult* result = nullptr);
    [[nodiscard]] std::size_t Count() const noexcept { return echoes_.size(); }
    [[nodiscard]] std::vector<TypedEchoStatus> Status() const;
    [[nodiscard]] std::vector<TypedEchoSnapshot> Snapshot() const;
    [[nodiscard]] EchoError Restore(World&, const std::vector<TypedEchoSnapshot>&,
                                    const std::string& levelId,
                                    std::uint64_t levelFingerprint);
private:
    struct Controller final {
        EntityId actor{};
        Cell spawnCell{};
        GameplayTape tape{};
        std::size_t cursor{0};
        TypedEchoState state{TypedEchoState::Running};
    };
    std::vector<Controller> echoes_{};
};
class EchoSystem final{
public:[[nodiscard]]EchoResult Spawn(World&,const recording::RecordingData&,Cell);[[nodiscard]]WorldError Advance(World&,AdvanceResult* result=nullptr);[[nodiscard]]EchoError Stop(World&,EntityId)noexcept;[[nodiscard]]EchoError Reset(World&,EntityId);[[nodiscard]]std::size_t Count()const noexcept{return echoes_.size();}[[nodiscard]]std::vector<EchoSnapshot>Snapshot()const;[[nodiscard]]EchoError Restore(World&,const std::vector<EchoSnapshot>&);
private:struct Controller final{EntityId actor{};Cell spawnCell{};recording::RecordingData tape{};recording::Replay replay{};std::size_t cursor{0};EchoState state{EchoState::Running};};[[nodiscard]]static bool ValidTape(const recording::RecordingData&)noexcept;std::vector<Controller>echoes_{};
};
}
