#include "mgs5vr/small_animal.hpp"
#include "mgs5vr/arm_ik.hpp"
#include "mgs5vr/input_bridge.hpp"
#include "mgs5vr/log.hpp"
#include "mgs5vr/opening_selector.hpp"
#include "mgs5vr/cabin_rat_realization.hpp"
#include "mgs5vr/ui_renderer.hpp"
#include <MinHook.h>
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <sstream>
#include <stdexcept>

namespace mgs5vr {
namespace {
uintptr_t base{};
std::atomic_bool enabled{};
struct NativeRatSelection {uint16_t* entries{};uint32_t count{};};
using SelectRats=void(*)(void*,NativeRatSelection*,const NativeRatSelection*);
SelectRats originalSelectRats{};
std::atomic_uint64_t cabinSelections{};
std::atomic_uint64_t cabinContact{};
struct Hands {HeadCameraSample frame;std::array<Pose,2> palms;HandContacts contacts;};
std::mutex handsMutex,animalsMutex;
Hands hands;
struct Animal {
    uintptr_t module{},model{},root{},metadata{};
    uint32_t logical{},slot{};
    Pose pose{};
    uint64_t seen{};
};
std::array<Animal,64> animals;
std::array<std::atomic_uintptr_t,64> activeModels;
std::atomic_uint activeCount{};
struct Carry {
    uintptr_t module{},model{};
    uint32_t logical{};
    unsigned hand{};
    Pose ground{},pose{};
    uint64_t began{},contact{},lowered{},activation{},cooldown{},lastUsable{};
    bool held{},lifted{},cabin{},gripArmed{};
} carry;
struct ReleasedContact {
    uintptr_t module{},model{};
    uint32_t logical{};
    Vec3 position{};
} releasedContact;
uint64_t skinUpdates{};
uint64_t lastRuntimeReport{};
template<class T> T read(uintptr_t address){
    T out{};SIZE_T n{};
    if(address)ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(address),&out,sizeof(out),&n);
    return n==sizeof(out)?out:T{};
}
template<class T> void put(uintptr_t address,const T& value){std::memcpy(reinterpret_cast<void*>(address),&value,sizeof(value));}
float length(Vec3 p){return std::sqrt(dot(p,p));}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
Vec3 unit(Vec3 p){return p*(1.f/std::max(length(p),.001f));}
std::array<float,16> matrix(Pose p){
    const auto x=rotate(p.orientation,{1,0,0}),y=rotate(p.orientation,{0,1,0}),z=rotate(p.orientation,{0,0,1});
    return {x.x,x.y,x.z,0,y.x,y.y,y.z,0,z.x,z.y,z.z,0,p.position.x,p.position.y,p.position.z,1};
}
Hands latestHands(){std::lock_guard lock(handsMutex);return hands;}
bool contextAllowed(const Hands& sample){
    const auto& f=sample.frame;const auto s=headCamera().status();
    return enabled.load()&&f.controllers.allowAnimalTouch&&!s.nativeMenuOpen&&!f.menuOpen&&!f.controllers.weaponReady
        &&!f.controllers.vehicleControls&&!f.controllers.optic.held&&!f.controllers.commandControls
        &&!f.controllers.equipmentOpen&&!f.controllers.avatarEditor&&!f.controllers.openingNativeMenu
        &&(!f.controllers.frontEnd||f.controllers.cabinPlay||f.controllers.openingSelector);
}
bool eligible(const Hands& sample,uint64_t now){
    const auto& f=sample.frame;const auto s=headCamera().status();
    return contextAllowed(sample)&&s.active&&f.applied&&f.activation==s.activation
        &&now>=f.sampleTime&&now-f.sampleTime<150;
}
bool cabinContains(const HeadCameraSample& frame,Vec3 world){
    const auto& bounds=frame.controllers.cabinBounds;
    const auto distance=world-frame.nativePose.position;
    return cabinRatContactContains(bounds,world)&&dot(distance,distance)<=36.f;
}
bool propOwnsHand(const ControllerFrame& controls,unsigned side){
    const auto bit=1u<<side;
    return (controls.studio&&(controls.studio->inputMask&bit))
        ||(controls.openingPropsActive&&std::any_of(controls.openingBench.tapes.begin(),
            controls.openingBench.tapes.end(),[side](const auto& tape){return tape.hand==static_cast<int>(side);}));
}
void selectRats(void* nativeSelector,NativeRatSelection* output,const NativeRatSelection* previous){
    originalSelectRats(nativeSelector,output,previous);
    if(!enabled.load()||!output||output->count||!output->entries)return;
    if(!nativeCabinPlay()&&!nativeTitleCabinMode())return;
    const auto frame=headCamera().publishedRigFrame(steadyMilliseconds());
    if(!frame||!frame->applied||!frame->controllers.presentationFocused)return;
    const auto& controls=frame->controllers;
    CabinRatSelectionContext context;
    context.freshFrame=true;context.nativeCabin=nativeCabinPlay();context.nativeTitle=nativeTitleCabinMode();
    context.frontEnd=controls.frontEnd;context.cabinPlay=controls.cabinPlay;
    context.openingBackend=controls.openingBackend;context.openingSelector=controls.openingSelector;
    context.openingNativeMenu=controls.openingNativeMenu;context.loading=controls.loading;
    context.avatarEditor=controls.avatarEditor;context.authoredCamera=controls.authoredCamera;
    context.scriptedDemo=controls.scriptedDemo||nativeScriptedDemoActive();
    context.nativeGamepad=controls.nativeGamepad||nativeGamepadActive();
    context.bounds=controls.cabinBounds;context.head=frame->nativePose.position;
    // Reject every field selector before traversing native actor data.
    if((!context.nativeCabin&&!context.nativeTitle)||context.loading||context.avatarEditor
        ||context.authoredCamera||context.scriptedDemo||context.nativeGamepad)return;
    const auto selector=reinterpret_cast<uintptr_t>(nativeSelector);
    if(read<uintptr_t>(selector)!=base+0x230b618)return;
    const auto registry=read<uintptr_t>(base+0x2c389a0);
    const auto pool=read<uintptr_t>(read<uintptr_t>(read<uintptr_t>(registry+0x30+33*8)+8)+0x20);
    const auto poolReference=read<uintptr_t>(pool+0x48);
    const auto module=read<uintptr_t>(poolReference+0x10)+0x20;
    if(read<uintptr_t>(module)!=base+0x23d9410||read<uintptr_t>(selector+8)!=poolReference
        ||read<uintptr_t>(selector+0x10)!=module
        ||read<uintptr_t>(read<uintptr_t>(module+0xc8)+0x10)+0x20!=selector
        ||read<uint64_t>(module+0x38)!=0xe0abbca053cf1501ull)return;
    const auto metadata=read<uintptr_t>(module+8),locators=read<uintptr_t>(module+0x108);
    context.logicalCount=read<uint8_t>(selector+0x18);context.capacity=read<uint8_t>(selector+0x19);
    if(!metadata||!locators||context.logicalCount!=2||context.capacity!=2
        ||read<uint32_t>(metadata+0x40)!=2||read<uint32_t>(metadata+0x44)!=2
        ||read<uint32_t>(read<uintptr_t>(module+0x10)+0x14)!=2)return;
    // Reuse the selector's native global-stop and per-rat NPC/enable methods.
    const auto manager=read<uintptr_t>(read<uintptr_t>(base+0x2c3a8a0)+8);
    const auto services=read<uintptr_t>(manager+0x98),status=read<uintptr_t>(services+0xf8);
    const auto statusMethod=read<uintptr_t>(read<uintptr_t>(status));
    const auto eligibility=read<uintptr_t>(read<uintptr_t>(module)+0x18);
    const auto provider=read<uintptr_t>(services+8),providerMethod=read<uintptr_t>(read<uintptr_t>(provider));
    if(statusMethod!=base+0x53eb20||eligibility!=base+0xc3d800||providerMethod!=base+0xa1a6d0)return;
    context.nativeStopped=reinterpret_cast<bool(*)(uintptr_t,uint8_t)>(statusMethod)(status,21);
    if(context.nativeStopped)return;
    const auto spatial=reinterpret_cast<uintptr_t(*)(uintptr_t)>(providerMethod)(provider);
    if(read<uintptr_t>(spatial)!=base+0x20e2a10)return;
    const auto spatialTable=read<uintptr_t>(spatial);
    if(read<uintptr_t>(spatialTable+0x38)!=base+0x15f890
        ||read<uintptr_t>(spatialTable+0x40)!=base+0x15f350)return;
    std::array<int32_t,4> grid{};std::array<int32_t,3> focus{};
    reinterpret_cast<void(*)(uintptr_t,int32_t*)>(base+0x15f890)(spatial,grid.data());
    reinterpret_cast<void(*)(uintptr_t,int32_t*,int32_t*,int32_t*)>(base+0x15f350)
        (spatial,&focus[0],&focus[2],&focus[1]);
    const auto positions=read<uintptr_t>(metadata+0x20),enabledBits=read<uintptr_t>(metadata);
    if(!positions||!enabledBits||grid[2]<=0||grid[3]<=0)return;
    std::array<CabinRatCandidate,2> rats{};
    for(size_t i=0;i<rats.size();++i){
        auto& rat=rats[i];const auto locator=locators+i*40;
        rat.locator=read<uint32_t>(read<uintptr_t>(locator)+0x10);rat.route=read<uint32_t>(locator+0x10);
        rat.position=read<Vec3>(positions+i*16);rat.enabled=(read<uint8_t>(enabledBits)&(1u<<i))!=0;
        rat.nativeEligible=reinterpret_cast<bool(*)(uintptr_t,uint32_t)>(eligibility)(module,static_cast<uint32_t>(i));
        // Native new-candidate grid inclusion has a 32 m boundary margin.
        rat.outsideNativeGrid=rat.position.x<float(grid[0])+32.f||rat.position.z<float(grid[1])+32.f
            ||rat.position.x>float(grid[0])+float(grid[2])-32.f||rat.position.z>float(grid[1])+float(grid[3])-32.f;
        const auto delta=rat.position-Vec3{float(focus[0]),float(focus[1]),float(focus[2])};
        rat.nativeDistanceSquared=dot(delta,delta);
    }
    context.ownedSelector=true;context.nativeCount=output->count;
    if(const auto selection=cabinRatSelection(context,rats)){
        for(uint32_t i=0;i<selection->count;++i)output->entries[i]=selection->indices[i];
        output->count=selection->count;
        // Native realization consumes this list; no skin, position, enable,
        // grid or eligibility metadata is written by the fallback.
        if(cabinSelections.fetch_add(1)==0)log("Owned cabin rat locators admitted outside unavailable field grid");
    }
}
Vec3 palmNormal(const Hands& h,unsigned side){return rotate(h.palms[side].orientation,{side?-1.f:1.f,0,0});}
Pose perch(const Hands& h,unsigned side){
    // The anatomical grip has -Y wrist-to-knuckles, -X out of the right palm
    // (+X on the left). The rat's native +Y is up and +Z faces its nose.
    const auto y=unit(palmNormal(h,side));
    const auto forward=rotate(h.palms[side].orientation,{0,-1,0});
    const auto z=unit(forward-y*dot(forward,y)),x=unit(cross(y,z));
    const auto p=h.palms[side].position+y*.022f+z*.035f;
    return nativeAffinePose({x.x,x.y,x.z,0,y.x,y.y,y.z,0,z.x,z.y,z.z,0,p.x,p.y,p.z,1}).value_or(Pose{{},p});
}
std::optional<Vec3> floorAt(Vec3 p,float ceiling){
    if(!valid(Pose{{},p})||!std::isfinite(ceiling)||!read<uintptr_t>(base+0x2c79710))return {};
    struct alignas(16) V {float x,y,z,w;};
    alignas(16) std::array<std::byte,0x250> query{};
    using Init=void*(*)(void*,uint32_t);
    using Ray=uint32_t(*)(void*,uint32_t,const V*,const V*,float);
    using Value=void*(*)(const void*,V*);
    reinterpret_cast<Init>(base+0xa0fb50)(query.data(),0);
    const uint64_t layers=0x800,filter=0x80000006;
    std::memcpy(query.data(),&layers,8);std::memcpy(query.data()+0x18,&filter,8);
    const V start{p.x,ceiling,p.z,0},end{p.x,ceiling-5,p.z,0};
    if(!reinterpret_cast<Ray>(base+0x1b9b130)(query.data(),0x04000700,&start,&end,0))return {};
    const auto q=reinterpret_cast<uintptr_t>(query.data());
    const auto count=read<uint32_t>(q+0x60);const auto index=read<int32_t>(q+0x64);
    if(!count||count>5||index<0||uint32_t(index)>=count)return {};
    V hit{},normal{};const auto record=query.data()+0x70+index*0x60;
    reinterpret_cast<Value>(base+0x1b9a5d0)(record,&hit);
    reinterpret_cast<Value>(base+0x1b99910)(record,&normal);
    if(normal.y<.65f||hit.y>ceiling+.01f||hit.y<end.y-.01f)return {};
    return Vec3{hit.x,hit.y,hit.z};
}
std::optional<Animal> identify(uintptr_t character,uint32_t index){
    if(read<uintptr_t>(character)!=base+0x22f36c0)return {};
    const auto module=read<uintptr_t>(character+0x60);
    if(read<uintptr_t>(module)!=base+0x23d9410)return {};
    const auto metadata=read<uintptr_t>(module+8),controller=read<uintptr_t>(character+8);
    if(read<uintptr_t>(controller)!=base+0x22e6070)return {};
    const auto count=read<uint32_t>(metadata+0x44),first=read<uint32_t>(controller+0xc);
    if(count>64||index>=count||index<first||index-first>=read<uint32_t>(controller+8))return {};
    const auto logical=read<uint16_t>(read<uintptr_t>(metadata+0x28)+index*2);
    const auto flags=read<uintptr_t>(module+0x10);
    if(logical>=read<uint32_t>(metadata+0x40)||logical>=read<uint32_t>(flags+0x14)
       ||(read<uint32_t>(read<uintptr_t>(flags+8)+logical*4)&0x6d0))return {};
    const auto record=read<uintptr_t>(controller+0x10)+(index-first)*0xc0ull;
    const auto root=read<uintptr_t>(record+0x60)+0x10,model=read<uintptr_t>(record+0x68);
    if(read<uintptr_t>(root)!=base+0x24c8ef0||read<uintptr_t>(model)!=base+0x20f4d90)return {};
    const auto pose=nativeAffinePose(read<std::array<float,16>>(model+0xa0));
    if(!pose)return {};
    return Animal{module,model,root,metadata,logical,index,*pose,steadyMilliseconds()};
}
void place(const Animal& a,Pose target){
    // This runs in this animal's skin transaction, after native movement.
    // Native queries and the skin share one root.
    const auto nativeRoot=read<Vec3>(a.root+0x10);
    const auto logicalPosition=read<uintptr_t>(a.metadata+0x20)+a.logical*16;
    const auto translatedLogical=translatedRatLogicalPosition(read<Vec3>(logicalPosition),nativeRoot,target.position);
    const auto delta=target.position-nativeRoot;
    put(a.root+0x20,read<Vec3>(a.root+0x20)+delta);
    put(a.root+0x10,target.position);
    put(a.root+0x60,target.orientation);put(a.root+0x80,target.orientation);
    put(a.root+0xe0,matrix(target));
    put(a.model+0x60,target.position);put(a.model+0xa0,matrix(target));
    put(logicalPosition,translatedLogical);
}
bool owns(const Animal& a){return carry.model==a.model&&carry.module==a.module&&carry.logical==a.logical;}
void release(const Animal& a,const char* reason,uint64_t now){
    place(a,carry.ground);
    releasedContact={a.module,a.model,a.logical,carry.ground.position};
    log("Small animal released id="+std::to_string(a.logical)+" reason="+reason);
    carry={};carry.cooldown=now+1800;cabinContact.store(0);
}
void observe(const Animal& a,const Hands& h){
    std::lock_guard lock(animalsMutex);
    const auto now=steadyMilliseconds();const bool usable=eligible(h,now);
    auto it=std::find_if(animals.begin(),animals.end(),[&](const auto& p){return p.model==a.model;});
    if(it==animals.end())it=std::min_element(animals.begin(),animals.end(),[](const auto& x,const auto& y){return x.seen<y.seen;});
    *it=a;
    if(carry.model&&now>carry.began+30000&&!carry.held)carry={};
    if(owns(a)){
        if(!contextAllowed(h)||carry.activation!=h.frame.activation){release(a,"interaction ended",now);return;}
        if(propOwnsHand(h.frame.controllers,carry.hand)){release(a,"hand occupied",now);return;}
        if(!usable||!h.frame.controllers.hands[carry.hand].gripTracked
            ||!h.frame.controllers.hands[carry.hand].aimTracked){
            // A missed publication is not a deliberate release. Preserve the
            // last complete hand/animal pose briefly, then return the animal
            // to its last safe floor if tracking does not recover.
            carry.contact=carry.lowered=0;carry.gripArmed=false;
            if(now-carry.lastUsable>350){release(a,"hand unavailable",now);return;}
            place(a,carry.pose);return;
        }
        carry.lastUsable=now;
        if(carry.cabin)cabinContact.store((now<<2)|(uint64_t{1}<<carry.hand));
        const auto& input=h.frame.controllers.hands[carry.hand];
        const auto target=perch(h,carry.hand);
        if(h.frame.controllers.cabinPlay&&!cabinContains(h.frame,target.position)){
            release(a,"cabin boundary",now);return;
        }
        const auto separation=length(target.position-carry.ground.position);
        if(!carry.held){
            const bool deliberateGrip=carry.cabin&&carry.gripArmed&&input.squeeze>.55f
                &&separation<.13f&&palmNormal(h,carry.hand).y>.5f;
            carry.gripArmed=input.squeeze<=.25f;
            if(separation>.45f||input.trigger>.2f||(input.squeeze>.7f&&!deliberateGrip)){
                release(a,"hand withdrew",now);return;
            }
            const bool close=separation<.19f&&palmNormal(h,carry.hand).y>.5f;
            if(!close)carry.contact=0;
            else if(deliberateGrip||(carry.contact&&now-carry.contact>=350)){
                carry.held=true;carry.pose=target;carry.began=now;
                log("Small animal scooped id="+std::to_string(a.logical)+" hand="+std::to_string(carry.hand));
            }else if(!carry.contact)carry.contact=now;
            place(a,carry.held?target:carry.ground);return;
        }
        if(target.position.y-carry.ground.position.y>.22f)carry.lifted=true;
        if(const auto floor=floorAt(target.position,h.frame.nativePose.position.y+.2f)){
            carry.ground.position=*floor;
            const auto f=rotate(target.orientation,{0,0,1});
            const auto yaw=std::atan2(f.x,f.z);
            carry.ground.orientation={0,std::sin(yaw*.5f),0,std::cos(yaw*.5f)};
            // The native arm surface solve keeps the glove above the floor.
            // Permit that clearance plus the animal's foot-to-palm offset.
            const bool lower=carry.lifted&&target.position.y-floor->y<.19f&&now-carry.began>900;
            if(!lower)carry.lowered=0;
            else if(!carry.lowered)carry.lowered=now;
            else if(now-carry.lowered>350){release(a,"lowered to ground",now);return;}
        }
        if(palmNormal(h,carry.hand).y<.15f){release(a,"palm turned over",now);return;}
        carry.pose=target;place(a,target);return;
    }
    if(carry.model||!usable||now<carry.cooldown)return;
    if((h.frame.controllers.openingSelector||h.frame.controllers.cabinPlay)
       &&!cabinContains(h.frame,a.pose.position))return;
    if(releasedContact.model==a.model&&releasedContact.module==a.module&&releasedContact.logical==a.logical){
        // Lowering the rat is a release, even when an open hand rests nearby.
        // Both hands must leave the contact area before offering it again.
        for(unsigned side=0;side<2;++side)
            if(!h.frame.controllers.hands[side].gripTracked||!h.frame.controllers.hands[side].aimTracked
                ||length(perch(h,side).position-releasedContact.position)<.4f)return;
        releasedContact={};
    }
    for(unsigned side=0;side<2;++side){
        const auto& input=h.frame.controllers.hands[side];
        // The rendered palm may be retained during partial tracking loss.
        if(!input.gripTracked||!input.aimTracked||input.trigger>.2f||input.squeeze>.7f||palmNormal(h,side).y<.5f
            ||propOwnsHand(h.frame.controllers,side))continue;
        const auto target=perch(h,side);
        if(length(target.position-a.pose.position)>.35f)continue;
        if(h.frame.nativePose.position.y-target.position.y<.35f)continue;
        auto floor=floorAt(a.pose.position,h.frame.nativePose.position.y+.2f);
        if(!floor||std::abs(floor->y-a.pose.position.y)>.3f)continue;
        carry={};carry.module=a.module;carry.model=a.model;carry.logical=a.logical;carry.hand=side;
        carry.ground=a.pose;carry.ground.position=*floor;carry.pose=carry.ground;
        carry.began=carry.lastUsable=now;carry.activation=h.frame.activation;
        carry.cabin=h.frame.controllers.cabinPlay||h.frame.controllers.openingSelector;
        carry.gripArmed=input.squeeze<=.25f;
        if(carry.cabin)cabinContact.store((now<<2)|(uint64_t{1}<<side));
        log("Small animal accepts open palm id="+std::to_string(a.logical));
        place(a,carry.ground);break;
    }
}
void refreshAnimals(){
    // Native active slots are independent of map-authored names. Follow the
    // current pool on every player publication, including block reloads.
    const auto registry=read<uintptr_t>(base+0x2c389a0);
    const auto pool=read<uintptr_t>(read<uintptr_t>(read<uintptr_t>(registry+0x30+33*8)+8)+0x20);
    const auto module=read<uintptr_t>(read<uintptr_t>(pool+0x48)+0x10)+0x20;
    if(read<uintptr_t>(module)!=base+0x23d9410){activeCount.store(0);return;}
    const auto metadata=read<uintptr_t>(module+8),characters=read<uintptr_t>(module+0x110);
    const auto count=read<uint32_t>(metadata+0x44);const auto batch=read<uint8_t>(module+0x119);
    if(count>64||!batch||batch>64){activeCount.store(0);return;}
    std::array<Animal,64> current{};unsigned n{};
    for(uint32_t slot=0;slot<count;++slot)
        if(auto a=identify(read<uintptr_t>(characters+(slot/batch)*8),slot))current[n++]=*a;
    {std::lock_guard lock(animalsMutex);
        animals=current;
        if(carry.model&&std::none_of(current.begin(),current.begin()+n,[](const auto& a){return owns(a);})){
            carry={};carry.cooldown=steadyMilliseconds()+1800;cabinContact.store(0);
        }
        if(releasedContact.model&&std::none_of(current.begin(),current.begin()+n,[](const auto& a){
            return a.model==releasedContact.model&&a.module==releasedContact.module&&a.logical==releasedContact.logical;
        }))releasedContact={};
    }
    for(unsigned i=0;i<n;++i)activeModels[i].store(current[i].model);
    activeCount.store(n);
}
}
void installSmallAnimalInteraction(uintptr_t imageBase){
    base=imageBase;
    const std::array<unsigned char,7> signature{0x4c,0x8b,0xc1,0xb9,0xff,0xff,0x00};
    if(read<std::array<unsigned char,7>>(base+0x12e2fe0)!=signature)throw std::runtime_error("Small animal active-slot ABI differs");
    const std::array<unsigned char,21> selectorSignature{0x48,0x8b,0xc4,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x81,0xec,0x20,0x01,0x00,0x00};
    auto* selector=reinterpret_cast<void*>(base+0xc10d80);
    if(read<std::array<unsigned char,21>>(base+0xc10d80)!=selectorSignature
        ||MH_CreateHook(selector,reinterpret_cast<void*>(&selectRats),reinterpret_cast<void**>(&originalSelectRats))!=MH_OK
        ||MH_EnableHook(selector)!=MH_OK)throw std::runtime_error("Cabin rat selector ABI/hook differs");
    enabled.store(true);log("Small animal palm interaction installed for every active native rat instance");
}
void stopSmallAnimalInteraction() noexcept{enabled.store(false);cabinContact.store(0);}
void publishSmallAnimalHands(const HeadCameraSample& f,const std::array<Pose,2>& p,const HandContacts& c){
    Hands sample;
    {std::lock_guard lock(handsMutex);hands={f,p,c};sample=hands;}
    if(enabled.load()){
        refreshAnimals();
        const auto now=steadyMilliseconds();
        if(f.controllers.cabinPlay&&now-lastRuntimeReport>=2000){
            lastRuntimeReport=now;
            std::lock_guard lock(animalsMutex);
            unsigned present{};
            for(const auto& animal:animals)if(animal.model&&now-animal.seen<2000)++present;
            log("Cabin native rat runtime slots="+std::to_string(present));
        }
    }
}
std::array<Pose,2> cabinAnimalPoses(const HeadCameraSample& frame){
    std::array<Pose,2> result{};
    if(!frame.controllers.cabinPlay&&!frame.controllers.openingSelector)return result;
    std::lock_guard lock(animalsMutex);
    size_t output=0;
    const auto now=steadyMilliseconds();
    for(const auto& animal:animals){
        if(output>=result.size()||!animal.model||now-animal.seen>=2000
           ||!cabinContains(frame,animal.pose.position))continue;
        result[output++]=animal.pose;
    }
    return result;
}
uint8_t cabinAnimalContactHands(uint64_t now){
    const auto sample=cabinContact.load(),at=sample>>2;
    return at&&now>=at&&now-at<=350?static_cast<uint8_t>(sample&3u):0;
}
void applySmallAnimalSkin(uintptr_t binding){
    if(!enabled.load())return;
    bool match=false;
    for(unsigned i=0,n=activeCount.load();i<n;++i)if(activeModels[i].load()+0xa0==binding){match=true;break;}
    if(!match)return;
    Animal animal;
    {std::lock_guard lock(animalsMutex);
        const auto it=std::find_if(animals.begin(),animals.end(),[&](const auto& a){return a.model+0xa0==binding;});
        if(it==animals.end())return;animal=*it;
    }
    const auto h=latestHands();const auto now=steadyMilliseconds();
    if(const auto p=nativeAffinePose(read<std::array<float,16>>(binding)))animal.pose=*p;
    animal.seen=now;observe(animal,h);
    std::lock_guard lock(animalsMutex);
    if(!carry.model||binding!=carry.model+0xa0)return;
    const auto target=carry.pose;
    put(binding,matrix(target));put(carry.model+0x60,target.position);++skinUpdates;
}
std::string inspectSmallAnimals(){
    const auto h=latestHands();std::lock_guard lock(animalsMutex);
    std::ostringstream o;o<<"{\"held\":"<<carry.held<<",\"selected\":"<<(carry.model!=0)
        <<",\"logical\":"<<carry.logical<<",\"lifted\":"<<carry.lifted<<",\"skinUpdates\":"<<skinUpdates
        <<",\"cabinSelections\":"<<cabinSelections.load()<<",\"palmUp\":["
        <<palmNormal(h,0).y<<','<<palmNormal(h,1).y<<"],\"rats\":[";
    bool first=true;const auto now=steadyMilliseconds();
    for(const auto& a:animals)if(a.model&&now-a.seen<2000){
        if(!first)o<<',';first=false;
        o<<"{\"id\":"<<a.logical<<",\"position\":["<<a.pose.position.x<<','<<a.pose.position.y<<','<<a.pose.position.z<<']';
        if(const auto f=floorAt(a.pose.position,h.frame.nativePose.position.y+.2f))o<<",\"floor\":"<<f->y;
        o<<'}';
    }
    o<<"],\"cabin\":[";
    bool cabinFirst=true;
    for(const auto& a:animals)if(a.model&&now-a.seen<2000&&cabinContains(h.frame,a.pose.position)){
        if(!cabinFirst)o<<',';cabinFirst=false;
        o<<"{\"id\":"<<a.logical<<",\"position\":["
            <<a.pose.position.x<<','<<a.pose.position.y<<','<<a.pose.position.z<<"]}";
    }
    o<<"]}";return o.str();
}
}
