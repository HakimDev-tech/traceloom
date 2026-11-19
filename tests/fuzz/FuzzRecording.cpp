#include "tle/recording/Recording.hpp"
#include "tle/recording/Replay.hpp"
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>
#include <cstdlib>
extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    tle::recording::RecordingData recording{};
    if (tle::recording::Deserialize(std::span<const std::uint8_t>{data, size}, recording) ==
        tle::recording::RecordingError::None) {
        std::vector<std::uint8_t> serialized;
        tle::recording::RecordingData roundTrip{};
        if (tle::recording::Serialize(recording, serialized) != tle::recording::RecordingError::None ||
            tle::recording::Deserialize(serialized, roundTrip) != tle::recording::RecordingError::None ||
            roundTrip != recording) std::abort();
        tle::recording::Replay replay;
        if (replay.Start(recording) != tle::recording::ReplayError::None) std::abort();
        for (unsigned step = 0; step < 8 &&
             replay.GetStatus().state == tle::recording::ReplayState::Running; ++step)
            (void)replay.Advance();
    }
    return 0;
}
