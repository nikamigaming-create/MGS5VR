#pragma once
#include "controls.hpp"
#include "core.hpp"
#include "gear_contact.hpp"
#include <filesystem>

namespace mgs5vr {
enum class DrawSlot { hip, back, sidearm, support, item };
struct PendingDraw {DrawSlot slot;uintptr_t owner;uint64_t activation,time;unsigned expectedEquipment{};int subIndex{-1};};
struct MountedReceiver {
    Pose world{};
    uintptr_t model{};
    unsigned equipment{};
    DrawSlot slot{};
    bool holstered{};
    uint64_t modelCode{};
};
struct FieldLoadout {
    uintptr_t owner{};
    uint64_t activation{},time{};
    std::array<unsigned,3> weapons{};
    // Native subindices are stable even when an intermediate pocket is empty.
    std::array<unsigned,16> pockets{}; // Support 0..7, Items 0..7
    std::array<int,3> rounds{-1,-1,-1}; // Unknown must never look like an empty chamber.
    int currentSupport{-1};
    std::array<int,3> launcherRounds{-1,-1,-1};
};
struct PouchEntry { unsigned equipment{}; Pose world{}; };
using PouchContents=std::array<PouchEntry,16>;
struct PouchGrip {size_t index{};unsigned equipment{};Pose palmFromItem{};float closed{};size_t hand{1};};
struct PouchResult {
    std::optional<PouchGrip> held;
    std::optional<size_t> equip;
    bool pulse{},ownsGrip{};
};
class PouchDraw {
public:
    PouchResult update(const PouchContents& contents,Pose palm,bool available,bool grip,uint64_t now,
                       size_t first=0,size_t end=16);
    bool holding() const {return held_.has_value();}
private:
    GearContact contact_;
    std::optional<PouchGrip> held_;
    size_t candidate_{16};
    uint64_t last_{},grabbedAt_{};
    bool pulled_{};
};
void publishFieldLoadout(FieldLoadout loadout);
std::optional<FieldLoadout> fieldLoadout(uintptr_t owner,uint64_t activation,uint64_t now);
struct ReceiverGrab {
    std::optional<MountedReceiver> acquired,equip;
    bool pulse{},waiting{};
    // Once the exact assembly is selected, its own Ready input is needed
    // to complete the handoff. Fire remains gated until Ready and release.
    bool allowReady{};
};
struct ReceiverPull {
    MountedReceiver mount;
    Pose palmAtContact;
    uint64_t time{};
    std::optional<Pose> controllerAtContact;
    std::optional<Vec3> trackingAtContact;
    float trackingTravel{.125f};
};
// Preserve the hand's exact contact with the native receiver until MGSV's
// ready animation takes the assembly. A changed native mount wins immediately.
std::optional<Pose> pulledReceiver(const ReceiverPull& pull,Pose palm,Pose nativeMount,uint64_t now);
// Receivers and palm are native world poses copied together from one skin.
class ReceiverContact {
public:
    ReceiverGrab update(const std::array<MountedReceiver,6>& mounts,Vec3 palm,bool grip,
                        unsigned equipped,uint64_t now,bool weaponReady=true,float trackingTravel=.125f);
private:
    GearContact contact_;
    uintptr_t candidate_{};
    std::optional<MountedReceiver> holstered_;
    Vec3 contactInMount_{};
    unsigned pending_{};
    uint64_t pressedAt_{};
    bool rejected_{};
};
struct DeviceDraw {
    bool pulse{},equip{},ownsHand{};
    std::optional<Pose> palmFromDevice;
};
class DeviceHolster {
public:
    bool holding() const { return inPalm_.has_value(); }
    DeviceDraw update(uintptr_t owner,std::optional<Pose> mount,Vec3 socket,Pose palm,bool grip,uint64_t now);
private:
    GearContact contact_;
    std::optional<Pose> inPalm_;
    Vec3 startInMount_{};
    uintptr_t owner_{};
    std::optional<uint64_t> requested_;
};
void requestBodyDraw(PendingDraw draw);
std::optional<PendingDraw> takeBodyDraw();
void cancelBodyDraw(bool rightHandOnly=false);
struct DrawGesture {
    std::optional<DrawSlot> draw, teach;
    bool ownsGrip{};
};

// Positions are in metres in the fitted torso's upright tracking convention.
class BodyDraw {
public:
    void configure(const ControlBindings& controls);
    DrawGesture update(bool eligible,bool grip,Vec3 position,uint64_t owner,uint64_t epoch,
                       std::optional<Vec3> trackedGrip={});
    bool savePosition(DrawSlot slot,Vec3 position,const std::filesystem::path& path,std::string& error);
    bool atSupport(Vec3 position) const;
    float firearmDistanceSquared(Vec3 position) const;
    bool pullingFirearm() const { return pending_ && *pending_ != DrawSlot::support; }
    bool enabled() const {return enabled_;}
    bool teaching() const {return teach_!=0;}
    void reset();
private:
    std::optional<DrawSlot> nearest(Vec3 position) const;
    std::array<Vec3,4> positions_{};
    int teach_{};
    bool enabled_{},armed_{},pressed_{};
    uint64_t owner_{},epoch_{};
    std::optional<DrawSlot> pending_;
    std::optional<DrawSlot> neutralSlot_;
    std::optional<Vec3> neutralGrip_,pullGrip_;
    Vec3 neutralPalm_{};
    Vec3 start_{};
};
}
