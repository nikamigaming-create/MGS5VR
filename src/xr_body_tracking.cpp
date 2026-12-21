#include "mgs5vr/xr_body_tracking.hpp"
#include "mgs5vr/log.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <mutex>
#include <string_view>

namespace mgs5vr {
namespace {
std::mutex bodyOverrideMutex;
std::optional<TrackedUpperBody> bodyOverrideSample;
uint64_t bodyOverrideExpiresMs{};
}
void publishBodyTrackingOverride(const TrackedUpperBody& sample, uint64_t expiresMs) {
    std::lock_guard lock(bodyOverrideMutex);
    bodyOverrideSample = sample;
    bodyOverrideExpiresMs = expiresMs;
}
void clearBodyTrackingOverride() {
    std::lock_guard lock(bodyOverrideMutex);
    bodyOverrideSample.reset();
    bodyOverrideExpiresMs = 0;
}
std::optional<TrackedUpperBody> bodyTrackingOverrideSnapshot(uint64_t nowMs) {
    std::lock_guard lock(bodyOverrideMutex);
    if (!bodyOverrideSample || nowMs > bodyOverrideExpiresMs) {
        bodyOverrideSample.reset();
        bodyOverrideExpiresMs = 0;
        return {};
    }
    return bodyOverrideSample;
}
}

namespace mgs5vr::openxr {
namespace {
// Our pinned SDK predates the META extension. Keep its wire types local.
#ifndef XR_META_body_tracking_fidelity
constexpr char XR_META_BODY_TRACKING_FIDELITY_EXTENSION_NAME[] = "XR_META_body_tracking_fidelity";
constexpr auto XR_TYPE_BODY_TRACKING_FIDELITY_STATUS_META = static_cast<XrStructureType>(1000284000);
enum XrBodyTrackingFidelityMETA {
    XR_BODY_TRACKING_FIDELITY_HIGH_META = 2,
    XR_BODY_TRACKING_FIDELITY_MAX_ENUM_META = 0x7fffffff
};
struct XrBodyTrackingFidelityStatusMETA {
    XrStructureType type;
    void* next;
    XrBodyTrackingFidelityMETA fidelity;
};
using PFN_xrRequestBodyTrackingFidelityMETA =
    XrResult (XRAPI_PTR *)(XrBodyTrackerFB, XrBodyTrackingFidelityMETA);
#endif

template<class Function>
bool loadFunction(XrInstance instance, const char* name, Function& function) {
    PFN_xrVoidFunction address{};
    if (XR_FAILED(xrGetInstanceProcAddr(instance, name, &address)) || !address) return false;
    function = reinterpret_cast<Function>(address);
    return true;
}
}

bool enableBodyTrackingExtensions(std::span<const XrExtensionProperties> advertised,
                                  std::vector<const char*>& enabled) {
    const auto exposed = [&](std::string_view name) {
        return std::ranges::any_of(advertised, [&](const auto& extension) {
            return name == extension.extensionName;
        });
    };
    if (!exposed(XR_FB_BODY_TRACKING_EXTENSION_NAME) ||
        !exposed(XR_META_BODY_TRACKING_FIDELITY_EXTENSION_NAME)) return false;
    enabled.push_back(XR_FB_BODY_TRACKING_EXTENSION_NAME);
    enabled.push_back(XR_META_BODY_TRACKING_FIDELITY_EXTENSION_NAME);
    return true;
}

bool supportsBodyTracking(XrInstance instance, XrSystemId system) {
    XrSystemBodyTrackingPropertiesFB body{XR_TYPE_SYSTEM_BODY_TRACKING_PROPERTIES_FB};
    XrSystemProperties properties{XR_TYPE_SYSTEM_PROPERTIES, &body};
    return XR_SUCCEEDED(xrGetSystemProperties(instance, system, &properties)) && body.supportsBodyTracking;
}

BodyTracker::BodyTracker(XrInstance instance, XrSession session) {
    status_.enabled = true;
    status_.available = true;
    status_.state = BodyTrackingState::tracker_failed;
    PFN_xrCreateBodyTrackerFB create{};
    PFN_xrRequestBodyTrackingFidelityMETA request{};
    if (!loadFunction(instance, "xrCreateBodyTrackerFB", create) ||
        !loadFunction(instance, "xrDestroyBodyTrackerFB", destroy_) ||
        !loadFunction(instance, "xrLocateBodyJointsFB", locate_) ||
        !loadFunction(instance, "xrRequestBodyTrackingFidelityMETA", request)) {
        log("OpenXR body tracking entry points unavailable");
        return;
    }
    XrBodyTrackerCreateInfoFB info{XR_TYPE_BODY_TRACKER_CREATE_INFO_FB, nullptr, XR_BODY_JOINT_SET_DEFAULT_FB};
    XrBodyTrackerFB candidate{XR_NULL_HANDLE};
    const auto result = create(session, &info, &candidate);
    if (XR_FAILED(result) || !candidate) {
        log("OpenXR body tracker creation result=" + std::to_string(result));
        return;
    }
    tracker_ = candidate;
    status_.state = BodyTrackingState::inactive;
    const auto requested = request(tracker_, XR_BODY_TRACKING_FIDELITY_HIGH_META);
    log("OpenXR high-fidelity body tracking request result=" + std::to_string(requested));
}

BodyTracker::~BodyTracker() {
    if (tracker_) destroy_(tracker_);
}

void BodyTracker::recordState(BodyTrackingStatus next) {
    status_ = next;
    if (!hasLoggedState_ || next.state != lastLoggedState_) {
        hasLoggedState_ = true;
        lastLoggedState_ = next.state;
        log(std::string("OpenXR IOBT state=") + std::string(bodyTrackingStateName(next.state))
            + " fidelity=" + std::to_string(next.fidelity)
            + " confidence=" + std::to_string(next.confidence)
            + " age_ms=" + std::to_string(next.ageMs)
            + " missing_mask=" + std::to_string(unsigned(next.missingJointMask)));
    }
}

std::optional<TrackedUpperBody> BodyTracker::locate(XrSpace space, XrTime predictedTime) {
    BodyTrackingStatus next{};
    next.enabled = true;
    next.available = true;
    if (!tracker_) {
        next.state = BodyTrackingState::tracker_failed;
        recordState(next);
        return {};
    }
    if (!space || predictedTime <= 0) {
        next.state = BodyTrackingState::inactive;
        recordState(next);
        return {};
    }
    std::array<XrBodyJointLocationFB, XR_BODY_JOINT_COUNT_FB> joints{};
    XrBodyTrackingFidelityStatusMETA fidelity{XR_TYPE_BODY_TRACKING_FIDELITY_STATUS_META, nullptr,
                                              XR_BODY_TRACKING_FIDELITY_MAX_ENUM_META};
    XrBodyJointLocationsFB locations{XR_TYPE_BODY_JOINT_LOCATIONS_FB, &fidelity};
    locations.jointCount = static_cast<uint32_t>(joints.size());
    locations.jointLocations = joints.data();
    const XrBodyJointsLocateInfoFB info{XR_TYPE_BODY_JOINTS_LOCATE_INFO_FB, nullptr, space, predictedTime};
    if (XR_FAILED(locate_(tracker_, &info, &locations)) || !locations.isActive || locations.jointCount != joints.size()) {
        next.state = BodyTrackingState::inactive;
        recordState(next);
        return {};
    }
    next.fidelity = static_cast<int32_t>(fidelity.fidelity);
    next.confidence = std::isfinite(locations.confidence) ? locations.confidence : 0.f;
    next.ageMs = locations.time > 0 ? (predictedTime - locations.time) / 1'000'000 : -1;
    if (fidelity.fidelity != XR_BODY_TRACKING_FIDELITY_HIGH_META) {
        next.state = BodyTrackingState::low_fidelity;
        recordState(next);
        return {};
    }
    if (!std::isfinite(locations.confidence) || locations.confidence < .5f || locations.confidence > 1.f) {
        next.state = BodyTrackingState::low_confidence;
        recordState(next);
        return {};
    }
    // Wired Quest Link streams onboard Quest 3 IOBT samples with pipeline
    // latency relative to predictedDisplayTime. Allow up to 150 ms before
    // rejecting a sample as stale.
    if (locations.time <= 0 || std::abs(locations.time - predictedTime) > 150'000'000) {
        next.state = BodyTrackingState::stale;
        recordState(next);
        return {};
    }

    // Upper-arm and lower-arm origins are the shoulder and elbow pivots.
    // The neck contributes a torso direction and may be an inferred position.
    constexpr std::array indices{XR_BODY_JOINT_CHEST_FB, XR_BODY_JOINT_NECK_FB,
        XR_BODY_JOINT_LEFT_ARM_UPPER_FB, XR_BODY_JOINT_RIGHT_ARM_UPPER_FB,
        XR_BODY_JOINT_LEFT_ARM_LOWER_FB, XR_BODY_JOINT_RIGHT_ARM_LOWER_FB};
    std::array<Vec3, indices.size()> points{};
    uint8_t missingMask{};
    for (size_t index = 0; index < indices.size(); ++index) {
        const auto jointId = indices[index];
        const auto& joint = joints[jointId];
        const auto flags = jointId == XR_BODY_JOINT_NECK_FB ? XR_SPACE_LOCATION_POSITION_VALID_BIT
            : XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_POSITION_TRACKED_BIT;
        if ((joint.locationFlags & flags) != flags) {
            missingMask |= static_cast<uint8_t>(1u << index);
            continue;
        }
        const auto& position = joint.pose.position;
        points[index] = {position.x, position.y, position.z};
        if (!valid(Pose{{}, points[index]})) missingMask |= static_cast<uint8_t>(1u << index);
    }
    if (missingMask) {
        next.state = BodyTrackingState::untracked_joint;
        next.missingJointMask = missingMask;
        recordState(next);
        return {};
    }
    next.state = BodyTrackingState::active;
    next.active = true;
    recordState(next);
    return TrackedUpperBody{points[0], points[1], {points[2], points[3]}, {points[4], points[5]}};
}
}
