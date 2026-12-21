#include <windows.h>
#include <Xinput.h>
#include <MinHook.h>
#include <intrin.h>
#include <atomic>
#include <cmath>
#include "mgs5vr/controls.hpp"
#include "mgs5vr/controller_rig.hpp"
#include "mgs5vr/native_input_delivery.hpp"
#include "mgs5vr/log.hpp"

namespace mgs5vr {
namespace {
struct alignas(16) NativeStep { float x{},y{},z{},w{}; };
using PrepareStep=NativeStep*(*)(uintptr_t,NativeStep*,float);
PrepareStep originalPrepareStep{};
uintptr_t footStopImage{};
std::atomic_uintptr_t activeFootController{};
std::mutex footStopMutex;
FootReleaseStop releaseStop;

template<class T> std::optional<T> readFootState(uintptr_t address){
    T value{};SIZE_T bytes{};
    if(!address||!ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(address),
        &value,sizeof(value),&bytes)||bytes!=sizeof(value))return {};
    return value;
}
uintptr_t footController(uintptr_t player){
    const auto base=footStopImage;
    if(readFootState<uintptr_t>(player)!=base+0x23b8218)return 0;
    const auto character=readFootState<uintptr_t>(player+0x370).value_or(0);
    if(readFootState<uintptr_t>(character)!=base+0x2295210)return 0;
    const auto components=readFootState<uintptr_t>(character+0x18).value_or(0);
    if(!components)return 0;
    const auto motion=readFootState<uintptr_t>(components+0x108).value_or(0);
    if(readFootState<uintptr_t>(motion)!=base+0x23aeaa0||readFootState<uintptr_t>(motion+8)!=character)return 0;
    const auto adjustment=readFootState<uintptr_t>(motion+0xe8).value_or(0);
    if(readFootState<uintptr_t>(adjustment)!=base+0x24c97f8)return 0;
    return readFootState<uintptr_t>(adjustment+0x68).value_or(0);
}
NativeStep* prepareFootStep(uintptr_t context,NativeStep* step,float interval){
    auto* result=originalPrepareStep(context,step,interval);
    if(context!=activeFootController.load()||!result||result!=step
       ||reinterpret_cast<uintptr_t>(_ReturnAddress())!=footStopImage+0x1ad1e77
       ||readFootState<uintptr_t>(context)!=footStopImage+0x24c8ee0)return result;
    const auto camera=headCamera().status();
    if(!camera.active||camera.suspended||!camera.sourcePlayerOwner||footController(camera.sourcePlayerOwner)!=context)
        return result;
    const auto now=steadyMilliseconds();
    const auto controls=controlInputAudit(now);
    const auto packet=nativeInputDeliveryAudit().snapshot().index0;
    const auto posture=nativePlayerPosture();
    const auto flags=readFootState<uint32_t>(context+0x1b0);
    const bool eligible=controls&&controls->rigInput&&controls->context==ControlContext::gameplay
        &&controls->travelMode==static_cast<int>(TravelMode::onFoot)&&!camera.nativeMenuOpen&&!camera.nativeIdroidOpen
        &&!nativeGamepadActive()&&(posture==PlayerPosture::standing||posture==PlayerPosture::crouched)
        &&packet.packetValid&&packet.xrMailboxFresh&&packet.source==NativeInputDeliverySource::xrMailbox
        &&packet.caller.inGame&&packet.caller.rva==0x34fc6&&now>=packet.timeMs&&now-packet.timeMs<=80
        &&!(packet.buttons&(XINPUT_GAMEPAD_A|XINPUT_GAMEPAD_B|XINPUT_GAMEPAD_X|XINPUT_GAMEPAD_Y
            |XINPUT_GAMEPAD_RIGHT_SHOULDER|XINPUT_GAMEPAD_LEFT_THUMB))&&flags&&!(flags.value()&0x4000c);
    // Both PlayerVars stick pairs sit in this native publication. Check the
    // engine's processed values as well as the XInput release that drove them.
    const auto axes=readFootState<std::array<float,8>>(footStopImage+0x2c1c07c);
    const bool held=std::hypot(float(packet.axes[0]),float(packet.axes[1]))>=10000.f;
    const bool neutral=axes&&(*axes)[0]==0.f&&(*axes)[1]==0.f
        &&std::hypot((*axes)[4],(*axes)[5])<=.03f
        &&std::hypot(float(packet.axes[0]),float(packet.axes[1]))<=983.f;
    // Preserve the last real move while a released thumb passes through the
    // transition band. Only the engine's accepted neutral can start stopping.
    if(eligible&&!held&&!neutral)return result;
    const auto requested=readFootState<NativeStep>(context+0x40);
    const float distance=requested?std::hypot(requested->x,requested->z):0.f;
    const bool ordinaryStep=requested&&distance<=.065f&&std::abs(requested->y)<=.025f;
    float scale{};
    {
        std::lock_guard guard(footStopMutex);
        scale=releaseStop.movementScale(context,eligible&&(held||neutral),held,now,ordinaryStep?distance:0.f);
    }
    if(scale<1.f&&requested){
        // The original output is this animation step plus native gravity.
        // Leave gravity and the following ground/capsule sweep in charge.
        const float removed=1.f-scale;
        step->x-=requested->x*removed;step->y-=requested->y*removed;step->z-=requested->z*removed;
        static std::atomic_bool reported{};
        if(!reported.exchange(true))log("Native on-foot stop limited a released player movement step");
    }
    return result;
}
}
void installNativeFootStop(){
    const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    const auto target=reinterpret_cast<void*>(base+0x1ad5360);
    constexpr std::array<uint8_t,14> prologue{0x48,0x83,0xec,0x28,0x48,0x8b,0x05,0xc5,0x3f,0x07,0x01,0x48,0x33,0xc4};
    constexpr std::array<uint8_t,5> call{0xe8,0xe9,0x34,0,0};
    if(readFootState<std::array<uint8_t,14>>(base+0x1ad5360)!=prologue
       ||readFootState<std::array<uint8_t,5>>(base+0x1ad1e72)!=call){
        log("Native on-foot stop unavailable: movement signatures differ");return;
    }
    footStopImage=base;
    if(MH_CreateHook(target,reinterpret_cast<void*>(&prepareFootStep),reinterpret_cast<void**>(&originalPrepareStep))!=MH_OK)
        return;
    if(MH_EnableHook(target)!=MH_OK){MH_RemoveHook(target);return;}
    log("Native on-foot release stop installed");
}
void publishNativeFootStopOwner(uintptr_t owner) noexcept{
    activeFootController.store(footStopImage&&owner?footController(owner):0);
}
}
