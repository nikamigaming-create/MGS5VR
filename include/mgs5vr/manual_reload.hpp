#pragma once
#include "core.hpp"
#include <span>
#include <string_view>

namespace mgs5vr {
// Local FOX model axes in metres. A weapon faces +Z. The magazine transform
// comes from the actual assembly, including a customized receiver or magazine.
enum class ReloadAction { none, slide, handle, bolt, pump, cylinder, hinge, tube, breech };
enum class Feed { magazine, drum, belt, shell, loader, projectile };
struct ReloadJoint {
    uint32_t name;
    Vec3 bind;
};
struct ReceiverProfile {
    uint64_t code;
    ReloadAction action;
    std::span<const ReloadJoint> joints;
    Vec3 contact;
    float stroke;
    std::string_view name;
};
struct PouchShape {
    float left,right,depth,bottom;
    float centerZ{};
    bool enclosed{};
};
struct AmmoProfile {
    uint64_t code;
    Feed feed;
    Vec3 grip,axis; // magazine-local grip and unit vector toward the chamber
    float seatingDepth;
    Vec3 halfSize;
    PouchShape pouch;
    std::string_view path,digest,diffuse;
};
std::span<const ReceiverProfile> reloadReceivers();
std::span<const AmmoProfile> reloadAmmunition();
const AmmoProfile* findAmmo(uint64_t code);
const ReceiverProfile* findReceiver(uint64_t code);
// Standalone launchers carry their only feed on a fitted child. Never
// redirect a rifle to its optional secondary attachment.
struct LauncherFeed {
    uint64_t receiver,barrel,ammo;
    Vec3 mount,socket; // carrier-local mount and barrel-local round
    bool front;
    std::string_view model;
};
std::span<const LauncherFeed> launcherFeeds();
const LauncherFeed* findLauncherFeed(uint64_t receiver,uint64_t barrel);
bool standaloneLauncher(uint64_t receiver);
std::optional<Pose> launcherSocket(const LauncherFeed& feed,Pose mount);
// A visual displacement relative to the receiver bind pose. Never advance
// a gameplay state or accumulate displacement from a preceding palette.
Pose reloadArticulation(const ReceiverProfile& receiver,float fraction);
// Only accept a fresh, named publication at its authored bind position.
std::optional<Pose> posedReloadJoint(const ReceiverProfile& receiver,uint32_t name,
                                    Pose root,Pose published,float fraction);

struct ReloadIdentity {
    uint32_t resource{};
    uint64_t receiver{},ammo{};
    uintptr_t gunModel{},ammoModel{};
    uintptr_t barrelModel{};
    uint64_t barrel{};
    bool hasFeed() const;
    bool operator==(const ReloadIdentity&) const = default;
};
enum class ReloadPhase {
    idle,moving,extracting,empty,lifting,carrying,guided,seated,needAction,pulling,returning,submitted,holdingOld
};
enum class ReloadTouch { none,tab,spare,well,action };
std::string_view reloadPhaseName(ReloadPhase phase);
std::string_view reloadActionName(ReloadAction action);
// TTWVR's seated spare position, in the upright torso's eye convention.
inline constexpr Vec3 defaultAmmoPouch{-.18f,-.45f,-.40f};
struct ReloadPresentation {
    ReloadIdentity id{};
    Vec3 pouchPosition{defaultAmmoPouch};
    ReloadPhase phase{};
    ReloadTouch touch{};
    Pose palmFromAmmo{};
    float slide{},stroke{};
    bool withdrawn{},ownsGrip{},actionOpen{},dry{};
};
std::array<float,5> reloadFingerCurls(const ReloadPresentation& state);
struct ReloadRig {
    ReloadIdentity id{};
    Pose reference,gun,magazine,pouch,tab,spare,spareGrip,well,action,stop;
    Vec3 feedAxis,pullAxis;
    std::optional<Pose> loose;
    ReloadAction type{};
    float seatingDepth{},stroke{};
    bool hideAttached{},openFirst{},mustExtract{},spareVisible{};
    // Only the local calibration can survive a native reload. The receiver,
    // support hand, pouch, socket and both eyes are solved again every frame.
    Pose gunInWrist{};
    Vec3 barrelInGrip{};
    bool seatedCopy{},autoRefill{};
};
// One per carried firearm. FOX can refill a dry weapon before the player
// reaches the pouch. Remember only the last shot on the exact live assembly.
class EmptyChamber {
public:
    bool observe(const ReloadRig& rig,int rounds,bool firing,uint64_t now);
    bool pending(uint32_t resource) const {return pending_&&id_.resource==resource;}
    void reset(){*this={};}
private:
    ReloadIdentity id_{};
    int rounds_{-1};
    uint64_t last_{},trigger_{};
    bool pending_{};
};
struct ReloadGrip {
    ReloadIdentity id;
    Pose gunInWrist;
    Vec3 barrelInGrip;
    bool autoRefill{};
};
class ReloadHandoff {
public:
    std::optional<ReloadGrip> update(const ReloadRig* live,bool submitted,bool manipulating,uint64_t now,
                                     bool lastShot=false);
    void reset(){*this={};}
private:
    std::optional<ReloadGrip> grip_;
    uint64_t began_{},last_{};
    bool engaged_{};
};
bool holdSeatedMagazine(ReloadRig& rig,const ReloadGrip& grip);
// Fit both interaction and rendering to the same completed hand and weapon.
// One world pose is shared by both eyes, including while the mag is on rails.
std::optional<ReloadRig> fitReload(ReloadIdentity id,Pose reference,Pose gun,Pose magSocket,
                                  Pose palm,const ReloadPresentation& state);
bool canCycleAt(const ReloadRig& rig,const ReloadPresentation& state,Pose palm);
struct ReloadInput {
    const ReloadRig* rig{};
    Pose palm{};
    uint64_t now{},sample{};
    int rounds{-1},mode{}; // 0 stock, 1 empty chamber only, 2 always cycle
    bool grip{},firing{},dry{};
};
struct ReloadResult {
    ReloadPresentation state{};
    bool pulse{},park{},blockFire{},submit{},chambered{};
    // An empty chamber blocks a shot. Only an actual reload gesture takes
    // the support hand away from the rifle, equipment or physical iDroid.
    bool usesHand() const {return state.phase!=ReloadPhase::idle;}
};
class ManualReload {
public:
    ReloadResult update(const ReloadInput& input);
    void reset();
    void configure(Vec3 position);
    const ReloadPresentation& state() const {return current_;}
private:
    // Relative to the receiver's socket, so turning or walking cannot
    // manufacture an insertion between two completed skin samples.
    struct Approach {uint64_t sample;float gap;Vec3 radial;};
    std::optional<Approach> approach_;
    ReloadPresentation current_{};
    Vec3 parked_{defaultAmmoPouch},start_{},pickupOffset_{};
    uint64_t last_{},began_{},submitUntil_{},offAxisSince_{};
    int rounds_{-1},mode_{};
    bool armed_{},extended_{};
};
}
