#pragma once
#include "core.hpp"
#include <array>
#include <cstddef>
#include <optional>
#include <span>

namespace mgs5vr {
// Cabin-local, metre-sized rigid objects. Identity is the cassette index, never
// a rack location. The immutable snapshot travels with the camera publication.
enum class CabinTapeState : uint8_t { resting, falling, held, guiding, seated, ejecting, presented, pulling };
struct CabinTape {
    Pose pose{};
    Vec3 velocity{},angularVelocity{};
    CabinTapeState state{CabinTapeState::resting};
    int hand{-1};
};
struct CabinHand {
    Pose pose{}; bool tracked{}; float grip{},trigger{};
    Vec3 indexTip{}; bool indexTipTracked{};
};
struct CabinLayout {
    Pose room{},seat{},player{},slot{},board{};
    Vec3 seatHalf{.250f,.035f,.180f},eject{};
    float floor{-1.1f};
    uint64_t generation{};
    bool verified{};
};
// Derived from the owned uth0_intr0 seat and board, with the native helicopter
// transform at (0,1200,0). The camera anchor is sampled by the game thread.
CabinLayout nativeCabinLayout(Pose worldOrigin,uint64_t generation) noexcept;
CabinLayout cabinDefaultLayout() noexcept;
struct CabinTapeGrip {
    Pose tapeInGrip{};
    uint64_t acquiredAt{};
    bool allowGuide{};
    Pose palmInGrip{}; // Rendered pinch relative to the original tracked grip.
};
struct CabinTapeContact {
    Pose correction{};
    uint64_t acquiredAt{};
    int tape{-1};
    bool atLatch{};
};
using CabinTapeContacts=std::array<CabinTapeContact,2>;
struct CabinBenchFrame {
    std::array<CabinTape,6> tapes{};
    std::array<CabinTapeGrip,2> grips{};
    Pose player{};
    int hovered{-1},inserted{-1},activated{-1};
    // Hover is per hand. The two hands may approach different tapes.
    std::array<int,2> nearTape{{-1,-1}};
    bool ejectPressed{},playPressed{},nearEject{},nearPlay{},playReady{},blocked{};
    float ejectTravel{},playTravel{};
    uint8_t hapticMask{},touchMask{};
    float lidOpen{1};
    CabinLayout layout{};
};
bool cabinTapeAtLatch(const CabinTape& tape,const CabinLayout& layout) noexcept;
// Deck-local key opposite the authored Eject switch. Both use the player's
// +Z face, independent of the door's hinge angle.
inline constexpr Vec3 cabinPlayKey{-.035f,.039f,.020f};
// Raw and solved grips must come from the same rig sample, in cabin space.
// The rendered tape always starts from its original contact, never the last
// frame's corrected pose. This also preserves a near-edge grip when turning it.
void joinCabinTape(CabinTape& tape,const CabinBenchFrame& bench,Pose solvedPalm) noexcept;
CabinTapeContact cabinTapeContact(const CabinBenchFrame& bench,std::size_t side,Pose input,Pose solved) noexcept;
struct CabinBox { Vec3 center{},half{}; };
enum class CabinPropKind : uint8_t { tape, camera, marker, paper, notes };
struct CabinPropId {
    CabinPropKind kind{};
    uint32_t index{};
    bool operator==(const CabinPropId&) const = default;
};
struct CabinPullTarget { CabinPropId id; Pose pose; Vec3 half; };
struct CabinPullInput {
    std::array<std::optional<CabinPropId>,2> take{};
    uint64_t generation{};
    uint8_t hapticMask{};
};
class CabinPullGesture {
public:
    // All poses are in the authored cabin model's metre coordinates.
    std::optional<CabinPropId> update(Pose grip,Pose aim,float squeeze,bool available,
        std::span<const CabinPullTarget> props,uint64_t now,bool& lockPulse);
private:
    std::optional<CabinPropId> target_;
    Vec3 start_{},back_{};
    uint64_t started_{},last_{};
    bool armed_{};
};
enum class CabinPullStep { flying, caught, blocked };
struct CabinPullFlight {
    Vec3 origin{};
    uint64_t started{},last{},generation{};
    float duration{};
    void begin(Vec3 position,uint64_t now,uint64_t scene) noexcept;
    CabinPullStep advance(Vec3& position,Vec3 catchPosition,Vec3 catchOffset,uint64_t now,uint64_t scene) noexcept;
};
inline constexpr Vec3 cabinTapeHalf{.05f,.031875f,.005414f};
inline constexpr float cabinTapeMass=.045f;
inline constexpr Vec3 cabinNativePlayer{.57275230f,-2.19787509f,-1.11045077f};
inline constexpr Vec3 cabinNativePlayerHalf{.0555f,.047f,.0162f};
inline constexpr Pose cabinNativeSeat{{},{0,-2.375f,-1.0675f}};
// Plane fitted to 301 owned uth0_pho00 left-wall vertices; 19 mm inward
// clears their irregular photo layers so new paper rests on their front.
inline constexpr Pose cabinNativeBoard{{.0810f,.70245f,-.0810f,.70245f},{-.9165f,-1.6743f,-1.145f}};
inline constexpr Vec3 cabinBoardHalf{.205f,.235f,.01f};
float cabinNativeSupportHeight(Vec3 roomPoint) noexcept;
void containCabinProp(Vec3& point,Vec3& velocity,Vec3 extent) noexcept;
// Compatibility helpers describe the measured native seat; no new tray is drawn.
CabinBox cabinBench() noexcept;
Pose cabinPlayerPose() noexcept;
Pose cabinSlotPose() noexcept;
Pose cabinCarrierPose(Pose player,float lidOpen) noexcept;
Vec3 cabinEjectButton() noexcept;
std::array<Pose,6> cabinTapeHomes() noexcept;

class CabinProps {
public:
    CabinBenchFrame update(const std::array<CabinHand,2>& hands,uint64_t now,
        CabinLayout layout=cabinDefaultLayout(),const CabinPullInput& pull={},const CabinTapeContacts& contacts={},
        bool playEnabled=false);
    void reset() noexcept;
private:
    void step(float dt);
    CabinBenchFrame frame_{};
    std::array<bool,2> grabbed_{},triggered_{};
    std::array<bool,2> grabArmed_{};
    std::array<bool,2> buttonContact_{};
    std::array<bool,2> playApproach_{};
    std::array<bool,2> atLatch_{};
    std::array<int,2> proximity_{{-1,-1}};
    std::array<bool,2> pullNeedsClear_{};
    std::array<Pose,2> rawHeldPose_{};
    std::array<bool,2> palmSeen_{};
    std::array<CabinPullFlight,2> pullFlight_{};
    std::array<Quat,6> seatedOrientation_{};
    Pose insertionOffset_{};
    uint64_t lastTime_{};
    float insertionTime_{},ejectionTime_{};
    bool initialized_{},activationSent_{};
};
}
