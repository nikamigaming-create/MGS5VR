#include "field_pickable.hpp"
#include "mgs5vr/field_collection.hpp"
#include "mgs5vr/input_bridge.hpp"
#include <MinHook.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <stdexcept>

namespace mgs5vr::field {
namespace {
template<class T> T member(const void* object, size_t offset) {
    T result;
    std::memcpy(&result, static_cast<const std::byte*>(object) + offset, sizeof(result));
    return result;
}
template<class T> T method(void* object, size_t offset) {
    return member<T>(member<void*>(object, 0), offset);
}
using Query = uint32_t(*)(void*, uint16_t*, uint32_t, const Position*, float, bool);
using Offer = bool(*)(std::byte*, void*, const uint16_t*, uint32_t, uint32_t, const Position*, uint16_t, bool);
using Update = void(*)(std::byte*, uint32_t);
using Selected = bool(*)(void*, std::byte*, uint32_t, void*);
Offer originalOffer{};
Update originalUpdate{};
std::atomic<bool> installed{};
struct Request {
    std::byte* plugin{};
    Pickable item{};
    uintptr_t owner{};
    uint64_t activation{}, epoch{}, started{}, selectedAt{};
};
std::mutex mutex;
Request request;

// The native handle includes the generation above its ten-bit table index.
// Query the service again before following an index into either table.
std::optional<Pickable> readItem(void* service, uint16_t handle) {
    const size_t index = handle & 0x3ff;
    if (index == 0x3ff) return {};
    const auto positions = member<void*>(service, 8);
    const auto info = member<void*>(service, 0x18);
    if (!positions || !info) return {};
    const auto equipment = member<uint16_t>(info, index * 16) & 0x7ff;
    if (!equipment) return {};
    return Pickable{service, handle, static_cast<uint16_t>(equipment), member<Vec3>(positions, index * 16)};
}
bool active(const Request& current, std::byte* plugin, uint64_t now) {
    return current.plugin && current.plugin == plugin && now >= current.started && now - current.started < 1200;
}
void finished(const Request& current) {
    std::lock_guard lock(mutex);
    if (request.plugin == current.plugin && request.started == current.started) request = {};
}
bool offer(std::byte* plugin, void* result, const uint16_t* handles, uint32_t count, uint32_t player,
           const Position* origin, uint16_t preferred, bool automatic) {
    Request current;
    { std::lock_guard lock(mutex); current = request; }
    if (!player && !automatic && active(current, plugin, steadyMilliseconds())) {
        if (stillPresent(plugin, current.item)) {
            // A completed pull gives the native swap prompt one reachable
            // candidate. Inventory rules, reservation and removal stay in MGSV.
            const Position contact{current.item.position};
            if (originalOffer(plugin, result, &current.item.handle, 1, player, &contact, current.item.handle, false))
                return true;
        }
        finished(current);
    }
    return originalOffer(plugin, result, handles, count, player, origin, preferred, automatic);
}
void update(std::byte* plugin, uint32_t player) {
    if (!player) {
        Request current;
        { std::lock_guard lock(mutex); current = request; }
        const auto now = steadyMilliseconds();
        if (active(current, plugin, now)) {
            bool selected = false;
            if (member<uint8_t>(plugin, 0xc4) == 1) {
                auto playerSystem = member<void*>(member<void*>(plugin, 8), 0x138);
                auto actions = member<void*>(playerSystem, 0xd0);
                alignas(16) std::array<std::byte, 0x70> action{};
                selected = method<Selected>(actions, 0x40)(actions, plugin, 1, action.data())
                    && member<uint32_t>(action.data(), 0x2c) == 0x28
                    && member<uint16_t>(action.data(), 0x20) == current.item.handle;
            }
            std::lock_guard lock(mutex);
            if (request.started == current.started && request.plugin == plugin) request.selectedAt = selected ? now : 0;
        }
    }
    originalUpdate(plugin, player);
}
}

std::optional<Pickable> findPickable(std::byte* plugin, const Position& center, float radius,
                                     Vec3 origin, Vec3 direction, float limit) {
    if (!installed.load(std::memory_order_acquire)) return {};
    auto service = member<void*>(plugin, 0x68);
    if (!service) return {};
    std::array<uint16_t, 4> ids{};
    const auto count = method<Query>(service, 0)(service, ids.data(), 4, &center, radius, false);
    if (count > ids.size()) return {};
    std::optional<Pickable> best;
    for (uint32_t i = 0; i < count; ++i) {
        auto item = readItem(service, ids[i]);
        if (!item) continue;
        const auto delta = item->position - origin;
        const auto distance = dot(delta, direction);
        const auto lateral = delta - direction * distance;
        const float width = .28f + .012f * distance;
        if (distance >= .3f && distance <= limit && dot(lateral,lateral) <= width * width) {
            best = item;
            limit = distance;
        }
    }
    return best;
}
bool stillPresent(std::byte* plugin, const Pickable& item) {
    if (item.service != member<void*>(plugin, 0x68)) return false;
    std::array<uint16_t,4> ids{};
    const Position center{item.position};
    const auto count = method<Query>(item.service, 0)(item.service, ids.data(), 4, &center, .18f, false);
    if (count > ids.size()) return false;
    const auto end = ids.begin()+count;
    if (std::find(ids.begin(), end, item.handle) == end) return false;
    const auto live = readItem(item.service, item.handle);
    if (!live || live->equipment != item.equipment) return false;
    const auto delta = live->position - item.position;
    return dot(delta,delta) <= .18f*.18f;
}
void pullPickable(std::byte* plugin, const Pickable& item, uintptr_t owner, uint64_t activation, uint64_t epoch) {
    std::lock_guard lock(mutex);
    request = {plugin, item, owner, activation, epoch, steadyMilliseconds()};
}
bool pickupPressed(uintptr_t owner, uint64_t activation, uint64_t epoch, uint64_t now, bool holding) {
    std::lock_guard lock(mutex);
    if (!holding || !request.plugin || owner != request.owner
        || activation != request.activation || epoch != request.epoch) {
        request = {};
        return false;
    }
    // The game worker can publish between the XR timestamp and this poll.
    if (now < request.started) return false;
    if (now - request.started >= 1200) { request = {}; return false; }
    return request.selectedAt && now >= request.selectedAt && now - request.selectedAt <= 45;
}
void installPickableOffer(uintptr_t base) {
    const auto target = reinterpret_cast<void*>(base + 0x120f2a0);
    const auto tick = reinterpret_cast<void*>(base + 0x120f930);
    constexpr uint8_t offerStart[]{0x40,0x57,0x41,0x54,0x41,0x56,0x48,0x81,0xec,0xd0,0,0,0};
    constexpr uint8_t tickStart[]{0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x57,0x41,0x56,0x41,0x57};
    if (std::memcmp(target,offerStart,sizeof(offerStart)) || std::memcmp(tick,tickStart,sizeof(tickStart))
        || std::memcmp(reinterpret_cast<void*>(base+0x120ec7a),"\xff\x10",2)
        || MH_CreateHook(target,reinterpret_cast<void*>(&offer),reinterpret_cast<void**>(&originalOffer)) != MH_OK
        || MH_CreateHook(tick,reinterpret_cast<void*>(&update),reinterpret_cast<void**>(&originalUpdate)) != MH_OK
        || MH_EnableHook(tick) != MH_OK || MH_EnableHook(target) != MH_OK)
        throw std::runtime_error("native pickable offer contract differs");
    installed.store(true,std::memory_order_release);
}
}
