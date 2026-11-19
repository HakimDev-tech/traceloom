#include "tle/recording/Recording.hpp"
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

int main() {
    tle::recording::RecordingData data{};
    data.initialState = tle::simulation::SimulationState{7, 10};
    data.finalTick = 11;
    data.commands = {tle::recording::RecordedCommand{{8, 2, -2}},\n                   tle::recording::RecordedCommand{{9, 1, 7}},\n                   tle::recording::RecordedCommand{{9, 4, 3}},\n                   tle::recording::RecordedCommand{{11, 1, 5}}};
    std::sort(data.commands.begin(), data.commands.end(), [](const auto& a, const auto& b) {
        return a.command.targetTick != b.command.targetTick
            ? a.command.targetTick < b.command.targetTick
            : a.command.order < b.command.order;
    });
    std::vector<std::uint8_t> bytes;
    if (tle::recording::Serialize(data, bytes) != tle::recording::RecordingError::None) {
        std::cerr << "canonical serialization failed\n";
        return 1;
    }
    constexpr char digits[] = "0123456789abcdef";
    for (const auto byte : bytes) {
        std::cout << digits[byte >> 4U] << digits[byte & 0x0fU];
    }
    std::cout << '\n';
    return 0;
}
