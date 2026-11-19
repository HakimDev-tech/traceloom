#include "tle/recording/Recording.hpp"
#include "tle/recording/Replay.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    tle::recording::RecordingData recording{};
    if (tle::recording::Deserialize(std::span<const std::uint8_t>{data, size}, recording) ==
        tle::recording::RecordingError::None) {
        std::vector<std::uint8_t> serialized;
        (void)tle::recording::Serialize(recording, serialized);
        tle::recording::Replay replay;
        (void)replay.Start(recording);
        for (unsigned step = 0; step < 8 &&
             replay.GetStatus().state == tle::recording::ReplayState::Running; ++step)
            (void)replay.Advance();
    }
    return 0;
}
