#pragma once
#include "cabin_props.hpp"
#include "gear_contact.hpp"
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace mgs5vr {
struct StudioPoint { float u{},v{}; };
struct StudioStroke { std::vector<StudioPoint> points; };
struct StudioInk { uint64_t revision{}; std::string text; std::vector<StudioStroke> strokes; };
struct StudioPaper {
    uint32_t id{};
    uint64_t photo{};
    Pose pose{}; // Authored helicopter model coordinates, retained across visits.
    Vec3 velocity{};
    int hand{-1};
    bool pinned{};
    // A newly printed field copy is offered at the camera, then goes to the
    // cabin when stowed. Its retained pose always belongs to the cabin.
    bool field{};
    Pose fieldPose{}; // OpenXR LOCAL; transient, never written as a cabin pose.
    std::shared_ptr<const StudioInk> ink;
};
struct StudioHand {
    Pose grip{},aim{};
    bool tracked{},aimTracked{};
    float squeeze{},trigger{};
    Vec3 indexTip{};
    bool indexTipTracked{};
    Pose palmCorrection{}; // Last matched skin sample in LOCAL, never integrated into the grip.
};
enum class StudioControl : uint8_t { back,next,print,erase,live,freeze,count };
enum class StudioFreeze : uint8_t { live,pending,frozen,unavailable };
struct CameraFreezeRequest {bool requested{};uint64_t activation{},referenceEpoch{},at{};};
void requestCameraFreeze(bool requested,uint64_t activation=0,uint64_t referenceEpoch=0) noexcept;
CameraFreezeRequest cameraFreezeRequest() noexcept;
void acknowledgeCameraFreeze(StudioFreeze status,bool owned) noexcept;
StudioFreeze cameraFreezeState() noexcept;
bool cameraWorldFrozen() noexcept;
struct StudioCollection {
    std::vector<StudioPaper> papers;
    std::vector<uint64_t> photos;
    uint64_t selectedPhoto{};
};
struct CabinStudioFrame {
    Pose roomTracking{},camera{},marker{},keyboard{};
    std::optional<Pose> fieldCameraHolster; // LOCAL, from the admitted native body/hip publication.
    std::vector<StudioPaper> papers;
    std::vector<uint64_t> photos; // Digital library. Paper objects are independent.
    int cameraHand{-1},markerHand{-1},editor{-1},hoverKey{-1};
    int hoverControl{-1};
    int pressedControl{-1},pressedKey{-1};
    std::array<std::optional<CabinPropId>,2> nearby{};
    std::array<std::optional<Pose>,2> pinTarget{}; // room-local, the actual release pose
    std::array<Pose,2> palmCorrection{};
    uint32_t writingOn{};
    float filmFeed{1};
    bool shutterDown{};
    uint64_t shutter{},revision{};
    uint64_t lastPhoto{};
    uint64_t selectedPhoto{},confirmPhoto{};
    uint32_t confirmPaper{};
    uint32_t outputPaper{}; // Transient copy retained by the camera's film slot until taken.
    Pose shutterPose{};
    uint8_t inputMask{},hapticMask{},touchMask{};
    uint8_t cameraCandidateMask{},pullingMask{};
    float cameraGripBlend{};
    std::array<float,2> paperGripBlend{};
    bool cabin{},available{},capacityReached{},keyboardOnly{};
    bool review{},freezeRequested{},freezeSupported{};
    StudioFreeze freezeState{StudioFreeze::live};
};
inline constexpr size_t studioPaperLimit=32;
inline constexpr size_t studioPhotoLimit=512;
inline constexpr size_t studioTextLimit=96;
inline constexpr Vec3 studioNotesHome{.775f,-2.207f,-.900f};
// Feet on the case, with clearance for either grip and a fully fed sheet
// between the rollers and the back wall of the cabin.
inline constexpr Vec3 studioCameraHome{.729f,-2.1372f,-1.164f};
inline constexpr Pose studioCameraLens{{},{-.019f,.003f,-.071f}};
// The film slot is on the front (-Z) at y=-.050, z=-.062. A photo
// extends forward from that slot, face up, rather than below the rear finder.
inline constexpr Pose studioCameraPrintPose{{-.70710678f,0,0,.70710678f},{0,-.050f,-.116f}};
inline constexpr Vec3 studioCameraHalf{.094f,.075f,.071f};
// Centers of the anatomical palms sit outside the 93 mm shell edges.
// The two index fingers lie on mirrored mechanical shutters.
inline constexpr Vec3 studioCameraRightGrip{.107f,-.008f,.027f};
inline constexpr Vec3 studioCameraLeftGrip{-.107f,-.008f,.027f};
inline constexpr Vec3 studioShutterCenter(size_t side,bool down=false) noexcept {
    return {side?.073f:-.073f,.028f,down?-.038f:-.041f};
}
inline constexpr Vec3 studioFinderCenter{-.020f,.014f,.0365f};
inline constexpr Vec3 studioStatusCenter{.033f,.014f,.0365f};
inline constexpr float studioFinderHalf=.029f;
inline constexpr Vec3 studioStatusHalf{.020f,.026f,0};
Pose studioFeedPose(float feed) noexcept;
inline constexpr Vec3 studioMarkerHome{.642f,-2.204f,-.938f};
inline constexpr Vec3 studioMarkerHalf{.008f,.008f,.08f};
inline constexpr Vec3 studioPrintHome{.390f,-2.209f,-1.130f};
inline constexpr Vec3 studioBoardCenter=cabinNativeBoard.position;
Vec3 studioPaperHalf(bool photo) noexcept;
inline constexpr float studioPaperThumbCurl=.10f,studioPaperIndexCurl=.88f;
inline constexpr float studioTapeIndexCurl=.83f;
inline constexpr float studioMarkerThumbCurl=.10f,studioMarkerIndexCurl=.70f;
// Paper contact in the anatomical palm, derived from this profile's finger chains.
Pose studioPaperContact(size_t side) noexcept;
Pose studioPaperPalmTransition(Pose grip,Pose sheet,bool photo,size_t side,float blend) noexcept;
Pose studioTapePalmInGrip(const CabinTapeGrip& grip,size_t side,uint64_t now) noexcept;
Pose studioMarkerGrip(size_t side) noexcept;
Pose studioCameraPalm(Pose camera,size_t side) noexcept;
Quat studioCameraThumb(size_t side,size_t joint) noexcept;
Pose studioCameraPalmTransition(Pose grip,Pose camera,size_t side,float blend) noexcept;
// Native anatomical frames in one shared space: +X left, +Y up, +Z forward.
// The mod-authored camera has a -Z lens and rests outside the right hip.
std::optional<Pose> studioFieldCameraHolster(Pose pelvis,Pose rightHip) noexcept;
void joinStudioBody(CabinStudioFrame& frame,Pose pelvis,Pose rightHip);
std::string_view studioKey(size_t index) noexcept;
Pose studioKeyPose(Pose keyboard,size_t index) noexcept;
inline constexpr Vec3 studioKeyHalf{.0215f,.0215f,0};
inline constexpr Vec3 studioChoiceHalf{.116f,.039f,0};
Pose studioEditorKeyPose(const CabinStudioFrame& frame,size_t index) noexcept;
Pose studioControlPose(Pose camera,StudioControl control) noexcept;
std::string_view studioControlLabel(StudioControl control) noexcept;
bool studioControlEnabled(const CabinStudioFrame& frame,StudioControl control) noexcept;
std::string studioWristHint(const CabinStudioFrame& frame);
inline constexpr Vec3 studioControlHalf{.025f,.008f,.002f};
// All arguments use OpenXR LOCAL space. Rejoin held geometry to the palms
// from the completed native skin transaction, including anatomical limits.
void joinStudioHands(CabinStudioFrame& frame,const std::array<Pose,2>& inputGrips,
    const std::array<Pose,2>& renderedPalms,const std::array<bool,2>& tracked);
bool sameStudioObject(const CabinStudioFrame& a,const CabinStudioFrame& b,size_t side) noexcept;
class CabinStudio {
public:
    bool ownsHand(size_t side) const {return (frame_.inputMask&(1u<<side))!=0;}
    std::shared_ptr<const CabinStudioFrame> update(bool allowed,bool cabin,Pose head,Pose roomTracking,
        const std::array<StudioHand,2>& hands,uint64_t now,uint64_t newPhoto=0,
        bool freezeSupported=false,StudioFreeze freeze=StudioFreeze::live,
        std::optional<Pose> fieldCameraHolster={},const CabinPullInput& pull={});
    void restore(std::vector<StudioPaper> papers);
    void restore(StudioCollection collection);
private:
    void print(uint64_t photo,bool field,uint64_t now);
    void control(StudioControl control,uint64_t now);
    void type(size_t key,uint64_t now);
    bool fingerPress(size_t side,int target,float depth,bool trigger) noexcept;
    CabinStudioFrame frame_{};
    std::array<Pose,2> attachment_{};
    std::array<CabinPullFlight,2> pullFlight_{};
    std::array<Pose,2> cameraPickupAttachment_{},cameraPreviousGrip_{};
    std::array<uint64_t,2> cameraPickupTime_{};
    std::array<Pose,2> markerPickupAttachment_{},markerPreviousGrip_{};
    std::array<uint64_t,2> markerPickupTime_{};
    // Each paper starts at its real pickup pose, then settles into the
    // authored finger contact in hand space without losing tracked movement.
    std::array<Pose,2> paperPickupAttachment_{};
    std::array<Pose,2> paperPreviousGrip_{};
    std::array<uint64_t,2> paperPickupTime_{};
    std::array<bool,2> squeezed_{},triggered_{};
    // Deletion, tracking loss and unavailable interaction must not acquire a
    // nearby prop until that hand has physically released its grip.
    std::array<bool,2> releaseAfterPaperDelete_{};
    std::array<bool,2> triggerReleaseRequired_{};
    std::array<bool,2> buttonArmed_{},buttonHeld_{};
    std::array<int,2> tipTarget_{{-1,-1}};
    uint64_t pressedUntil_{},keyUntil_{},feedStart_{};
    std::array<GearContact,2> cameraContact_{};
    uint64_t last_{},lastShot_{},processedPhoto_{};
    uint32_t nextId_{1},writingPaper_{};
    bool initialized_{},cameraDropped_{},markerDropped_{};
    Pose droppedCamera_{};
    Vec3 cameraVelocity_{},markerVelocity_{};
};
}
