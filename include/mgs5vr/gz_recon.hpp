#pragma once
#include "head_camera.hpp"
#include <array>
#include <cstddef>
#include <optional>
namespace mgs5vr {
// A partial read must never be written back as a valid zero-valued native
// field. Read the homing job's parameters, scan flags and view as a unit.
struct GzHomingState {
    std::array<float,5> parameters{};
    std::array<std::byte,20> unused{};
    std::array<uint8_t,2> scan{};
    std::array<std::byte,14> reserved{};
    uintptr_t viewport{},camera{};
};
static_assert(offsetof(GzHomingState,scan)==0x28&&offsetof(GzHomingState,viewport)==0x38
              &&offsetof(GzHomingState,camera)==0x40&&sizeof(GzHomingState)==0x48);
template<class Read>
std::optional<GzHomingState> readGzHomingState(uintptr_t owner,Read&& read){
    GzHomingState state;
    if(!owner||!read(owner+0x778,&state,sizeof(state))||!state.viewport||!state.camera)return {};
    return state;
}

struct GzReconSession {
    uintptr_t owner{},entity{},pool{};
    uint64_t activation{};
    bool matches(const GzReconSession& next) const noexcept {
        return owner&&entity&&pool&&activation&&owner==next.owner&&entity==next.entity
            &&pool==next.pool&&activation==next.activation;
    }
};

// Native marker points are float4s. A failed read is never a point at
// the world origin, even if the user's aim passes through that position.
struct GzReconPoints {
    struct Point {Vec3 position{}; float w{};};
    static_assert(sizeof(Point)==16);
    std::array<Point,256> values{};
    template<class Read>
    bool load(uintptr_t points,uint32_t count,Read&& read){
        return points&&count&&count<=values.size()&&read(points,values.data(),count*sizeof(Point));
    }
};

void installGzRecon(uintptr_t base);
void publishGzReconFrame(const HeadCameraSample& frame);
void stopGzRecon() noexcept;
}
