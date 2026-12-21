#include "mgs5vr/field_gear.hpp"
#include "mgs5vr/arm_ik.hpp"
#include <algorithm>
#include <cmath>

namespace mgs5vr {
Pose pocketMesh(Pose mount,unsigned equipment){
    // These retail meshes have their broad face on the ground in bind pose.
    if((equipment>=391&&equipment<=395)||(equipment>=421&&equipment<=423))
        return compose(mount,Pose{{.70710678f,0,0,.70710678f},{}});
    return mount;
}
std::optional<Pose> supportHandleInPalm(unsigned equipment){
    // World placement pivots are near the middle of the base. Use the
    // midpoint of the exposed bar on each carried FMDL instead (metres).
    Vec3 bar{};
    if(equipment>=421&&equipment<=423)bar={0,.010f,.209f};       // pt03
    else if(equipment>=417&&equipment<=419)bar={0,.005f,.204f}; // pt04
    else if(equipment>=425&&equipment<=427)bar={0,.023f,.206f}; // pt06
    else return {};
    // Mesh X crosses the knuckles. The body hangs past the curled fingers
    // along palm -Y, away from the wrist, even during a complete wrist roll.
    constexpr Pose contact{{-.5f,.5f,.5f,.5f},{-.025f,-.025f,-.002f}};
    return compose(contact,Pose{{},bar*-1.f});
}
std::optional<GearLayout> fitFieldGear(const GearSkeleton& bones,const std::array<unsigned,16>& pockets){
    const auto heading=nativeTorsoHeading(bones.chest);
    if(!heading||!valid(Pose{{},bones.clavicleCenter})||!std::isfinite(bones.spineLength)
       ||(bones.pelvis&&!valid(*bones.pelvis)))return {};
    // FOX gear faces +Z. VR equipment authoring and saved draw coordinates
    // face -Z. Only saved gestures and the arms-only fallback stay upright.
    constexpr Pose faceViewer{{0,1,0,0},{}};
    const auto upright=compose(Pose{*heading,bones.clavicleCenter},faceViewer);
    const auto sternum=bones.pelvis?compose(Pose{bones.chest.orientation,bones.clavicleCenter},faceViewer):upright;
    GearLayout fit{};
    fit.drawReference=compose(upright,Pose{{},{0,.18f,-.16f}});
    fit.binocular=compose(sternum,Pose{{},{.07f,-.12f,-.14f}});
    fit.idroid=compose(sternum,Pose{{},{-.19f,-.16f,-.14f}});
    const float drop=std::clamp(bones.spineLength,.30f,.48f);
    fit.belt=bones.pelvis?compose(*bones.pelvis,faceViewer):compose(upright,Pose{{},{0,-drop,-.10f}});
    fit.itemPicker=compose(fit.belt,Pose{{},{-.16f,.015f,-.105f}});
    if(bones.legs&&valid(bones.legs->leftThigh)&&valid(bones.legs->rightThigh)){
        const auto& legs=*bones.legs;
        fit.holster=thighHolster(legs.leftThigh.position,legs.rightThigh.position,legs.rightKnee);
        fit.cargoPockets=fit.holster&&bones.pelvis&&bones.garment==leatherJacketGarment;
    }
    for(size_t i=0;i<pockets.size();++i){
        if(!pockets[i])continue;
        Pose mount;
        const bool support=i<8;
        if(fit.cargoPockets){
            // Closed trouser pockets have no individual exterior models.
            // Preserve each native subindex, including holes in the loadout.
            const auto& thigh=support?bones.legs->rightThigh:bones.legs->leftThigh;
            const float row=i%8<4?-.10f:-.19f;
            const float depth=-.052f+.044f*static_cast<float>(i%4);
            mount=compose(thigh,Pose{{},{support?-.105f:.105f,row,depth}});
        }else{
            const float angle=.34f+.46f*static_cast<float>(i%4);
            const float side=support?1.f:-1.f;
            const float halfYaw=-side*angle*.5f;
            mount=compose(fit.belt,Pose{{0,std::sin(halfYaw),0,std::cos(halfYaw)},
                {side*.235f*std::sin(angle),i%8<4?.045f:-.045f,-.185f*std::cos(angle)}});
        }
        fit.contents[i]={pockets[i],mount};
    }
    return fit;
}
namespace {
#include "sidearm_profiles.inc"
}
std::span<const SidearmProfile> holsterProfiles(){return sidearms;}
const SidearmProfile* sidearmProfile(uint64_t code){
    for(const auto& item:sidearms)if(item.code==code)return &item;
    return nullptr;
}
HolsteredSidearm fitSidearm(Pose holster,uint64_t code){
    const auto profile=sidearmProfile(code);
    const auto receiver=compose(holster,profile?profile->seat():sidearmInHolster);
    return {receiver,compose(receiver,profile?Pose{{},profile->grip}:gripInSidearm)};
}
std::optional<SidearmGuide> guideSidearm(const ReceiverPull& pull,Pose holster,Pose controller){
    const auto profile=sidearmProfile(pull.mount.modelCode);
    if(!pull.mount.holstered||pull.mount.slot!=DrawSlot::sidearm||!profile
       ||!valid(holster)||!valid(controller)||!valid(pull.palmAtContact)||!valid(pull.mount.world)
       ||!pull.controllerAtContact||!valid(*pull.controllerAtContact))return {};
    const auto start=compose(pull.mount.world,inverse(fitSidearm({},profile->code).grip));
    const auto delta=relativePose(holster,controller).position-relativePose(start,*pull.controllerAtContact).position;
    // A crouched thigh can be nearly horizontal. Accept either a lift
    // toward the chest or a pull along the actual opening, never a push
    // into the bottom or a wrist rotation in place.
    const float upward=std::max(delta.y,rotate(holster.orientation,delta).y);
    const float lift=std::clamp(std::min({std::sqrt(dot(delta,delta)),upward*1.4f,pull.trackingTravel}),0.f,.125f);
    const auto raised=compose(holster,Pose{{},{0,lift,0}});
    return SidearmGuide{compose(raised,relativePose(start,pull.palmAtContact)),
                        compose(raised,profile->seat()),lift};
}
std::optional<Pose> carriedSidearm(const ReceiverPull& pull,const MountedReceiver& current,Pose palm){
    if(!current.holstered||!pull.mount.holstered||!current.model||!current.equipment
       ||current.model!=pull.mount.model||current.equipment!=pull.mount.equipment||current.modelCode!=pull.mount.modelCode
       ||current.slot!=DrawSlot::sidearm||pull.mount.slot!=current.slot
       ||!valid(palm)||!valid(pull.palmAtContact)||!valid(pull.mount.world))return {};
    const auto profile=sidearmProfile(current.modelCode);
    if(pull.controllerAtContact&&profile){
        // The final arm may have been limited by the elbow or a surface.
        // Only its actual travel along the well may lift the visible mesh.
        const auto gripInHolster=fitSidearm({},profile->code).grip;
        const auto start=compose(pull.mount.world,inverse(gripInHolster));
        const auto holster=compose(current.world,inverse(gripInHolster));
        const auto delta=relativePose(holster,palm).position-relativePose(start,pull.palmAtContact).position;
        const float lift=std::clamp(std::min(delta.y,pull.trackingTravel),0.f,.125f);
        return compose(holster,compose(Pose{{},{0,lift,0}},profile->seat()));
    }
    const auto grip=compose(palm,relativePose(pull.palmAtContact,pull.mount.world));
    return compose(grip,inverse(profile?Pose{{},profile->grip}:gripInSidearm));
}
GearTarget nearestGear(size_t side,Vec3 palm,const PouchContents& contents,
                       const std::array<MountedReceiver,6>& receivers,std::optional<Pose> device,Vec3 socket){
    GearTarget result{};
    if(side>1||!valid(Pose{{},palm}))return result;
    const auto test=[&](GearKind kind,size_t i,Pose pose,float reach){
        if(!valid(pose))return;
        const auto delta=pose.position-palm;
        const float distance=dot(delta,delta);
        if(distance<reach*reach&&(result.kind==GearKind::none||distance<result.distanceSquared))
            result={kind,i,distance};
    };
    if(side)for(size_t i=0;i<receivers.size();++i){
        const auto& gun=receivers[i];
        if(gun.model&&gun.equipment)test(GearKind::receiver,i,gun.world,receiverReach);
    }
    for(size_t i=side?0:8;i<(side?8:16);++i)
        if(contents[i].equipment)test(GearKind::compartment,i,contents[i].world,compartmentReach);
    if(device)test(GearKind::device,side,compose(*device,Pose{{},socket}),deviceReach);
    return result;
}
}
