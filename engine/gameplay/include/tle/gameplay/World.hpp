#pragma once
#include <compare>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace tle::gameplay {
inline constexpr std::uint32_t kMaxEntities=4096,kMaxWorldDimension=1024;
inline constexpr std::size_t kMaxQueuedCommands=10000,kMaxSystems=64;
struct Cell final { std::int32_t x{0},y{0}; [[nodiscard]] constexpr bool operator==(const Cell&)const noexcept=default; [[nodiscard]] constexpr auto operator<=>(const Cell&)const noexcept=default; };
struct EntityId final { std::uint32_t index{0},generation{0}; [[nodiscard]] constexpr bool IsValid()const noexcept{return generation!=0;} [[nodiscard]] constexpr bool operator==(const EntityId&)const noexcept=default; [[nodiscard]] constexpr auto operator<=>(const EntityId&)const noexcept=default; };
enum class ActorKind:std::uint8_t{None,Player,Echo,Neutral};
enum class MechanismKind:std::uint8_t{None,Switch,Door,PressurePlate,Trigger,EchoPlate};
enum class Direction:std::uint8_t{North,East,South,West};
enum class CommandKind:std::uint8_t{Move,Interact};
struct Collider final{bool enabled{false},solid{true},trigger{false};std::uint32_t category{1},mask{0xffffffffU};[[nodiscard]] constexpr bool operator==(const Collider&)const noexcept=default;};
struct Entity final{EntityId id{};Cell position{};ActorKind actor{ActorKind::None};bool canInteract{false};std::uint32_t interactionRange{1};Collider collider{};MechanismKind mechanism{MechanismKind::None};bool active{false},open{false},enabled{true};EntityId linkedEntity{};[[nodiscard]] constexpr bool operator==(const Entity&)const noexcept=default;};
struct EntityDescriptor final{Cell position{};ActorKind actor{ActorKind::None};bool canInteract{false};std::uint32_t interactionRange{1};Collider collider{};MechanismKind mechanism{MechanismKind::None};bool active{false},open{false},enabled{true};EntityId linkedEntity{};};
struct GameplayCommand final{std::uint64_t targetTick{0},order{0};CommandKind kind{CommandKind::Move};EntityId actor{},target{};Direction direction{Direction::North};[[nodiscard]] constexpr bool operator==(const GameplayCommand&)const noexcept=default;};
enum class WorldError:std::uint8_t{None,InvalidWorld,OutOfBounds,EntityLimit,InvalidEntity,InvalidLifecycle,InvalidCollider,InvalidMechanism,InvalidCommand,CommandInPast,DuplicateOrder,CommandLimit,Collision,InteractionRejected,TickOverflow,InvalidSystem,SystemLimit,SystemFailure,InvalidSnapshot};
struct CommandExecutionResult final {
 GameplayCommand command{};
 WorldError error{WorldError::None};
 EntityId resolvedTarget{};
 [[nodiscard]] constexpr bool Accepted() const noexcept { return error == WorldError::None; }
 [[nodiscard]] constexpr bool operator==(const CommandExecutionResult&) const noexcept = default;
};
struct SpawnResult final{WorldError error{WorldError::None};EntityId id{};};
struct CollisionResult final{EntityId entity{};Cell cell{};bool trigger{false};};
struct AdvanceResult final{WorldError error{WorldError::None};std::uint64_t completedTick{0};std::size_t executedCommands{0},rejectedCommands{0};std::vector<CommandExecutionResult> commandResults{};[[nodiscard]] constexpr bool Succeeded()const noexcept{return error==WorldError::None;}};
enum class SystemPhase:std::uint8_t{AfterCommands,AfterCollision,AfterMechanisms};
using SystemCallback=std::function<WorldError(class World&)>;
struct SystemDescriptor final{SystemPhase phase{SystemPhase::AfterCommands};std::string name{};SystemCallback callback{};};
struct SlotSnapshot final{std::uint32_t generation{1};bool alive{false};Entity entity{};[[nodiscard]] constexpr bool operator==(const SlotSnapshot&)const noexcept=default;};
struct WorldSnapshot final{std::uint32_t width{0},height{0};std::uint64_t tick{0};std::vector<SlotSnapshot> slots{};std::vector<Cell> blockedCells{};std::vector<GameplayCommand> queuedCommands{};[[nodiscard]] bool operator==(const WorldSnapshot&)const noexcept=default;};
class World final{
public:
 World()noexcept=default;World(std::uint32_t width,std::uint32_t height);
 [[nodiscard]] bool IsValid()const noexcept;[[nodiscard]] std::uint32_t Width()const noexcept{return width_;}[[nodiscard]] std::uint32_t Height()const noexcept{return height_;}[[nodiscard]] std::uint64_t Tick()const noexcept{return tick_;}
 [[nodiscard]] SpawnResult Spawn(const EntityDescriptor&);[[nodiscard]] WorldError Destroy(EntityId);[[nodiscard]] Entity* Get(EntityId)noexcept;[[nodiscard]] const Entity* Get(EntityId)const noexcept;[[nodiscard]] std::vector<EntityId> Entities()const;
 [[nodiscard]] WorldError SetBlocked(Cell,bool);[[nodiscard]] bool IsBlocked(Cell)const noexcept;[[nodiscard]] bool CanOccupy(Cell,EntityId ignore={})const noexcept;[[nodiscard]] std::vector<CollisionResult> QueryCollisions(Cell,EntityId ignore={})const;
 [[nodiscard]] WorldError Queue(const GameplayCommand&);[[nodiscard]] AdvanceResult Advance();[[nodiscard]] WorldError RegisterSystem(SystemDescriptor);
 [[nodiscard]] WorldSnapshot Snapshot()const;[[nodiscard]] WorldError Restore(const WorldSnapshot&);void Reset();
private:
 struct Slot final{std::uint32_t generation{1};bool alive{false};Entity entity{};};
 [[nodiscard]] bool InBounds(Cell)const noexcept;[[nodiscard]] bool OccupiedBySolid(Cell,EntityId)const noexcept;[[nodiscard]] WorldError AdvanceImpl(AdvanceResult&);[[nodiscard]] WorldError Execute(const GameplayCommand&,EntityId* resolvedTarget=nullptr);[[nodiscard]] WorldError Interact(EntityId,EntityId,EntityId* resolvedTarget=nullptr);void UpdateMechanisms()noexcept;[[nodiscard]] bool IsActorAt(Cell)const noexcept;
 std::uint32_t width_{0},height_{0};std::uint64_t tick_{0};std::vector<Slot> slots_{};std::vector<std::uint32_t> freeIndices_{};std::vector<Cell> blockedCells_{};std::vector<GameplayCommand> commands_{};std::vector<SystemDescriptor> systems_{};bool advancing_{false};
};
}
