#include "mgs5vr/xr_body_tracking.hpp"
#include <array>
#include <cstring>
#include <stdexcept>
#include <string_view>

namespace {
int requestedFidelity{}, reportedFidelity{2}, destroyed{};
bool active{true}, trackedElbow{true};
float confidence{1.f};
XrDuration age{};
constexpr XrTime displayTime = 1'000'000'000;
struct FidelityResult { XrStructureType type; void* next; int32_t fidelity; };

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
XrResult XRAPI_CALL create(XrSession, const XrBodyTrackerCreateInfoFB* info, XrBodyTrackerFB* tracker) {
    require(info->bodyJointSet == XR_BODY_JOINT_SET_DEFAULT_FB, "unexpected joint set");
    *tracker = reinterpret_cast<XrBodyTrackerFB>(1);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL destroy(XrBodyTrackerFB) { ++destroyed; return XR_SUCCESS; }
XrResult XRAPI_CALL request(XrBodyTrackerFB, int32_t fidelity) {
    requestedFidelity = fidelity;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL locate(XrBodyTrackerFB, const XrBodyJointsLocateInfoFB* info, XrBodyJointLocationsFB* locations) {
    require(info->time == displayTime && locations->jointCount == XR_BODY_JOINT_COUNT_FB, "bad locate request");
    FidelityResult status{};
    std::memcpy(&status, locations->next, sizeof(status));
    require(static_cast<int32_t>(status.type) == 1000284000, "missing META fidelity result");
    status.fidelity = reportedFidelity;
    std::memcpy(locations->next, &status, sizeof(status));
    locations->isActive = active;
    locations->confidence = confidence;
    locations->time = info->time - age;
    for (uint32_t i = 0; i < locations->jointCount; ++i) {
        auto& joint = locations->jointLocations[i];
        joint.locationFlags = XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_POSITION_TRACKED_BIT;
        joint.pose.position.x = static_cast<float>(i) / 100;
    }
    locations->jointLocations[XR_BODY_JOINT_NECK_FB].locationFlags = XR_SPACE_LOCATION_POSITION_VALID_BIT;
    if (!trackedElbow)
        locations->jointLocations[XR_BODY_JOINT_LEFT_ARM_LOWER_FB].locationFlags = XR_SPACE_LOCATION_POSITION_VALID_BIT;
    return XR_SUCCESS;
}
}

XRAPI_ATTR XrResult XRAPI_CALL xrGetInstanceProcAddr(XrInstance, const char* function, PFN_xrVoidFunction* address) {
    const std::string_view name(function);
    if (name == "xrCreateBodyTrackerFB") *address = reinterpret_cast<PFN_xrVoidFunction>(create);
    else if (name == "xrDestroyBodyTrackerFB") *address = reinterpret_cast<PFN_xrVoidFunction>(destroy);
    else if (name == "xrLocateBodyJointsFB") *address = reinterpret_cast<PFN_xrVoidFunction>(locate);
    else if (name == "xrRequestBodyTrackingFidelityMETA") *address = reinterpret_cast<PFN_xrVoidFunction>(request);
    else return XR_ERROR_FUNCTION_UNSUPPORTED;
    return XR_SUCCESS;
}
XRAPI_ATTR XrResult XRAPI_CALL xrGetSystemProperties(XrInstance, XrSystemId, XrSystemProperties* properties) {
    auto* body = static_cast<XrSystemBodyTrackingPropertiesFB*>(properties->next);
    require(body && body->type == XR_TYPE_SYSTEM_BODY_TRACKING_PROPERTIES_FB, "missing system property");
    body->supportsBodyTracking = XR_TRUE;
    return XR_SUCCESS;
}

int main() {
    using namespace mgs5vr::openxr;
    std::array<XrExtensionProperties,2> available{{{XR_TYPE_EXTENSION_PROPERTIES},{XR_TYPE_EXTENSION_PROPERTIES}}};
    strcpy_s(available[0].extensionName, XR_FB_BODY_TRACKING_EXTENSION_NAME);
    strcpy_s(available[1].extensionName, "XR_META_body_tracking_fidelity");
    std::vector<const char*> enabled;
    require(!enableBodyTrackingExtensions(std::span{available}.first(1), enabled) && enabled.empty(),
            "base body tracking alone cannot supply high fidelity");
    require(enableBodyTrackingExtensions(available, enabled) && enabled.size() == 2, "missing extension pair");
    require(supportsBodyTracking(XR_NULL_HANDLE, 1), "system capability unavailable");
    {
        BodyTracker tracker(XR_NULL_HANDLE, XR_NULL_HANDLE);
        const auto read = [&] { return tracker.locate(reinterpret_cast<XrSpace>(1), displayTime); };
        require(requestedFidelity == 2, "high fidelity never requested");
        const auto body = read();
        require(body && body->chest.x == XR_BODY_JOINT_CHEST_FB / 100.f
                && body->shoulders[1].x == XR_BODY_JOINT_RIGHT_ARM_UPPER_FB / 100.f
                && body->elbows[0].x == XR_BODY_JOINT_LEFT_ARM_LOWER_FB / 100.f, "wrong anatomical joints");
        require(tracker.status().state == mgs5vr::BodyTrackingState::active && tracker.status().active, "active status missing");
        age = 100'000'000;
        require(read().has_value() && tracker.status().state == mgs5vr::BodyTrackingState::active,
                "100 ms Quest Link sample age should be accepted");
        age = 0;
        reportedFidelity = 1;
        require(!read() && tracker.status().state == mgs5vr::BodyTrackingState::low_fidelity,
                "request success hid actual low fidelity");
        reportedFidelity = 2; trackedElbow = false;
        require(!read() && tracker.status().state == mgs5vr::BodyTrackingState::untracked_joint
                && tracker.status().missingJointMask != 0, "untracked elbow accepted");
        trackedElbow = true; confidence = .49f;
        require(!read() && tracker.status().state == mgs5vr::BodyTrackingState::low_confidence,
                "low-confidence body accepted");
        confidence = 1; age = 150'000'001;
        require(!read() && tracker.status().state == mgs5vr::BodyTrackingState::stale, "stale body accepted");
        age = 0; active = false;
        require(!read() && tracker.status().state == mgs5vr::BodyTrackingState::inactive, "inactive body accepted");
        active = true;
        require(read().has_value() && tracker.status().state == mgs5vr::BodyTrackingState::active,
                "valid tracking failed to resume");
        mgs5vr::publishBodyTrackingOverride(*body, 5000);
        require(mgs5vr::bodyTrackingOverrideSnapshot(4000).has_value(), "active override missing");
        require(!mgs5vr::bodyTrackingOverrideSnapshot(5001).has_value(), "expired override retained");
        mgs5vr::publishBodyTrackingOverride(*body, 9000);
        mgs5vr::clearBodyTrackingOverride();
        require(!mgs5vr::bodyTrackingOverrideSnapshot(1000).has_value(), "cleared override retained");
    }
    require(destroyed == 1, "tracker lifetime mismatch");
}
