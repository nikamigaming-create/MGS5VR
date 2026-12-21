#include "mgs5vr/field_collection.hpp"
#include "field_pickable.hpp"
#include "mgs5vr/optic_markers.hpp"
#include "mgs5vr/log.hpp"
#include <MinHook.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <mutex>
#include <stdexcept>
#include <string>

namespace mgs5vr {
namespace {
// Native collectible offer and harvest in the English TPP 1.0.15.4 player plugin.
using field::Position;
struct alignas(16) Collection {
    Position position;
    uint32_t uid{};
    uint16_t index{};
    uint8_t type{},flags{};
};
static_assert(offsetof(Collection,index)==0x14 && offsetof(Collection,type)==0x16);
using Offer=bool(*)(std::byte*,void*,uint32_t,const Position*,const Position*,float,uint32_t);
using Find=bool(*)(void*,const Position*,float,uint32_t,Collection*);
using Inspect=bool(*)(void*,uint32_t,Collection*,uint8_t);
using Harvest=void(*)(std::byte*,uint32_t);
Offer ordinaryOffer{};
Find findNearby{};
Inspect inspect{};
Harvest harvest{};

struct Hand {
    uintptr_t player{};
    uint64_t activation{},epoch{},sample{};
    float squeeze{};
    Pose aim{};
    Vec3 localGrip{},localForward{};
};
std::mutex handMutex;
Hand latestHand;

struct Pull {
    Hand start;
    Collection target;
    void* service{};
    std::optional<field::Pickable> pickable;
};
// The game can ask more than once per pose, including on another worker.
std::mutex gestureMutex;
std::optional<Pull> pull;
Hand last;
bool armed{};
float length(Vec3 v){return std::sqrt(dot(v,v));}
bool resource(uint8_t type){
    return type==1||type==2||(type>=7&&type<=46)||(type>=100&&type<=109);
}
bool visible(Vec3 from,Vec3 target){
    std::optional<Vec3> hit;
    return fieldSurface(from,target,hit)&&(!hit||length(*hit-from)+.12f>=length(target-from));
}
std::optional<Pull> selectTarget(std::byte* plugin,void* service,const Hand& hand){
    const auto direction=rotate(hand.aim.orientation,{0,0,-1});
    const auto origin=hand.aim.position+direction*.12f;
    constexpr float reach=12.f;
    std::optional<Vec3> obstruction;
    if(!fieldSurface(origin,origin+direction*reach,obstruction))return {};
    const float limit=obstruction?std::min(reach,length(*obstruction-origin)+.12f):reach;
    // Only on a new squeeze. The game performs its own spatial lookup and
    // excludes unavailable locators. The first resource along the hand ray wins.
    for(float along=.5f;along<limit+.5f;along+=1.f){
        const Position probe{origin+direction*std::min(along,limit)};
        auto item=field::findPickable(plugin,probe,.82f,origin,direction,limit);
        if(item&&!visible(origin,item->position+Vec3{0,.06f,0}))item.reset();
        std::optional<Pull> picked;
        if(item)picked=Pull{hand,{},service,item};
        Collection candidate{},live{};
        if(!findNearby(service,&probe,.82f,0xfff,&candidate)||!resource(candidate.type)
           ||!inspect(service,candidate.index,&live,1)||candidate.uid!=live.uid||candidate.type!=live.type){
            if(picked)return picked;
            continue;
        }
        const auto target=live.position.xyz+Vec3{0,.14f,0},delta=target-origin;
        const float distance=dot(delta,direction);
        if(distance>=.3f&&distance<=limit&&length(delta-direction*distance)<=.28f+.012f*distance
           &&(!item||distance<dot(item->position-origin,direction))&&visible(origin,target))
            return Pull{hand,live,service,{}};
        if(picked)return picked;
    }
    return {};
}
void updateGlove(std::byte* plugin,uint32_t playerId,const Position* player,const Hand& hand){
    const auto now=steadyMilliseconds();
    if(!hand.player||now<hand.sample||now-hand.sample>120||length(player->xyz-hand.aim.position)>2.3f){
        last={};armed=false;pull.reset();return;
    }
    if(hand.sample==last.sample&&hand.activation==last.activation&&hand.player==last.player)return;
    if(hand.player!=last.player||hand.activation!=last.activation||hand.epoch!=last.epoch
       ||hand.sample<last.sample||hand.sample-last.sample>120){
        armed=false;pull.reset();
    }
    last=hand;
    if(hand.squeeze<=.25f){armed=true;pull.reset();return;}
    void* service{};
    std::memcpy(&service,plugin+0x78,sizeof(service));
    if(!service){pull.reset();return;}
    if(armed&&hand.squeeze>.55f){
        armed=false;
        if(auto target=selectTarget(plugin,service,hand)){
            pull=*target;
            rumbleMailbox().publish({.23f,0,now});
        }
        return;
    }
    if(!pull)return;
    const auto selected=*pull;
    const auto elapsed=hand.sample-selected.start.sample;
    const auto motion=hand.localGrip-selected.start.localGrip;
    const auto back=-dot(motion,selected.start.localForward);
    if(service!=selected.service||elapsed>420||back<-.07f||
       length(motion+selected.start.localForward*back)>.12f){pull.reset();return;}
    if(back<.105f||back<.0006f*float(elapsed))return;
    pull.reset();
    if(selected.pickable){
        const auto& item=*selected.pickable;
        if(field::stillPresent(plugin,item)&&visible(hand.aim.position,item.position+Vec3{0,.06f,0}))
            field::pullPickable(plugin,item,hand.player,hand.activation,hand.epoch);
        return;
    }
    Collection current{};
    if(!inspect(service,selected.target.index,&current,1)||current.uid!=selected.target.uid
       ||current.type!=selected.target.type||length(current.position.xyz-selected.target.position.xyz)>.15f
       ||!visible(hand.aim.position,current.position.xyz+Vec3{0,.14f,0}))return;
    // Ask the actual player plugin to qualify this locator through its normal
    // offer routine. Preserve its pending local prompt while the glove uses it.
    std::array<std::byte,24> localCandidate{};
    std::memcpy(localCandidate.data(),plugin+0xa0,localCandidate.size());
    const auto localKind=plugin[0xc4];
    alignas(16) std::array<std::byte,0x40> offer{};
    const bool accepted=ordinaryOffer(plugin,offer.data(),playerId,player,&current.position,.15f,current.index);
    uint32_t uid{};uint16_t index{};
    std::memcpy(&uid,plugin+0xb0,sizeof(uid));
    std::memcpy(&index,plugin+0xb4,sizeof(index));
    if(accepted&&index==current.index&&uid==current.uid&&std::to_integer<uint8_t>(plugin[0xb6])==current.type){
        harvest(plugin,playerId);
        rumbleMailbox().publish({.45f,0,now});
        log("Field glove native harvest type="+std::to_string(current.type)+" uid="+std::to_string(uid));
    }
    std::memcpy(plugin+0xa0,localCandidate.data(),localCandidate.size());
    plugin[0xc4]=localKind;
}
bool offerCollection(std::byte* plugin,void* result,uint32_t playerId,const Position* player,
                     const Position* search,float radius,uint32_t preferred){
    if(playerId==0&&player){
        Hand hand;
        {std::lock_guard lock(handMutex);hand=latestHand;}
        std::unique_lock lock(gestureMutex,std::try_to_lock);
        if(lock.owns_lock())updateGlove(plugin,playerId,player,hand);
    }
    return ordinaryOffer(plugin,result,playerId,player,search,radius,preferred);
}
}

void publishFieldCollectionHand(const HeadCameraSample& frame){
    const auto& controls=frame.controllers;
    const auto& left=controls.hands[0];
    Hand hand;
    if(frame.applied&&frame.playerOwner&&frame.stereoTracked&&controls.presentationFocused&&!frame.menuOpen
       &&!controls.frontEnd&&!controls.loading&&!controls.cabinPlay&&!controls.cabinTransit&&!controls.scriptedDemo
       &&!controls.vehicleControls&&!controls.nativeActionControls&&!controls.nativeGamepad&&!controls.weaponReady
       &&!controls.commandControls&&!controls.equipmentOpen&&!controls.optic.active&&!controls.cameraWorldFrozen
       &&!frame.idroidDeviceTracked&&!frame.rocketArmGuidance&&left.gripTracked&&left.aimTracked){
        hand={frame.playerOwner,frame.activation,controls.referenceEpoch,frame.sampleTime,left.squeeze,
            nativeTrackedPose(frame.nativePose,frame.headPose,left.aim),left.grip.position,rotate(left.aim.orientation,{0,0,-1})};
    }
    std::lock_guard lock(handMutex);latestHand=hand;
}
void installFieldCollection(uintptr_t base){
    const auto signature=[base](uintptr_t rva,std::initializer_list<uint8_t> bytes){
        return std::memcmp(reinterpret_cast<void*>(base+rva),bytes.begin(),bytes.size())==0;
    };
    if(!signature(0x120ef90,{0x40,0x53,0x55,0x56,0x57,0x48,0x81,0xec,0xa8,0,0,0})
       ||!signature(0x120f00d,{0xff,0x10,0x84,0xc0})||!signature(0xd4d5a0,{0x48,0x8b,0xc4,0x55,0x56,0x57})
       ||!signature(0xd4d410,{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18})
       ||!signature(0x12091a0,{0x48,0x89,0x5c,0x24,0x20,0x56,0x57,0x41,0x56}))
        throw std::runtime_error("native collectible contract differs");
    findNearby=reinterpret_cast<Find>(base+0xd4d5a0);
    inspect=reinterpret_cast<Inspect>(base+0xd4d410);
    harvest=reinterpret_cast<Harvest>(base+0x12091a0);
    const auto target=reinterpret_cast<void*>(base+0x120ef90);
    if(MH_CreateHook(target,reinterpret_cast<void*>(&offerCollection),reinterpret_cast<void**>(&ordinaryOffer))!=MH_OK
       ||MH_EnableHook(target)!=MH_OK)throw std::runtime_error("native collectible offer hook failed");
    field::installPickableOffer(base);
}
}
