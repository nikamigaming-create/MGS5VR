#pragma once
#include "cabin_studio.hpp"
#include <cstdint>
struct ID3D11DeviceContext;
struct ID3D11Texture2D;
namespace mgs5vr {
struct StudioPhotoPixels { uint32_t width{},height{};std::vector<uint32_t> bgra; };
StudioCollection loadCabinStudio();
void saveCabinStudio(std::shared_ptr<const CabinStudioFrame> frame) noexcept;
uint64_t completedStudioPhoto() noexcept;
uint64_t acceptedStudioShutter() noexcept;
// Copy only the independent, camera-posed native scene. Completion is polled
// after native command submission at Present; PNG/state I/O runs off rendering.
bool captureStudioPhoto(ID3D11DeviceContext*,ID3D11Texture2D*,uint64_t shutter) noexcept;
void pollStudioPhoto(ID3D11DeviceContext*) noexcept;
std::shared_ptr<const StudioPhotoPixels> studioPhotoPixels(uint64_t photo);

inline bool studioCameraRequested(const CabinStudioFrame& frame,bool menuOpen,bool opticHeld,bool rocketGuidance) noexcept{
    return frame.available&&frame.cameraHand>=0&&frame.cameraHand<2
        &&!(frame.pullingMask&(1u<<frame.cameraHand))&&!frame.review&&!menuOpen&&!opticHeld&&!rocketGuidance;
}

// The next optic pass can overwrite the shared scene. Borrow its typed view
// only for a matching camera draw, leaving the idle finder texture intact.
template<class View>
View* studioViewfinderSource(const void* cameraScene,const void* sharedScene,View* sharedView,View* idle) noexcept{
    return cameraScene&&cameraScene==sharedScene&&sharedView?sharedView:idle;
}

// A print or gallery can upload a placeholder while a PNG is unavailable.
// Neither surface should redraw it for each eye or require a new selection
// or ink revision when the file becomes readable again.
class StudioPhotoSurface {
public:
    template<class Upload>
    bool update(uint64_t photo,uint64_t revision,uint64_t now,Upload&& upload){
        if(photo!=photo_||revision!=revision_){
            photo_=photo;
            revision_=revision;
            ready_=false;
        }else if(retryAfter_?now<retryAfter_:ready_)return ready_;

        const auto image=photo?studioPhotoPixels(photo):nullptr;
        // Keep the existing caption if a retry still has no photo. Only a
        // successful upload can replace a previous texture.
        const bool uploaded=(!ready_||image)&&upload(image.get());
        if(uploaded)ready_=true;
        retryAfter_=(!uploaded||(photo&&!image))?now+1000:0;
        return ready_;
    }
private:
    uint64_t photo_{},revision_{},retryAfter_{};
    bool ready_{};
};

void stopCabinStudioStore() noexcept;
}
