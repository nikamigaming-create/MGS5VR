#pragma once
#include "core.hpp"
#include <cstdint>

namespace mgs5vr {
struct HeadCameraSample;
void installFieldCollection(uintptr_t moduleBase);
void publishFieldCollectionHand(const HeadCameraSample& frame);
namespace field {
bool pickupPressed(uintptr_t owner, uint64_t activation, uint64_t epoch, uint64_t now, bool holding);
}
}
