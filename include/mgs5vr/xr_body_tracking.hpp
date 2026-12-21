#pragma once

#include "arm_ik.hpp"
#include <openxr/openxr.h>
#include <span>
#include <vector>

namespace mgs5vr::openxr {

bool enableBodyTrackingExtensions(std::span<const XrExtensionProperties> advertised,
                                  std::vector<const char*>& enabled);
bool supportsBodyTracking(XrInstance instance, XrSystemId system);

// Owns one session's tracker. Destroy it before destroying its OpenXR session.
class BodyTracker {
public:
    BodyTracker(XrInstance instance, XrSession session);
    ~BodyTracker();
    BodyTracker(const BodyTracker&) = delete;
    BodyTracker& operator=(const BodyTracker&) = delete;

    std::optional<TrackedUpperBody> locate(XrSpace space, XrTime predictedTime);
    BodyTrackingStatus status() const noexcept { return status_; }

private:
    XrBodyTrackerFB tracker_{XR_NULL_HANDLE};
    PFN_xrDestroyBodyTrackerFB destroy_{};
    PFN_xrLocateBodyJointsFB locate_{};
    BodyTrackingStatus status_{};
    BodyTrackingState lastLoggedState_{BodyTrackingState::unavailable};
    bool hasLoggedState_{};
    void recordState(BodyTrackingStatus next);
};

}
