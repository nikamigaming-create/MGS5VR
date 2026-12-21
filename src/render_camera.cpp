#include "mgs5vr/render_camera.hpp"
#include "mgs5vr/field_gear.hpp"
#include "mgs5vr/cabin_studio_store.hpp"
#include "mgs5vr/optic_native_lighting_probe.hpp"
#include "mgs5vr/head_camera.hpp"
#include "mgs5vr/opening_selector.hpp"
#include "mgs5vr/input_bridge.hpp"
#include "mgs5vr/log.hpp"
#include "mgs5vr/optic_renderer.hpp"
#include "mgs5vr/optic_exposure.hpp"
#include "mgs5vr/cabin_cover.hpp"
#include "mgs5vr/optic_markers.hpp"
#include "mgs5vr/field_collection.hpp"
#include "mgs5vr/small_animal.hpp"
#include "mgs5vr/player_visibility.hpp"
#include "mgs5vr/scene_capture.hpp"
#include "mgs5vr/ui_renderer.hpp"
#include "mgs5vr/menu_surface.hpp"
#include "mgs5vr/controller_rig.hpp"
#include "mgs5vr/idroid_rig.hpp"
#include "mgs5vr/idroid_attachment.hpp"
#include "mgs5vr/rocket_arm.hpp"
#include "mgs5vr/control_prompts.hpp"
#include "mgs5vr/gz_player.hpp"
#include "mgs5vr/gz_rig.hpp"
#include "mgs5vr/gz_recon.hpp"
#include "mgs5vr/forearm_visibility.hpp"
#include <windows.h>
#include <intrin.h>
#include <MinHook.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <limits>
#include <mutex>
#include <stdexcept>
#include <sstream>
#include <vector>

namespace {
using MatrixFn=float*(*)(void*,float*);
MatrixFn originalWorld{},originalView{};
using ExtentsFn=uintptr_t(*)(void*,float*);
ExtentsFn originalExtents{};
using ViewportFn=uintptr_t(*)(void*,uint8_t);
using ProjectionFn=uintptr_t(*)(float*,float,float,float,float,float,float,float,float,float);
using SceneFn=uintptr_t(*)(void*,void*,void*,uint32_t);
using RegisterTargetFn=uintptr_t(*)(void*,void*);
using ListenerFn=void*(*)(void*,void*,const float*);
ViewportFn originalViewport{};ProjectionFn originalProjection{};SceneFn originalScene{};
RegisterTargetFn originalRegisterTarget{};
ListenerFn originalListener{},originalVirtualListener{};
using PublisherFn=uintptr_t(*)(void*);
PublisherFn originalPublisher{};
thread_local uintptr_t publicationOwner{};
using GzGroupFn=void(*)(void*,const uint64_t*);
using GzVisibilityFn=uintptr_t(*)(void*);
GzGroupFn gzHideGroup{},gzShowGroup{};
GzVisibilityFn originalGzVisibility{};
std::mutex gzVisibilityMutex;
mgs5vr::GzPlayerHead gzHiddenHead;
struct GzHiddenGroup {uint64_t name{};uint16_t index{};uint8_t flags{},native{};};
std::array<GzHiddenGroup,128> gzHiddenBodyGroups{};
size_t gzHiddenBodyCount{};
bool gzBodyOff{};
struct GzHiddenWeapon {
    uintptr_t component{},weapon{},character{},model{};
    uint8_t flags{},native{};
} gzHiddenWeapon;
bool gzWeaponReady{};
constexpr uint64_t gzHeadGroup=0x619a9e88501ull;
constexpr uint64_t gzRootGroup=0x5874f948d635ull;
template<class T> T gzRead(uintptr_t address){
    T value{};SIZE_T copied{};
    if(!address||!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(address),
        &value,sizeof(value),&copied)||copied!=sizeof(value))return {};
    return value;
}
bool ownsGzHead(const mgs5vr::GzPlayerHead& p){
    const auto image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    if(!p.model||!p.character||!p.player||gzRead<uintptr_t>(p.model)!=image+0x18437c0
       ||gzRead<uintptr_t>(p.character)!=image+0x15f7460
       ||gzRead<uintptr_t>(p.player+0x38)!=p.entity)return false;
    const auto models=gzRead<uintptr_t>(p.character+0x238);
    if(!models||gzRead<uintptr_t>(models)!=p.model)return false;
    const auto count=gzRead<uint16_t>(p.model+0x1e8);
    const auto names=gzRead<uintptr_t>(p.model+0x188);
    if(!names||!count||count>128)return false;
    for(uint16_t i=0;i<count;++i)if((gzRead<uint64_t>(names+i*8)&0xffffffffffffull)==gzHeadGroup)return true;
    return false;
}
bool ownsGzWeapon(){
    const auto image=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    const auto& w=gzHiddenWeapon;
    const auto table=gzRead<uintptr_t>(gzHiddenHead.entity+0x68);
    const auto entity=gzRead<uintptr_t>(w.weapon+0x38);
    return w.model&&ownsGzHead(gzHiddenHead)&&table&&entity
        &&gzRead<uintptr_t>(table+28*8)==w.component+0x28
        &&gzRead<uintptr_t>(w.component)==image+0x1749470
        &&gzRead<uintptr_t>(w.component+0x178)==w.weapon
        &&gzRead<uintptr_t>(w.weapon)==image+0x16c30d0
        &&gzRead<uintptr_t>(gzRead<uintptr_t>(entity+0x68))==w.character+0x28
        &&gzRead<uintptr_t>(w.character)==image+0x15f7460
        &&gzRead<uintptr_t>(gzRead<uintptr_t>(w.character+0x238))==w.model
        &&gzRead<uintptr_t>(w.model)==image+0x18437c0
        &&(gzRead<uint64_t>(gzRead<uintptr_t>(w.model+0x188))&0xffffffffffffull)==gzRootGroup;
}
void restoreGzWeaponLocked(){
    if(gzShowGroup&&ownsGzWeapon()){
        const auto& w=gzHiddenWeapon;
        if((gzRead<uint8_t>(gzRead<uintptr_t>(w.model+0x180))&15)==((w.flags|1)&15)
            &&gzRead<uint8_t>(gzRead<uintptr_t>(w.model+0x178))==static_cast<uint8_t>(w.native&~4u))
            gzShowGroup(reinterpret_cast<void*>(w.model),&gzRootGroup);
    }
    gzHiddenWeapon={};
}
void hideGzStowedWeaponLocked(){
    restoreGzWeaponLocked();
    if(gzWeaponReady||!gzHideGroup||!ownsGzHead(gzHiddenHead))return;
    const auto table=gzRead<uintptr_t>(gzHiddenHead.entity+0x68);
    const auto weaponInterface=table?gzRead<uintptr_t>(table+28*8):0;
    if(weaponInterface<0x28)return;
    const auto component=weaponInterface-0x28,weapon=gzRead<uintptr_t>(component+0x178);
    const auto entity=gzRead<uintptr_t>(weapon+0x38),weaponTable=gzRead<uintptr_t>(entity+0x68);
    const auto bodyInterface=gzRead<uintptr_t>(weaponTable);
    if(bodyInterface<0x28)return;
    const auto character=bodyInterface-0x28,model=gzRead<uintptr_t>(gzRead<uintptr_t>(character+0x238));
    gzHiddenWeapon={component,weapon,character,model};
    if(!ownsGzWeapon()){gzHiddenWeapon={};return;}
    auto& w=gzHiddenWeapon;
    w.flags=gzRead<uint8_t>(gzRead<uintptr_t>(model+0x180));
    w.native=gzRead<uint8_t>(gzRead<uintptr_t>(model+0x178));
    if((w.flags&1)||!(w.native&4)){gzHiddenWeapon={};return;}
    // Only the primary weapon's normal draw is concealed while lowered.
    // Native attachment animation, inventory and shadow passes remain live.
    gzHideGroup(reinterpret_cast<void*>(model),&gzRootGroup);
}
void restoreGzBodyLocked(){
    if(gzShowGroup&&ownsGzHead(gzHiddenHead)){
        const auto flags=gzRead<uintptr_t>(gzHiddenHead.model+0x180);
        const auto native=gzRead<uintptr_t>(gzHiddenHead.model+0x178);
        const auto names=gzRead<uintptr_t>(gzHiddenHead.model+0x188);
        for(size_t i=0;i<gzHiddenBodyCount;++i){const auto& g=gzHiddenBodyGroups[i];
            // GZ hide sets explicit bit 0 and clears native draw bit 2.
            // Inherited high bits are recalculated by its group publisher.
            if((gzRead<uint64_t>(names+g.index*8)&0xffffffffffffull)==g.name
                &&(gzRead<uint8_t>(flags+g.index)&15)==((g.flags|1)&15)
                &&gzRead<uint8_t>(native+g.index)==static_cast<uint8_t>(g.native&~4u))
                gzShowGroup(reinterpret_cast<void*>(gzHiddenHead.model),&g.name);
        }
    }
    gzHiddenBodyCount=0;
}
void hideGzBodyLocked(){
    if(!gzBodyOff||!gzHideGroup||!ownsGzHead(gzHiddenHead))return;
    const auto model=gzHiddenHead.model;
    const auto count=gzRead<uint16_t>(model+0x1e8);
    const auto names=gzRead<uintptr_t>(model+0x188);
    const auto flags=gzRead<uintptr_t>(model+0x180),native=gzRead<uintptr_t>(model+0x178);
    const auto asset=gzRead<uintptr_t>(model+0x190),records=gzRead<uintptr_t>(asset+8);
    if(!count||count>128||!names||!flags||!native||!records)return;
    std::array<int16_t,128> parents{};std::array<uint64_t,128> groups{};
    std::array<bool,128> keep{};int arm=-1;
    for(uint16_t i=0;i<count;++i){
        parents[i]=gzRead<int16_t>(records+i*8+4);
        groups[i]=gzRead<uint64_t>(names+i*8)&0xffffffffffffull;
        if(parents[i]<-1||parents[i]>=i)return;
        if(groups[i]==0x92574e74fd8cull){if(arm>=0)return;arm=i;}
    }
    if(arm<0||parents[arm]<0)return;
    for(int i=arm;i>=0;i=parents[i]){if(groups[i]==0xff131a166b34ull)return;keep[i]=true;}
    for(uint16_t i=0;i<count;++i){
        auto ancestor=parents[i];
        while(ancestor>=0&&ancestor!=arm)ancestor=parents[ancestor];
        if(ancestor==arm)keep[i]=true;
    }
    for(uint16_t i=0;i<count;++i){
        if(keep[i]||(parents[i]>=0&&!keep[parents[i]])||groups[i]==gzHeadGroup)continue;
        const auto previous=gzRead<uint8_t>(flags+i),draw=gzRead<uint8_t>(native+i);
        if((previous&1)||!(draw&4))continue;
        if(gzHiddenBodyCount==gzHiddenBodyGroups.size())return;
        gzHiddenBodyGroups[gzHiddenBodyCount++]={groups[i],i,previous,draw};
        gzHideGroup(reinterpret_cast<void*>(model),&groups[i]);
    }
    mgs5vr::setForearmPlayer(gzHiddenHead.player,model,true);
}
void restoreGzHeadLocked(){
    restoreGzWeaponLocked();gzWeaponReady=false;
    restoreGzBodyLocked();gzBodyOff=false;mgs5vr::setForearmPlayer(0,0,true);
    if(gzShowGroup&&gzHideGroup&&ownsGzHead(gzHiddenHead)){
        // The native player visibility publisher owns this bit. A scope or
        // authored action can still require the head hidden after VR exits.
        const auto fn=(gzRead<uint32_t>(gzHiddenHead.player+0x480)&8)?gzHideGroup:gzShowGroup;
        fn(reinterpret_cast<void*>(gzHiddenHead.model),&gzHeadGroup);
    }
    gzHiddenHead={};
}
void updateGzHeadVisibility(const std::optional<mgs5vr::GzPlayerHead>& player,const mgs5vr::HeadCameraSample& frame){
    std::lock_guard lock(gzVisibilityMutex);
    if(!gzHideGroup||!player||!frame.applied||frame.playerOwner!=player->entity){restoreGzHeadLocked();return;}
    if(gzHiddenHead.model&&gzHiddenHead.model!=player->model)restoreGzHeadLocked();
    if(!ownsGzHead(*player))return;
    gzHiddenHead=*player;gzHideGroup(reinterpret_cast<void*>(player->model),&gzHeadGroup);
    const bool bodyOff=!frame.controllers.fullBody;
    if(bodyOff!=gzBodyOff){restoreGzBodyLocked();gzBodyOff=bodyOff;}
    if(gzBodyOff)hideGzBodyLocked();else mgs5vr::setForearmPlayer(0,0,true);
    gzWeaponReady=frame.controllers.weaponReady;
    hideGzStowedWeaponLocked();
}
uintptr_t updateGzNativeVisibility(void* player){
    {
        std::lock_guard lock(gzVisibilityMutex);
        if(reinterpret_cast<uintptr_t>(player)==gzHiddenHead.player){restoreGzBodyLocked();restoreGzWeaponLocked();}
    }
    const auto result=originalGzVisibility(player);
    std::lock_guard lock(gzVisibilityMutex);
    if(reinterpret_cast<uintptr_t>(player)==gzHiddenHead.player&&gzHideGroup&&ownsGzHead(gzHiddenHead)){
        gzHideGroup(reinterpret_cast<void*>(gzHiddenHead.model),&gzHeadGroup);
        hideGzBodyLocked();
        hideGzStowedWeaponLocked();
    }
    return result;
}
uintptr_t base{};
unsigned char* gzBackgroundBranch{};
void setGzBackgroundBranch(unsigned char value){
    if(!gzBackgroundBranch)return;
    DWORD protection{};
    if(!VirtualProtect(gzBackgroundBranch,1,PAGE_EXECUTE_READWRITE,&protection))
        throw std::runtime_error("Cannot update GZ presentation policy");
    *gzBackgroundBranch=value;
    FlushInstructionCache(GetCurrentProcess(),gzBackgroundBranch,1);
    DWORD ignored{};VirtualProtect(gzBackgroundBranch,1,protection,&ignored);
}
mgs5vr::RenderBuild renderBuild=mgs5vr::RenderBuild::phantomPain_1_0_15_4;
mgs5vr::RenderLayout layout=mgs5vr::phantomPainRender;
struct Pair {
    uintptr_t camera{},identity{};
    uint64_t sequence{},tick{};
    DWORD thread{};
    mgs5vr::HeadCameraSample sample{};
    std::array<float,8> nativeInput{};
    std::array<float,16> world{},view{};
    bool haveWorld{},applied{},validInverse{};
    float inverseError{};
};
thread_local Pair current;
thread_local uintptr_t primaryListener{};
thread_local uint64_t primaryListenerSequence{};
std::array<Pair,8> latest{};
Pair lastMatrixFailure{};
std::mutex latestMutex;
struct ListenerProof {
    uintptr_t camera{},listener{};
    uint64_t sequence{},tracking{},activation{},tick{};
    std::array<float,8> native{},submitted{},consumed{},virtualConsumed{};
    bool primaryAccepted{},virtualAccepted{};
};
ListenerProof listenerProof;
std::atomic_uint64_t listenerUpdates{},virtualListenerUpdates{},listenerFailures{};
std::atomic_uint64_t sequence{},pairCount{},missed{};
std::atomic_uint64_t lastCameraPublication{};
std::atomic_bool enabled{},nativePairVerified{};
// Both the camera observer and GZ Present can publish diagnostics. Guard
// the whole report, including the stream's temporary hexadecimal formatting.
std::mutex evidenceMutex;
std::ofstream evidence;
unsigned reports{};
struct PresentTrace { uint64_t frame{},tick{}; DWORD thread{}; USHORT count{}; std::array<void*,24> stack{}; };
PresentTrace presentTrace;
std::atomic_uint64_t presentCount{};
struct ViewportSample {
    uintptr_t viewport{},camera{},caller{};
    uint64_t tick{};DWORD thread{};
    int width{},height{};float scale{};
    std::array<float,4> extents{};
    std::array<float,144> matrices{}; // Native viewport bytes +0x280 through +0x4bf.
    std::array<float,48> cameraMatrices{}; // GrCamera world, view, previous view.
    USHORT stackCount{};std::array<void*,32> stack{};
};
std::array<ViewportSample,8> viewports{};
struct SceneSource {uintptr_t viewport{},grCamera{};Pair pair;};
SceneSource sceneSource;
std::mutex sceneMutex;
thread_local uintptr_t eyeViewport{};
thread_local uintptr_t visibilityViewport{};
std::atomic_uint64_t visibilityUpdates{};
std::atomic_bool trackedNearReported{};
thread_local uintptr_t stereoTarget{};
thread_local uint32_t sceneRenderPass{};
thread_local mgs5vr::EyeFrame drawingEye{};
thread_local bool clipProjection{},gpuProjection{},insideStereo{};
thread_local mgs5vr::OpticNativeLightingScope* viewportLighting{};
std::atomic_uint64_t sceneCalls{},scenePairs{},sceneRejected{},sceneCopies{};
std::atomic_uint64_t duplicatePresentsSkipped{};
std::atomic_uint32_t sceneContextType{99};
std::atomic_uint32_t sceneFailure{};
std::atomic<DWORD> sceneThread{};
__declspec(noinline) uintptr_t publishCamera(void* publisher){
    // GZ replaces temporary source-camera objects while a stable scene-camera
    // publisher continues to own the viewport. Do not bind HMD activation to
    // the address of that temporary pose buffer.
    struct Scope {
        uintptr_t previous{publicationOwner};
        explicit Scope(void* owner){publicationOwner=reinterpret_cast<uintptr_t>(owner);}
        ~Scope(){publicationOwner=previous;}
    } scope(publisher);
    return originalPublisher(publisher);
}
template<class T> T field(const void* object,size_t offset){T out{};std::memcpy(&out,static_cast<const unsigned char*>(object)+offset,sizeof(out));return out;}
mgs5vr::Pose pose(const float* values){return {{values[0],values[1],values[2],values[3]},{values[4],values[5],values[6]}};}
std::array<float,8> values(mgs5vr::Pose p){return {p.orientation.x,p.orientation.y,p.orientation.z,p.orientation.w,p.position.x,p.position.y,p.position.z,1};}
float inverseError(const std::array<float,16>& a,const std::array<float,16>& b){
    float error=0;
    for(size_t row=0;row<4;++row)for(size_t col=0;col<4;++col){
        double value=0;for(size_t k=0;k<4;++k)value+=static_cast<double>(a[row*4+k])*b[k*4+col];
        if(!std::isfinite(value))return INFINITY;
        error=std::max(error,static_cast<float>(std::abs(value-(row==col?1.0:0.0))));
    }
    return error;
}
void record(Pair& p){
    p.tick=GetTickCount64();p.thread=GetCurrentThreadId();p.sequence=++sequence;
    lastCameraPublication.store(p.tick);
    p.inverseError=std::max(inverseError(p.world,p.view),inverseError(p.view,p.world));
    p.validInverse=p.inverseError<0.003f;
    if(p.validInverse&&!p.applied)nativePairVerified.store(true);
    if(!p.validInverse&&p.applied){mgs5vr::headCamera().cancel(mgs5vr::HeadCameraStop::matrixMismatch);nativePairVerified.store(false);}
    ++pairCount;
    std::unique_lock lock(latestMutex,std::try_to_lock);
    if(!lock.owns_lock()){++missed;return;}
    if(!p.validInverse&&p.applied)lastMatrixFailure=p;
    Pair* slot=nullptr;
    for(auto& item:latest)if(item.camera==p.camera){slot=&item;break;}
    if(!slot)for(auto& item:latest)if(!item.camera){slot=&item;break;}
    if(!slot)slot=&*std::min_element(latest.begin(),latest.end(),[](const auto& a,const auto& b){return a.tick<b.tick;});
    *slot=p;
}
__declspec(noinline) void* listener(void* object,void* output,const float* input){
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    if(!enabled.load()||caller!=base+layout.listenerReturn)return originalListener(object,output,input);
    primaryListener=0;primaryListenerSequence=0;
    // This exact camera publication selects its listener through publisher+0x60.
    // An explicitly selected alternate listener transform remains native.
    if(!current.applied||!current.validInverse||!current.sequence||!object
        ||reinterpret_cast<uintptr_t>(input)!=current.camera+layout.cameraPose
        ||std::memcmp(input,current.nativeInput.data(),sizeof(current.nativeInput)))return originalListener(object,output,input);
    const auto tracked=mgs5vr::trackedListenerPose(current.sample,mgs5vr::headCamera().status(),mgs5vr::steadyMilliseconds());
    if(!tracked)return originalListener(object,output,input);
    alignas(16) const auto adjusted=values(*tracked);
    auto* result=originalListener(object,output,adjusted.data());
    ListenerProof proof;proof.camera=current.camera;proof.listener=reinterpret_cast<uintptr_t>(object);
    proof.sequence=current.sequence;proof.tracking=current.sample.trackingSequence;proof.activation=current.sample.activation;
    proof.tick=GetTickCount64();proof.native=current.nativeInput;proof.submitted=adjusted;
    std::memcpy(proof.consumed.data(),static_cast<unsigned char*>(object)+0x20,sizeof(proof.consumed));
    proof.primaryAccepted=field<int32_t>(output,0)==0&&proof.consumed==adjusted;
    ++listenerUpdates;
    if(proof.primaryAccepted){primaryListener=proof.listener;primaryListenerSequence=current.sequence;}
    else ++listenerFailures;
    {std::unique_lock lock(latestMutex,std::try_to_lock);if(lock.owns_lock())listenerProof=proof;}
    return result;
}
__declspec(noinline) void* virtualListener(void* object,void* output,const float* input){
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    const auto source=reinterpret_cast<uintptr_t>(input);
    if(!enabled.load()||caller!=base+layout.virtualListenerReturn||primaryListener!=reinterpret_cast<uintptr_t>(object)
        ||!primaryListenerSequence||primaryListenerSequence!=current.sequence
        ||(source!=current.camera+layout.cameraPose&&source!=current.camera+layout.alternateListenerPose))return originalVirtualListener(object,output,input);
    const auto tracked=mgs5vr::trackedListenerPose(current.sample,mgs5vr::headCamera().status(),mgs5vr::steadyMilliseconds());
    if(!tracked)return originalVirtualListener(object,output,input);
    alignas(16) const auto adjusted=values(*tracked);
    auto* result=originalVirtualListener(object,output,adjusted.data());
    std::array<float,8> consumed{};std::memcpy(consumed.data(),static_cast<unsigned char*>(object)+0x40,sizeof(consumed));
    const bool accepted=field<int32_t>(output,0)==0&&consumed==adjusted;
    ++virtualListenerUpdates;if(!accepted)++listenerFailures;
    {std::unique_lock lock(latestMutex,std::try_to_lock);
        if(lock.owns_lock()&&listenerProof.sequence==current.sequence&&listenerProof.listener==primaryListener){
            listenerProof.virtualConsumed=consumed;listenerProof.virtualAccepted=accepted;
        }
    }
    primaryListener=0;primaryListenerSequence=0;
    return result;
}
__declspec(noinline) uintptr_t projection(float* output,float a,float b,float c,float d,float e,float f,float g,float h,float i){
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    const bool visibilityClip=enabled.load()&&visibilityViewport&&caller==base+layout.clipReturn
        &&reinterpret_cast<uintptr_t>(output)==visibilityViewport+layout.clipProjection;
    // Visibility is prepared before scene replay. Only its owned clip matrix
    // needs the closer plane here; the native center camera/GPU matrix stays
    // untouched. On TPP 1.0.15.4, the final two arguments are near and far.
    if(visibilityClip&&layout.cameraNearPlane&&!current.sample.controllers.frontEnd)
        h=mgs5vr::trackedNearPlane(h,i);
    const auto result=originalProjection(output,a,b,c,d,e,f,g,h,i);
    if(enabled.load()&&layout.uiProjectionReturn&&caller==base+layout.uiProjectionReturn)mgs5vr::applyUiEyeProjection(output);
    if(visibilityClip){
        std::array<float,16> matrix{};std::memcpy(matrix.data(),output,sizeof(matrix));
        if(mgs5vr::widenVisibilityProjection(matrix,current.sample.headPose,current.sample.views)){
            std::memcpy(output,matrix.data(),sizeof(matrix));
            if(++visibilityUpdates==1)mgs5vr::log("Native visibility projection covers both tracked eyes with a symmetric turn margin");
        }
    }
    if(!enabled.load()||!eyeViewport)return result;
    const bool clip=caller==base+layout.clipReturn&&reinterpret_cast<uintptr_t>(output)==eyeViewport+layout.clipProjection;
    const bool gpu=caller==base+layout.gpuReturn&&reinterpret_cast<uintptr_t>(output)==eyeViewport+layout.gpuProjection;
    if(!clip&&!gpu)return result;
    // The optical pass shares the native scene's visibility preparation.
    // Its narrow zoom belongs ONLY to the raster projection, never to the
    // clipping/frustum preparation reused by the subsequent full-size eyes.
    if(clip&&drawingEye.eye==2){clipProjection=true;return result;}
    std::array<float,16> matrix{};std::memcpy(matrix.data(),output,sizeof(matrix));
    if(!mgs5vr::setEyeProjection(matrix,drawingEye.view.fov))return result;
    std::memcpy(output,matrix.data(),sizeof(matrix));if(clip)clipProjection=true;if(gpu)gpuProjection=true;
    if(gpu&&viewportLighting)viewportLighting->refreshProjection(matrix);
    return result;
}
__declspec(noinline) uintptr_t viewport(void* input,uint8_t history){
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    // Native visibility is prepared before scene replay. Widen its clip matrix
    // while the native builder derives the frustum planes, using this same
    // center-head publication. Neither eye's image projection is widened here.
    const auto priorVisibility=visibilityViewport;
    const auto now=mgs5vr::steadyMilliseconds();
    if(enabled.load()&&!insideStereo&&caller==base+layout.viewportReturn&&current.applied&&current.validInverse
        &&current.sample.stereoTracked&&now>=current.sample.sampleTime&&now-current.sample.sampleTime<=150){
        const auto camera=field<uintptr_t>(input,layout.viewportCamera);
        if(camera&&std::memcmp(reinterpret_cast<void*>(camera+0x70),current.view.data(),sizeof(current.view))==0)
            visibilityViewport=reinterpret_cast<uintptr_t>(input);
    }
    const auto result=originalViewport(input,history);
    visibilityViewport=priorVisibility;
    if(enabled.load()&&!insideStereo&&caller==base+layout.viewportReturn&&current.applied&&current.validInverse&&current.sample.stereoTracked){
        const auto camera=field<uintptr_t>(input,layout.viewportCamera);
        if(camera&&std::memcmp(reinterpret_cast<void*>(camera+0x70),current.view.data(),sizeof(current.view))==0){
            std::lock_guard lock(sceneMutex);sceneSource={reinterpret_cast<uintptr_t>(input),camera,current};
        }
    }
    return result;
}
struct NativeRestore {
    uintptr_t camera{},viewport{};
    std::array<float,2> cameraPlanes{};
    float cameraFocal{},viewportAspect{},gzDepthOfField{};
    std::array<unsigned char,0xc0> cameraMatrices{};
    std::array<unsigned char,0x240> viewportMatrices{};
    NativeRestore(uintptr_t c,uintptr_t v):camera(c),viewport(v){
        std::memcpy(cameraMatrices.data(),reinterpret_cast<void*>(c+0x30),cameraMatrices.size());
        std::memcpy(viewportMatrices.data(),reinterpret_cast<void*>(v+layout.viewportMatrices),viewportMatrices.size());
        if(layout.cameraNearPlane)std::memcpy(cameraPlanes.data(),reinterpret_cast<void*>(c+layout.cameraNearPlane),sizeof(cameraPlanes));
        if(layout.cameraFocalScale)std::memcpy(&cameraFocal,reinterpret_cast<void*>(c+layout.cameraFocalScale),sizeof(cameraFocal));
        if(renderBuild==mgs5vr::RenderBuild::groundZeroes_1_0_0_5)
            std::memcpy(&gzDepthOfField,reinterpret_cast<void*>(c+0x110),sizeof(float));
        std::memcpy(&viewportAspect,reinterpret_cast<void*>(v+layout.viewportScale),sizeof(viewportAspect));
    }
    void restore() const{
        std::memcpy(reinterpret_cast<void*>(camera+0x30),cameraMatrices.data(),cameraMatrices.size());
        std::memcpy(reinterpret_cast<void*>(viewport+layout.viewportMatrices),viewportMatrices.data(),viewportMatrices.size());
        if(layout.cameraNearPlane)std::memcpy(reinterpret_cast<void*>(camera+layout.cameraNearPlane),cameraPlanes.data(),sizeof(float));
        if(layout.cameraFocalScale)std::memcpy(reinterpret_cast<void*>(camera+layout.cameraFocalScale),&cameraFocal,sizeof(cameraFocal));
        if(renderBuild==mgs5vr::RenderBuild::groundZeroes_1_0_0_5)
            std::memcpy(reinterpret_cast<void*>(camera+0x110),&gzDepthOfField,sizeof(float));
        std::memcpy(reinterpret_cast<void*>(viewport+layout.viewportScale),&viewportAspect,sizeof(viewportAspect));
    }
    void applyNativeProjectionScales(mgs5vr::EyeFov fov) const{
        if(!layout.cameraFocalScale)return;
        std::array<float,16> projection{};
        std::memcpy(projection.data(),viewportMatrices.data()+layout.gpuProjection-layout.viewportMatrices,sizeof(projection));
        const auto scales=mgs5vr::nativeProjectionScales(cameraFocal,viewportAspect,projection,fov);
        if(!scales)return;
        // Updating only the final matrix leaves camera/FOV consumers on the
        // desktop focal and aspect scales. Publish matching native parameters
        // for this replay, then restore them before the next eye/native pass.
        std::memcpy(reinterpret_cast<void*>(camera+layout.cameraFocalScale),&scales->focal,sizeof(float));
        std::memcpy(reinterpret_cast<void*>(viewport+layout.viewportScale),&scales->aspect,sizeof(float));
        static std::atomic_bool reported{};
        if(!reported.exchange(true))mgs5vr::log("Native camera focal/aspect parameters match the replayed eye projection: focal="
            +std::to_string(cameraFocal)+" -> "+std::to_string(scales->focal)+" aspect="
            +std::to_string(viewportAspect)+" -> "+std::to_string(scales->aspect));
    }
    void applyTrackedNearPlane() const{
        if(!layout.cameraNearPlane)return;
        const float nearClip=mgs5vr::trackedNearPlane(cameraPlanes[0],cameraPlanes[1]);
        if(!std::isfinite(nearClip)||nearClip==cameraPlanes[0])return;
        // Change the source field only during this exact scene replay, not
        // just projection Z terms after the builder. Native deferred depth
        // reconstruction and both clip/GPU matrices then consume one plane.
        std::memcpy(reinterpret_cast<void*>(camera+layout.cameraNearPlane),&nearClip,sizeof(nearClip));
        if(!trackedNearReported.exchange(true))mgs5vr::log("TPP tracked scene uses a 2 cm native near plane; native camera restored between passes");
    }
    void applyGzTrackedFocus() const{
        if(renderBuild!=mgs5vr::RenderBuild::groundZeroes_1_0_0_5)return;
        // GZ's own DisableDepthOfField writes this native value to source
        // camera +0x3c. Its publisher copies it to GrCamera +0x110. Apply
        // that policy only to the tracked eye replay; restore authored focus
        // for the desktop/theatre and scripted cameras.
        const float disabled=gzRead<float>(base+0x1e01fc4);
        if(std::isfinite(disabled)&&disabled==100.f)
            std::memcpy(reinterpret_cast<void*>(camera+0x110),&disabled,sizeof(disabled));
    }
    void preserveOpticVisibility() const{
        if(renderBuild!=mgs5vr::RenderBuild::phantomPain_1_0_15_4)return;
        // TPP viewport builder 0x1b9490 derives six normalized world-space
        // visibility planes at +0x440..+0x49f from clip*view. The optical pass
        // may change its raster camera, but reuses the head scene's prepared
        // draw/LOD lists. Preserve that exact wide visibility volume instead
        // of replacing it with a volume centered on the hand-held optic.
        constexpr size_t planes=0x440,bytes=6*4*sizeof(float);
        std::memcpy(reinterpret_cast<void*>(viewport+planes),
            viewportMatrices.data()+planes-layout.viewportMatrices,bytes);
    }
    ~NativeRestore(){restore();mgs5vr::clearUiRenderSource();eyeViewport=0;stereoTarget=0;drawingEye={};insideStereo=false;}
};
// The magnified native draw changes shared visibility/LOD state.
// Preserve both full head draws while the independent lens is rendered, then
// finish their overlays from the same source transaction. This keeps three
// native draws and never borrows an optic image from the preceding frame.
struct HeadSceneCopy {
    mgs5vr::ComPtr<ID3D11Texture2D> texture;
    uint64_t source{};
    bool transfer(ID3D11DeviceContext* context,uint64_t sourceId,bool restore){
        if(!context)return false;
        mgs5vr::ComPtr<ID3D11Texture2D> target;
        if(!mgs5vr::sceneSourceTexture(context,target.GetAddressOf()))return false;
        D3D11_TEXTURE2D_DESC desc{},prior{};target->GetDesc(&desc);
        mgs5vr::ComPtr<ID3D11Device> device,copyDevice;target->GetDevice(&device);
        if(texture){texture->GetDesc(&prior);texture->GetDevice(&copyDevice);}
        const bool compatible=texture&&copyDevice.Get()==device.Get()&&desc.Width==prior.Width
            &&desc.Height==prior.Height&&desc.Format==prior.Format&&desc.SampleDesc.Count==prior.SampleDesc.Count;
        if(restore&&(!compatible||source!=sourceId))return false;
        if(!restore&&!compatible){
            texture.Reset();desc.BindFlags=0;desc.MiscFlags=desc.CPUAccessFlags=0;desc.Usage=D3D11_USAGE_DEFAULT;
            if(FAILED(device->CreateTexture2D(&desc,nullptr,texture.GetAddressOf())))return false;
        }
        ID3D11RenderTargetView* targets[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT]{};
        ID3D11DepthStencilView* depth{};
        context->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,targets,&depth);
        context->OMSetRenderTargets(0,nullptr,nullptr);
        context->CopyResource(restore?target.Get():texture.Get(),restore?texture.Get():target.Get());
        context->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT,targets,depth);
        for(auto* view:targets)if(view)view->Release();
        if(depth)depth->Release();
        if(!restore)source=sourceId;
        return true;
    }
};
thread_local std::array<HeadSceneCopy,2> opticHeadScenes;

// TPP GrPluginTonemap keeps CPU adaptation in GrViewport and asynchronously
// reads four GrReadbackDx11 objects. Sharing just those readbacks lets a lens
// draw influence a later head frame even after restoring camera matrices.
// The readback objects themselves point to registered CPU textures. Isolating
// only the GPU objects still writes lens luminance into the head's CPU ring.
// Give the lens its own native texture handles as well as readbacks/history.
using mgs5vr::ExposureState;
std::atomic_int lensExposureOverride{-1};
std::atomic_bool diagnosticLensRendering{true};
std::atomic_uint64_t lensLuminanceName{};
bool lensExposureIsolationEnabled(){
    if(renderBuild!=mgs5vr::RenderBuild::phantomPain_1_0_15_4)return false;
    const auto override=lensExposureOverride.load();
    if(override>=0)return override==1;
    // Matched field renders establish independent head/lens adaptation. Keep
    // an explicit diagnostic opt-out for unsupported native-resource failures.
    static const bool isolationEnabled=[](){
        wchar_t value[2]{};
        const auto length=GetEnvironmentVariableW(L"MGS5VR_SCOPE_EXPOSURE_ISOLATION",value,2);
        if(length)return length==1&&value[0]==L'1';
        // A launch forwarded through an already-running Steam client cannot
        // inherit the test helper's environment. Keep this override local to
        // the game, without restarting Steam or selecting a global XR runtime.
        std::array<wchar_t,32768> executable{};
        const auto size=GetModuleFileNameW(nullptr,executable.data(),static_cast<DWORD>(executable.size()));
        if(!size||size>=executable.size())return true;
        const auto settings=std::filesystem::path(executable.data()).parent_path()/L"mgs5vr.ini";
        return GetPrivateProfileIntW(L"diagnostics",L"scope_exposure_isolation",1,settings.c_str())==1;
    }();
    return isolationEnabled;
}
struct ExposureAudit {
    uint64_t source{},lensPasses{},observedPasses{},headPasses{},headSource{};uintptr_t viewport{};
    bool isolated{},restored{};float head{},lens{};
    std::array<uintptr_t,4> headReadbacks{},lensReadbacks{};
    std::array<uintptr_t,4> headLuminance{},lensLuminance{};
};
std::mutex exposureAuditMutex;
ExposureAudit exposureAudit;
struct LensExposureCache {
    uintptr_t viewport{},device{};uint64_t identity{},lastUse{};
    std::array<uintptr_t,4> originals{},readbacks{};
    std::array<uint32_t,4> originalHandles{},handles{};
    std::array<uintptr_t,4> originalTextures{},textures{};
    ExposureState state{};
    bool ready{},attempted{};
    void release(){
        // Match GrViewport's native cleanup: release the registered CPU
        // resource lease, then destroy its associated GPU readback object.
        using ReleaseResource=int(*)(uint32_t);
        const auto releaseResource=reinterpret_cast<ReleaseResource>(base+0x1b9e40);
        for(auto& handle:handles)if(handle){releaseResource(handle);handle=0;}
        for(auto& object:readbacks)if(object){
            // GrViewport's own cleanup calls this scalar deleting destructor.
            using Destroy=void*(*)(void*,unsigned);
            const auto table=field<uintptr_t>(reinterpret_cast<void*>(object),0);
            reinterpret_cast<Destroy>(field<uintptr_t>(reinterpret_cast<void*>(table),0))(
                reinterpret_cast<void*>(object),1);object=0;
        }
        textures={};
        ready=attempted=false;
    }
    bool prepare(uintptr_t owner,uint64_t opticIdentity,uint64_t now){
        if(renderBuild!=mgs5vr::RenderBuild::phantomPain_1_0_15_4)return false;
        const auto nativeDevice=field<uintptr_t>(reinterpret_cast<void*>(base+0x2b77f58),0);
        if(!nativeDevice)return false;
        const auto table=field<uintptr_t>(reinterpret_cast<void*>(nativeDevice),0);
        if(table!=base+0x21086e0||field<uintptr_t>(reinterpret_cast<void*>(table),0xc8)!=base+0x2b2700
           ||field<uintptr_t>(reinterpret_cast<void*>(table),0xb8)!=base+0x2b27c0)return false;
        std::array<uintptr_t,4> headBuffers{};
        std::array<uint32_t,4> headHandles{};
        std::array<uintptr_t,4> headTextures{},entries{};
        std::array<std::array<unsigned char,64>,4> descriptors{};
        std::memcpy(headBuffers.data(),reinterpret_cast<void*>(owner+0x658),sizeof(headBuffers));
        std::memcpy(headHandles.data(),reinterpret_cast<void*>(owner+0x648),sizeof(headHandles));
        const auto registry=field<uintptr_t>(reinterpret_cast<void*>(base+0x2b73428),0);
        if(!registry)return false;
        const auto registryData=field<uintptr_t>(reinterpret_cast<void*>(registry),8);
        if(!registryData)return false;
        for(size_t n=0;n<4;++n){
            const auto object=reinterpret_cast<void*>(headBuffers[n]);
            if(!object||field<uintptr_t>(object,0)!=base+0x2116718
               ||(headHandles[n]&0x7f)!=0xb)return false;
            entries[n]=registryData+size_t(headHandles[n]>>17)*0x70;
            headTextures[n]=field<uintptr_t>(reinterpret_cast<void*>(entries[n]),0x20);
            if(!headTextures[n]||field<uintptr_t>(object,8)!=headTextures[n]
               ||field<uintptr_t>(reinterpret_cast<void*>(headTextures[n]),0)!=base+0x2116700)return false;
            descriptors[n]=field<std::array<unsigned char,64>>(reinterpret_cast<void*>(entries[n]),0x28);
        }
        if(owner!=viewport||nativeDevice!=device||opticIdentity!=identity||headBuffers!=originals
           ||headHandles!=originalHandles||headTextures!=originalTextures
           ||now<lastUse||now-lastUse>500){
            release();viewport=owner;device=nativeDevice;identity=opticIdentity;originals=headBuffers;
            originalHandles=headHandles;originalTextures=headTextures;
        }
        lastUse=now;
        if(ready||attempted)return ready;
        attempted=true;
        using CreateResource=uint32_t(*)(const void*);
        const auto createResource=reinterpret_cast<CreateResource>(base+0x242620);
        using Create=void*(*)(void*,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
        const auto create=reinterpret_cast<Create>(base+0x2b2700);
        for(size_t n=0;n<4;++n){
            const auto object=reinterpret_cast<void*>(originals[n]);
            // Copy the verified native CPU texture descriptor, not its data
            // or object. A process-local private name gives it a distinct
            // resource lease; the retail factory owns allocation and lifetime.
            alignas(16) auto descriptor=descriptors[n];
            const auto name=(field<uint64_t>(descriptor.data(),0)&0xffff000000000000ull)
                |0x00004d3500000000ull|(++lensLuminanceName&0xffffffffull);
            std::memcpy(descriptor.data(),&name,sizeof(name));
            handles[n]=createResource(descriptor.data());
            if(!handles[n]||(handles[n]&0x7f)!=0xb){release();attempted=true;return false;}
            // Resource creation can grow the registry's entry storage.
            const auto data=field<uintptr_t>(reinterpret_cast<void*>(registry),8);
            textures[n]=field<uintptr_t>(reinterpret_cast<void*>(data+size_t(handles[n]>>17)*0x70),0x20);
            if(!textures[n]||std::find(originalTextures.begin(),originalTextures.end(),textures[n])!=originalTextures.end()
               ||field<uintptr_t>(reinterpret_cast<void*>(textures[n]),0)!=base+0x2116700){
                release();attempted=true;return false;
            }
            readbacks[n]=reinterpret_cast<uintptr_t>(create(reinterpret_cast<void*>(device),
                textures[n],field<uintptr_t>(object,0x10),field<uintptr_t>(object,0x18),
                field<uintptr_t>(object,0x20),field<uintptr_t>(object,0x28)));
            if(!readbacks[n]||field<uintptr_t>(reinterpret_cast<void*>(readbacks[n]),8)!=textures[n]){
                release();attempted=true;return false;
            }
        }
        state=ExposureState::capture(viewport);ready=true;
        mgs5vr::log("Native optic exposure: separate four CPU luminance textures, GPU readbacks and adaptation history");
        return true;
    }
};
// One bounded cache per native scene worker. The OS releases it on process
// exit; avoid calling retail destructors after the retail heap is torn down.
thread_local LensExposureCache lensExposure;
struct LensExposureGuard {
    uintptr_t viewport{};ExposureState head{};uint64_t source{};
    bool isolated{},headPass{};
    explicit LensExposureGuard(bool lens,uintptr_t owner,uint64_t identity,uint64_t frame,uint64_t now):source(frame){
        if(renderBuild!=mgs5vr::RenderBuild::phantomPain_1_0_15_4)return;
        if(!lens){viewport=owner;headPass=true;return;}
        if(!lensExposureIsolationEnabled()){
            // Observe the same native owner in the unfixed path for matched
            // in-game comparisons; do not change its adaptation or readbacks.
            viewport=owner;head=ExposureState::capture(owner);return;
        }
        if(!lensExposure.prepare(owner,identity,now)){
            std::lock_guard lock(exposureAuditMutex);
            exposureAudit.source=source;exposureAudit.viewport=owner;
            exposureAudit.isolated=exposureAudit.restored=false;
            exposureAudit.headReadbacks={};exposureAudit.lensReadbacks={};
            exposureAudit.headLuminance={};exposureAudit.lensLuminance={};
            return;
        }
        viewport=owner;head=ExposureState::capture(owner);isolated=true;
        lensExposure.state.apply(owner);
        std::memcpy(reinterpret_cast<void*>(owner+0x648),lensExposure.handles.data(),sizeof(lensExposure.handles));
        std::memcpy(reinterpret_cast<void*>(owner+0x658),lensExposure.readbacks.data(),sizeof(lensExposure.readbacks));
    }
    ~LensExposureGuard(){
        if(!viewport)return;
        if(headPass){
            std::lock_guard lock(exposureAuditMutex);
            ++exposureAudit.headPasses;exposureAudit.headSource=source;
            exposureAudit.viewport=viewport;
            exposureAudit.head=field<float>(reinterpret_cast<void*>(viewport),ExposureState::currentOffset);
            std::memcpy(exposureAudit.headReadbacks.data(),reinterpret_cast<void*>(viewport+0x658),sizeof(exposureAudit.headReadbacks));
            return;
        }
        if(!isolated){
            const auto after=ExposureState::capture(viewport);
            std::lock_guard lock(exposureAuditMutex);
            ++exposureAudit.observedPasses;exposureAudit.source=source;exposureAudit.viewport=viewport;
            exposureAudit.isolated=exposureAudit.restored=false;
            exposureAudit.head=head.current;exposureAudit.lens=after.current;
            std::memcpy(exposureAudit.headReadbacks.data(),reinterpret_cast<void*>(viewport+0x658),sizeof(exposureAudit.headReadbacks));
            exposureAudit.lensReadbacks={};exposureAudit.headLuminance={};exposureAudit.lensLuminance={};return;
        }
        lensExposure.state=ExposureState::capture(viewport);
        std::memcpy(reinterpret_cast<void*>(viewport+0x648),lensExposure.originalHandles.data(),sizeof(lensExposure.originalHandles));
        std::memcpy(reinterpret_cast<void*>(viewport+0x658),lensExposure.originals.data(),sizeof(lensExposure.originals));
        head.apply(viewport);
        const bool restored=head.same(ExposureState::capture(viewport));
        std::lock_guard lock(exposureAuditMutex);
        ++exposureAudit.lensPasses;++exposureAudit.observedPasses;exposureAudit.source=source;exposureAudit.viewport=viewport;
        exposureAudit.isolated=true;exposureAudit.restored=restored;
        exposureAudit.head=head.current;exposureAudit.lens=lensExposure.state.current;
        exposureAudit.headReadbacks=lensExposure.originals;exposureAudit.lensReadbacks=lensExposure.readbacks;
        exposureAudit.headLuminance=lensExposure.originalTextures;exposureAudit.lensLuminance=lensExposure.textures;
    }
};
__declspec(noinline) uintptr_t registerTarget(void* graphics,void* target){
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    const bool second=enabled.load()&&insideStereo&&sceneRenderPass>0&&stereoTarget
        &&reinterpret_cast<uintptr_t>(target)==stereoTarget&&caller==base+layout.registerReturn;
    const auto before=second?field<uint32_t>(graphics,layout.presentCount):0;
    // The active D3D11 implementation performs required GPU setup before
    // appending to its present vector. Always execute that native setup.
    const auto result=originalRegisterTarget(graphics,target);
    if(second&&before){
        const auto after=field<uint32_t>(graphics,layout.presentCount);
        const auto capacity=field<uint32_t>(graphics,layout.presentCapacity);
        const auto data=field<uintptr_t>(graphics,layout.presentData);
        if(after==before+1&&after<=capacity&&data
            &&field<uintptr_t>(reinterpret_cast<void*>(data),size_t(before-1)*8)==stereoTarget
            &&field<uintptr_t>(reinterpret_cast<void*>(data),size_t(before)*8)==stereoTarget){
            // The render job has not published this vector to its presentation
            // worker yet. Remove only the append produced by this eye's call.
            std::memcpy(static_cast<unsigned char*>(graphics)+layout.presentCount,&before,sizeof(before));
            ++duplicatePresentsSkipped;
        }
    }
    return result;
}
__declspec(noinline) uintptr_t scene(void* render,void* graphics,void* task,uint32_t worker){
    const auto id=++sceneCalls;sceneThread.store(GetCurrentThreadId());
    const auto status=mgs5vr::headCamera().status();
    if(!enabled.load()||!status.active||mgs5vr::nativeAvatarEditActive()||mgs5vr::nativeSceneCanvasActive()||insideStereo||!mgs5vr::sceneCaptureAvailable())
        return originalScene(render,graphics,task,worker);
    SceneSource source;{std::lock_guard lock(sceneMutex);source=sceneSource;}
    bool contains=false;auto candidate=field<uintptr_t>(render,layout.renderViewports);
    for(unsigned n=0;candidate&&n<16;++n){if(candidate==source.viewport){contains=true;break;}candidate=field<uintptr_t>(reinterpret_cast<void*>(candidate),layout.viewportNext);}
    const auto now=mgs5vr::steadyMilliseconds();
    const auto& sample=source.pair.sample;
    const bool gz=renderBuild==mgs5vr::RenderBuild::groundZeroes_1_0_0_5;
    const auto drawOwner=mgs5vr::trackedDrawOwner(source.pair.identity,sample,status,gz);
    // GZ installs its own rig. controllerRigEnabled() describes only TPP.
    // Both games need a fresh skin for the moving handset. Native Pause
    // stops skin publication and can still draw from tracked eye cameras.
    const bool missingRig=gz?!mgs5vr::mayReplayGzStereo(sample,drawOwner):
        mgs5vr::controllerRigEnabled()&&!sample.rigSequence
        &&(!sample.menuOpen||(sample.menuIdroid&&sample.controllers.handheldMenus))
        &&!sample.controllers.frontEnd&&!sample.controllers.avatarEditor&&!sample.controllers.authoredCamera;
    if(missingRig||!contains||sample.activation!=status.activation||now<sample.sampleTime
        ||now-sample.sampleTime>mgs5vr::freshEyeAgeMs
        ||std::memcmp(reinterpret_cast<void*>(source.grCamera+0x30),source.pair.world.data(),sizeof(source.pair.world))){++sceneRejected;return originalScene(render,graphics,task,worker);}
    const auto contextOwner=field<uintptr_t>(graphics,layout.graphicsContext);
    auto* context=contextOwner?field<ID3D11DeviceContext*>(reinterpret_cast<void*>(contextOwner),8):nullptr;
    if(!context){++sceneRejected;return originalScene(render,graphics,task,worker);}
    sceneContextType.store(context->GetType());
    // Optional read-only native visibility evidence for this accepted source,
    // before either eye changes GrCamera or begins native replay.
    mgs5vr::observePlayerVisibilityForSource(source.pair.sample,id);
    NativeRestore saved(source.grCamera,source.viewport);insideStereo=true;stereoTarget=field<uintptr_t>(render,layout.renderTarget);
    alignas(16) std::array<float,16> authoredView{},authoredProjection{};
    // Every native UI camera inherits this viewport's aspect, including the
    // field HUD. Preserve its canvas projection before any eye replay changes
    // the scalar; a title-only snapshot leaves gameplay correction disabled.
    std::memcpy(authoredProjection.data(),saved.viewportMatrices.data(),sizeof(authoredProjection));
    if(source.pair.sample.controllers.frontEnd){
        // Title layout retains the native publication camera; the stereo
        // replay alone supplies the tracked cabin cameras.
        authoredView=source.pair.view;
    }
    mgs5vr::publishOpticMarkerFrame(source.pair.sample);
    mgs5vr::publishFieldCollectionHand(source.pair.sample);
    const auto markerSnapshot=mgs5vr::opticWaypoints();
    const auto cameraCount=pairCount.load();uintptr_t result{};bool complete=true;
    mgs5vr::beginSceneTiming(context,id);
    const bool titleSurface=source.pair.sample.controllers.frontEnd
        &&!source.pair.sample.controllers.scriptedDemo;
    // The front end has no player-hand interaction. Exclude this player's
    // verified model groups from BOTH eye replays as well as the panel source;
    // hiding only the source leaves tracked arms floating around the title.
    // The guard restores the exact native visibility flags on every exit.
    mgs5vr::MenuCapturePlayerExclusion excludeTitlePlayer(titleSurface?source.pair.sample.playerOwner:0,
        titleSurface&&source.pair.sample.controllers.openingSelector);
    // The telescope has one real ocular. Draw its own narrow-angle native
    // scene after both ordinary HMD eyes. All three draws use the
    // same simulation/hand publication and only one native present is queued.
    const auto& optic=source.pair.sample.controllers.optic;
    const auto& scope=source.pair.sample.weaponScope;
    const bool scopeAtEye=std::any_of(source.pair.sample.views.begin(),source.pair.sample.views.end(),
        [&](const auto& eye){return mgs5vr::weaponScopeEyeVisible(scope,eye.pose);});
    const auto scopeView=!optic.held&&!source.pair.sample.menuOpen&&scopeAtEye
        ?mgs5vr::weaponScopeSceneView(scope):std::nullopt;
    const bool binocularLensVisible=optic.held&&optic.pose.tracked
        &&source.pair.sample.controllers.magnification>1.0001f&&std::any_of(
        source.pair.sample.views.begin(),source.pair.sample.views.end(),
        [&](const auto& eye){return mgs5vr::binocularLensInView(optic.pose,eye,optic.maxEyeDistance);});
    const bool collimator=scope.dotReticle&&scope.magnification==1.f&&!scope.opaqueAtOnePower;
    const auto& studio=source.pair.sample.controllers.studio;
    const bool rocketGuidance=source.pair.sample.rocketArmGuidance&&!source.pair.sample.menuOpen;
    const bool studioCamera=studio&&mgs5vr::studioCameraRequested(*studio,source.pair.sample.menuOpen,optic.held,rocketGuidance);
    const std::optional<mgs5vr::EyeView> studioView=studioCamera
        ?std::optional<mgs5vr::EyeView>{mgs5vr::EyeView{studio->shutter&&studio->shutter>mgs5vr::acceptedStudioShutter()
            ?studio->shutterPose:mgs5vr::compose(studio->camera,mgs5vr::studioCameraLens),{-.50f,.50f,.50f,-.50f}}}:std::nullopt;
    const float rocketAspect=std::abs(authoredProjection[5]/authoredProjection[0]);
    const float rocketX=std::atan(1.f/std::abs(authoredProjection[0]));
    const float rocketY=std::atan(1.f/std::abs(authoredProjection[5]));
    const bool rocketSocket=rocketGuidance&&source.pair.sample.rocketArmSocketTracked;
    const auto rocketPose=rocketSocket&&source.pair.sample.controllers.rocketArmScreen
        ?mgs5vr::rocketArmRenderPose(source.pair.sample.rocketArmCamera):std::nullopt;
    const std::optional<mgs5vr::EyeView> rocketView=rocketPose&&std::isfinite(rocketAspect)
        &&rocketAspect>.5f&&rocketAspect<3.f
        ?std::optional<mgs5vr::EyeView>{{source.pair.sample.headPose,{-rocketX,rocketX,rocketY,-rocketY}}}:std::nullopt;
    const auto opticView=rocketGuidance?rocketView:studioView?studioView:!diagnosticLensRendering.load()?std::nullopt:binocularLensVisible?mgs5vr::binocularSceneView(optic.pose,
        source.pair.sample.controllers.magnification):collimator?std::nullopt:scopeView;
    mgs5vr::ComPtr<ID3D11Texture2D> opticScene;
    // Snapshot text and both-eye facing once for this stereo transaction.
    // A live binding reload must never give the two eyes different help.
    const auto& hintSource=source.pair.sample;
    const auto& hintControls=hintSource.controllers;
    const bool accHint=hintControls.cabinDeployHint&&hintControls.cabinPlay&&!hintControls.cabinTransit
        &&!hintSource.menuOpen&&!hintSource.menuIdroid&&hintSource.wristPanelTracked
        &&!hintControls.equipmentOpen&&!hintControls.commandControls&&!hintControls.nativeGamepad
        &&!hintControls.frontEnd&&!hintControls.loading&&!hintControls.scriptedDemo&&!hintControls.optic.held;
    const auto studioHint=studio?mgs5vr::studioWristHint(*studio):std::string{};
    const bool heldObjectHint=!studioHint.empty()
        &&hintSource.wristPanelTracked&&!hintSource.menuOpen&&!hintControls.loading;
    const auto hintBindings=accHint?mgs5vr::controlPromptBindings():nullptr;
    const std::string hintBinding=heldObjectHint
        ?studioHint
        :hintBindings?hintBindings->label("system.idroid"):std::string{};
    const std::array<mgs5vr::Pose,2> hintEyes{
        mgs5vr::nativeEyePose(hintSource.nativePose,hintSource.headPose,hintSource.views[0].pose),
        mgs5vr::nativeEyePose(hintSource.nativePose,hintSource.headPose,hintSource.views[1].pose)};
    const bool drawAccHint=(accHint||heldObjectHint)&&!hintBinding.empty()&&hintBinding!="UNBOUND"
        &&mgs5vr::panelFacesBothEyes(hintSource.wristPanel,hintEyes);
    const auto& kit=hintControls.wristKit;
    std::optional<mgs5vr::Pose> kitPose;
    if(kit.page!=mgs5vr::KitPage::hidden&&hintSource.wristPanelTracked&&!drawAccHint
       &&!hintSource.menuOpen&&!hintSource.menuIdroid&&!hintControls.equipmentOpen
       &&!hintControls.commandControls&&!hintControls.nativeGamepad&&!hintControls.frontEnd
       &&!hintControls.scriptedDemo&&!hintControls.loading&&!hintControls.cabinPlay
       &&mgs5vr::panelFacesBothEyes(hintSource.wristPanel,hintEyes)){
        const auto head=mgs5vr::nativeTrackedPose(hintSource.nativePose,hintSource.headPose,hintSource.headPose);
        const auto panel=mgs5vr::kitPanel(kit.page,hintSource.wristPanel,head);
        if(mgs5vr::panelFacesBothEyes(panel.pose,hintEyes))kitPose=panel.pose;
    }
    const uint32_t extraPass=opticView?1u:0u;
    mgs5vr::setCabinCoverOpening(source.pair.sample.controllers.openingPropsActive
        ?source.pair.sample.controllers.openingBench.lidOpen:0.f);
    // The eye draw and the final overlays may be separated by the lens.
    // Preserve each eye's exact transforms. Rebuilding the viewport for
    // overlays also records native opaque/depth work and can change the
    // projection after the saved colour and depth have already been drawn.
    struct HeadDraw {
        mgs5vr::EyeFrame frame{};
        mgs5vr::Pose native{};
        std::array<float,16> view{},projection{};
        mgs5vr::HudView hud{};
    };
    std::array<HeadDraw,2> heads{};
    const auto finishHead=[&](ID3D11DeviceContext* afterContext,const HeadDraw& head){
        drawingEye=head.frame;
        const auto eye=drawingEye.eye;
        const auto& native=head.native;
        const auto& eyeView=head.view;
        const auto& eyeProjection=head.projection;
        const auto hudView=head.hud;
        const auto& skinForLight=source.pair.sample;
        const auto& handsForLight=skinForLight.controllers;
        const bool cabinLight=handsForLight.openingPropsActive||handsForLight.cabinPlay;
        const bool physicalProps=cabinLight||skinForLight.itemPocket||skinForLight.sidearmHolster
            ||skinForLight.reloadRig||handsForLight.optic.held||(studio&&studio->available&&studio->cameraHand>=0);
        // Meter the native scene once for this pair before the first late prop.
        const mgs5vr::PropLightScope propLighting(physicalProps?afterContext:nullptr,drawingEye,eyeView,cabinLight);
        if(afterContext&&source.pair.sample.controllers.openingPropsActive){
            // The title camera is the only authenticated native cabin anchor
            // currently available. Keep the props in that same FOX frame so
            // they move with the authored helicopter shot instead of becoming
            // a head-locked overlay. The shared layout keeps the radio and all
            // six semantic tapes reachable and large enough to read.
            // Use the same title-camera basis as the existing spatial panel.
            // Raw nativePose is the FOX camera heading; placing OpenXR-local
            // props directly on it mirrors the rack away from the viewer.
            const auto& cabin=source.pair.sample.controllers;
            const auto titleOrigin=cabin.openingWorldAnchored?cabin.openingWorldOrigin:
                mgs5vr::nativeTrackedPose(source.pair.sample.nativePose,source.pair.sample.headPose,cabin.openingOrigin);
            const auto& bench=cabin.openingBench;
            const auto propWorld=[&](mgs5vr::Pose pose){
                alignas(16) auto propValues=values(mgs5vr::compose(titleOrigin,pose));
                std::array<float,16> world{};originalWorld(propValues.data(),world.data());
                return world;
            };
            mgs5vr::CabinDeckMatrices deck{};
            deck.slot=propWorld(bench.layout.slot);
            const auto key=[&](mgs5vr::Pose pose,float travel){
                return propWorld(mgs5vr::compose(pose,mgs5vr::Pose{{},{0,0,-.0018f*travel}}));
            };
            deck.eject=key({bench.player.orientation,bench.layout.eject},bench.ejectTravel);
            deck.play=key(mgs5vr::compose(bench.player,mgs5vr::Pose{{},mgs5vr::cabinPlayKey}),bench.playTravel);
            for(size_t i=0;i<bench.tapes.size();++i)deck.tapes[i]=propWorld(bench.tapes[i].pose);
            mgs5vr::drawOpeningProps(afterContext,bench,deck,eyeView,eyeProjection,drawingEye);
        }
        if(afterContext&&studio&&studio->available&&!studio->keyboardOnly){
            const auto matrix=[&](mgs5vr::Pose pose){alignas(16) auto v=values(pose);std::array<float,16> world{};
                originalWorld(v.data(),world.data());return world;};
            const auto& sample=source.pair.sample;
            const bool anchoredCabin=studio->cabin&&sample.controllers.openingWorldAnchored;
            const auto room=anchoredCabin
                ?mgs5vr::compose(sample.controllers.openingWorldOrigin,sample.controllers.openingLayout.room)
                :mgs5vr::nativeTrackedPose(sample.nativePose,sample.headPose,studio->roomTracking);
            const auto cameraWorld=anchoredCabin&&studio->cameraHand<0
                ?mgs5vr::compose(room,mgs5vr::compose(mgs5vr::inverse(studio->roomTracking),studio->camera))
                :mgs5vr::nativeTrackedPose(sample.nativePose,sample.headPose,studio->camera);
            mgs5vr::CabinStudioMatrices matrices{};
            // The photo tool shares the outer hip with the sortie sidearm.
            // Keep its existing grip, paper and keyboard interactions, and
            // bring its housing into view when the player picks it up.
            matrices.showCamera=!sample.sortieCargoPockets||!studio->fieldCameraHolster||studio->cameraHand>=0;
            matrices.camera=matrix(cameraWorld);
            for(size_t i=0;i<6;++i){
                auto button=mgs5vr::studioControlPose(cameraWorld,static_cast<mgs5vr::StudioControl>(i));
                if(studio->pressedControl==static_cast<int>(i))
                    button=mgs5vr::compose(button,mgs5vr::Pose{{},{0,0,-.0016f}});
                matrices.controls[i]=matrix(button);
            }
            matrices.cameraStatus=matrix(mgs5vr::compose(cameraWorld,mgs5vr::Pose{{},mgs5vr::studioStatusCenter}));
            matrices.finder=matrix(mgs5vr::compose(cameraWorld,mgs5vr::Pose{{},mgs5vr::studioFinderCenter}));
            for(size_t side=0;side<2;++side){
                const bool pressed=studio->shutterDown&&studio->cameraHand==static_cast<int>(side);
                matrices.shutters[side]=matrix(mgs5vr::compose(cameraWorld,mgs5vr::Pose{{},mgs5vr::studioShutterCenter(side,pressed)}));
            }
            for(const auto& paper:studio->papers)matrices.papers.push_back(matrix(paper.field
                ?mgs5vr::nativeTrackedPose(sample.nativePose,sample.headPose,paper.fieldPose)
                :mgs5vr::compose(room,paper.pose)));
            if(studio->cabin){
                matrices.marker=matrix(mgs5vr::compose(room,studio->marker));
                matrices.notes=matrix(mgs5vr::compose(room,mgs5vr::Pose{{},mgs5vr::studioNotesHome}));
                matrices.padFace=matrix(mgs5vr::compose(room,mgs5vr::Pose{{-.70710678f,0,0,.70710678f},mgs5vr::studioNotesHome}));
                for(size_t i=0;i<studio->pinTarget.size();++i)
                    if(studio->pinTarget[i])matrices.placement[i]=matrix(mgs5vr::compose(room,*studio->pinTarget[i]));
            }
            if(studio->editor>=0){
                matrices.keyboard=matrix(mgs5vr::compose(room,studio->keyboard));
                for(size_t key=0;key<44;++key){
                    if(studio->confirmPaper&&key!=33&&key!=43)continue;
                    auto pose=mgs5vr::studioEditorKeyPose(*studio,key);
                    if(studio->pressedKey==static_cast<int>(key))pose=mgs5vr::compose(pose,mgs5vr::Pose{{},{0,0,-.0018f}});
                    matrices.keys[key]=matrix(mgs5vr::compose(room,pose));
                }
                const auto keyboard=mgs5vr::compose(room,studio->keyboard);
                matrices.caption=matrix(mgs5vr::compose(keyboard,mgs5vr::Pose{{},{0,.078f,0}}));
                matrices.paperConfirmation=matrices.keyboard;
            }
            mgs5vr::drawCabinStudio(afterContext,*studio,matrices,eyeView,eyeProjection,drawingEye,studioCamera?opticScene.Get():nullptr);
        }
        if(afterContext&&!source.pair.sample.menuOpen){
            const auto worldFromMount=[&](mgs5vr::Pose pose){
                alignas(16) auto v=values(pose);
                // Retail writes its output with MOVAPS. The return type itself
                // must be aligned even when MSVC elides a copy into the caller.
                struct alignas(16) NativeWorld {std::array<float,16> values;};
                NativeWorld world{};
                originalWorld(v.data(),world.values.data());
                return world;
            };
            const auto& devices=source.pair.sample.fieldDevicePose;
            const auto& skin=source.pair.sample;
            if(skin.itemPocket||skin.sidearmHolster||skin.reloadRig){
                mgs5vr::PouchRenderList items{};
                items.closedCompartments=skin.sortieCargoPockets;
                if(const auto& reload=skin.reloadRig){
                    items.ammoCode=reload->id.ammo;
                    items.dry=skin.controllers.reload.dry&&skin.controllers.reload.id==reload->id;
                    items.ammoDock=worldFromMount(reload->pouch).values;
                    // The spare stays in its holder during extraction. The
                    // player can bring the old magazine back over this spot.
                    if(reload->spareVisible){
                        items.parkedAmmo=worldFromMount(reload->spare).values;
                        items.showParkedAmmo=true;
                    }
                    if(reload->loose){
                        items.showLooseAmmo=true;
                        items.looseAmmo=worldFromMount(*reload->loose).values;
                    }
                }
                if(skin.sidearmHolster){
                    items.hasHolster=true;items.holster=worldFromMount(*skin.sidearmHolster).values;
                    items.sidearmCode=skin.sidearmCode;
                    items.lightChannel=skin.sidearmLightChannel;
                }
                if(skin.sidearmLight){
                    items.hasLight=true;
                    items.sidearmLight=worldFromMount(*skin.sidearmLight).values;
                }
                if(skin.sidearmMagazine){
                    items.sidearmMagazine=worldFromMount(*skin.sidearmMagazine).values;
                    items.sidearmAmmoCode=skin.sidearmAmmoCode;
                }
                if(skin.sidearmReceiver){items.hasSidearm=true;items.sidearm=worldFromMount(*skin.sidearmReceiver).values;}
                for(size_t i=0;i<items.equipment.size();++i){
                    auto entry=skin.pouchContents[i];
                    if(!entry.equipment)continue;
                    const bool carried=skin.controllers.pouchGrip&&skin.controllers.pouchGrip->index==i&&skin.carriedPouchItem;
                    if(items.closedCompartments&&!carried)continue;
                    if(!items.closedCompartments)items.compartments[i]=worldFromMount(entry.world).values;
                    if(carried)entry=*skin.carriedPouchItem;
                    else entry.world=mgs5vr::pocketMesh(entry.world,entry.equipment);
                    items.equipment[i]=entry.equipment;
                    alignas(16) auto v=values(entry.world);
                    originalWorld(v.data(),items.worlds[i].data());
                }
                mgs5vr::drawPouchContents(afterContext,items,eyeView,eyeProjection,drawingEye);
            }
            if(devices[0]&&(!skin.sortieCargoPockets||skin.controllers.palmFromFieldDevice[0]))
                mgs5vr::drawStowedIdroid(afterContext,worldFromMount(*devices[0]).values,eyeView,eyeProjection,drawingEye);
            if(devices[1]&&(!skin.sortieCargoPockets||skin.controllers.palmFromFieldDevice[1])
               &&!optic.held&&!source.pair.sample.controllers.binocularSelected)
                mgs5vr::drawPhysicalBinoculars(afterContext,worldFromMount(*devices[1]).values,eyeView,
                    eyeProjection,1.f,nullptr,false,&drawingEye);
        }
        if(afterContext&&optic.held&&optic.pose.tracked&&optic.pose.kind==mgs5vr::OpticKind::binocular){
            const auto body=mgs5vr::nativeTrackedPose(source.pair.sample.nativePose,
                source.pair.sample.headPose,optic.pose.renderBody);
            alignas(16) auto bodyValues=values(body);
            alignas(16) std::array<float,16> bodyWorld{};
            originalWorld(bodyValues.data(),bodyWorld.data());
            mgs5vr::drawPhysicalBinoculars(afterContext,bodyWorld,eyeView,eyeProjection,
                source.pair.sample.controllers.magnification,opticScene.Get(),
                // Raising the ocular to either eye opens its physical lens
                // for both eyes. Independent pupil-radius gates left the
                // other eye looking at opaque brown glass at normal IPD.
                binocularLensVisible,&drawingEye);
        }
        if(afterContext&&scopeView&&mgs5vr::weaponScopeEyeVisible(scope,source.pair.sample.views[eye].pose)){
            const auto ocular=mgs5vr::nativeTrackedPose(source.pair.sample.nativePose,source.pair.sample.headPose,scope.ocular);
            alignas(16) auto ocularValues=values(ocular);
            alignas(16) std::array<float,16> ocularWorld{};
            originalWorld(ocularValues.data(),ocularWorld.data());
            mgs5vr::drawPhysicalWeaponScope(afterContext,ocularWorld,eyeView,eyeProjection,scope.radius,scope.magnification,opticScene.Get(),scope.dotReticle,scope.opaqueAtOnePower);
        }
        const auto& wrist=source.pair.sample;
        if(afterContext&&rocketView&&opticScene){
            const float width=wrist.controllers.rocketArmScreenWidth;
            if(const auto panel=rocketSocket?mgs5vr::rocketArmDisplay(wrist.rocketArmSocket,width,rocketAspect):std::nullopt){
                // A flipped-up oval above the wrist socket follows the exact forearm
                // transaction rendered in both eyes. Preserve flight pixels
                // and their native aspect; do not borrow terminal equipment.
                const auto screen=*panel;
                alignas(16) auto screenValues=values(screen);
                alignas(16) std::array<float,16> screenWorld{};
                originalWorld(screenValues.data(),screenWorld.data());
                mgs5vr::drawIdroidGuidance(afterContext,screenWorld,eyeView,eyeProjection,
                    width,rocketAspect,opticScene.Get(),drawingEye);
            }
        }
        if(rocketGuidance&&eye==0){
            static uint64_t lastRocketReport{};
            if(now-lastRocketReport>=1000){
                lastRocketReport=now;
                mgs5vr::log("Rocket guidance source="+std::to_string(id)+" rig="+std::to_string(wrist.rigSequence)
                    +" aspect="+std::to_string(rocketAspect)+" view="+std::to_string(rocketView.has_value())
                    +" pixels="+std::to_string(bool(opticScene))+" socket="+std::to_string(rocketSocket));
            }
        }
        if(!titleSurface&&!wrist.menuOpen&&hudView==mgs5vr::HudView::world
                &&wrist.controllers.hudMode!=mgs5vr::HudMode::off){
            std::optional<std::array<float,16>> markerHousing;
            if(optic.held&&optic.pose.tracked&&optic.pose.kind==mgs5vr::OpticKind::binocular){
                const auto body=mgs5vr::nativeTrackedPose(wrist.nativePose,wrist.headPose,optic.pose.renderBody);
                alignas(16) auto bodyValues=values(body);markerHousing.emplace();
                originalWorld(bodyValues.data(),markerHousing->data());
            }
            mgs5vr::drawWorldWaypoints(afterContext,eyeView,eyeProjection,native.position,markerSnapshot,
                wrist.controllers.hudMode,wrist.controllers.enemyWorldMarkers,markerHousing?&*markerHousing:nullptr,wrist.controllers.enemyMarkerScale);
        }
        if(afterContext&&drawAccHint){
            alignas(16) auto hintPose=values(wrist.wristPanel);
            alignas(16) std::array<float,16> hintWorld{};
            originalWorld(hintPose.data(),hintWorld.data());
            mgs5vr::drawAccWristHint(afterContext,hintWorld,eyeView,eyeProjection,hintBinding);
        }else if(afterContext&&kitPose&&!titleSurface){
            alignas(16) auto pose=values(*kitPose);
            alignas(16) std::array<float,16> world{};
            originalWorld(pose.data(),world.data());
            mgs5vr::drawWristKit(afterContext,world,eyeView,eyeProjection,kit,drawingEye);
        }
        if(afterContext&&!titleSurface&&wrist.playerOwner&&wrist.controllers.eyepatch
           &&!wrist.controllers.frontEnd&&!wrist.controllers.scriptedDemo){
            // Use this source transaction for the patch and both eyes, including
            // the runtime's actual IPD and asymmetric FOV. Never unhide the head.
            mgs5vr::drawFirstPersonEyepatch(afterContext,wrist.headPose,wrist.views[1].pose,drawingEye.view);
        }
        // The equipment category screen is native UI orders 133..136. The
        // worker-side UI hook remaps those real pixels to the wrist picker;
        // there is deliberately no generated instruction-card draw here.
        try{if(mgs5vr::captureSceneEye(afterContext,drawingEye))++sceneCopies;else {complete=false;sceneFailure=5;}}
        catch(const std::exception& ex){complete=false;sceneFailure=7;mgs5vr::log(std::string("Native eye capture: ")+ex.what());}
    };
    const auto currentContext=[&]{
        const auto owner=field<uintptr_t>(graphics,layout.graphicsContext);
        return owner?field<ID3D11DeviceContext*>(reinterpret_cast<void*>(owner),8):nullptr;
    };
    for(uint32_t pass=0;pass<2+extraPass;++pass){
        sceneRenderPass=pass;
        const bool lensPass=extraPass&&pass==2;
        const bool rocketPass=lensPass&&rocketView.has_value();
        const uint32_t eye=pass;
        // Share this pass role with native UI workers and custom markers.
        // Equipping binoculars is not recon vision; the source-frame optic
        // must be aligned with the eye. A rifle's lens is never binoculars.
        const auto hudView=mgs5vr::hudViewForPass(eye,optic.held&&optic.active
            &&optic.pose.tracked&&optic.pose.kind==mgs5vr::OpticKind::binocular);
        saved.restore();eyeViewport=source.viewport;clipProjection=gpuProjection=false;
        drawingEye={lensPass?*opticView:source.pair.sample.views[eye],id,source.pair.sample.trackingSequence,status.activation,source.pair.sample.sampleTime,eye,false,false};
        if(!lensPass)drawingEye.delivery=drawOwner;
        // FOX sky/lighting expects a centered render projection. Keep the
        // runtime's asymmetric optics separately and crop the enclosing image
        // at submission. The handheld camera alone owns magnification.
        drawingEye.displayFov=drawingEye.view.fov;
        drawingEye.magnification=1.f;
        const auto renderFov=mgs5vr::enclosingEyeFov(drawingEye.displayFov);
        if(!renderFov){complete=false;sceneFailure=4;break;}
        drawingEye.view.fov=*renderFov;
        const auto native=rocketPass?*rocketPose
            :mgs5vr::nativeEyePose(source.pair.sample.nativePose,source.pair.sample.headPose,drawingEye.view.pose);
        alignas(16) auto nativeValues=values(native);
        alignas(16) std::array<float,16> eyeWorld{},eyeView{};
        alignas(16) std::array<unsigned char,0x140> inverseInput{};
        std::memcpy(inverseInput.data()+layout.inversePose,nativeValues.data(),sizeof(nativeValues));
        originalWorld(nativeValues.data(),eyeWorld.data());originalView(inverseInput.data(),eyeView.data());
        const auto eyeInverseError=std::max(inverseError(eyeWorld,eyeView),inverseError(eyeView,eyeWorld));
        if(eyeInverseError>=0.003f){
            std::ostringstream failure;failure.precision(9);
            failure<<"Native eye inverse rejected source="<<id<<" lens="<<lensPass
                <<" rocket="<<rocketGuidance<<" error="<<eyeInverseError<<" pose=";
            for(const auto value:nativeValues)failure<<value<<',';
            mgs5vr::log(failure.str());
            // A rejected remote-camera transform has no authority over the
            // already captured, valid Snake eyes. Restore those head passes
            // without this frame's feed; never trigger the theatre fallback.
            if(lensPass&&rocketGuidance){opticScene.Reset();continue;}
            complete=false;sceneFailure=3;break;
        }
        std::memcpy(reinterpret_cast<void*>(source.grCamera+0x30),eyeWorld.data(),sizeof(eyeWorld));
        std::memcpy(reinterpret_cast<void*>(source.grCamera+0x70),eyeView.data(),sizeof(eyeView));
        // Until per-eye temporal resources are isolated, publish a zero-motion
        // camera history. This avoids introducing the opposite eye's history.
        std::memcpy(reinterpret_cast<void*>(source.grCamera+0xb0),eyeView.data(),sizeof(eyeView));
        if(!titleSurface&&!rocketPass)saved.applyTrackedNearPlane();
        if(!titleSurface&&!source.pair.sample.controllers.authoredCamera)saved.applyGzTrackedFocus();
        // The viewport builder can consume adaptation data too. Own the lens
        // state before any native viewport work, and restore it on early exits.
        std::optional<LensExposureGuard> exposure;
        exposure.emplace(lensPass,source.viewport,
            rocketPass?std::numeric_limits<uint64_t>::max():optic.held?1:scope.weaponIdentity,id,mgs5vr::steadyMilliseconds());
        {
            // FOX records its opaque/depth passes while building the viewport,
            // before originalScene composites it. Keep the same eye publication
            // around that work, and refresh its projection at the native upload.
            std::optional<mgs5vr::OpticNativeLightingScope> lighting;
            std::optional<mgs5vr::OpticLightingMatrix> binocularWorld;
            if(!lensPass){
                if(optic.held&&optic.pose.tracked&&optic.pose.kind==mgs5vr::OpticKind::binocular){
                    const auto body=mgs5vr::nativeTrackedPose(source.pair.sample.nativePose,source.pair.sample.headPose,optic.pose.renderBody);
                    alignas(16) auto bodyValues=values(body);binocularWorld.emplace();originalWorld(bodyValues.data(),binocularWorld->data());
                }
                auto pendingEye=drawingEye;pendingEye.projected=true;
                const auto pendingProjection=field<std::array<float,16>>(reinterpret_cast<void*>(source.viewport),layout.gpuProjection);
                lighting.emplace(pendingEye,source.grCamera,eyeView,pendingProjection,true,binocularWorld?&*binocularWorld:nullptr);
                viewportLighting=&*lighting;
            }
            originalViewport(reinterpret_cast<void*>(source.viewport),0);
            viewportLighting=nullptr;
        }
        if(!clipProjection||!gpuProjection){complete=false;sceneFailure=4;break;}
        // A remote projectile camera can be entirely outside Snake's view.
        // Keep the native planes just built from its position. Hand-held
        // optics still share the head's prepared visibility volume.
        if(lensPass&&!rocketPass)saved.preserveOpticVisibility();
        // Keep native visibility preparation independent of the telescope's
        // narrow raster FOV. Update scalar consumers only after clip/GPU build.
        // The optical raster has its own narrow projection. Keep the shared
        // camera's focal/LOD consumers on the HMD scale: those native jobs
        // outlive this draw and must not cull the peripheral world as though
        // the user were looking only through the magnified camera.
        if(!rocketPass)saved.applyNativeProjectionScales(lensPass
            ?mgs5vr::enclosingEyeFov(source.pair.sample.views[0].fov).value_or(source.pair.sample.views[0].fov)
            :drawingEye.view.fov);
        std::memcpy(reinterpret_cast<void*>(source.viewport+layout.previousView),eyeView.data(),sizeof(eyeView));
        std::memcpy(reinterpret_cast<void*>(source.viewport+layout.previousProjection),reinterpret_cast<void*>(source.viewport+layout.gpuProjection),sizeof(eyeView));
        drawingEye.projected=true;
        const auto eyeProjection=field<std::array<float,16>>(reinterpret_cast<void*>(source.viewport),layout.gpuProjection);
        mgs5vr::setUiRenderSource(drawingEye,source.grCamera,eyeView,eyeProjection,source.pair.sample,authoredView,authoredProjection,hudView);
        mgs5vr::ReconModelVisibilityScope reconVisibility(source.pair.sample.controllers.hudMode,
            hudView,source.pair.sample.controllers.binocularActorGlow);
        {
            // Observe the native lighting on this exact synchronous replay;
            // never borrow the handheld lens pass or a newer camera pose.
            std::optional<mgs5vr::OpticLightingMatrix> binocularWorld;
            if(!lensPass&&optic.held&&optic.pose.tracked
               &&optic.pose.kind==mgs5vr::OpticKind::binocular){
                const auto body=mgs5vr::nativeTrackedPose(source.pair.sample.nativePose,
                    source.pair.sample.headPose,optic.pose.renderBody);
                alignas(16) auto bodyValues=values(body);
                binocularWorld.emplace();
                originalWorld(bodyValues.data(),binocularWorld->data());
            }
            mgs5vr::OpticNativeLightingScope lightingSource(drawingEye,source.grCamera,
                eyeView,eyeProjection,!lensPass,
                binocularWorld?&*binocularWorld:nullptr);
            result=originalScene(render,graphics,task,worker);
        }
        exposure.reset();
        mgs5vr::clearUiRenderSource();
        // Native passes may finish and replace the current deferred context.
        auto* afterContext=currentContext();
        if(lensPass){
            // This texture is separate from the stereo mailbox. Capturing an
            // unfinished eye into the mailbox can publish a partial pair and
            // later overwrite pixels that the XR compositor is still reading.
            if(!mgs5vr::capturePhysicalOpticScene(afterContext,eyeView,eyeProjection,native.position,opticScene.GetAddressOf(),
                !rocketGuidance&&!studioCamera&&mgs5vr::worldHudVisible(source.pair.sample.controllers.hudMode,hudView),&markerSnapshot,source.pair.sample.controllers.enemyMarkerScale))
                mgs5vr::log("Physical optic scene copy unavailable; retaining normal head views");
            if(studioCamera&&opticScene&&studio->shutter>mgs5vr::acceptedStudioShutter())
                mgs5vr::captureStudioPhoto(afterContext,opticScene.Get(),studio->shutter);
            continue;
        }
        mgs5vr::snapshotNativeEyeDepth(afterContext,drawingEye);
        heads[eye]={drawingEye,native,eyeView,eyeProjection,hudView};
        if(!extraPass)finishHead(afterContext,heads[eye]);
        else if(!opticHeadScenes[eye].transfer(afterContext,id,false)){
            complete=false;sceneFailure=8;break;
        }
    }
    if(extraPass&&complete){
        saved.restore();eyeViewport=0;
        for(uint32_t eye=0;eye<2&&complete;++eye){
            auto* afterContext=currentContext();
            if(!opticHeadScenes[eye].transfer(afterContext,id,true)){
                complete=false;sceneFailure=8;break;
            }
            finishHead(afterContext,heads[eye]);
        }
    }
    if(titleSurface){
        // Late native Title layers finish after this scene callback. Leave a
        // clean native-camera pass last, then copy its completed menu at
        // Present for the next stereo pair. Never feed an eye containing the
        // spatial panel back into the panel's image.
        saved.restore();sceneRenderPass=2+extraPass;eyeViewport=0;drawingEye={};
        mgs5vr::clearUiRenderSource();
        result=originalScene(render,graphics,task,worker);
    }
    if(pairCount.load()!=cameraCount){complete=false;sceneFailure=6;}
    const auto timingOwner=field<uintptr_t>(graphics,layout.graphicsContext);
    mgs5vr::endSceneTiming(timingOwner?field<ID3D11DeviceContext*>(reinterpret_cast<void*>(timingOwner),8):context,id,complete);
    if(complete){++scenePairs;}
    else {
        ++sceneRejected;mgs5vr::cancelSceneEyes(id);mgs5vr::headCamera().cancel(mgs5vr::HeadCameraStop::matrixMismatch);
        mgs5vr::log("Native scene pair stopped: reason="+std::to_string(sceneFailure.load())+" eye="+std::to_string(drawingEye.eye));
        saved.restore();eyeViewport=0;stereoTarget=0;drawingEye={};insideStereo=false;
        return originalScene(render,graphics,task,worker);
    }
    return result;
}
__declspec(noinline) float* world(void* input,float* output){
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    if(!enabled.load())return originalWorld(input,output);
    const auto source=reinterpret_cast<uintptr_t>(input);
    if(caller==base+layout.worldReturn){
        if(renderBuild==mgs5vr::RenderBuild::groundZeroes_1_0_0_5){
            const auto menu=mgs5vr::gzMenuState();
            if(menu)mgs5vr::headCamera().setNativeMenuOpen(menu->pause||menu->idroid,menu->idroid,menu->pause);
        }
        if(const auto menu=mgs5vr::nativeMenuOpen()){
            mgs5vr::headCamera().setNativeMenuOpen(*menu,mgs5vr::nativeIdroidOpen(),mgs5vr::nativePauseMenuOpen(),
                mgs5vr::nativeIdroidTutorialPaused());
        }
        current={};current.camera=source-layout.cameraPose;
        current.identity=layout.publisher?publicationOwner:current.camera;
        primaryListener=0;primaryListenerSequence=0;
        std::array<float,8> native{};std::memcpy(native.data(),input,sizeof(native));
        current.nativeInput=native;
        current.sample={pose(native.data()),{},0,0,false};
        std::optional<mgs5vr::GzPlayerHead> gzPlayer;
        if(nativePairVerified.load()&&current.identity){
            if(renderBuild==mgs5vr::RenderBuild::groundZeroes_1_0_0_5){
                const auto read=[](uintptr_t address,void* output,size_t size){
                    SIZE_T copied{};return address&&ReadProcessMemory(GetCurrentProcess(),
                        reinterpret_cast<const void*>(address),output,size,&copied)&&copied==size;
                };
                gzPlayer=mgs5vr::readGzPlayerHead(base,current.sample.nativePose,read);
                mgs5vr::observeGzRigCamera(current.identity,gzPlayer);
                if(const auto& player=gzPlayer){
                    if(mgs5vr::headCamera().publishPlayerHead(current.identity,player->entity,current.sample.nativePose,
                        player->root,player->head,mgs5vr::steadyMilliseconds())){
                        static bool reported{};
                        if(!reported){reported=true;mgs5vr::log("GZ native player head joined to scene camera");}
                    }
                }
            }
            // Pause/Help can stop native skin jobs while camera/UI jobs keep
            // running. Publish tracked skin before selecting this camera's rig
            // sample so both eye replays and wrist UI use the same generation.
            mgs5vr::refreshPausedControllerRig(current.identity,current.sample.nativePose);
            current.sample=mgs5vr::headCamera().resolveCurrent(current.identity,current.sample.nativePose);
        }
        if(renderBuild==mgs5vr::RenderBuild::groundZeroes_1_0_0_5)updateGzHeadVisibility(gzPlayer,current.sample);
        alignas(16) auto adjusted=values(current.sample.nativePose);
        // Title's animated UI builds geometry from the native publication.
        // Keep that source intact, and move only the two render cameras into
        // the cabin. Moving the source first deforms its menu before UI replay.
    const bool replace=current.sample.applied&&!current.sample.controllers.frontEnd&&!current.sample.controllers.avatarEditor;
        auto* result=originalWorld(replace?static_cast<void*>(adjusted.data()):input,output);
        std::memcpy(current.world.data(),output,sizeof(current.world));
        current.applied=current.sample.applied;current.haveWorld=true;
        return result;
    }
    // The inverse builder invokes this function synchronously in the same native
    // publication. Reuse the exact pose selected for the world matrix.
    if(caller==base+layout.inverseWorldReturn&&current.haveWorld&&current.camera+layout.cameraPose==source
       &&current.applied&&!current.sample.controllers.frontEnd&&!current.sample.controllers.avatarEditor){
        alignas(16) auto adjusted=values(current.sample.nativePose);
        return originalWorld(adjusted.data(),output);
    }
    return originalWorld(input,output);
}
__declspec(noinline) float* view(void* input,float* output){
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    auto* result=originalView(input,output);
    if(enabled.load()&&caller==base+layout.viewReturn&&current.haveWorld&&current.camera==reinterpret_cast<uintptr_t>(input)+layout.viewInputToCamera){
        std::memcpy(current.view.data(),output,sizeof(current.view));
        try{record(current);}catch(...){}
        current.haveWorld=false;
    }
    return result;
}
__declspec(noinline) uintptr_t extents(void* input,float* output){
    const auto caller=reinterpret_cast<uintptr_t>(_ReturnAddress());
    const auto result=originalExtents(input,output);
    if(insideStereo&&eyeViewport==reinterpret_cast<uintptr_t>(input)&&gpuProjection){
        const auto* matrix=reinterpret_cast<const float*>(eyeViewport+layout.gpuProjection);
        output[0]=1/matrix[0];output[1]=1/matrix[5];output[2]=matrix[14];output[3]=matrix[10];
    }
    thread_local uint64_t last{};const auto now=GetTickCount64();
    if(!enabled.load()||now-last<2000)return result;
    last=now;
    ViewportSample next;next.viewport=reinterpret_cast<uintptr_t>(input);next.caller=caller;next.tick=now;next.thread=GetCurrentThreadId();
    next.stackCount=CaptureStackBackTrace(1,static_cast<DWORD>(next.stack.size()),next.stack.data(),nullptr);
    std::array<unsigned char,0x5e4> bytes{};SIZE_T copied{};
    if(!ReadProcessMemory(GetCurrentProcess(),input,bytes.data(),bytes.size(),&copied)||copied!=bytes.size())return result;
    std::memcpy(next.extents.data(),output,sizeof(next.extents));
    std::memcpy(next.matrices.data(),bytes.data()+layout.viewportMatrices,sizeof(next.matrices));
    std::memcpy(&next.camera,bytes.data()+layout.viewportCamera,sizeof(next.camera));
    std::memcpy(&next.width,bytes.data()+layout.viewportWidth,sizeof(next.width));std::memcpy(&next.height,bytes.data()+layout.viewportHeight,sizeof(next.height));
    std::memcpy(&next.scale,bytes.data()+layout.viewportScale,sizeof(next.scale));
    if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(next.camera+0x30),next.cameraMatrices.data(),sizeof(next.cameraMatrices),&copied)
        ||copied!=sizeof(next.cameraMatrices))return result;
    try{
        std::unique_lock lock(latestMutex,std::try_to_lock);
        if(lock.owns_lock())for(auto& slot:viewports)if(!slot.viewport||slot.viewport==next.viewport){slot=next;break;}
    }catch(...){}
    return result;
}
template<size_t N> bool matches(uintptr_t address,const std::array<unsigned char,N>& expected){
    std::array<unsigned char,N> actual{};SIZE_T copied{};
    return ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(address),actual.data(),N,&copied)&&copied==N&&actual==expected;
}
}
namespace mgs5vr {
bool setRenderCameraExposureIsolation(bool isolate){
    if(renderBuild!=RenderBuild::phantomPain_1_0_15_4)return false;
    // A diagnostic override changes only the next lens pass. Any guard already
    // in flight keeps its lease and restores its captured head state normally.
    lensExposureOverride.store(isolate?1:0);return true;
}
bool setRenderCameraLensRendering(bool renderLens){
    if(renderBuild!=RenderBuild::phantomPain_1_0_15_4)return false;
    diagnosticLensRendering.store(renderLens);return true;
}
std::string renderCameraExposureDiagnostics(){
    std::lock_guard lock(exposureAuditMutex);const auto& a=exposureAudit;
    std::ostringstream out;out<<std::boolalpha;
    out<<"{\"schema\":1,\"experimental_enabled\":"<<lensExposureIsolationEnabled()
        <<",\"lens_render_enabled\":"<<diagnosticLensRendering.load()
        <<",\"source\":"<<a.source<<",\"lens_passes\":"<<a.lensPasses
        <<",\"observed_lens_passes\":"<<a.observedPasses
        <<",\"head_passes\":"<<a.headPasses<<",\"head_source\":"<<a.headSource
        <<",\"isolated\":"<<a.isolated<<",\"head_restored\":"<<a.restored
        <<",\"head_exposure\":"<<a.head<<",\"lens_exposure\":"<<a.lens<<",\"viewport\":\"0x"<<std::hex<<a.viewport<<std::dec<<"\"";
    const auto array=[&](const char* name,const auto& values){out<<",\""<<name<<"\":[";
        for(size_t n=0;n<values.size();++n){if(n)out<<',';out<<"\"0x"<<std::hex<<values[n]<<std::dec<<"\"";}out<<']';};
    array("head_readbacks",a.headReadbacks);array("lens_readbacks",a.lensReadbacks);
    array("head_luminance_textures",a.headLuminance);array("lens_luminance_textures",a.lensLuminance);
    out<<'}';return out.str();
}
void installRenderCamera(uintptr_t moduleBase,const std::filesystem::path& directory,RenderBuild build){
    renderBuild=build;layout=renderLayout(build);
    const bool gz=build==RenderBuild::groundZeroes_1_0_0_5;
    constexpr std::array<unsigned char,10> worldEntry{0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x70};
    constexpr std::array<unsigned char,8> viewEntry{0x48,0x8b,0xc4,0x48,0x89,0x58,0x08,0x55};
    constexpr std::array<unsigned char,8> extentsEntry{0xf3,0x0f,0x10,0x0d,0x24,0x23,0xee,0x01};
    constexpr std::array<unsigned char,9> viewportEntry{0x40,0x57,0x48,0x81,0xec,0xa0,0,0,0};
    constexpr std::array<unsigned char,10> projectionEntry{0x48,0x8b,0xc4,0x48,0x81,0xec,0x88,0,0,0};
    constexpr std::array<unsigned char,12> sceneEntry{0x40,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    constexpr std::array<unsigned char,17> registerEntry{0x40,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0x6c,0x24,0xd9};
    constexpr std::array<unsigned char,16> listenerEntry{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x57};
    constexpr std::array<unsigned char,17> virtualListenerEntry{0x41,0x0f,0x28,0,0xc7,0x02,0,0,0,0,0x48,0x8b,0xc2,0x0f,0x29,0x41,0x40};
    constexpr std::array<unsigned char,15> listenerCaller{0x4c,0x8b,0xc0,0x48,0x8d,0x55,0x07,0x48,0x8b,0xcf,0xe8,0x5e,0x23,0x93,0x01};
    constexpr std::array<unsigned char,15> virtualListenerCaller{0x4c,0x8b,0xc0,0x48,0x8d,0x55,0x07,0x48,0x8b,0xcf,0xe8,0x02,0x24,0x93,0x01};
    constexpr std::array<unsigned char,8> gzExtentsEntry{0xf3,0x0f,0x10,0x0d,0x3c,0x5c,0x5e,0};
    constexpr std::array<unsigned char,11> gzViewportEntry{0x48,0x8b,0xc4,0x57,0x48,0x81,0xec,0xb0,0,0,0};
    constexpr std::array<unsigned char,11> gzPublisherEntry{0x48,0x8b,0xc4,0x55,0x57,0x41,0x54,0x41,0x56,0x41,0x57};
    const auto directCall=[&](uintptr_t returnRva,uintptr_t targetRva){
        std::array<unsigned char,5> bytes{};SIZE_T copied{};int32_t displacement{};
        if(!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<void*>(moduleBase+returnRva-5),bytes.data(),bytes.size(),&copied)
            ||copied!=bytes.size()||bytes[0]!=0xe8)return false;
        std::memcpy(&displacement,bytes.data()+1,4);
        return static_cast<int64_t>(returnRva)+displacement==static_cast<int64_t>(targetRva);
    };
    if(!matches(moduleBase+layout.world,worldEntry)||!matches(moduleBase+layout.view,viewEntry)
        ||!(gz?matches(moduleBase+layout.extents,gzExtentsEntry):matches(moduleBase+layout.extents,extentsEntry))
        ||!(gz?matches(moduleBase+layout.viewport,gzViewportEntry):matches(moduleBase+layout.viewport,viewportEntry))
        ||!matches(moduleBase+layout.projection,projectionEntry)||!matches(moduleBase+layout.scene,sceneEntry)
        ||!matches(moduleBase+layout.registerTarget,registerEntry)||!matches(moduleBase+layout.listener,listenerEntry)
        ||!matches(moduleBase+layout.virtualListener,virtualListenerEntry)
        ||(gz&&!matches(moduleBase+layout.publisher,gzPublisherEntry))
        ||(!gz&&(!matches(moduleBase+0x438123,listenerCaller)||!matches(moduleBase+0x43813f,virtualListenerCaller)))
        ||!directCall(layout.worldReturn,layout.world)||!directCall(layout.viewReturn,layout.view)
        ||!directCall(layout.inverseWorldReturn,layout.world)||!directCall(layout.viewportReturn,layout.viewport)
        ||!directCall(layout.clipReturn,layout.projection)||!directCall(layout.gpuReturn,layout.projection)
        ||!directCall(layout.listenerReturn,layout.listener)||!directCall(layout.virtualListenerReturn,layout.virtualListener))
        throw std::runtime_error("Native scene/matrix/listener signature mismatch");
    // These are the native GPU-projection builder's focal loads, not a field
    // borrowed from the other game: TPP +0x10c, GZ +0xf8.
    constexpr std::array<unsigned char,8> tppFocalLoad{0xf3,0x0f,0x10,0x88,0x0c,0x01,0,0};
    constexpr std::array<unsigned char,8> gzFocalLoad{0xf3,0x0f,0x10,0x88,0xf8,0,0,0};
    if(!(gz?matches(moduleBase+0xf425a7,gzFocalLoad):matches(moduleBase+0x1b96ee,tppFocalLoad)))
        throw std::runtime_error("Native perspective focal-field signature mismatch");
    // GZ's presentation manager requests a display suspension on desktop
    // focus loss. XR owns its presentation independently. Bypass only that
    // display request; preserve native focus state and input handling.
    // The private 1.0.0.5 trace joins the focus flag writer, this consumer,
    // and the stalled presentation queue. No TPP address is used here.
    constexpr std::array<unsigned char,18> gzFocusBranch{
        0x48,0x8b,0x05,0x06,0xf8,0xec,0x00,0x0f,0xb6,0x48,0x38,
        0xf6,0xd1,0xf6,0xc1,0x01,0x75,0x0e};
    if(gz&&!matches(moduleBase+0xfd33c3,gzFocusBranch))
        throw std::runtime_error("GZ background presentation signature mismatch");
    constexpr std::array<unsigned char,16> gzGroupSignature{
        0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xd9,0x0f,0xb7,0x89,0xe8,0x01,0,0};
    constexpr std::array<unsigned char,16> gzVisibilitySignature{
        0x40,0x53,0x56,0x57,0x41,0x54,0x41,0x57,0x48,0x83,0xec,0x30,0x48,0x8b,0x59,0x38};
    if(gz){
        constexpr std::array<unsigned char,14> disableDof{
            0xf3,0x0f,0x10,0x05,0xdc,0x85,0xa5,0x01,0xf3,0x0f,0x11,0x41,0x14,0xc3};
        constexpr std::array<unsigned char,13> copyDof{
            0xf3,0x0f,0x10,0x4e,0x3c,0xf3,0x0f,0x11,0x8f,0x10,0x01,0,0};
        if(!matches(moduleBase+0x3a99e0,disableDof)||!matches(moduleBase+0x39c6f0,copyDof))
            throw std::runtime_error("GZ native focus policy signature mismatch");
        if(!matches(moduleBase+0xf520a0,gzGroupSignature)||!matches(moduleBase+0xf540a0,gzGroupSignature)
           ||!matches(moduleBase+0x6be910,gzVisibilitySignature)
           ||!directCall(0x6bea79,0xf520a0)||!directCall(0x6bea80,0xf540a0))
            throw std::runtime_error("GZ native head visibility signature mismatch");
        gzHideGroup=reinterpret_cast<GzGroupFn>(moduleBase+0xf520a0);
        gzShowGroup=reinterpret_cast<GzGroupFn>(moduleBase+0xf540a0);
    }
    base=moduleBase;
    if(gz){installGzRig(base);installGzRecon(base);}
    if(!directory.empty()){
        std::filesystem::create_directories(directory);
        std::lock_guard lock(evidenceMutex);
        evidence.open(directory/("matrices-"+std::to_string(GetCurrentProcessId())+".jsonl"));
        if(!evidence)throw std::runtime_error("Cannot open native matrix evidence");
        reports=0;
        evidence<<std::setprecision(9)<<"{\"schema\":1,\"image_base\":"<<base<<",\"paired_native_publication\":true,\"joined_to_present\":false}\n";
    }
    struct Hook {uintptr_t rva;void* wrapper;void** original;};
    std::vector<Hook> hooks{
        {layout.world,reinterpret_cast<void*>(&world),reinterpret_cast<void**>(&originalWorld)},
        {layout.view,reinterpret_cast<void*>(&view),reinterpret_cast<void**>(&originalView)},
        {layout.extents,reinterpret_cast<void*>(&extents),reinterpret_cast<void**>(&originalExtents)},
        {layout.viewport,reinterpret_cast<void*>(&viewport),reinterpret_cast<void**>(&originalViewport)},
        {layout.projection,reinterpret_cast<void*>(&projection),reinterpret_cast<void**>(&originalProjection)},
        {layout.scene,reinterpret_cast<void*>(&scene),reinterpret_cast<void**>(&originalScene)},
        {layout.registerTarget,reinterpret_cast<void*>(&registerTarget),reinterpret_cast<void**>(&originalRegisterTarget)},
        {layout.listener,reinterpret_cast<void*>(&listener),reinterpret_cast<void**>(&originalListener)},
        {layout.virtualListener,reinterpret_cast<void*>(&virtualListener),reinterpret_cast<void**>(&originalVirtualListener)}};
    if(layout.publisher)hooks.push_back({layout.publisher,reinterpret_cast<void*>(&publishCamera),reinterpret_cast<void**>(&originalPublisher)});
    if(gz)hooks.push_back({0x6be910,reinterpret_cast<void*>(&updateGzNativeVisibility),reinterpret_cast<void**>(&originalGzVisibility)});
    for(const auto& hook:hooks){const auto result=MH_CreateHook(reinterpret_cast<void*>(base+hook.rva),hook.wrapper,hook.original);
        if(result!=MH_OK)throw std::runtime_error(std::string("Native scene hook: ")+MH_StatusToString(result));
    }
    for(const auto& hook:hooks)if(MH_EnableHook(reinterpret_cast<void*>(base+hook.rva))!=MH_OK){
        for(const auto& installed:hooks)MH_DisableHook(reinterpret_cast<void*>(base+installed.rva));
        throw std::runtime_error("Cannot enable native scene/matrix hooks");
    }
    enabled.store(true);
    if(gz){
        gzBackgroundBranch=reinterpret_cast<unsigned char*>(moduleBase+0xfd33d3);
        setGzBackgroundBranch(0xeb);
        log("GZ presentation continues independently of desktop focus");
        try{installGzUiRenderer(base);}catch(const std::exception& ex){log(std::string("GZ UI integration unavailable: ")+ex.what());}
    }
    if(!gz){
        try{installUiRenderer(base);}catch(const std::exception& ex){log(std::string("Native UI integration unavailable: ")+ex.what());}
        try{installOpticMarkers(base);}catch(const std::exception& ex){log(std::string("Native optic markers unavailable: ")+ex.what());}
        try{installFieldCollection(base);}catch(const std::exception& ex){log(std::string("Field collection unavailable: ")+ex.what());}
    }
    log(gz?"Ground Zeroes 1.0.0.5 native scene adapter installed":"The Phantom Pain 1.0.15.4 native scene adapter installed");
    log("Native camera matrix integration installed; head control remains off until explicitly toggled");
    log("Native listener integration installed; guarded by the active source camera publication");
}
void reportRenderCamera(){
    // Never stall Present waiting for the other reporter's file I/O.
    std::unique_lock writer(evidenceMutex,std::try_to_lock);
    if(!writer.owns_lock()||!evidence.is_open()||!evidence||reports>=1024)return;
    evidence<<std::dec;
    std::array<Pair,8> snapshot;
    PresentTrace presentSnapshot;Pair failureSnapshot;std::array<ViewportSample,8> viewportSnapshot;ListenerProof audioSnapshot;
    {std::lock_guard lock(latestMutex);snapshot=latest;presentSnapshot=presentTrace;failureSnapshot=lastMatrixFailure;viewportSnapshot=viewports;audioSnapshot=listenerProof;}
    const auto status=headCamera().status();
    reportUiRenderer(evidence);
    evidence<<"{\"event\":\"native_scene_pairs\",\"calls\":"<<sceneCalls.load()<<",\"pairs\":"<<scenePairs.load()
        <<",\"copies\":"<<sceneCopies.load()<<",\"rejected\":"<<sceneRejected.load()<<",\"thread\":"<<sceneThread.load()
        <<",\"d3d_context_type\":"<<sceneContextType.load()<<",\"failure\":"<<sceneFailure.load()
        <<",\"duplicate_presents_skipped\":"<<duplicatePresentsSkipped.load()<<"}\n";
    const auto array=[&](const auto& data){evidence<<'[';for(size_t n=0;n<data.size();++n){if(n)evidence<<',';if(std::isfinite(data[n]))evidence<<data[n];else evidence<<"null";}evidence<<']';};
    if(audioSnapshot.sequence){
        evidence<<"{\"event\":\"native_listener\",\"updates\":"<<listenerUpdates.load()<<",\"virtual_updates\":"<<virtualListenerUpdates.load()
            <<",\"failures\":"<<listenerFailures.load()<<",\"camera\":"<<audioSnapshot.camera<<",\"listener\":"<<audioSnapshot.listener
            <<",\"source_sequence\":"<<audioSnapshot.sequence<<",\"tracking_sequence\":"<<audioSnapshot.tracking
            <<",\"activation\":"<<audioSnapshot.activation<<",\"tick_ms\":"<<audioSnapshot.tick
            <<",\"primary_accepted\":"<<(audioSnapshot.primaryAccepted?"true":"false")
            <<",\"virtual_accepted\":"<<(audioSnapshot.virtualAccepted?"true":"false")<<",\"native_pose\":";array(audioSnapshot.native);
        evidence<<",\"submitted_pose\":";array(audioSnapshot.submitted);evidence<<",\"consumed_pose\":";array(audioSnapshot.consumed);
        evidence<<",\"virtual_consumed_pose\":";array(audioSnapshot.virtualConsumed);evidence<<"}\n";
    }
    evidence<<"{\"event\":\"native_command_capture\",\"finish_execute_taggedFinish_taggedExecute_complete_failure_pendingFamilies_pendingLists\":";
    array(sceneCaptureCounters());evidence<<"}\n";
    for(const auto& p:snapshot)if(p.camera){
        evidence<<"{\"tick_ms\":"<<p.tick<<",\"camera\":\"0x"<<std::hex<<p.camera<<std::dec<<"\",\"sequence\":"<<p.sequence
            <<",\"identity\":"<<p.identity<<",\"thread\":"<<p.thread<<",\"tracking_sequence\":"<<p.sample.trackingSequence<<",\"applied\":"<<(p.applied?"true":"false")
            <<",\"inverse_valid\":"<<(p.validInverse?"true":"false")
            <<",\"player_sequence\":"<<p.sample.playerSequence<<",\"player_owner\":"<<p.sample.playerOwner
            <<",\"rig_sequence\":"<<p.sample.rigSequence<<",\"predicted_xr_time\":"<<p.sample.controllers.predictedXrTime
            <<",\"player_head\":";array(std::array<float,3>{p.sample.playerHead.x,p.sample.playerHead.y,p.sample.playerHead.z});
        evidence<<",\"pose\":";array(values(p.sample.nativePose));
        evidence<<",\"world\":";array(p.world);evidence<<",\"view\":";array(p.view);
        evidence<<",\"inverse_error\":"<<p.inverseError<<",\"active\":"<<(status.active?"true":"false")
            <<",\"stop_reason\":"<<static_cast<unsigned>(status.reason)<<",\"cancellations\":"<<status.cancellations
            <<",\"awaiting_player\":"<<(status.awaitingPlayer?"true":"false")<<"}\n";
    }
    if(failureSnapshot.sequence){
        evidence<<"{\"event\":\"matrix_failure\",\"sequence\":"<<failureSnapshot.sequence<<",\"inverse_error\":"<<failureSnapshot.inverseError
            <<",\"pose\":";array(values(failureSnapshot.sample.nativePose));
        evidence<<",\"world\":";array(failureSnapshot.world);evidence<<",\"view\":";array(failureSnapshot.view);evidence<<"}\n";
    }
    if(presentSnapshot.count){
        evidence<<"{\"event\":\"present_stack\",\"frame\":"<<presentSnapshot.frame<<",\"tick_ms\":"<<presentSnapshot.tick
            <<",\"thread\":"<<presentSnapshot.thread<<",\"stack\":[";
        for(USHORT n=0;n<presentSnapshot.count;++n){if(n)evidence<<',';evidence<<"\"0x"<<std::hex<<reinterpret_cast<uintptr_t>(presentSnapshot.stack[n])<<std::dec<<'"';}
        evidence<<"]}\n";
    }
    for(const auto& v:viewportSnapshot)if(v.viewport){
        evidence<<"{\"event\":\"viewport_extents\",\"viewport\":\"0x"<<std::hex<<v.viewport<<"\",\"gr_camera\":\"0x"<<v.camera
            <<"\",\"caller_rva\":\"0x"<<v.caller-base<<std::dec<<"\",\"tick_ms\":"<<v.tick<<",\"thread\":"<<v.thread
            <<",\"width\":"<<v.width<<",\"height\":"<<v.height<<",\"scale\":"<<v.scale<<",\"extents\":";array(v.extents);
        evidence<<",\"viewport_matrix_offset\":"<<layout.viewportMatrices<<",\"viewport_matrices\":";array(v.matrices);evidence<<",\"gr_camera_world_view_previous\":";array(v.cameraMatrices);
        evidence<<",\"stack\":[";for(USHORT n=0;n<v.stackCount;++n){if(n)evidence<<',';evidence<<"\"0x"<<std::hex<<reinterpret_cast<uintptr_t>(v.stack[n])<<std::dec<<'"';}evidence<<"]}\n";
    }
    evidence.flush();++reports;
}
EyeFrame observeRenderPresent(void*) noexcept {
    if(!enabled.load())return {};
    const auto publication=lastCameraPublication.load(),now=GetTickCount64();
    // A loading/Start Mission screen can present indefinitely without running
    // the scene-camera publisher. Do not strand its native confirmation behind
    // an empty stereo submission. An ordinary producer stall is not a native
    // scene transition: keep its generation/input owner and let the existing
    // bounded eye/pose freshness checks handle unavailable frames.
    if(publication&&now>=publication&&now-publication>500)
        headCamera().awaitScene(nativeLoadingTipsOpen());
    const auto frame=++presentCount;if(frame%300!=1)return {};
    PresentTrace next;next.frame=frame;next.tick=GetTickCount64();next.thread=GetCurrentThreadId();
    next.count=CaptureStackBackTrace(1,static_cast<DWORD>(next.stack.size()),next.stack.data(),nullptr);
    try{
        {std::unique_lock lock(latestMutex,std::try_to_lock);if(lock.owns_lock())presentTrace=next;}
        // GZ's renderer can be exercised independently of the TPP owner/rig
        // observer. It must still report its native image/pose transaction.
        if(renderBuild==RenderBuild::groundZeroes_1_0_0_5)mgs5vr::reportRenderCamera();
    }catch(...){}
    return {}; // Scene-capture command-list metadata owns the image/pose join.
}
void stopRenderCamera() noexcept {enabled.store(false);stopGzRig();stopGzRecon();stopOpticMarkers();stopUiRenderer();headCamera().cancel();try{
    {std::lock_guard lock(gzVisibilityMutex);restoreGzHeadLocked();}
    setGzBackgroundBranch(0x75);gzBackgroundBranch=nullptr;
    reportRenderCamera();
    std::lock_guard lock(evidenceMutex);
    if(evidence.is_open())evidence.close();
}catch(...){}}
}
