#pragma once
#include "tle/gameplay/World.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
namespace tle::input{
enum class PhysicalKey:std::uint16_t{Unknown,W,A,S,D,Up,Left,Down,Right,Space,E};
enum class Action:std::uint8_t{MoveNorth,MoveEast,MoveSouth,MoveWest,Interact,Count};
inline constexpr std::size_t kActionCount=static_cast<std::size_t>(Action::Count);
struct Mapping final{PhysicalKey key{PhysicalKey::Unknown};Action action{Action::MoveNorth};[[nodiscard]]constexpr bool operator==(const Mapping&)const noexcept=default;};
struct InputFrame final{std::array<bool,kActionCount>held{},pressed{},released{};[[nodiscard]]bool IsHeld(Action a)const noexcept{return static_cast<std::size_t>(a)<kActionCount&&held[static_cast<std::size_t>(a)];}[[nodiscard]]bool WasPressed(Action a)const noexcept{return static_cast<std::size_t>(a)<kActionCount&&pressed[static_cast<std::size_t>(a)];}};
enum class InputError:std::uint8_t{None,InvalidMapping,DuplicateKey,DuplicateAction,MappingLimit,OrderOverflow};
struct InputCommandsResult final{InputError error{InputError::None};std::vector<gameplay::GameplayCommand>commands{};[[nodiscard]]bool Succeeded()const noexcept{return error==InputError::None;}};
struct QueueCommandsResult final{gameplay::WorldError error{gameplay::WorldError::None};std::size_t queued{0};[[nodiscard]]bool Succeeded()const noexcept{return error==gameplay::WorldError::None;}};
[[nodiscard]]QueueCommandsResult QueueCommandsAtomically(gameplay::World&,std::span<const gameplay::GameplayCommand>);
class InputMapper final{public:[[nodiscard]]InputError SetMappings(std::span<const Mapping>);[[nodiscard]]InputFrame Update(std::span<const PhysicalKey>)noexcept;[[nodiscard]]InputCommandsResult Commands(const InputFrame&,gameplay::EntityId,std::uint64_t targetTick,std::uint64_t firstOrder)const;void Reset()noexcept;private:std::array<PhysicalKey,kActionCount>keys_{};std::array<bool,kActionCount>previous_{};bool configured_{false};};
}
