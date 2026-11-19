#pragma once
#include "tle/input/InputMapper.hpp"
#include <cstddef>
namespace tle::platform{
struct KeyboardPollResult final{input::InputError inputError{input::InputError::None};gameplay::WorldError worldError{gameplay::WorldError::None};std::size_t queued{0};[[nodiscard]]bool Succeeded()const noexcept{return inputError==input::InputError::None&&worldError==gameplay::WorldError::None;}};
class KeyboardInputAdapter final{public:KeyboardInputAdapter();void Reset()noexcept{mapper_.Reset();}[[nodiscard]]KeyboardPollResult Poll(gameplay::World&,gameplay::EntityId,std::uint64_t targetTick,std::uint64_t firstOrder=0);private:input::InputMapper mapper_{};};
}
