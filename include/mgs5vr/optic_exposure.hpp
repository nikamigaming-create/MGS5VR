#pragma once

#include <array>
#include <cstdint>
#include <cstring>

namespace mgs5vr {

// TPP 1.0.15.4 viewport adaptation fields. LensExposureGuard owns the separate
// resource swap. Copying the gaps would overwrite unrelated live renderer state.
struct ExposureState {
    static constexpr std::uintptr_t averageOffset = 0x4e0;
    static constexpr std::uintptr_t currentOffset = 0x594;
    static constexpr std::uintptr_t previousOffset = 0x6ec;
    static constexpr std::uintptr_t historyOffset = 0x6b8;
    static constexpr std::uintptr_t slotOffset = 0x6f0;

    std::array<unsigned char, 32> average{}; // current and previous luminance
    float current{}, previous{};
    std::array<unsigned char, 24> history{}; // five floats and ring index
    std::uint8_t slot{};

    static ExposureState capture(std::uintptr_t viewport) {
        ExposureState s;
        const auto* bytes = reinterpret_cast<const unsigned char*>(viewport);
        std::memcpy(s.average.data(), bytes + averageOffset, s.average.size());
        std::memcpy(&s.current, bytes + currentOffset, sizeof(s.current));
        std::memcpy(&s.previous, bytes + previousOffset, sizeof(s.previous));
        std::memcpy(s.history.data(), bytes + historyOffset, s.history.size());
        s.slot = bytes[slotOffset];
        return s;
    }

    void apply(std::uintptr_t viewport) const {
        auto* bytes = reinterpret_cast<unsigned char*>(viewport);
        std::memcpy(bytes + averageOffset, average.data(), average.size());
        std::memcpy(bytes + currentOffset, &current, sizeof(current));
        std::memcpy(bytes + previousOffset, &previous, sizeof(previous));
        std::memcpy(bytes + historyOffset, history.data(), history.size());
        bytes[slotOffset] = slot;
    }

    bool same(const ExposureState& other) const {
        // Compare float bits too, without comparing struct padding.
        return average == other.average && history == other.history && slot == other.slot
            && std::memcmp(&current, &other.current, sizeof(current)) == 0
            && std::memcmp(&previous, &other.previous, sizeof(previous)) == 0;
    }
};

} // namespace mgs5vr
