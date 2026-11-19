#include "tle/gameplay/Save.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    tle::gameplay::SaveData save{};
    if (tle::gameplay::DeserializeSave(std::span<const std::uint8_t>{data, size}, save) ==
        tle::gameplay::SaveError::None) {
        std::vector<std::uint8_t> serialized;
        (void)tle::gameplay::SerializeSave(save, serialized);
        tle::gameplay::World world;
        tle::gameplay::EchoSystem echoes;
        (void)tle::gameplay::RestoreSave(world, echoes, save);
    }
    return 0;
}
