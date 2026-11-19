#include "tle/gameplay/Save.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include <cstdlib>
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    tle::gameplay::SaveData save{};
    if (tle::gameplay::DeserializeSave(std::span<const std::uint8_t>{data, size}, save) ==
        tle::gameplay::SaveError::None) {
        std::vector<std::uint8_t> serialized, canonical{};
        tle::gameplay::SaveData roundTrip{};
        if (tle::gameplay::SerializeSave(save, serialized) != tle::gameplay::SaveError::None ||
            tle::gameplay::DeserializeSave(serialized, roundTrip) != tle::gameplay::SaveError::None ||
            tle::gameplay::SerializeSave(roundTrip, canonical) != tle::gameplay::SaveError::None ||
            canonical != serialized) std::abort();
        tle::gameplay::World world;
        tle::gameplay::EchoSystem echoes;
        if (tle::gameplay::RestoreSave(world, echoes, save) != tle::gameplay::SaveError::None) std::abort();
    }
    return 0;
}
