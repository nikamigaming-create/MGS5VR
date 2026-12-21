#pragma once
#include "mgs5vr/core.hpp"

namespace mgs5vr::field {
struct alignas(16) Position { Vec3 xyz{}; float w{}; };
struct Pickable {
    void* service{};
    uint16_t handle{}, equipment{};
    Vec3 position{};
};
std::optional<Pickable> findPickable(std::byte* plugin, const Position& center, float radius,
                                     Vec3 origin, Vec3 direction, float limit);
bool stillPresent(std::byte* plugin, const Pickable& item);
void pullPickable(std::byte* plugin, const Pickable& item, uintptr_t owner, uint64_t activation, uint64_t epoch);
void installPickableOffer(uintptr_t base);
}
