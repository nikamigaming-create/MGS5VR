#pragma once
#include "body_draw.hpp"
#include <span>
#include <string_view>

namespace mgs5vr {

// Inputs are world poses from one completed skin. A tracked torso has already
// been fitted by solveSpine. Feeding raw XR joints here would apply it twice.
struct GearLegs {
    Pose leftThigh,rightThigh;
    Vec3 rightKnee;
};
struct GearSkeleton {
    Pose chest;
    Vec3 clavicleCenter;
    float spineLength{};
    std::optional<Pose> pelvis;
    std::optional<GearLegs> legs;
    uint64_t garment{};
};
struct GearLayout {
    Pose drawReference,belt,itemPicker,binocular,idroid;
    std::optional<Pose> holster;
    PouchContents contents{};
    bool cargoPockets{};
};
inline constexpr uint64_t leatherJacketGarment=0x84a0c8208601c0f4ull;
// The same equipment can have different stow and carry origins. Only the
// solved skin uses these transforms. A draw still measures actual hand travel.
Pose pocketMesh(Pose mount,unsigned equipment);
std::optional<Pose> supportHandleInPalm(unsigned equipment);
inline constexpr std::array<float,5> supportHandleCurl{.50f,.98f,.90f,.90f,.87f};
inline constexpr uint64_t geistReceiver=0x84a3f7e45cc8c385ull;
// The HG10 rail and FL01 share a measured, forward-opening channel.
inline constexpr uint64_t lightFL01=0x84a2122e7711fb8bull;
inline constexpr std::string_view lightFL01Path="Assets/tpp/weapon/flt/Scenes/fl01_main0_def.fmdl";
inline constexpr std::string_view lightFL01Digest="aa73dd186f958c1340ecb859a8292ce60e2d791bad762de8ebc72c15d0f44050";
inline constexpr std::string_view lightFL01Diffuse="Assets/tpp/weapon/flt/Pictures/fl01_main0_def_c00_bsm.dds";
std::optional<GearLayout> fitFieldGear(const GearSkeleton& bones,const std::array<unsigned,16>& pockets);

// The visible receiver and the squeeze socket have different origins. Keep
// this calibration in one place through fitting, partial draw and handoff.
inline constexpr Pose sidearmInHolster{{.70710678f,0,0,.70710678f},{0,.012f,-.039f}};
inline constexpr Pose gripInSidearm{{},{0,-.030f,-.059f}};
struct HolsteredSidearm {Pose receiver,grip;};
struct SidearmProfile {
    uint64_t code;
    Vec3 grip;
    float rise,offset,width,depth;
    std::string_view path,digest,diffuse;
    // Thicker liners grow away from the same attachment on the leg.
    Pose seat() const {return {sidearmInHolster.orientation,{.034f*(width-1.f),rise,offset}};}
};
std::span<const SidearmProfile> holsterProfiles();
const SidearmProfile* sidearmProfile(uint64_t code);
HolsteredSidearm fitSidearm(Pose holster,uint64_t code=geistReceiver);
// Guide the hand before arm IK. Once the weapon clears the lip, the
// normal native Ready chain takes over. No second weapon is spawned.
struct SidearmGuide {Pose palm,receiver;float lift;};
std::optional<SidearmGuide> guideSidearm(const ReceiverPull& pull,Pose holster,Pose controller);
std::optional<Pose> carriedSidearm(const ReceiverPull& pull,const MountedReceiver& current,Pose palm);

// One spatial winner per hand. Physical contacts take precedence over the
// optional taught gestures. All distances are metres in the same skin.
enum class GearKind { none, compartment, receiver, device };
struct GearTarget {
    GearKind kind{};
    size_t index{};
    float distanceSquared{};
};
inline constexpr float compartmentReach=.065f,receiverReach=.09f,deviceReach=.085f;
GearTarget nearestGear(size_t side,Vec3 palm,const PouchContents& contents,
                       const std::array<MountedReceiver,6>& receivers,
                       std::optional<Pose> device,Vec3 deviceSocket);
}
