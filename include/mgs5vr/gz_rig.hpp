#pragma once
#include "gz_player.hpp"
#include "head_camera.hpp"
namespace mgs5vr {
struct GzInputState {
    bool enabled{};
    uintptr_t camera{},playerOwner{};
    std::optional<GzMenuState> menu;
    std::optional<bool> basicAction;
};
std::optional<GzMenuState> gzMenuState() noexcept;
GzInputState gzInputState() noexcept;

inline StereoDeliveryOwner gzDeliveryOwner(const GzInputState& input,const HeadCameraStatus& status,
                                           const ControllerFrame& controls,bool tracking) noexcept {
    if(!input.enabled||!input.menu||input.menu->pause||input.camera!=status.sourceCamera
       ||input.playerOwner!=status.sourcePlayerOwner||input.menu->idroid!=status.nativeMenuOpen
       ||input.menu->idroid!=status.nativeIdroidOpen)return {};
    return trackedDeliveryOwner(status,controls,tracking,true);
}

// Closing the native map clears the rig before the first field skin arrives.
// Do not let that camera-only draw replace the last joined pair, even when
// its pixels would meet the ordinary 150 ms deadline. Pause and non-player
// views still use their own presentation paths.
inline bool mayReplayGzStereo(const HeadCameraSample& sample,const StereoDeliveryOwner& owner) noexcept {
    const auto& controls=sample.controllers;
    if(!trackedSceneControls(controls)||controls.nativeGamepad
       ||(sample.menuOpen&&(!sample.menuIdroid||!controls.handheldMenus)))return true;
    return sample.rigSequence&&owner.complete();
}

// GZ can move the camera just ahead of its skin on a weapon raise/lower.
// This can bridge only that short interval with an already admitted pair.
// A new camera, player, menu, tracking gap or clock discontinuity disarms it.
class GzWeaponHandoff {
public:
    void observe(const GzInputState& input,const HeadCameraStatus& status,bool gameplay,
                 bool ready,uint64_t now) noexcept {
        if(!gameplay||!input.enabled||!input.menu||input.menu->pause||input.menu->idroid
           ||!status.active||!status.activation||!input.camera||!input.playerOwner
           ||input.camera!=status.sourceCamera||input.playerOwner!=status.sourcePlayerOwner){
            *this={};return;
        }
        if(!sameOwner(status)||now<sampled_||now-sampled_>150)changed_=0;
        else if(ready!=ready_)changed_=now;
        camera_=input.camera;player_=input.playerOwner;activation_=status.activation;
        ready_=ready;sampled_=now;
    }
    bool mayRetain(const HeadCameraStatus& status,uint64_t now,uint64_t imageTime) const noexcept {
        return sameOwner(status)&&!status.nativeMenuOpen&&shortRigPoseGap(status)
            &&now>=sampled_&&recentHandoffImage(changed_,imageTime,now,500);
    }
private:
    bool sameOwner(const HeadCameraStatus& status) const noexcept {
        return camera_==status.sourceCamera&&player_==status.sourcePlayerOwner&&activation_==status.activation;
    }
    uintptr_t camera_{},player_{};
    uint64_t activation_{},sampled_{},changed_{};
    bool ready_{};
};

// The camera, terminal and skin change on different ticks. Once the native
// camera has closed the map, the admitted eyes identify the exact handset
// generation that may cover the first field pose mismatch. No input history
// can extend the image deadline or turn a rejected draw into a new frame.
inline bool mayRetainGzMap(const GzInputState& input,const HeadCameraStatus& camera,
                           const ControllerFrame& controls,const EyeFrame& admitted,uint64_t now) noexcept {
    if(!shortRigPoseGap(camera)||camera.nativeMenuOpen||camera.nativeIdroidOpen||camera.menuGeneration<2
       ||!camera.activation||admitted.activation!=camera.activation||!controls.handheldMenus
       ||!trackedSceneControls(controls)||controls.nativeGamepad||!input.enabled||!input.menu
       ||input.menu->idroid||input.menu->pause||input.camera!=camera.sourceCamera
       ||input.playerOwner!=camera.sourcePlayerOwner||!admitted.sampleTime
       ||now<admitted.sampleTime||now-admitted.sampleTime>250)return false;
    const StereoDeliveryOwner priorMap{camera.sourceCamera,camera.sourcePlayerOwner,
        controls.referenceEpoch,controls.presentationEpoch,camera.menuGeneration-1,true};
    return priorMap.complete()&&admitted.delivery==priorMap;
}
void installGzRig(uintptr_t base);
void observeGzRigCamera(uintptr_t identity,const std::optional<GzPlayerHead>& player);
void stopGzRig() noexcept;
}
