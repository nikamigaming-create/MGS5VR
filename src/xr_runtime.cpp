#include "mgs5vr/xr_runtime.hpp"
#include "mgs5vr/xr_body_tracking.hpp"
#include "mgs5vr/cabin_studio_store.hpp"
#include "mgs5vr/optic_native_lighting_probe.hpp"
#include "mgs5vr/log.hpp"
#include "mgs5vr/input_bridge.hpp"
#include "mgs5vr/controls.hpp"
#include "mgs5vr/control_prompts.hpp"
#include "mgs5vr/controls_editor.hpp"
#include "mgs5vr/controls_panel_renderer.hpp"
#include "mgs5vr/native_controls.hpp"
#include "mgs5vr/native_text_input.hpp"
#include "mgs5vr/idroid_hand_use.hpp"
#include "mgs5vr/native_performance.hpp"
#include "mgs5vr/head_camera.hpp"
#include "mgs5vr/tracking_fault.hpp"
#include "mgs5vr/controller_rig.hpp"
#include "mgs5vr/gz_rig.hpp"
#include "mgs5vr/player_visibility.hpp"
#include "mgs5vr/forearm_visibility.hpp"
#include "mgs5vr/ui_renderer.hpp"
#include "mgs5vr/native_video.hpp"
#include "mgs5vr/opening_selector.hpp"
#include "mgs5vr/cabin_walk.hpp"
#include "mgs5vr/small_animal.hpp"
#include "mgs5vr/vehicle_weapon.hpp"
#include "mgs5vr/vehicle_pedals.hpp"
#include "mgs5vr/rocket_arm.hpp"
#include "mgs5vr/hand_throw.hpp"
#include "mgs5vr/body_draw.hpp"
#include "mgs5vr/field_gear.hpp"
#include "mgs5vr/field_collection.hpp"
#include "mgs5vr/mounted_grip.hpp"
#include "mgs5vr/eye_resampler.hpp"
#include <Xinput.h>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstring>
#include <deque>
#include <fstream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <vector>

namespace mgs5vr {
namespace {
uint64_t nextRigPresentationEpoch(){
    static std::atomic_uint64_t epoch{};return epoch.fetch_add(1)+1;
}
void xrCheck(XrResult result,const char* op) {
    if(XR_FAILED(result)) throw std::runtime_error(std::string(op)+" XrResult="+std::to_string(result));
}
Pose fromXr(XrPosef p) { return {{p.orientation.x,p.orientation.y,p.orientation.z,p.orientation.w},{p.position.x,p.position.y,p.position.z}}; }
XrPosef toXr(Pose p) { return {{p.orientation.x,p.orientation.y,p.orientation.z,p.orientation.w},{p.position.x,p.position.y,p.position.z}}; }
constexpr XrPosef identity{{0,0,0,1},{0,0,0}};
constexpr auto validPoseBits=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_VALID_BIT;
bool sameLuid(LUID a,LUID b) { return a.LowPart==b.LowPart&&a.HighPart==b.HighPart; }

struct XrStageTiming {
    // Fixed 0.25 ms bins through 256 ms, then one overflow bin. Reported
    // percentiles are upper bounds; overflow uses the measured maximum.
    static constexpr double binMilliseconds=.25;
    std::array<uint64_t,1025> bins{};
    uint64_t count{},overBudget{};
    double total{},maximum{};
    void add(double milliseconds,double budget) noexcept {
        const auto index=static_cast<size_t>(std::min(milliseconds/binMilliseconds,
            static_cast<double>(bins.size()-1)));
        ++bins[index];++count;total+=milliseconds;maximum=std::max(maximum,milliseconds);
        if(budget>0&&milliseconds>budget)++overBudget;
    }
    double percentile(double fraction) const noexcept {
        const auto rank=static_cast<uint64_t>(std::ceil(static_cast<double>(count)*fraction));
        uint64_t cumulative{};
        for(size_t index=0;index<bins.size();++index){
            cumulative+=bins[index];
            if(cumulative>=rank)return index+1==bins.size()?maximum
                :std::min(maximum,static_cast<double>(index+1)*binMilliseconds);
        }
        return maximum;
    }
};
struct XrStageDiagnostics {
    using Clock=std::chrono::steady_clock;
    std::array<XrStageTiming,6> stages{};
    uint64_t budgetSamples{};
    double minimumBudget{},maximumBudget{};
    void record(const std::array<Clock::duration,6>& durations,XrDuration period) noexcept {
        const double budget=period>0?static_cast<double>(period)/1e6:0;
        if(budget>0){
            if(!budgetSamples)minimumBudget=maximumBudget=budget;
            else {minimumBudget=std::min(minimumBudget,budget);maximumBudget=std::max(maximumBudget,budget);}
            ++budgetSamples;
        }
        for(size_t index=0;index<stages.size();++index)
            stages[index].add(std::chrono::duration<double,std::milli>(durations[index]).count(),budget);
    }
    void report() noexcept {
        try{
            constexpr std::array<const char*,6> names{"wait","tracking","consume","upload","submit","total"};
            std::ostringstream line;line.setf(std::ios::fixed);line.precision(3);
            line<<"XR stages samples="<<stages[0].count<<" budget_samples="<<budgetSamples
                <<" budget_ms_min_max="<<minimumBudget<<','<<maximumBudget
                <<" bin_ms="<<XrStageTiming::binMilliseconds<<" percentiles=upper_bounds";
            for(size_t index=0;index<stages.size();++index){
                const auto& stage=stages[index];
                line<<' '<<names[index]<<"_ms_mean_p50_p95_max="
                    <<(stage.count?stage.total/static_cast<double>(stage.count):0)<<','
                    <<stage.percentile(.5)<<','<<stage.percentile(.95)<<','<<stage.maximum
                    <<' '<<names[index]<<"_over_budget="<<stage.overBudget
                    <<' '<<names[index]<<"_overflow="<<stage.bins.back();
            }
            log(line.str());
        }catch(...){}
        stages={};budgetSamples=0;minimumBudget=maximumBudget=0;
    }
};

struct Instance {
    XrInstance handle{XR_NULL_HANDLE};
    XrSystemId system{XR_NULL_SYSTEM_ID};
    XrSystemProperties properties{XR_TYPE_SYSTEM_PROPERTIES};
    std::string runtime;
    bool refreshControl{};
    bool touchPlusControllerProfile{};
    bool bodyTracking{};
    Instance() {
        log("OpenXR loading runtime and enumerating extensions");
        uint32_t count=0;
        xrCheck(xrEnumerateInstanceExtensionProperties(nullptr,0,&count,nullptr),"Enumerate OpenXR extensions");
        std::vector<XrExtensionProperties> extensions(count,{XR_TYPE_EXTENSION_PROPERTIES});
        xrCheck(xrEnumerateInstanceExtensionProperties(nullptr,count,&count,extensions.data()),"Read OpenXR extensions");
        const bool d3d=std::any_of(extensions.begin(),extensions.end(),[](const auto& x){return std::strcmp(x.extensionName,XR_KHR_D3D11_ENABLE_EXTENSION_NAME)==0;});
        if(!d3d) throw std::runtime_error("OpenXR runtime does not expose XR_KHR_D3D11_enable");
        std::vector<const char*> enabled{XR_KHR_D3D11_ENABLE_EXTENSION_NAME};
        touchPlusControllerProfile=std::any_of(extensions.begin(),extensions.end(),[](const auto& x){return std::strcmp(x.extensionName,XR_META_TOUCH_CONTROLLER_PLUS_EXTENSION_NAME)==0;});
        if(touchPlusControllerProfile)enabled.push_back(XR_META_TOUCH_CONTROLLER_PLUS_EXTENSION_NAME);
        refreshControl=std::any_of(extensions.begin(),extensions.end(),[](const auto& x){return std::strcmp(x.extensionName,XR_FB_DISPLAY_REFRESH_RATE_EXTENSION_NAME)==0;});
        if(refreshControl)enabled.push_back(XR_FB_DISPLAY_REFRESH_RATE_EXTENSION_NAME);
        bodyTracking=openxr::enableBodyTrackingExtensions(extensions,enabled);
        XrInstanceCreateInfo info{XR_TYPE_INSTANCE_CREATE_INFO};
        strcpy_s(info.applicationInfo.applicationName,"MGS5VR native stereo experiment");
        strcpy_s(info.applicationInfo.engineName,"MGS5VR");
        info.applicationInfo.applicationVersion=1;
        info.applicationInfo.apiVersion=XR_MAKE_VERSION(1,0,0);
        info.enabledExtensionCount=static_cast<uint32_t>(enabled.size());info.enabledExtensionNames=enabled.data();
        log("OpenXR creating instance");
        xrCheck(xrCreateInstance(&info,&handle),"Create OpenXR instance");
        XrInstanceProperties props{XR_TYPE_INSTANCE_PROPERTIES};
        const auto result=xrGetInstanceProperties(handle,&props);
        if(XR_FAILED(result)) { xrDestroyInstance(handle); handle=XR_NULL_HANDLE; xrCheck(result,"Read runtime properties"); }
        runtime=props.runtimeName;
    }
    void getSystem() {
        XrSystemGetInfo info{XR_TYPE_SYSTEM_GET_INFO}; info.formFactor=XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
        xrCheck(xrGetSystem(handle,&info,&system),"Get headset (power on/connect headset if unavailable)");
        xrCheck(xrGetSystemProperties(handle,system,&properties),"Read headset properties");
        if(bodyTracking)bodyTracking=openxr::supportsBodyTracking(handle,system);
    }
    ~Instance() {
        if(handle){
            log("OpenXR destroying instance");
            xrDestroyInstance(handle);
            log("OpenXR instance destroyed");
        }
    }
    Instance(const Instance&)=delete;
    Instance& operator=(const Instance&)=delete;
};

struct Session {
    Instance& instance;
    XrSession handle{XR_NULL_HANDLE};
    std::optional<openxr::BodyTracker> bodyTracker;
    BodyTrackingStatus lastBodyTrackingStatus{};
    XrSpace local{XR_NULL_HANDLE}, view{XR_NULL_HANDLE}, floor{XR_NULL_HANDLE};
    XrActionSet actions{XR_NULL_HANDLE};
    XrAction grip{XR_NULL_HANDLE},aim{XR_NULL_HANDLE},recenter{XR_NULL_HANDLE};
    XrAction sticks{},triggers{},squeezes{},thumbClick{},triggerTouch{},thumbTouch{},thumbRestTouch{},stickTouch{},menu{};
    XrAction vibration{};
    std::array<XrAction,4> face{}; // Native Xbox A, B, X, Y.
    std::array<XrAction,4> faceTouch{};
    XrAction fallbackSelect{},fallbackBack{};
    std::array<ControllerFaceLayout,2> faceLayouts{};
    std::array<XrSpace,2> gripSpaces{},aimSpaces{};
    std::array<XrPath,2> hands{};
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    LUID luid{};
    bool running{}, focused{}, recenterRequested{true}, exiting{};
    bool priorRecenter{}, priorFocused{};
    bool priorHeadToggle{};
    bool automaticEntryDone{};
    bool manualScreenSelected{};
    bool priorTitleMenu{};
    bool titleUiReady{};
    bool priorLoadingTips{};
    bool openingBackend{};
    bool cabinPlay{};
    ControlBindings controls;
    ControlBindings handheldActions;
    ControlBindings editorActivation;
    ControlsEditor controlsEditor;
    bool editorOpeningHeld{},editorInputOwned{};
    ControlAxisOwnership axisOwnership;
    LiveControls liveControls;
    std::filesystem::path controlsPath;
    std::optional<std::filesystem::file_time_type> observedControlsWrite;
    std::optional<std::filesystem::file_time_type> handledControlsWrite;
    uint64_t controlsPollAt{};
    NativeControls nativeControls;
    IdroidBackRecovery idroidBackRecovery;
    IdroidTabInput idroidTabInput;
    CinematicMenuNavigation cinematicMenuNavigation;
    IdroidFocusWeapon idroidFocusWeapon;
    bool lastMappedWeaponReady{},idroidTriggerReleaseRequired{};
    GzWeaponHandoff gzWeaponHandoff;
    GzInputState gzInput;
    WeaponTrackingContinuity weaponTrackingContinuity;
    IdroidHandUseController idroidHandUse;
    IdroidHandUse priorIdroidHandUse{IdroidHandUse::device};
    IdroidMenuPress idroidMenuPress;
    uint64_t cabinStowUntil{},cabinHelpConfirmUntil{};
    uintptr_t cabinHelpOwner{};
    bool priorHandheldFree{},priorHandheldGrip{},priorIdroidRouting{};
    bool borrowedReloadPending{};
    bool borrowedReloadSent{};
    uint64_t borrowedReloadPulseUntil{};
    std::optional<HeadCameraSample> handUseRigHistory;
    RocketArmSteering rocketSteering,rocketSocketSteering;
    RigInput rigControls;
    RigOptics opticsControls;
    bool binocularSelected{};
    WeaponScopeZoomInput weaponZoomInput;
    SnapTurn snapControls;
    NativeSmoothTurn smoothControls;
    CabinTurn cabinTurn;
    CabinTurn cinematicTurn;
    HospitalHeadLook hospitalHeadLook;
    OpticStabilizer opticStabilizer;
    float snapYaw{};
    bool priorLoading{},priorCabinPlay{},priorTitleCabin{},priorCabinTransit{};
    OpticGate opticGate;
    bool priorBinocularSelected{};
    bool priorBButton{},priorOpticTracked{};
    std::array<std::array<char,96>,4> equipmentLabels{};
    uint64_t opticMarkSequence{};
    uint64_t opticClearSequence{};
    uint64_t opticIntelSequence{};
    bool opticIntelPressed{};
    RigCommands commandsControls;
    float reportedMagnification{1};
    uint64_t hapticAt{};
    uint8_t wheelHeld{};
    std::deque<XrEventDataReferenceSpaceChangePending> localChanges;
    Pose referenceFromLocal{};
    uint64_t referenceChain{1};
    uint64_t referenceEpoch{1};
    uint64_t presentationEpoch{nextRigPresentationEpoch()};
    ControllerFrame controllerFrame{};
    OpeningSelector openingSelector;
    OpeningContinueHandoff continueHandoff;
    bool titleNativeMenu{true};
    TitlePanelRelease titlePanelRelease;
    CabinStudio cabinStudio;
    std::array<CabinPullGesture,2> cabinPullGestures{};
    std::array<uint64_t,4> cabinPullEpochs{};
    uint64_t cabinPullGeneration{};
    NativeTextKeyboard textKeyboard;
    OpeningSelectorFrame openingFrame{};
    bool openingAssetsReady{};
    uint64_t openingAssetPollAt{};
    explicit Session(Instance& i):instance(i){
        cabinStudio.restore(loadCabinStudio());
        wchar_t enabled[2]{};
        controllerTrackingFaultProbe().configure(
            GetEnvironmentVariableW(L"MGS5VR_TRACKING_FAULT_TEST",enabled,2)==1&&enabled[0]==L'1');
        headTrackingFaultProbe().configure(controllerTrackingFaultProbe().enabled());
    }
    void requestRefreshRate(){
        if(!instance.refreshControl){log("OpenXR refresh rate is controlled by the headset runtime; 90 Hz target must be set there");return;}
        PFN_xrEnumerateDisplayRefreshRatesFB enumerate{};PFN_xrRequestDisplayRefreshRateFB request{};
        if(XR_FAILED(xrGetInstanceProcAddr(instance.handle,"xrEnumerateDisplayRefreshRatesFB",reinterpret_cast<PFN_xrVoidFunction*>(&enumerate)))
           ||XR_FAILED(xrGetInstanceProcAddr(instance.handle,"xrRequestDisplayRefreshRateFB",reinterpret_cast<PFN_xrVoidFunction*>(&request)))||!enumerate||!request)return;
        uint32_t count{};if(XR_FAILED(enumerate(handle,0,&count,nullptr))||!count||count>32)return;
        std::vector<float> rates(count);if(XR_FAILED(enumerate(handle,count,&count,rates.data())))return;
        if(std::any_of(rates.begin(),rates.end(),[](float hz){return std::abs(hz-90.f)<.01f;}))
            log("OpenXR requested 90 Hz; result="+std::to_string(request(handle,90.f)));
        else log("OpenXR runtime does not offer 90 Hz; retaining its supported refresh rate");
    }
    XrPath path(const char* p) { XrPath v; xrCheck(xrStringToPath(instance.handle,p,&v),"Create OpenXR path"); return v; }
    XrAction action(const char* name,const char* label,XrActionType type,bool withHands=false) {
        XrActionCreateInfo info{XR_TYPE_ACTION_CREATE_INFO};
        strcpy_s(info.actionName,name); strcpy_s(info.localizedActionName,label);
        info.actionType=type;
        if(withHands){info.countSubactionPaths=2;info.subactionPaths=hands.data();}
        XrAction result; xrCheck(xrCreateAction(actions,&info,&result),"Create action"); return result;
    }
    void refreshControlLabels(){
        pickerBound=controls.label("equipment.open")!="UNBOUND";
        bodyDraw.configure(controls);
        manualReload.configure({.01f*controls.setting("settings.ammo_pouch_x_cm"),
            .01f*controls.setting("settings.ammo_pouch_y_cm"),.01f*controls.setting("settings.ammo_pouch_z_cm")});
        handheldActions=controls;handheldActions.suspend();
        editorActivation=controls;editorActivation.suspend();
        publishControlPromptBindings(controls);
        constexpr std::array<std::string_view,4> categories{"equipment.primary","equipment.secondary","equipment.support","equipment.items"};
        for(size_t n=0;n<categories.size();++n){
            const auto label=controls.label(categories[n]);
            strncpy_s(equipmentLabels[n].data(),equipmentLabels[n].size(),label.c_str(),_TRUNCATE);
        }
    }
    void reloadControls(const PhysicalControls& physical,uint64_t now){
        if(!controlsPath.empty()&&now>=controlsPollAt){
            controlsPollAt=now+750;
            std::error_code error;
            const auto write=std::filesystem::last_write_time(controlsPath,error);
            if(error){observedControlsWrite.reset();liveControls.cancel();}
            else if(observedControlsWrite!=write){
                // Wait for two stable observations. Editors can truncate then
                // rewrite a file, or replace it using an atomic rename.
                observedControlsWrite=write;liveControls.cancel();
            }else if(handledControlsWrite!=write){
                const auto size=std::filesystem::file_size(controlsPath,error);
                if(!error&&size<=262144){
                    std::ifstream file(controlsPath,std::ios::binary);
                    if(file){
                        std::string contents(static_cast<size_t>(size),'\0');
                        file.read(contents.data(),static_cast<std::streamsize>(contents.size()));
                        const auto after=std::filesystem::last_write_time(controlsPath,error);
                        if(file&&!error&&after==write){
                            handledControlsWrite=write;
                            std::istringstream input(contents);
                            const auto errors=liveControls.stage(input);
                            if(errors.empty())log("Controls edit validated; release all buttons and center both sticks to apply live");
                            else {log("Controls edit rejected; keeping the last working layout");for(const auto& message:errors)log("Controls: "+message);}
                        }
                    }
                }else if(!error){
                    handledControlsWrite=write;liveControls.cancel();
                    log("Controls edit rejected: file exceeds 256 KiB; keeping the last working layout");
                }
            }
        }
        bool preservePresentation{};
        if(liveControls.apply(controls,physical,&preservePresentation)){
            if(!preservePresentation){
                presentationEpoch=nextRigPresentationEpoch();
                nativeControls.suspend();rigControls.suspend();commandsControls.suspend();
                opticsControls.reset();opticGate.reset();snapControls.reset();smoothControls.reset();
                weaponZoomInput.update(false,false);
            }
            refreshControlLabels();
            log("Controls applied LIVE: "+controlsPath.string()+"; no restart required");
        }
    }
    void initialize() {
        refreshControlLabels();
        PFN_xrGetD3D11GraphicsRequirementsKHR requirementsFn{};
        xrCheck(xrGetInstanceProcAddr(instance.handle,"xrGetD3D11GraphicsRequirementsKHR",reinterpret_cast<PFN_xrVoidFunction*>(&requirementsFn)),"Get D3D11 requirements function");
        XrGraphicsRequirementsD3D11KHR requirements{XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR};
        xrCheck(requirementsFn(instance.handle,instance.system,&requirements),"Get XR GPU requirements");
        luid=requirements.adapterLuid;
        ComPtr<IDXGIFactory1> factory;
        checkHr(CreateDXGIFactory1(IID_PPV_ARGS(&factory)),"Create DXGI factory");
        ComPtr<IDXGIAdapter1> selected;
        for(UINT n=0;;++n){
            ComPtr<IDXGIAdapter1> adapter;
            const auto r=factory->EnumAdapters1(n,&adapter);
            if(r==DXGI_ERROR_NOT_FOUND)break;
            checkHr(r,"Enumerate XR GPU");
            DXGI_ADAPTER_DESC1 desc{}; checkHr(adapter->GetDesc1(&desc),"Read GPU LUID");
            if(sameLuid(desc.AdapterLuid,luid)){selected=adapter;break;}
        }
        if(!selected)throw std::runtime_error("Headset GPU not found; cannot create D3D11 session");
        const D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_1,D3D_FEATURE_LEVEL_11_0};
        D3D_FEATURE_LEVEL actual{};
        checkHr(D3D11CreateDevice(selected.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            levels,2,D3D11_SDK_VERSION,&device,&actual,&context),"Create XR D3D11 device");
        if(actual<requirements.minFeatureLevel) throw std::runtime_error("GPU does not satisfy OpenXR feature level");
        uint32_t count=0;
        xrCheck(xrEnumerateEnvironmentBlendModes(instance.handle,instance.system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,0,&count,nullptr),"Enumerate blend modes");
        std::vector<XrEnvironmentBlendMode> modes(count);
        xrCheck(xrEnumerateEnvironmentBlendModes(instance.handle,instance.system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,count,&count,modes.data()),"Read blend modes");
        if(std::find(modes.begin(),modes.end(),XR_ENVIRONMENT_BLEND_MODE_OPAQUE)==modes.end())throw std::runtime_error("Opaque VR environment blend mode unavailable");
        XrGraphicsBindingD3D11KHR graphics{XR_TYPE_GRAPHICS_BINDING_D3D11_KHR}; graphics.device=device.Get();
        XrSessionCreateInfo ci{XR_TYPE_SESSION_CREATE_INFO}; ci.next=&graphics; ci.systemId=instance.system;
        xrCheck(xrCreateSession(instance.handle,&ci,&handle),"Create D3D11 OpenXR session");
        XrReferenceSpaceCreateInfo space{XR_TYPE_REFERENCE_SPACE_CREATE_INFO}; space.poseInReferenceSpace=identity;
        space.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_LOCAL;
        xrCheck(xrCreateReferenceSpace(handle,&space,&local),"Create LOCAL space");
        space.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_VIEW;
        xrCheck(xrCreateReferenceSpace(handle,&space,&view),"Create VIEW space");
        space.referenceSpaceType=XR_REFERENCE_SPACE_TYPE_STAGE;
        // Optional runtime floor: never invent one from the initial seated HMD.
        if(XR_FAILED(xrCreateReferenceSpace(handle,&space,&floor)))floor=XR_NULL_HANDLE;
        hands={path("/user/hand/left"),path("/user/hand/right")};
        XrActionSetCreateInfo ai{XR_TYPE_ACTION_SET_CREATE_INFO};
        strcpy_s(ai.actionSetName,"theatre");strcpy_s(ai.localizedActionSetName,"MGS5VR theatre");
        xrCheck(xrCreateActionSet(instance.handle,&ai,&actions),"Create action set");
        grip=action("grip_pose","Grip pose",XR_ACTION_TYPE_POSE_INPUT,true);
        aim=action("aim_pose","Aim pose",XR_ACTION_TYPE_POSE_INPUT,true);
        recenter=action("recenter","Recenter screen",XR_ACTION_TYPE_BOOLEAN_INPUT);
        sticks=action("sticks","Native gamepad sticks",XR_ACTION_TYPE_VECTOR2F_INPUT,true);
        triggers=action("triggers","Native gamepad triggers",XR_ACTION_TYPE_FLOAT_INPUT,true);
        squeezes=action("squeezes","Native gamepad shoulders",XR_ACTION_TYPE_FLOAT_INPUT,true);
        thumbClick=action("thumb_click","Native gamepad stick clicks",XR_ACTION_TYPE_BOOLEAN_INPUT,true);
        triggerTouch=action("trigger_touch","Index finger contact",XR_ACTION_TYPE_BOOLEAN_INPUT,true);
        thumbTouch=action("thumb_touch","Thumb contact",XR_ACTION_TYPE_BOOLEAN_INPUT,true);
        thumbRestTouch=action("thumb_rest_touch","Thumb-rest contact",XR_ACTION_TYPE_BOOLEAN_INPUT,true);
        stickTouch=action("stick_touch","Thumbstick contact",XR_ACTION_TYPE_BOOLEAN_INPUT,true);
        vibration=action("vibration","Native feedback and wheel contact",XR_ACTION_TYPE_VIBRATION_OUTPUT,true);
        menu=action("menu","Tap iDroid; hold Pause",XR_ACTION_TYPE_BOOLEAN_INPUT);
        // Read each face button through its owning hand. An unscoped read can
        // aggregate left-select from the simple profile into Touch's right B
        // in an operator override, making left X also press Cancel.
        face={action("a","Native gamepad A",XR_ACTION_TYPE_BOOLEAN_INPUT,true),action("b","Native gamepad B",XR_ACTION_TYPE_BOOLEAN_INPUT,true),
            action("x","Native gamepad X",XR_ACTION_TYPE_BOOLEAN_INPUT,true),action("y","Native gamepad Y",XR_ACTION_TYPE_BOOLEAN_INPUT,true)};
        faceTouch={action("a_touch","A button contact",XR_ACTION_TYPE_BOOLEAN_INPUT,true),
            action("b_touch","B button contact",XR_ACTION_TYPE_BOOLEAN_INPUT,true),
            action("x_touch","X button contact",XR_ACTION_TYPE_BOOLEAN_INPUT,true),
            action("y_touch","Y button contact",XR_ACTION_TYPE_BOOLEAN_INPUT,true)};
        // Do not bind Vive/WMR trigger-to-confirm or simple-controller select
        // to the Touch face actions. The operator can override every suggested
        // source, even when its profile is not the active physical controller.
        fallbackSelect=action("fallback_select","Legacy controller select",XR_ACTION_TYPE_BOOLEAN_INPUT,true);
        fallbackBack=action("fallback_back","Legacy controller back",XR_ACTION_TYPE_BOOLEAN_INPUT,true);
        struct Profile { const char* name; const char* center; const char* menuButton; int layout; };
        std::vector<Profile> profiles{
            {"/interaction_profiles/oculus/touch_controller","/user/hand/right/input/thumbstick/click","/user/hand/left/input/menu/click",0},
            {"/interaction_profiles/valve/index_controller","/user/hand/right/input/thumbstick/click","/user/hand/left/input/b/click",1},
            {"/interaction_profiles/htc/vive_controller","/user/hand/right/input/trackpad/click","/user/hand/left/input/menu/click",2},
            {"/interaction_profiles/microsoft/motion_controller","/user/hand/right/input/thumbstick/click","/user/hand/left/input/menu/click",3},
            {"/interaction_profiles/khr/simple_controller","/user/hand/right/input/select/click","/user/hand/left/input/menu/click",4}
        };
        if(instance.touchPlusControllerProfile)
            profiles.push_back({"/interaction_profiles/meta/touch_controller_plus","/user/hand/right/input/thumbstick/click","/user/hand/left/input/menu/click",0});
        for(const auto& p:profiles){
            std::vector<XrActionSuggestedBinding> bindings={{grip,path("/user/hand/left/input/grip/pose")},
                {grip,path("/user/hand/right/input/grip/pose")},{aim,path("/user/hand/left/input/aim/pose")},
                {aim,path("/user/hand/right/input/aim/pose")},{recenter,path(p.center)},{menu,path(p.menuButton)}};
            const auto bind=[&](XrAction a,const std::string& s){bindings.push_back({a,path(s.c_str())});};
            bind(vibration,"/user/hand/left/output/haptic");bind(vibration,"/user/hand/right/output/haptic");
            for(const char* hand:{"/user/hand/left/input/","/user/hand/right/input/"}){
                const std::string h=hand;
                if(p.layout<4){
                    bind(sticks,h+(p.layout==2?"trackpad":"thumbstick"));
                    bind(thumbClick,h+(p.layout==2?"trackpad/click":"thumbstick/click"));
                    bind(triggers,h+"trigger/value");
                    bind(squeezes,h+((p.layout==2||p.layout==3)?"squeeze/click":"squeeze/value"));
                }
                if(p.layout<=1){
                    bind(triggerTouch,h+"trigger/touch");
                    bind(thumbTouch,h+"thumbstick/touch");
                    bind(stickTouch,h+"thumbstick/touch");
                    if(p.layout==0){
                        bind(thumbTouch,h+"thumbrest/touch");
                        bind(thumbRestTouch,h+"thumbrest/touch");
                    }
                    const bool leftHand=h=="/user/hand/left/input/";
                    bind(thumbTouch,h+(p.layout==0&&leftHand?"x/touch":"a/touch"));
                    bind(thumbTouch,h+(p.layout==0&&leftHand?"y/touch":"b/touch"));
                    bind(faceTouch[leftHand?2:0],h+(p.layout==0&&leftHand?"x/touch":"a/touch"));
                    bind(faceTouch[leftHand?3:1],h+(p.layout==0&&leftHand?"y/touch":"b/touch"));
                }
            }
            if(p.layout<=1){
                bind(face[0],"/user/hand/right/input/a/click");bind(face[1],"/user/hand/right/input/b/click");
                bind(face[2],p.layout==0?"/user/hand/left/input/x/click":"/user/hand/left/input/a/click");
                // Index left B is reserved for Start. Its native Y mapping needs a custom binding.
                if(p.layout==0)bind(face[3],"/user/hand/left/input/y/click");
            }else if(p.layout==4){bind(fallbackSelect,"/user/hand/right/input/select/click");bind(fallbackSelect,"/user/hand/left/input/select/click");}
            else {bind(fallbackSelect,"/user/hand/right/input/trigger/value");bind(fallbackBack,"/user/hand/right/input/menu/click");}
            XrInteractionProfileSuggestedBinding suggested{XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
            suggested.interactionProfile=path(p.name);suggested.countSuggestedBindings=static_cast<uint32_t>(bindings.size());suggested.suggestedBindings=bindings.data();
            const auto r=xrSuggestInteractionProfileBindings(instance.handle,&suggested);
            if(r==XR_ERROR_PATH_UNSUPPORTED)log(std::string("Runtime does not support controller profile: ")+p.name);
            else xrCheck(r,"Suggest controller bindings");
        }
        for(size_t n=0;n<2;++n){
            XrActionSpaceCreateInfo as{XR_TYPE_ACTION_SPACE_CREATE_INFO};as.poseInActionSpace=identity;as.subactionPath=hands[n];
            as.action=grip;xrCheck(xrCreateActionSpace(handle,&as,&gripSpaces[n]),"Create grip space");
            as.action=aim;xrCheck(xrCreateActionSpace(handle,&as,&aimSpaces[n]),"Create aim space");
        }
        XrSessionActionSetsAttachInfo attach{XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};attach.countActionSets=1;attach.actionSets=&actions;
        xrCheck(xrAttachSessionActionSets(handle,&attach),"Attach actions");
        if(instance.bodyTracking)bodyTracker.emplace(instance.handle,handle);
        else log("OpenXR high-fidelity body tracking unavailable on this system");
    }
    void poll(){
        for(;;){
            XrEventDataBuffer buffer{XR_TYPE_EVENT_DATA_BUFFER};
            const auto r=xrPollEvent(instance.handle,&buffer);
            if(r==XR_EVENT_UNAVAILABLE)break;
            xrCheck(r,"Poll OpenXR events");
            if(buffer.type==XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING){
                presentationEpoch=nextRigPresentationEpoch();focused=priorFocused=false;exiting=true;break;
            }
            if(buffer.type==XR_TYPE_EVENT_DATA_INTERACTION_PROFILE_CHANGED){
                const auto& change=*reinterpret_cast<const XrEventDataInteractionProfileChanged*>(&buffer);
                if(change.session==handle){presentationEpoch=nextRigPresentationEpoch();priorFocused=false;}
            }
            if(buffer.type==XR_TYPE_EVENT_DATA_REFERENCE_SPACE_CHANGE_PENDING){
                const auto& change=*reinterpret_cast<const XrEventDataReferenceSpaceChangePending*>(&buffer);
                if(change.session==handle&&change.referenceSpaceType==XR_REFERENCE_SPACE_TYPE_LOCAL)
                    localChanges.insert(std::upper_bound(localChanges.begin(),localChanges.end(),change.changeTime,
                        [](XrTime time,const auto& pending){return time<pending.changeTime;}),change);
            }
            if(buffer.type!=XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)continue;
            const auto& e=*reinterpret_cast<const XrEventDataSessionStateChanged*>(&buffer);
            if(e.session!=handle)continue;
            log("OpenXR session state="+std::to_string(e.state));
            const bool nextFocused=e.state==XR_SESSION_STATE_FOCUSED;
            if(focused&&!nextFocused){presentationEpoch=nextRigPresentationEpoch();priorFocused=false;}
            focused=nextFocused;
            if(e.state==XR_SESSION_STATE_READY&&!running){
                XrSessionBeginInfo begin{XR_TYPE_SESSION_BEGIN_INFO};begin.primaryViewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
                xrCheck(xrBeginSession(handle,&begin),"Begin XR session");running=true;recenterRequested=true;requestRefreshRate();
            }else if(e.state==XR_SESSION_STATE_STOPPING&&running){xrCheck(xrEndSession(handle),"End XR session");running=false;}
            else if(e.state==XR_SESSION_STATE_EXITING||e.state==XR_SESSION_STATE_LOSS_PENDING)exiting=true;
        }
    }
    bool boolean(XrAction a,XrPath hand=XR_NULL_PATH){
        XrActionStateGetInfo info{XR_TYPE_ACTION_STATE_GET_INFO};info.action=a;info.subactionPath=hand;
        XrActionStateBoolean state{XR_TYPE_ACTION_STATE_BOOLEAN};
        xrCheck(xrGetActionStateBoolean(handle,&info,&state),"Read controller button");
        return state.isActive&&state.currentState;
    }
    float scalar(XrAction a,XrPath hand){
        XrActionStateGetInfo info{XR_TYPE_ACTION_STATE_GET_INFO};info.action=a;info.subactionPath=hand;
        XrActionStateFloat state{XR_TYPE_ACTION_STATE_FLOAT};
        xrCheck(xrGetActionStateFloat(handle,&info,&state),"Read controller axis");
        return state.isActive&&std::isfinite(state.currentState)?std::clamp(state.currentState,0.0f,1.0f):0;
    }
    XrVector2f stick(XrPath hand){
        XrActionStateGetInfo info{XR_TYPE_ACTION_STATE_GET_INFO};info.action=sticks;info.subactionPath=hand;
        XrActionStateVector2f state{XR_TYPE_ACTION_STATE_VECTOR2F};
        xrCheck(xrGetActionStateVector2f(handle,&info,&state),"Read controller stick");
        if(!state.isActive||!std::isfinite(state.currentState.x)||!std::isfinite(state.currentState.y))return {};
        return {std::clamp(state.currentState.x,-1.0f,1.0f),std::clamp(state.currentState.y,-1.0f,1.0f)};
    }
    std::optional<Vec3> throwVelocity;
    TrackedHand trackedHand(size_t n,XrTime time){
        TrackedHand result;
        if(n==1)throwVelocity.reset();
        const auto locate=[&](XrAction action,XrSpace space,Pose& output){
            XrActionStateGetInfo info{XR_TYPE_ACTION_STATE_GET_INFO};info.action=action;info.subactionPath=hands[n];
            XrActionStatePose state{XR_TYPE_ACTION_STATE_POSE};xrCheck(xrGetActionStatePose(handle,&info,&state),"Read controller tracking state");
            if(!state.isActive)return false;
            XrSpaceVelocity velocity{XR_TYPE_SPACE_VELOCITY};
            XrSpaceLocation pose{XR_TYPE_SPACE_LOCATION};
            if(n==1&&action==grip)pose.next=&velocity;
            xrCheck(xrLocateSpace(space,local,time,&pose),"Locate controller pose");
            // Runtime-valid inferred poses remain usable when an idle Touch
            // controller temporarily loses optical tracking. Invalid poses
            // still release input; never extend a stale sample ourselves.
            if((pose.locationFlags&validPoseBits)!=validPoseBits||!valid(fromXr(pose.pose)))return false;
            if((pose.locationFlags&XR_SPACE_LOCATION_POSITION_TRACKED_BIT)
               &&(velocity.velocityFlags&XR_SPACE_VELOCITY_LINEAR_VALID_BIT)){
                const auto v=velocity.linearVelocity;
                throwVelocity=Vec3{v.x,v.y,v.z};
            }
            output=fromXr(pose.pose);return true;
        };
        result.gripTracked=locate(grip,gripSpaces[n],result.grip);
        result.aimTracked=locate(aim,aimSpaces[n],result.aim);
        const auto fault=controllerTrackingFaultProbe().mask(steadyMilliseconds())>>(n*2);
        if(fault&1){result.gripTracked=false;result.grip={};}
        if(fault&2){result.aimTracked=false;result.aim={};}
        return result;
    }
    WeaponGripSmoothing weaponSmoothing;
    HandThrow handThrow;
    WristKit wristKit;
    bool pickerBound{};
    bool saveWristKit(KitKey button,int value){
        const std::string_view key=button==KitKey::holsters?"settings.body_draw":
            button==KitKey::throwing?"settings.hand_throw":"settings.manual_reload";
        if(controlsPath.empty()||liveControls.pending())return false;
        std::error_code ec;
        const auto size=std::filesystem::file_size(controlsPath,ec);
        if(ec||size>262144)return false;
        std::ifstream file(controlsPath,std::ios::binary);
        if(!file)return false;
        const std::string baseline{std::istreambuf_iterator<char>{file},{}};
        file.close();
        ControlBindings current;
        std::istringstream before(baseline);
        if(!current.load(before).empty()||current.setting(key)!=controls.setting(key))return false;
        const auto changed=replaceControlBinding(baseline,key,std::to_string(value));
        std::string error;
        LiveControls staged;
        std::istringstream candidate(changed);
        if(!staged.stage(candidate,key).empty()||!saveControlBinding(controlsPath,baseline,changed,error)){
            log("Field Kit change declined: "+error);
            return false;
        }
        // Use the binding editor's neutral-input transition. No chord or
        // button is synthesized by a tap. The next tap reads this change too.
        liveControls=std::move(staged);
        controlsPollAt=steadyMilliseconds()+750;
        log("Left wrist Field Kit saved "+std::string(key)+"="+std::to_string(value));
        return true;
    }
    BodyDraw bodyDraw;
    ManualReload manualReload;
    ReloadHandoff reloadHandoff;
    std::array<EmptyChamber,3> chambers{};
    bool cycleTrigger{},cycleTriggerDown{},mustReleaseFire{};
    void parkAmmoPouch(Vec3 position){
        if(controlsPath.empty())return;
        std::ifstream file(controlsPath,std::ios::binary);
        if(!file)return;
        const std::string baseline{std::istreambuf_iterator<char>{file},{}};
        file.close();
        auto changed=baseline;
        const std::array coordinates{position.x,position.y,position.z};
        for(size_t axis=0;axis<coordinates.size();++axis){
            const std::string key=std::string("settings.ammo_pouch_")+"xyz"[axis]+"_cm";
            changed=replaceControlBinding(std::move(changed),key,std::to_string(std::lround(coordinates[axis]*100)));
        }
        std::string error;
        if(changed!=baseline&&!saveControlBinding(controlsPath,baseline,changed,error))
            log("Manual reload pouch moved for this session only: "+error);
    }
    ReceiverContact receiverContact;
    std::array<PouchDraw,2> pouchDraw{};
    std::optional<HeadCameraSample> pouchSkin;
    DeviceHolster binocularContact,idroidContact;
    GearContact pocketContact;
    bool pocketHeld{};
    uintptr_t gearOwner{};
    uint64_t gearEpoch{},gearActivation{},gearPresentation{};
    bool bodyBinocularHeld{},receiverGrip{};
    std::optional<ReceiverPull> receiverPull;
    std::optional<HeadCameraSample> throwableContact;
    bool drawFieldActive{};
    std::optional<PointThrow> handRelease;
    VehiclePedalInput vehiclePedals;
    void suspendInput(XrTime time){
        wristKit.close();
        pocketContact={};pocketHeld=false;pouchDraw={};pouchSkin.reset();
        manualReload.reset();reloadHandoff.reset();chambers={};cycleTrigger=false;cycleTriggerDown=true;
        receiverContact={};binocularContact={};idroidContact={};receiverGrip=false;receiverPull.reset();
        if(bodyBinocularHeld){bodyBinocularHeld=false;binocularSelected=false;}
        bodyDraw.reset();cancelBodyDraw();drawFieldActive=false;throwableContact.reset();
        handThrow={};handRelease.reset();
        controlsEditor.close();publishControlsEditor(controlsEditor.frame());editorActivation.suspend();
        requestCameraFreeze(false);
        cabinStudio.update(false,false,{}, {},{},steadyMilliseconds());
        textKeyboard.update(false,{}, {},0);publishNativeTextPanel(false);cancelNativeTextKeys();
        controllerTrackingFaultProbe().focused(false);
        headTrackingFaultProbe().focused(false);
        if(priorFocused)presentationEpoch=nextRigPresentationEpoch();
        publishControlInputAudit({});
        controllerFrame=passiveControllerFrame(controllerFrame,time,referenceEpoch);
        requestFullBodyVisibility(false);
        controllerFrame.vehicleView=nativeVehicleView();
        controllerFrame.presentationEpoch=presentationEpoch;
        idroidBackRecovery.suspend();requestNativeIdroidClose(false);requestHandheldIdroidOpen(0);
        idroidMenuPress={};gzWeaponHandoff={};gzInput={};nativeControls.suspend();
        snapControls.reset();smoothControls.reset();cabinTurn.reset();cinematicTurn.reset();rigControls.suspend();controls.suspend();
        idroidTabInput.update({},false,steadyMilliseconds());
        cinematicMenuNavigation.update({},false,steadyMilliseconds());
        publishCinematicMenuDirection(0,0,steadyMilliseconds());
        idroidFocusWeapon.reset();axisOwnership.reset();lastMappedWeaponReady=false;priorIdroidRouting=false;
        weaponTrackingContinuity={};
        idroidTriggerReleaseRequired=true;publishHandheldFocusedWeapon(false,steadyMilliseconds());
        vehiclePedals.reset();publishVehicleWeaponInput(false,false,false,steadyMilliseconds(),0);
        opticsControls.reset();opticGate.reset();opticStabilizer.reset();weaponSmoothing.reset();commandsControls.suspend();
        openingSelector.reset();openingFrame={};continueHandoff={};priorFocused=false;priorRecenter=false;
        gamepadMailbox().publish({},false,steadyMilliseconds());
        publishNativeFootStopOwner(0);
    }
    void syncInput(XrTime time,Pose& head,std::array<EyeView,2>& views,bool stereoTracked){
        if(!focused){suspendInput(time);return;}
        XrActiveActionSet active{actions,XR_NULL_PATH};
        XrActionsSyncInfo sync{XR_TYPE_ACTIONS_SYNC_INFO};sync.countActiveActionSets=1;sync.activeActionSets=&active;
        const auto r=xrSyncActions(handle,&sync);
        if(r==XR_SESSION_NOT_FOCUSED){suspendInput(time);return;}
        xrCheck(r,"Sync controller actions");
        controllerTrackingFaultProbe().focused(true);
        headTrackingFaultProbe().focused(true);
        if(!priorFocused){
            presentationEpoch=nextRigPresentationEpoch();
            snapControls.reset();
            smoothControls.reset();
            for(size_t side=0;side<hands.size();++side){
                faceLayouts[side]=ControllerFaceLayout::standard;
                XrInteractionProfileState profile{XR_TYPE_INTERACTION_PROFILE_STATE};
                if(XR_SUCCEEDED(xrGetCurrentInteractionProfile(handle,hands[side],&profile))&&profile.interactionProfile){
                    char name[XR_MAX_PATH_LENGTH]{};uint32_t length{};
                    xrCheck(xrPathToString(instance.handle,profile.interactionProfile,sizeof(name),&length,name),"Read controller profile name");
                    faceLayouts[side]=controllerFaceLayout(name);
                    log(std::string(side?"Right":"Left")+" controller profile="+name+"; face inputs isolated from legacy fallbacks");
                }
            }
        }
        const auto previousStudio=controllerFrame.studio;
        controllerFrame={{trackedHand(0,time),trackedHand(1,time)},time,referenceEpoch};
        controllerFrame.presentationFocused=true;
        controllerFrame.presentationEpoch=presentationEpoch;
        const bool right=controllerFrame.hands[1].gripTracked;
        // OpenXR action activity is independent of optical pose tracking.
        // Occluding a controller must not release B or the held wrist trigger.
        const float ls=scalar(squeezes,hands[0]),rs=scalar(squeezes,hands[1]);
        const float lt=scalar(triggers,hands[0]),rt=scalar(triggers,hands[1]);
        for(size_t n=0;n<2;++n){
            auto& hand=controllerFrame.hands[n];
            if(!hand.gripTracked)continue;
            hand.trigger=n?rt:lt;hand.squeeze=n?rs:ls;
            hand.triggerTouched=boolean(triggerTouch,hands[n]);
            hand.thumbTouched=boolean(thumbTouch,hands[n]);
        }
        auto nativeStatus=headCamera().status();
        gzInput=gzInputState();
        // GZ has independent native menu owners. Route input from those live
        // owners while its native UI remains on the existing render path.
        // Do not activate TPP hooks or claim its physical iDroid adapter here.
        if(gzInput.enabled){
            nativeStatus.nativeMenuOpen=!gzInput.menu||gzInput.menu->pause||gzInput.menu->idroid;
            nativeStatus.nativeIdroidOpen=gzInput.menu&&gzInput.menu->idroid;
        }
        const bool liveIdroid=nativeStatus.nativeMenuOpen&&nativeStatus.nativeIdroidOpen;
        const bool trackedControls=controllerRigEnabled()||(gzInput.playerOwner&&gzInput.menu.has_value());
        // GZ's own basic-action query admits ordinary foot controls. Mounted,
        // scripted and unrecognized actions keep their native camera axes.
        controllerFrame.nativeActionId=controllerRigEnabled()?nativePlayerAction():0;
        const auto detectedMode=controllerRigEnabled()?nativeTravelMode(controllerFrame.nativeActionId):
            gzInput.playerOwner?(gzInput.basicAction.value_or(false)?TravelMode::onFoot:TravelMode::nativeAction):TravelMode::unknown;
        const bool title=controllerRigEnabled()&&nativeTitleModeActive();
        const bool spatialTitle=title&&nativeTitleCabinMode()&&!manualScreenSelected&&!nativeGamepadActive();
        const bool loading=controllerRigEnabled()&&nativeLoadingTipsOpen();
        const bool avatarEditor=controllerRigEnabled()&&nativeAvatarEditActive();
        const auto publishedDemoMode=controllerRigEnabled()?nativeDemoMode():NativeDemoMode::none;
        const auto demoMode=publishedDemoMode==NativeDemoMode::staleCandidate
            &&headCamera().staleDemoRecoveryReady()?NativeDemoMode::none:publishedDemoMode;
        const bool scriptedDemo=demoMode!=NativeDemoMode::none;
        const bool interactiveLook=demoMode==NativeDemoMode::interactiveLook;
        // Continue can close the title widget while TPP remains in its native
        // 40050 helicopter scene. Enter cabin play only after the Lua reader
        // confirms that mission and TitleMode is off; loading stays front-end.
        const auto cabinState=nativeCabinState();
        cabinPlay=openingCabinEnabled()&&controllerRigEnabled()&&cabinState!=NativeCabin::inactive&&!title&&!loading;
        const bool departing=cabinPlay&&cabinState==NativeCabin::departing;
        const bool cabinTransit=openingCabinEnabled()&&controllerRigEnabled()&&nativeCabinTransit()
            &&!title&&!loading&&!scriptedDemo;
        // The native loading terminal is not a playable cabin.  Never turn a
        // button press into an invented sandbox state; leave the handoff to
        // the game's own player/camera publication.
        // Only the actual title owns title UI suppression. A missing player
        // publication during loading/prologue must not latch this state.
        openingBackend=title;
        const auto mode=(cabinPlay||cabinTransit)&&!title&&detectedMode==TravelMode::unknown?TravelMode::onFoot:detectedMode;
        controllerFrame.vehicleMounted=detectedMode==TravelMode::vehicle;
        controllerFrame.vehicleView=nativeVehicleView();
        controllerFrame.vehicleMounted=controllerFrame.vehicleMounted
            ||(controllerFrame.vehicleView.valid&&walkerGearMounted(controllerFrame.vehicleView.object));
        if(loading!=priorLoadingTips){
            const bool wasLoading=priorLoadingTips;
            priorLoadingTips=loading;
            // The Title cabin and the playable field publish different native
            // cameras. If the accepted title camera was discarded during that
            // handoff, let the first verified player-head publication enter
            // tracked VR again instead of leaving the user on the theatre quad.
            if(wasLoading&&!loading&&!title&&!manualScreenSelected&&!headCamera().status().active){
                automaticEntryDone=false;
                log("Re-arming automatic tracked VR after native loading handoff");
            }
            log(std::string("Native loading tips ")+(loading?"opened":"closed")
                +" title="+std::to_string(title)+" head_active="+std::to_string(headCamera().status().active));
        }
        // Native title/loading screens own their pixels until real gameplay
        // publishes a fresh player camera. No frozen cabin can cover them.
        controllerFrame.frontEnd=title||loading;
        controllerFrame.loading=loading;
        controllerFrame.avatarEditor=avatarEditor;
        controllerFrame.nativeSceneCanvas=nativeSceneCanvasActive()
            ||(gzInput.enabled&&gzInput.menu&&(gzInput.menu->pause
                ||(gzInput.menu->idroid&&!handheldMenusSelected())));
        controllerFrame.scriptedDemo=scriptedDemo;
        controllerFrame.scriptedLook=interactiveLook;
        controllerFrame.authoredCamera=(title&&!spatialTitle)||avatarEditor||scriptedDemo;
        controllerFrame.openingBackend=openingBackend;
        controllerFrame.cabinPlay=cabinPlay;
        controllerFrame.cabinTransit=cabinTransit;
        controllerFrame.cabinDeployHint=cabinPlay&&!cabinTransit;
        if(title!=priorTitleMenu){
            priorTitleMenu=title;
            titleUiReady=false;
            // Title UI closure precedes the Lua mission-state publication on
            // some frames. Keep the accepted camera until the verified cabin,
            // loading terminal, or player scene takes ownership.
            automaticEntryDone=manualScreenSelected;
            nativeStatus=headCamera().status();
            log(title?"Native Title presentation active":"Native Title presentation closed; preserving VR/screen choice");
        }
        if(title&&nativeTitleMenuOpen())titleUiReady=true;
        const bool startupScreen=title&&!titleUiReady&&!nativeOpeningCinematic();
        // Startup logos/Press Start belong to one stable native screen. The
        // title backdrop can publish a player before its real menu exists;
        // accepting that camera early makes logos jump onto a near VR panel.
        if(startupScreen&&(nativeStatus.active||nativeStatus.pending||nativeStatus.awaitingPlayer)){
            headCamera().cancel();automaticEntryDone=manualScreenSelected;
            nativeStatus=headCamera().status();
        }
        // Enter tracked gameplay as soon as the real player is available.
        // Front-end/loading states retain their native menu controls. A manual
        // screen/VR choice is respected for the remainder of this XR session.
        const auto now=steadyMilliseconds();
        if(now>=openingAssetPollAt){
            openingAssetPollAt=now+1000;
            openingAssetsReady=openingPropsAvailable();
        }
        const auto l=stick(hands[0]),rr=stick(hands[1]);
        const auto faceButtons=isolatedFaceButtons(faceLayouts,
            {boolean(face[0],hands[1]),boolean(face[1],hands[1]),boolean(face[2],hands[0]),boolean(face[3],hands[0])},
            {boolean(fallbackSelect,hands[0]),boolean(fallbackSelect,hands[1])},
            {boolean(fallbackBack,hands[0]),boolean(fallbackBack,hands[1])});
        PhysicalControls physical;
        physical.buttons={faceButtons[0]?1.f:0.f,faceButtons[1]?1.f:0.f,
            faceButtons[2]?1.f:0.f,faceButtons[3]?1.f:0.f,
            boolean(menu)?1.f:0.f,boolean(thumbClick,hands[0])?1.f:0.f,
            boolean(thumbClick,hands[1])?1.f:0.f,ls,rs,lt,rt};
        // These controls are bound only on Touch interaction profiles with an
        // exposed thumb-rest path. Unbound profiles report an inactive action.
        physical.buttons[19]=boolean(thumbRestTouch,hands[0])?1.f:0.f;
        physical.buttons[20]=boolean(thumbRestTouch,hands[1])?1.f:0.f;
        // Touch is independent of a click and of optical pose tracking. Read
        // each face through its owning hand; unsupported profiles stay idle.
        for(size_t n=0;n<4;++n)physical.buttons[21+n]=boolean(faceTouch[n],hands[n<2?1:0])?1.f:0.f;
        for(size_t n=0;n<2;++n){
            physical.buttons[25+n]=boolean(stickTouch,hands[n])?1.f:0.f;
            physical.buttons[27+n]=boolean(triggerTouch,hands[n])?1.f:0.f;
        }
        physical.leftStick={l.x,l.y};physical.rightStick={rr.x,rr.y};
        reloadControls(physical,now);
        const auto editorPhysical=physical;
        const auto editorMode=nativeControls.selected()?ControlsMode::nativeButtons:
            nativePauseMenuOpen()?ControlsMode::menus:scriptedDemo?ControlsMode::cinematic:liveIdroid?ControlsMode::idroid:
            binocularSelected?ControlsMode::binoculars:rigControls.equipmentPhase()?ControlsMode::equipment:
            commandsControls.active()?ControlsMode::commands:cabinPlay?ControlsMode::acc:title?ControlsMode::title:
            detectedMode==TravelMode::vehicle?ControlsMode::driving:detectedMode==TravelMode::horse?ControlsMode::horse:
            nativeStatus.nativeMenuOpen?ControlsMode::menus:ControlsMode::field;
        editorActivation.update(editorPhysical,controlsModeContext(editorMode),now);
        const bool editorAllowed=stereoTracked&&!loading&&!avatarEditor&&!nativeGamepadActive();
        const bool editorChord=editorAllowed&&editorActivation.bindingChordHeld("system.controls",editorPhysical);
        const bool editorOpen=editorAllowed&&editorActivation.active("system.controls");
        if(editorOpen&&!editorOpeningHeld&&!controlsEditor.visible()){
            controlsEditor.open(head,editorMode,controls,controlsPath,referenceEpoch);
            log("VR controls editor opened: "+std::string(controlsModeName(editorMode)));
        }
        editorOpeningHeld=editorOpen;
        if(!editorAllowed&&controlsEditor.visible())controlsEditor.close();
        controlsEditor.update(editorPhysical,{controllerFrame.hands[0].aim,controllerFrame.hands[1].aim},
            {controllerFrame.hands[0].aimTracked,controllerFrame.hands[1].aimTracked},editorMode,controls,now,referenceEpoch,!manualScreenSelected,
            lastBodyTrackingStatus);
        if(const auto enabled=controlsEditor.takeVrRequest()){
            manualScreenSelected=!*enabled;
            const auto state=headCamera().status();
            if(*enabled!=(state.active||state.pending||state.awaitingPlayer))headCamera().toggle();
            // This explicit request already owns entry. Refresh the status
            // used below so automatic entry cannot toggle it a second time.
            nativeStatus=headCamera().status();automaticEntryDone=true;recenterRequested=manualScreenSelected;
            log(*enabled?"Live VR setting: immersive VR":"Live VR setting: spatial screen");
        }
        publishControlsEditor(controlsEditor.frame());editorInputOwned=controlsEditor.ownsInput();
        if(editorInputOwned)physical={};
        else if(editorChord){
            // Reserve the editor chord before its hold threshold: MENU and L3
            // must not open native Pause/iDroid or start running underneath it.
            const auto consumed=editorActivation.heldInputMask("system.controls",editorPhysical);
            // Chords are formed over separate XR samples. Cancel any pending
            // Menu tap before masking it, and keep it blocked through release.
            controls.requireRelease(consumed);
            handheldActions.requireRelease(consumed);
            for(size_t n=0;n<physical.buttons.size();++n)if(consumed&(1u<<n))physical.buttons[n]=0;
        }
        // The effective reload/binocular chords must survive the LEFT grip's
        // menu-focus edge while being formed. Observe their gestures in the
        // gameplay context; route only those two actions from this decoder.
        handheldActions.update(physical,ControlContext::gameplay,now);
        setHandheldMenus(controls.setting("settings.handheld_menus")>=.5f);
        // Apply controller fit once, before devices, skin and action rays fork.
        for(size_t n=0;n<2;++n){
            auto& hand=controllerFrame.hands[n];if(!hand.gripTracked)continue;
            const std::string prefix=n?"settings.right_hand_":"settings.left_hand_";
            const Pose offset{binocularGripRotation(controls.setting(prefix+"pitch_degrees"),
                controls.setting(prefix+"yaw_degrees"),controls.setting(prefix+"roll_degrees")),
                {controls.setting(prefix+"x_cm")*.01f,controls.setting(prefix+"y_cm")*.01f,controls.setting(prefix+"z_cm")*.01f}};
            const auto fitted=compose(hand.grip,offset);
            if(hand.aimTracked)hand.aim=compose(compose(fitted,inverse(hand.grip)),hand.aim);
            hand.grip=fitted;
        }
        controllerFrame.frontEnd=title||loading;
        controllerFrame.loading=loading;
        controllerFrame.avatarEditor=avatarEditor;
        controllerFrame.scriptedDemo=scriptedDemo;
        controllerFrame.scriptedLook=interactiveLook;
        controllerFrame.authoredCamera=(title&&!spatialTitle)||avatarEditor||scriptedDemo;
        controllerFrame.openingBackend=openingBackend;
        controllerFrame.cabinPlay=cabinPlay;
        controllerFrame.cabinTransit=cabinTransit;
        controllerFrame.cabinDeployHint=cabinPlay&&!cabinTransit;
        // Physical props belong to the cabin scene, not the title menu's
        // transient focus publication. Native actions still require ready focus.
        const bool titleCabin=spatialTitle&&openingCabinEnabled()&&!loading&&!avatarEditor&&!scriptedDemo;
        controllerFrame.openingRoomRequested=titleCabin&&openingAssetsReady;
        const auto openingFocus=nativeTitleFocus();
        if(!title)titleNativeMenu=true;
        const auto cabinPublished=headCamera().publishedView();
        const bool sameRoom=cabinPublished&&cabinPublished->controllers.openingWorldAnchored
            &&cabinPublished->controllers.needsCabinAnchor()
            &&cabinPublished->controllers.cabinPlay==cabinPlay;
        const auto openingLayout=sameRoom?cabinPublished->controllers.openingLayout:CabinLayout{};
        auto propHands=controllerFrame.hands;
        const auto gearHands=cabinWeaponHands(now);
        const auto animalHands=titleCabin||cabinPlay?cabinAnimalContactHands(now):0;
        // The prop simulation runs before the binding update. Reserve the
        // switch chord now, including the neutral handoff out of Native Buttons.
        const bool nativeReserved=nativeControls.exclusive()||controls.bindingChordHeld("system.native_buttons",physical);
        // Losing ownership must be tracking loss to the cassette simulation.
        // A tracked hand with zero squeeze would *insert* a guided cassette.
        const bool tapeInput=openingAssetsReady&&openingLayout.verified&&!departing
            &&(titleCabin?!titleNativeMenu:cabinPlay&&!nativeStatus.nativeMenuOpen)
            &&stereoTracked&&!editorInputOwned&&!scriptedDemo&&!loading&&!binocularSelected
            &&!manualScreenSelected&&!nativeGamepadActive()&&!nativeReserved
            &&!(previousStudio&&previousStudio->available&&previousStudio->editor>=0);
        for(size_t side=0;side<2;++side)
            if(!tapeInput||((gearHands|animalHands)&(1u<<side)))propHands[side]={};
        CabinTapeContacts tapeContacts{};
        const auto contactFrame=headCamera().publishedRigFrame(steadyMilliseconds());
        const bool freshContact=contactFrame&&contactFrame->activation==nativeStatus.activation
            &&contactFrame->controllers.referenceEpoch==referenceEpoch
            &&contactFrame->controllers.presentationEpoch==presentationEpoch
            &&now>=contactFrame->sampleTime&&now-contactFrame->sampleTime<=100;
        if(freshContact){
            const auto& source=contactFrame->controllers;
            for(size_t side=0;side<2;++side){
                propHands[side].indexTip=source.hands[side].indexTip;
                propHands[side].indexTipTracked=propHands[side].gripTracked
                    &&source.hands[side].indexTipTracked;
                if(!propHands[side].gripTracked||!source.hands[side].gripTracked
                   ||!source.openingPropsActive||!source.openingWorldAnchored||!contactFrame->renderedPalmTracked[side]
                   ||!openingLayout.verified||!source.openingBench.grips[side].acquiredAt
                   ||source.openingBench.layout.generation!=openingLayout.generation)continue;
                const auto cabinFromNative=inverse(source.openingWorldOrigin);
                const auto input=nativeTrackedPose(contactFrame->nativePose,contactFrame->headPose,source.hands[side].grip);
                tapeContacts[side]=cabinTapeContact(source.openingBench,side,compose(cabinFromNative,input),
                    compose(cabinFromNative,contactFrame->renderedPalms[side]));
            }
        }
        if(previousStudio&&previousStudio->available){
            const auto& prior=*previousStudio;
            for(size_t side=0;side<2;++side)
                if(prior.cameraHand==static_cast<int>(side)||prior.markerHand==static_cast<int>(side)
                    ||std::any_of(prior.papers.begin(),prior.papers.end(),[&](const auto& paper){return paper.hand==static_cast<int>(side);})){
                    propHands[side]={};
                }
        }
        CabinPullInput pull;
        const auto cabinOrigin=headCamera().openingTrackingOrigin(now);
        const bool pullAvailable=tapeInput&&openingAssetsReady&&cabinOrigin&&openingLayout.verified
            &&!nativeStatus.nativeMenuOpen&&previousStudio&&previousStudio->available&&previousStudio->cabin;
        const std::array<uint64_t,4> pullEpochs{openingLayout.generation,referenceEpoch,presentationEpoch,cabinPlay?2u:1u};
        if(!pullAvailable)cabinPullGestures={};
        else {
            if(cabinPullEpochs!=pullEpochs){
                cabinPullEpochs=pullEpochs;++cabinPullGeneration;cabinPullGestures={};
            }
            pull.generation=cabinPullGeneration;
            if(openingFrame.bench.layout.generation==openingLayout.generation){
                std::array<CabinPullTarget,8+studioPaperLimit> targets{};
                size_t count=0;
                const auto fromAnchor=inverse(openingLayout.room);
                const auto fromLocal=inverse(compose(*cabinOrigin,openingLayout.room));
                for(size_t i=0;i<openingFrame.bench.tapes.size();++i){
                    const auto& tape=openingFrame.bench.tapes[i];
                    if(tape.hand<0&&(tape.state==CabinTapeState::resting||tape.state==CabinTapeState::falling))
                        targets[count++]={{CabinPropKind::tape,static_cast<uint32_t>(i)},compose(fromAnchor,tape.pose),cabinTapeHalf};
                }
                if(previousStudio->cameraHand<0)
                    targets[count++]={{CabinPropKind::camera,0},compose(inverse(previousStudio->roomTracking),previousStudio->camera),studioCameraHalf};
                if(previousStudio->markerHand<0)
                    targets[count++]={{CabinPropKind::marker,0},previousStudio->marker,studioMarkerHalf};
                for(const auto& paper:previousStudio->papers)
                    if(paper.hand<0&&!paper.field&&!paper.pinned&&paper.id!=previousStudio->outputPaper)
                        targets[count++]={{CabinPropKind::paper,paper.id},paper.pose,studioPaperHalf(paper.photo!=0)};
                const bool binocularChord=controls.bindingChordHeld("gameplay.equip_binoculars",physical);
                for(size_t side=0;side<2;++side){
                    const auto& hand=propHands[side];
                    const bool tapeHeld=std::any_of(openingFrame.bench.tapes.begin(),openingFrame.bench.tapes.end(),
                        [&](const auto& tape){return tape.hand==static_cast<int>(side);});
                    bool pulse=false;
                    pull.take[side]=cabinPullGestures[side].update(compose(fromLocal,hand.grip),compose(fromLocal,hand.aim),
                        hand.squeeze,hand.gripTracked&&hand.aimTracked&&hand.trigger<=.25f&&!tapeHeld
                            &&!binocularChord,
                        std::span(targets).first(count),now,pulse);
                    if(pulse)pull.hapticMask|=uint8_t(1u<<side);
                }
                if(pull.take[0]&&pull.take[0]==pull.take[1])pull.take[1].reset();
            }
        }
        if(titleCabin)openingFrame=openingSelector.update(true,openingAssetsReady,false,head,propHands,now,
            cabinOrigin,tapeInput?openingFocus:OpeningNativeFocus{},openingLayout,pull,tapeContacts);
        else if(cabinPlay)openingFrame=openingSelector.updateCabin(true,head,propHands,now,
            cabinOrigin,openingLayout,pull,tapeContacts);
        else {
            // Native title focus can disappear for one publication while the
            // same cabin is still loaded. Suppress actions, but keep its props.
            if(!title||loading)openingSelector.reset();
            else openingSelector.cancelRoute();
            openingFrame={};
        }
        controllerFrame.openingPropsActive=openingAssetsReady&&openingLayout.verified&&!departing
            &&(openingFrame.active||openingFrame.cabinActive);
        controllerFrame.openingSelector=titleCabin&&controllerFrame.openingPropsActive&&openingFocus.ready;
        controllerFrame.openingNativeMenu=titleCabin&&(titleNativeMenu||nativeControls.exclusive()
            ||!controllerFrame.openingPropsActive);
        controllerFrame.openingSelection=controllerFrame.openingSelector?openingFrame.selection:-1;
        controllerFrame.openingBench=openingFrame.bench;
        controllerFrame.openingOrigin=controllerFrame.needsCabinAnchor()?openingFrame.origin:Pose{};
        std::array<StudioHand,2> studioHands{};
        for(size_t side=0;side<2;++side){const auto& hand=controllerFrame.hands[side];
            studioHands[side]={hand.grip,hand.aim,hand.gripTracked,hand.aimTracked,hand.squeeze,hand.trigger};
            if(freshContact){
                const auto& source=contactFrame->controllers.hands[side];
                studioHands[side].indexTip=source.indexTip;
                studioHands[side].indexTipTracked=source.indexTipTracked&&source.gripTracked;
                const auto& rendered=contactFrame->controllers.studio;
                if(rendered&&rendered->available&&previousStudio&&previousStudio->available
                    &&rendered->cabin==previousStudio->cabin&&contactFrame->renderedPalmTracked[side]
                    &&sameStudioObject(*rendered,*previousStudio,side))
                    studioHands[side].palmCorrection=rendered->palmCorrection[side];
            }
            if(((gearHands|animalHands)&(1u<<side))||std::any_of(openingFrame.bench.tapes.begin(),openingFrame.bench.tapes.end(),[&](const auto& tape){return tape.hand==static_cast<int>(side);}))
                studioHands[side].tracked=studioHands[side].aimTracked=false;
        }
        const bool studioCabin=controllerFrame.openingPropsActive;
        const bool studioAllowed=stereoTracked&&!controllerFrame.openingNativeMenu&&!editorInputOwned&&!loading&&!departing&&!scriptedDemo&&!avatarEditor&&!nativeGamepadActive()&&!manualScreenSelected
            &&!nativeStatus.nativeMenuOpen&&!binocularSelected&&!nativeReserved
            &&(studioCabin||(nativeStatus.active&&!title&&!cabinPlay&&!cabinTransit&&!nativeStatus.nativeMenuOpen
                &&!controllerFrame.vehicleMounted&&!controllerFrame.optic.held));
        const auto studioRoom=studioCabin?compose(openingFrame.origin,openingLayout.room):Pose{};
        const auto contactTime=steadyMilliseconds();
        const auto loadout=fieldLoadout(nativeStatus.sourcePlayerOwner,nativeStatus.activation,contactTime);
        if(contactFrame&&((contactFrame->itemPocket&&contactFrame->controllers.fieldGear)
           ||contactFrame->controllers.manualReload))pouchSkin=contactFrame;
        // Never compete using a palm from a later skin, or let an old loadout
        // win a squeeze while the new field assembly is being published.
        if(pouchSkin&&(!loadout||pouchSkin->playerOwner!=loadout->owner||pouchSkin->activation!=loadout->activation
            ||pouchSkin->controllers.referenceEpoch!=referenceEpoch||pouchSkin->controllers.presentationEpoch!=presentationEpoch
            ||pouchSkin->controllers.fieldWeapons!=loadout->weapons||pouchSkin->controllers.fieldPockets!=loadout->pockets
            ||!pouchSkin->controllers.presentationFocused||pouchSkin->menuOpen||pouchSkin->menuGeneration!=nativeStatus.menuGeneration
            ||contactTime<pouchSkin->sampleTime||contactTime-pouchSkin->sampleTime>350))pouchSkin.reset();
        std::array<bool,2> nearCompartment{},nearDevice{};
        bool atFirearmMount=false;
        if(pouchSkin&&studioAllowed&&!studioCabin&&!cabinTransit&&!cabinPlay&&!bodyDraw.teaching()&&bodyDraw.enabled()){
            for(size_t side=0;side<2;++side){
                if(!pouchSkin->renderedPalmTracked[side]||!controllerFrame.hands[side].gripTracked||cabinStudio.ownsHand(side))continue;
                const auto& palm=pouchSkin->renderedPalms[side];
                const auto& accessory=side?pouchSkin->binocularMount:pouchSkin->idroidMount;
                const auto target=nearestGear(side,palm.position,pouchSkin->pouchContents,pouchSkin->mountedReceivers,
                                              accessory,side?binocularPrimarySocket:Vec3{});
                const bool lockedPouch=pouchDraw[side].holding();
                const bool lockedGun=side&&(receiverGrip||bodyDraw.pullingFirearm());
                const bool lockedDevice=(side?binocularContact:idroidContact).holding();
                nearCompartment[side]=lockedPouch||(!lockedGun&&!lockedDevice&&target.kind==GearKind::compartment);
                nearDevice[side]=lockedDevice||(!lockedGun&&!lockedPouch&&target.kind==GearKind::device);
                if(side&&pouchSkin->drawReference&&!lockedPouch&&!lockedDevice){
                    const auto torsoPalm=relativePose(*pouchSkin->drawReference,palm);
                    atFirearmMount=lockedGun||target.kind==GearKind::receiver||
                        (target.kind==GearKind::none&&bodyDraw.firearmDistanceSquared(torsoPalm.position)<.13f*.13f);
                }
                if((side&&atFirearmMount)||nearDevice[side]||nearCompartment[side])studioHands[side].squeeze=0;
            }
        }
        std::optional<Pose> studioHolster;
        if(studioAllowed&&!studioCabin&&!cabinPlay&&!cabinTransit&&mode==TravelMode::onFoot){
            // Use the same admitted skin as the gun and pocket contacts.
            // Re-reading with the earlier input timestamp can reject a skin
            // completed mid-poll and cancel a real touch before the grip edge.
            // The standalone camera also works with body draw switched off.
            const auto* source=pouchSkin?&*pouchSkin:contactFrame?&*contactFrame:nullptr;
            if(source&&contactTime>=source->sampleTime&&contactTime-source->sampleTime<=150
                &&source->playerOwner==nativeStatus.sourcePlayerOwner&&source->menuGeneration==nativeStatus.menuGeneration
                &&!source->menuOpen&&(source->body.valid||source->drawReference.has_value())&&source->activation==nativeStatus.activation
                &&source->controllers.referenceEpoch==referenceEpoch
                &&source->controllers.presentationEpoch==presentationEpoch
                &&source->controllers.presentationFocused&&source->controllers.studio
                &&source->controllers.studio->available&&!source->controllers.studio->cabin)
                studioHolster=source->controllers.studio->fieldCameraHolster;
        }
        controllerFrame.studio=cabinStudio.update(studioAllowed,studioCabin,head,studioRoom,studioHands,now,completedStudioPhoto(),
            studioAllowed&&nativeStatus.active&&!title&&!gzInput.enabled,cameraFreezeState(),studioHolster,pull);
        if(previousStudio&&previousStudio->cameraCandidateMask&&!controllerFrame.studio->cameraCandidateMask
            &&controllerFrame.studio->cameraHand<0){
            log("Gear camera candidate lost: allowed="+std::to_string(studioAllowed)
                +" holster="+std::to_string(studioHolster.has_value())
                +" tracked="+std::to_string(studioHands[1].tracked)
                +" grip="+std::to_string(studioHands[1].squeeze)
                +" time="+std::to_string(now));
        }
        // Reuse the established mod-owned world-pause lease; tracking, skin,
        // the native eye renderer and the editor keep publishing while paused.
        requestCameraFreeze(controllerFrame.studio->freezeRequested||controlsEditor.visible(),nativeStatus.activation,referenceEpoch);
        controllerFrame.cameraWorldFrozen=cameraWorldFrozen();
        saveCabinStudio(controllerFrame.studio);
        const bool profileKeyboard=stereoTracked&&!editorInputOwned&&!loading&&!manualScreenSelected&&!nativeGamepadActive()&&!nativeReserved
            &&nativeStatus.active&&nativeProfileMenuActive()&&nativeTextInputReady();
        const auto keyboard=textKeyboard.update(profileKeyboard,head,studioHands,presentationEpoch,referenceEpoch,nativeStatus.activation);
        if(keyboard->available){controllerFrame.studio=keyboard;
            if(const auto key=textKeyboard.takeKey();key.character)
                queueNativeTextKey(key.character,presentationEpoch,referenceEpoch,nativeStatus.activation);
        }else {publishNativeTextPanel(false);cancelNativeTextKeys();}
        if(openingFrame.blocked&&openingFrame.selection>=0
           &&static_cast<size_t>(openingFrame.selection)<openingTapeLabels.size())
            log("Opening tape blocked by native safety policy: "+std::string(openingTapeLabels[openingFrame.selection]));
        // Label/geometry changes belong to this same input publication.
        controllerFrame.equipmentLabels=equipmentLabels;
        controllerFrame.nativeGamepad=nativeGamepadActive();
        controllerFrame.wristSurfaceLift=controls.setting("settings.wrist_surface_lift_cm")*.01f;
        controllerFrame.weaponHudSetback=controls.setting("settings.weapon_hud_setback_cm")*.01f;
        controllerFrame.wristTextScale=controls.setting("settings.wrist_text_scale");
        controllerFrame.wristSelectorHeight=controls.setting("settings.wrist_selector_height_cm")*.01f;
        controllerFrame.wristPickerWidth=controls.setting("settings.wrist_picker_width_cm")*.01f;
        controllerFrame.idroidScreenWidth=controls.setting("settings.idroid_screen_width_cm")*.01f;
        controllerFrame.idroidScreenDepth=controls.setting("settings.idroid_screen_depth_cm")*.01f;
        controllerFrame.idroidScreenOffset={controls.setting("settings.idroid_screen_x_cm")*.01f,
            controls.setting("settings.idroid_screen_y_cm")*.01f,0};
        controllerFrame.idroidScreenRotation=binocularGripRotation(controls.setting("settings.idroid_screen_pitch_degrees"),
            controls.setting("settings.idroid_screen_yaw_degrees"),controls.setting("settings.idroid_screen_roll_degrees"));
        controllerFrame.idroidGripOffset={controls.setting("settings.idroid_grip_x_cm")*.01f,
            controls.setting("settings.idroid_grip_y_cm")*.01f,controls.setting("settings.idroid_grip_z_cm")*.01f};
        controllerFrame.idroidGripRotation=binocularGripRotation(controls.setting("settings.idroid_grip_pitch_degrees"),
            controls.setting("settings.idroid_grip_yaw_degrees"),controls.setting("settings.idroid_grip_roll_degrees"));
        // Both exact-build adapters publish the device through their own
        // native attachment path and share the saved presentation preference.
        controllerFrame.handheldMenus=handheldMenusSelected();
        controllerFrame.menuQuadWidth=controls.setting("settings.menu_quad_width_cm")*.01f;
        controllerFrame.menuQuadDistance=controls.setting("settings.menu_quad_distance_cm")*.01f;
        controllerFrame.menuQuadTilt=controls.setting("settings.menu_quad_tilt_degrees");
        controllerFrame.playerHeightOffset=controls.setting("settings.player_height_offset_cm")*.01f;
        controllerFrame.playerPosture=nativePlayerPosture();
        const auto bodyMode=controls.setting("settings.full_body");
        const bool bodyTrackingEnabled=controls.setting("settings.body_tracking")!=0;
        controllerFrame.fullBody=bodyMode!=0;
        controllerFrame.nativePostureIk=bodyMode==2;
        controllerFrame.anatomicalBodyCamera=controllerRigEnabled()||controllerFrame.fullBody;
        if(!bodyTrackingEnabled){
            controllerFrame.bodyTrackingStatus={BodyTrackingState::disabled,false,bodyTracker.has_value(),false,false};
        }else if(stereoTracked&&controllerRigEnabled()){
            if(const auto simulated=bodyTrackingOverrideSnapshot(now)){
                controllerFrame.trackedUpperBody=simulated;
                controllerFrame.bodyTrackingStatus={BodyTrackingState::simulated,true,true,true,true,2,1.f,0,0};
            }else if(bodyTracker){
                controllerFrame.trackedUpperBody=bodyTracker->locate(local,time);
                controllerFrame.bodyTrackingStatus=bodyTracker->status();
            }else {
                controllerFrame.bodyTrackingStatus={BodyTrackingState::unavailable,true,false,false,false};
            }
        }else {
            controllerFrame.bodyTrackingStatus={bodyTracker?BodyTrackingState::inactive:BodyTrackingState::unavailable,true,bodyTracker.has_value(),false,false};
        }
        lastBodyTrackingStatus=controllerFrame.bodyTrackingStatus;
        controllerFrame.coverAssistance=controls.setting("settings.cover_assistance")!=0;
        controllerFrame.seatedMode=controls.setting("settings.seated_mode")!=0;
        controllerFrame.cinematicFreeMove=controls.setting("settings.cinematic_free_move")!=0;
        requestFullBodyVisibility(controllerFrame.drawsFullBody());
        controllerFrame.eyepatch=controls.setting("settings.eyepatch")!=0;
        controllerFrame.rocketArmScreen=controls.setting("settings.rocket_arm_screen")!=0;
        controllerFrame.rocketArmScreenWidth=controls.setting("settings.rocket_arm_screen_width_cm")/100.f;
        requestEyepatchVisibility(controllerFrame.eyepatch);
        controllerFrame.supportGripRadius=controls.setting("settings.support_grip_radius_cm")*.01f;
        controllerFrame.trackedWeaponObstruction=controls.setting("settings.tracked_weapon_obstruction")!=0;
        controllerFrame.blockFiringNearCover=controls.setting("settings.block_firing_near_cover")!=0;
        controllerFrame.supportDetachRadius=controls.setting("settings.support_detach_radius_cm")*.01f;
        controllerFrame.handRestCurl=controls.setting("settings.hand_rest_curl_percent")*.01f;
        controllerFrame.handTouchCurl=controls.setting("settings.hand_touch_curl_percent")*.01f;
        controllerFrame.hudMode=static_cast<HudMode>(static_cast<unsigned>(controls.setting("settings.hud_mode")));
        controllerFrame.enemyWorldMarkers=controls.setting("settings.enemy_world_markers")!=0;
        controllerFrame.enemyMarkerScale=controls.setting("settings.enemy_marker_scale_percent")*.01f;
        controllerFrame.scopeEyeRelief=controls.setting("settings.scope_eye_relief_cm")*.01f;
        controllerFrame.weaponAimPitch=controls.setting("settings.weapon_aim_pitch_degrees");
        controllerFrame.binocularAutoMark=controls.setting("settings.binocular_auto_mark")>=.5f;
        controllerFrame.binocularActorGlow=controls.setting("settings.binocular_actor_glow")>=.5f;
        controllerFrame.binocularMarkDwellMs=static_cast<uint64_t>(controls.setting("settings.binocular_mark_dwell_ms"));
        const bool cabinControlsReady=(cabinPlay||cabinTransit)&&!loading;
        const auto idroidPopup=nativePopupSnapshot();
        // Daily rewards can own Confirm while the ordinary popup reader is
        // clear. The Lua presentation reader recognizes that second owner.
        const bool menuOverlay=controllerRigEnabled()&&(nativeSceneMenuActive()||idroidPopup.active==true);
        const auto idroidTutorial=nativeIdroidTutorialMode();
        const auto idroidBorrow=handheldIdroidBorrow(now);
        const bool borrowedIdroid=idroidBorrow.player&&idroidBorrow.activation==nativeStatus.activation;
        const bool idroidRouting=((liveIdroid&&!nativeIdroidClosing())||borrowedIdroid)
            &&controllerFrame.handheldMenus&&handheldMenuRoutingAvailable()
            &&!nativeControls.selected()&&!nativeGamepadActive();
        const bool uiOnlyIdroid=handheldIdroidOwned(0,nativeStatus.activation);
        auto handUseRig=headCamera().publishedRigFrame(now);
        if(handUseRig)handUseRigHistory=handUseRig;
        else if(handUseRigHistory&&nativeStatus.active&&!nativeStatus.suspended
                &&idroidHandUseSourceFresh(handUseRigHistory->playerOwner,handUseRigHistory->activation,
                    handUseRigHistory->controllers.referenceEpoch,handUseRigHistory->sampleTime,
                    nativeStatus.activation,referenceEpoch,now)
                &&(handUseRigHistory->rocketArmGuidance
                   ||handheldIdroidOwned(handUseRigHistory->playerOwner,nativeStatus.activation))){
            // A source-camera/skin publication gap cannot steal a continuously
            // held support/reload chord. Renderers still require fresh joined
            // frames; this cached native contact is used only by arbitration.
            handUseRig=handUseRigHistory;
        }else handUseRigHistory.reset();
        const bool rocketFlightOwned=handUseRig&&handUseRig->rocketArmGuidance&&nativeStatus.active&&!nativeStatus.suspended
            &&idroidHandUseSourceFresh(handUseRig->playerOwner,handUseRig->activation,
                handUseRig->controllers.referenceEpoch,handUseRig->sampleTime,nativeStatus.activation,referenceEpoch,now);
        const bool handUseOwner=handUseRig&&handUseRig->activation==nativeStatus.activation
            &&handUseRig->controllers.referenceEpoch==referenceEpoch
            &&handheldIdroidOwned(handUseRig->playerOwner,nativeStatus.activation);
        const bool idroidPhysicalCoexist=idroidRouting&&uiOnlyIdroid&&handUseOwner
            &&!loading&&!scriptedDemo&&!nativePauseMenuOpen()&&!menuOverlay&&idroidPopup.active==false
            &&idroidTutorial&&*idroidTutorial==0;
        controllerFrame.handheldMenuCoexist=idroidPhysicalCoexist;
        const bool requestedIdroidFocus=idroidRouting&&controls.heldModifier("system.idroid_focus",physical);
        const bool handUseEligible=idroidPhysicalCoexist&&!requestedIdroidFocus&&mode==TravelMode::onFoot&&!binocularSelected;
        const bool readyHeld=controls.heldModifier("gameplay.ready_weapon",physical)
            &&right&&controllerFrame.hands[1].aimTracked;
        const bool reloadChord=handUseEligible&&controls.bindingChordHeld("gameplay.reload",physical);
        const auto contactDelta=handUseRig
            ?controllerFrame.hands[0].grip.position-handUseRig->weaponSupportGrip.position:Vec3{};
        const auto handUse=idroidHandUse.update({handUseEligible,liveIdroid||borrowedIdroid,readyHeld,
            controls.heldModifier("gameplay.support_grip",physical),
            handUseOwner&&handUseRig->nativeFirearmActive&&handUseRig->weaponSupportGripTracked
                &&controllerFrame.hands[0].gripTracked,
            reloadChord,handUseOwner&&(handUseRig->weaponRig.flags&0x1c0)==0x40
                &&(handUseRig->weaponRig.mode&0x04000000)!=0,
            std::sqrt(dot(contactDelta,contactDelta)),controllerFrame.supportGripRadius,
            controllerFrame.supportDetachRadius,handUseOwner?handUseRig->playerOwner:0,
            nativeStatus.activation,referenceEpoch},now);
        const bool handheldGrip=physical.buttons[7]>.5f;
        if(liveIdroid&&handheldGrip&&!priorHandheldGrip){
            std::ostringstream message;
            message<<"LEFT iDroid grip arbitration eligible="<<handUseEligible<<" owner="<<handUseOwner
                <<" ready="<<readyHeld<<" contact="<<(handUseRig&&handUseRig->weaponSupportGripTracked)
                <<" distance="<<std::sqrt(dot(contactDelta,contactDelta))
                <<" reload="<<reloadChord<<" use="<<static_cast<unsigned>(handUse);
            log(message.str());
        }
        priorHandheldGrip=handheldGrip;
        controllerFrame.handheldIdroidStowed=handUse!=IdroidHandUse::device;
        const bool handUseAcquired=handUse!=IdroidHandUse::device&&priorIdroidHandUse==IdroidHandUse::device;
        if(handUse!=priorIdroidHandUse){
            priorIdroidHandUse=handUse;
            std::ostringstream message;
            message<<"LEFT iDroid hand use="<<static_cast<unsigned>(handUse)
                <<" eligible="<<handUseEligible<<" owner="<<handUseOwner<<" ready="<<readyHeld
                <<" rig="<<bool(handUseRig)<<" firearm="<<(handUseRig&&handUseRig->nativeFirearmActive)
                <<" contact="<<(handUseRig&&handUseRig->weaponSupportGripTracked)
                <<" distance="<<std::sqrt(dot(contactDelta,contactDelta));
            log(message.str());
        }
        if(handUseAcquired&&handUse==IdroidHandUse::reload&&handUseOwner){
            borrowedReloadSent=false;
            requestHandheldIdroidBorrow(handUseRig->playerOwner,nativeStatus.activation);
        }
        if(idroidBorrow.player&&handUse==IdroidHandUse::device&&!idroidBorrow.returnRequested){
            if(handUseEligible&&idroidBorrow.stopped){
                returnHandheldIdroidBorrow(idroidBorrow);requestHandheldIdroidOpen(nativeStatus.activation);
            }else cancelHandheldIdroidBorrow();
        }
        const bool idroidFocus=requestedIdroidFocus&&!controllerFrame.handheldIdroidStowed;
        const bool focusedWeapon=idroidFocusWeapon.update(idroidPhysicalCoexist&&mode==TravelMode::onFoot
            &&handheldFocusedWeaponRoutingAvailable()&&handUseOwner&&handUseRig->nativeFirearmActive
            &&!binocularSelected,idroidFocus,readyHeld,lastMappedWeaponReady);
        publishHandheldFocusedWeapon(focusedWeapon,now);
        const bool idroidFree=idroidRouting&&!idroidFocus&&!menuOverlay&&nativeIdroidOverlayOnly()
            &&idroidPopup.active&&!*idroidPopup.active&&idroidTutorial&&*idroidTutorial==0;
        const bool handheldGameplayResumed=idroidFree&&!priorHandheldFree;
        priorHandheldFree=idroidFree;
        controllerFrame.handheldMenuFree=idroidFree;
        publishHandheldMenuControl(idroidFree?HandheldMenuControl::locomotion:
            idroidFocus?HandheldMenuControl::menu:
            idroidRouting?HandheldMenuControl::blocked:HandheldMenuControl::native,now);
        const bool gameplayContext=trackedControls&&(cabinControlsReady||detectedMode!=TravelMode::unknown)&&!title&&!loading&&!avatarEditor&&!scriptedDemo
            &&(nativeStatus.active||nativeStatus.pending)&&(!nativeStatus.nativeMenuOpen||idroidFree);
        // Scripted prologue/cinematic gameplay may have no tracked player rig.
        // Preserve native holds and BOTH sticks instead of routing movement
        // through menu navigation while that camera adapter is unavailable.
        const bool sceneFallback=controllerRigEnabled()&&!gameplayContext&&!title&&!loading&&!avatarEditor&&!scriptedDemo&&!nativeStatus.nativeMenuOpen;
        const auto controlContext=nativeControls.selected()?ControlContext::nativeButtons:!gameplayContext?ControlContext::menus:
            liveIdroid?(binocularSelected?ControlContext::binoculars:mode==TravelMode::vehicle?ControlContext::vehicle:mode==TravelMode::horse?ControlContext::horse:ControlContext::gameplay):
            commandsControls.active()?ControlContext::commands:
            rigControls.equipmentPhase()!=0?ControlContext::equipment:
            binocularSelected?ControlContext::binoculars:mode==TravelMode::vehicle?ControlContext::vehicle:
            mode==TravelMode::horse?ControlContext::horse:ControlContext::gameplay;
        // The passenger and the on-foot player share locomotion ownership.
        // Cabin transit masks native walking below while the player is aboard;
        // adding transit to this identity latches a held stick off on exit until
        // it is centered. Preserve that stick across disembark so walking resumes
        // when the native exit action finishes. ACC/menu/loading owners still
        // require release through their distinct context and state bits.
        const bool titleRack=controllerFrame.openingSelector&&!controllerFrame.openingNativeMenu;
        const uint32_t axisOwner=static_cast<uint32_t>(controlContext)
            |(uint32_t(idroidFocus)<<4)|(uint32_t(idroidRouting)<<5)
            |(uint32_t(cabinPlay)<<6)|(uint32_t(scriptedDemo)<<7)|(uint32_t(loading)<<8)
            |(uint32_t(rocketFlightOwned)<<9)|(uint32_t(titleRack)<<10);
        auto routedPhysical=axisOwnership.update(physical,axisOwner);
        // The offhand trigger normally opens the picker. Only a fresh press
        // at the waiting action can borrow it. Keep ownership until release
        // even if the action leaves the hand or a skin is interrupted.
        const int reloadMode=static_cast<int>(controls.setting("settings.manual_reload"));
        const bool leftTriggerDown=physical.buttons[9]>(cycleTriggerDown?.10f:.22f);
        if(!leftTriggerDown)cycleTrigger=false;
        if(leftTriggerDown&&!cycleTriggerDown&&reloadMode&&readyHeld&&mode==TravelMode::onFoot
           &&controlContext==ControlContext::gameplay&&pouchSkin&&pouchSkin->reloadRig
           &&contactTime-pouchSkin->sampleTime<=150&&pouchSkin->renderedPalmTracked[0]
           &&controllerFrame.hands[0].gripTracked&&!liveIdroid&&!binocularSelected&&!nativeGamepadActive()
           &&!cabinStudio.ownsHand(0)&&canCycleAt(*pouchSkin->reloadRig,manualReload.state(),pouchSkin->renderedPalms[0]))
            cycleTrigger=true;
        cycleTriggerDown=leftTriggerDown;
        if(cycleTrigger)routedPhysical.buttons[9]=0;
        if(priorIdroidRouting&&!idroidRouting){
            // Native closing precedes both Terminal Stop and the menu flag.
            // A held Back/focus chord must not become generic menu
            // B/LB and reach the now-live player as Reload/equipment input.
            uint32_t closingInputs{};
            for(unsigned n=0;n<physical.buttons.size();++n)
                if(physical.buttons[n]>.09f)closingInputs|=1u<<n;
            const bool carriedWeapon=lastMappedWeaponReady&&readyHeld;
            controls.requireRelease(closingInputs,carriedWeapon);
            handheldActions.requireRelease(closingInputs,carriedWeapon);
        }
        priorIdroidRouting=idroidRouting;
        controls.update(routedPhysical,controlContext,now,titleRack);
        if(idroidPhysicalCoexist&&handheldActions.active("gameplay.reload")&&handUse==IdroidHandUse::reload
                &&!borrowedReloadSent)
            borrowedReloadPending=true;
        if(idroidBorrow.player&&idroidBorrow.stopped&&!liveIdroid&&borrowedReloadPending){
            borrowedReloadPending=false;borrowedReloadSent=true;
            borrowedReloadPulseUntil=now+120;idroidHandUse.reloadRequested(now);
            log("VR reload gesture delivered after native terminal stow");
        }
        if(!borrowedIdroid&&handUse!=IdroidHandUse::reload){
            borrowedReloadPending=borrowedReloadSent=false;borrowedReloadPulseUntil=0;
        }
        const auto nativeInput=nativeControls.update(controls,physical,manualScreenSelected);
        if(nativeInput.changed){
            controls.suspend();rigControls.suspend();commandsControls.suspend();opticsControls.reset();opticGate.reset();snapControls.reset();
            log(nativeInput.selected?"Native buttons ON: all XInput controls; release inputs before use":"Native buttons OFF: normal VR bindings; release inputs before use");
        }
        const auto activeControl=[&](std::string_view name){
            if(idroidPhysicalCoexist&&!requestedIdroidFocus&&(name=="gameplay.reload"||name=="gameplay.equip_binoculars"))
                return handheldActions.active(name);
            return controls.active(name);
        };
        const bool idroidTap=activeControl("system.idroid");
        const bool titleMenuToggle=controllerFrame.openingSelector&&!editorInputOwned&&!nativeInput.exclusive;
        // Help can suspend the camera's iDroid presentation while the native
        // terminal is still open. Stow ownership follows the terminal, not
        // liveIdroid's camera/presentation flags.
        const bool terminalOpenForStow=nativeIdroidOpen();
        const bool noticeOwnsMenu=menuOverlay&&(cabinControlsReady||terminalOpenForStow||borrowedIdroid);
        const bool cabinStowTap=cabinControlsReady&&terminalOpenForStow&&!uiOnlyIdroid&&!nativeInput.exclusive;
        const bool fieldIdroidOpen=controllerFrame.handheldMenus&&handheldMenuRoutingAvailable()
            &&gameplayContext&&!cabinPlay&&!nativeStatus.nativeMenuOpen
            &&rigControls.equipmentPhase()==0&&!commandsControls.active()&&!nativeInput.exclusive
            &&!nativeGamepadActive()&&!menuOverlay&&idroidPopup.active==false&&idroidTutorial&&*idroidTutorial==0;
        const bool vrMenuOwner=noticeOwnsMenu||titleMenuToggle||uiOnlyIdroid||borrowedIdroid||fieldIdroidOpen
            ||(cabinStowTap&&nativePauseMenuOpen());
        const auto menuPress=idroidMenuPress.update(idroidTap,vrMenuOwner,
            cabinControlsReady?std::optional<bool>{terminalOpenForStow}:std::nullopt);
        const bool switchingTitlePanel=titleMenuToggle&&(menuPress.began||openingFrame.showNativeChoice);
        if(switchingTitlePanel)titleNativeMenu=openingFrame.showNativeChoice||!titleNativeMenu;
        if(titleCabin&&(switchingTitlePanel||nativeInput.exclusive)){
            controllerFrame.openingNativeMenu=titleNativeMenu||nativeInput.exclusive;
            openingSelector.cancelRoute();
            openingFrame.pulse=OpeningPulse::none;
        }
        const bool fieldContext=loadout&&priorFocused&&gameplayContext&&stereoTracked
            &&mode==TravelMode::onFoot&&!nativeStatus.suspended&&!nativeStatus.nativeMenuOpen&&!liveIdroid
            &&!nativeInput.exclusive&&!cabinPlay&&!cabinTransit&&!editorInputOwned&&!rocketFlightOwned;
        controllerFrame.fieldIdroidAvailable=fieldIdroidOpen;
        controllerFrame.fieldGear=fieldContext&&(bodyDraw.enabled()||bodyDraw.teaching());
        controllerFrame.manualReload=fieldContext&&reloadMode&&!bodyDraw.teaching()&&readyHeld&&!binocularSelected;
        if(loadout){
            controllerFrame.fieldWeapons=loadout->weapons;controllerFrame.fieldPockets=loadout->pockets;
            controllerFrame.fieldRounds=loadout->rounds;
            controllerFrame.launcherRounds=loadout->launcherRounds;
        }
        if(gearOwner!=nativeStatus.sourcePlayerOwner||gearActivation!=nativeStatus.activation
           ||gearEpoch!=referenceEpoch||gearPresentation!=presentationEpoch){
            pocketContact={};pocketHeld=false;pouchDraw={};
            receiverContact={};binocularContact={};idroidContact={};receiverGrip=false;receiverPull.reset();
            bodyDraw.reset();cancelBodyDraw();manualReload.reset();reloadHandoff.reset();chambers={};
            handThrow={};handRelease.reset();throwableContact.reset();wristKit.close();
            if(bodyBinocularHeld){bodyBinocularHeld=false;binocularSelected=false;}
            gearOwner=nativeStatus.sourcePlayerOwner;gearActivation=nativeStatus.activation;gearEpoch=referenceEpoch;
            gearPresentation=presentationEpoch;
        }
        const bool gearRig=controllerFrame.fieldGear&&pouchSkin&&pouchSkin->drawReference
            &&contactTime-pouchSkin->sampleTime<=150;
        const bool gearBindings=controlContext==ControlContext::gameplay&&!idroidTap
            &&!activeControl("system.pause")&&!activeControl("system.recenter")&&!activeControl("system.toggle_vr")
            &&!controls.bindingChordHeld("gameplay.equip_binoculars",physical)
            &&!controls.bindingChordHeld("gameplay.reload",physical)
            &&!activeControl("gameplay.switch_weapon")&&!activeControl("equipment.open")
            &&!bodyDraw.teaching()&&!controllerFrame.cameraWorldFrozen&&controllerFrame.studio
            &&!controllerFrame.studio->freezeRequested;
        const bool gearInput=gearRig&&gearBindings;
        const bool pocketGrip=controls.heldModifier("gameplay.support_grip",physical);
        const auto* reloadRig=controllerFrame.manualReload&&gearBindings&&pouchSkin&&pouchSkin->reloadRig
            &&pouchSkin->renderedPalmTracked[0]&&controllerFrame.hands[0].gripTracked
            &&!(controllerFrame.studio->inputMask&1)&&!idroidContact.holding()&&!pouchDraw[0].holding()&&!pocketHeld
            &&!activeControl("gameplay.reload")?&*pouchSkin->reloadRig:nullptr;
        // The native weapon can be busy with its automatic reload while the
        // player is still reaching for the spare. Keep the obligation on this
        // assembly across a stow, never on a different slot or on the menu.
        if(!reloadMode||nativeGamepadActive()||nativeInput.exclusive)chambers={};
        const auto resource=fieldContext&&pouchSkin&&pouchSkin->weaponRig.resourceAccepted
            &&contactTime-pouchSkin->sampleTime<=150?pouchSkin->weaponRig.resourceHandle:0u;
        const auto equipment=(resource>>5)&0x7ffu;
        const auto assembly=nativeCustomWeaponAssembly(equipment);
        auto* chamber=assembly&&loadout->weapons[*assembly%3]==equipment?&chambers[*assembly%3]:nullptr;
        const bool launcher=pouchSkin&&pouchSkin->reloadRig&&pouchSkin->reloadRig->id.barrel;
        const int rounds=chamber?(launcher?loadout->launcherRounds:loadout->rounds)[*assembly%3]:-1;
        const bool firing=controls.value("gameplay.fire_or_cqc")>.1f;
        if(chamber&&activeControl("gameplay.reload"))chamber->reset();
        const bool lastShot=chamber&&reloadRig&&reloadRig->id.resource==resource
            &&chamber->observe(*reloadRig,rounds,firing,contactTime);
        const bool dry=chamber&&chamber->pending(resource)&&rounds>=0;
        const auto reload=manualReload.update({reloadRig,reloadRig?pouchSkin->renderedPalms[0]:Pose{},
            contactTime,reloadRig?pouchSkin->sampleTime:0,rounds,reloadMode,pocketGrip||cycleTrigger,firing,dry});
        if(chamber&&reload.chambered)chamber->reset();
        controllerFrame.reload=reload.state;
        if(reload.park)parkAmmoPouch(reload.state.pouchPosition);
        const bool reloadOwnsHand=reload.usesHand()||cycleTrigger;
        const auto& accessoryRig=pouchSkin;
        const bool accessoryAvailable=controllerFrame.fieldGear&&gearBindings&&accessoryRig;
        const auto accessoryContact=[&](DeviceHolster& contact,size_t side,std::optional<Pose> mount,Vec3 socket,bool grip){
            const bool available=accessoryAvailable&&(gearRig||contact.holding())&&mount&&controllerFrame.hands[side].gripTracked
                &&accessoryRig->renderedPalmTracked[side]&&!(controllerFrame.studio->inputMask&(1u<<side));
            return contact.update(gearOwner,available?mount:std::nullopt,socket,
                available?accessoryRig->renderedPalms[side]:Pose{},grip,now);
        };
        const auto handset=accessoryContact(idroidContact,0,accessoryAvailable&&fieldIdroidOpen&&!reloadOwnsHand&&!pocketHeld&&!nearCompartment[0]&&!pouchDraw[0].holding()?accessoryRig->idroidMount:std::nullopt,
                                            {},activeControl("gameplay.support_grip"));
        if(handset.equip)requestHandheldIdroidOpen(nativeStatus.activation);
        const bool opticWasGripped=binocularContact.holding();
        const auto chestOptic=accessoryContact(binocularContact,1,accessoryAvailable&&!binocularSelected&&!nearCompartment[1]&&!atFirearmMount&&!pouchDraw[1].holding()?accessoryRig->binocularMount:std::nullopt,
            binocularPrimarySocket,activeControl("gameplay.ready_weapon"));
        if(!opticWasGripped&&chestOptic.ownsHand)log("Field binocular acquired at its chest socket");
        if(chestOptic.equip)log("Field binocular pull reached its native handoff");
        controllerFrame.palmFromFieldDevice={handset.palmFromDevice,chestOptic.palmFromDevice};
        const bool pocketAvailable=gearInput&&!reloadOwnsHand&&pouchSkin->itemPocket&&pouchSkin->renderedPalmTracked[0]
            &&controllerFrame.hands[0].gripTracked&&!(controllerFrame.studio->inputMask&1)
            &&!handset.ownsHand&&!readyHeld&&!binocularSelected&&!nearDevice[0]&&!nearCompartment[0]&&!pouchDraw[0].holding();
        const auto pocketDelta=pocketAvailable?pouchSkin->renderedPalms[0].position-pouchSkin->itemPocket->position:Vec3{};
        const auto pocketDistance=dot(pocketDelta,pocketDelta);
        const auto pocket=pocketContact.update(gearOwner,pocketAvailable,pocketDistance<.09f*.09f,
            pocketDistance<.16f*.16f,pocketGrip,now);
        if(pocket.grab&&activeControl("gameplay.support_grip"))pocketHeld=true;
        if(!controllerFrame.fieldGear||!controllerFrame.hands[0].gripTracked||!pocketGrip||idroidTap
           ||(controlContext!=ControlContext::equipment&&controlContext!=ControlContext::gameplay))pocketHeld=false;
        const auto beginHelpStow=[&](){
            cabinHelpOwner=nativeIdroidInformationalHelpOwner();
            cabinStowUntil=cabinHelpOwner?now+3000:0;
            cabinHelpConfirmUntil=cabinHelpOwner?now+180:0;
        };
        if(menuPress.began&&!noticeOwnsMenu){
            std::ostringstream diagnostic;
            diagnostic<<"VR iDroid Menu tap activation="<<nativeStatus.activation
                <<" field_open="<<fieldIdroidOpen<<" live="<<liveIdroid
                <<" ui_only="<<uiOnlyIdroid<<" borrowed="<<borrowedIdroid
                <<" gameplay="<<gameplayContext<<" native_menu="<<nativeStatus.nativeMenuOpen
                <<" equipment="<<rigControls.equipmentPhase()<<" commands="<<commandsControls.active()
                <<" exclusive="<<nativeInput.exclusive<<" gamepad="<<nativeGamepadActive()
                <<" routing="<<handheldMenuRoutingAvailable()<<" tutorial=";
            diagnostic<<(idroidTutorial?std::to_string(*idroidTutorial):"unknown");
            log(diagnostic.str());
            if(borrowedIdroid){
                cancelHandheldIdroidBorrow();borrowedReloadPending=false;borrowedReloadPulseUntil=0;
                requestHandheldIdroidOpen(0);
                if(terminalOpenForStow)requestNativeIdroidClose(true);
            }else if(cabinStowTap||(terminalOpenForStow&&uiOnlyIdroid&&nativePauseMenuOpen())){
                beginHelpStow();
                // START below owns ordinary seated-player stow. Requesting
                // terminal Close here first invalidates menu input readiness
                // before that player can consume START, stranding SUBJECT.
            }else if(terminalOpenForStow&&uiOnlyIdroid)requestNativeIdroidClose(true);
            else if(fieldIdroidOpen)requestHandheldIdroidOpen(nativeStatus.activation);
        }
        if(idroidBackRecovery.update(terminalOpenForStow,activeControl("menus.back"),!nativeInput.exclusive&&!noticeOwnsMenu,now)){
            if(uiOnlyIdroid&&nativeIdroidInformationalHelpOwner())beginHelpStow();
            else requestNativeIdroidClose(true);
        }
        // The same captured Help owner can belong to a field UI-only handset.
        // Wait for its native acknowledgement before submitting terminal Close;
        // a one-shot request sent while paused would be consumed and discarded.
        if((!cabinControlsReady&&!uiOnlyIdroid)||nativeInput.exclusive||noticeOwnsMenu||now>=cabinStowUntil||!terminalOpenForStow){
            cabinStowUntil=cabinHelpConfirmUntil=0;cabinHelpOwner=0;
        }
        const bool cabinHelpConfirm=cabinStowUntil&&now<cabinHelpConfirmUntil&&cabinHelpOwner
            &&nativeIdroidInformationalHelpOwner()==cabinHelpOwner;
        if(cabinStowUntil&&terminalOpenForStow&&!nativePauseMenuOpen())requestNativeIdroidClose(true);
        else if(!terminalOpenForStow||nativeInput.exclusive)requestNativeIdroidClose(false);
        const bool manualToggle=headCamera().available()&&activeControl("system.toggle_vr");
        if(manualToggle||nativeStatus.active||nativeStatus.pending||nativeStatus.awaitingPlayer)automaticEntryDone=true;
        if(loading&&(nativeStatus.active||nativeStatus.pending||nativeStatus.awaitingPlayer)){
            // Native loading tips include the actionable Start Mission prompt.
            // Publish its live pixels while preserving the requested VR mode.
            headCamera().awaitScene(loading);
            nativeStatus=headCamera().status();
        }
        if(!automaticEntryDone&&!manualScreenSelected&&!startupScreen&&!loading&&stereoTracked&&(detectedMode!=TravelMode::unknown||title||avatarEditor||scriptedDemo)
           &&nativeStatus.enabled&&headCamera().available()&&!nativeStatus.nativeMenuOpen){
            automaticEntryDone=true;headCamera().toggle();nativeStatus=headCamera().status();
            log(title?"Tracked VR entered for the native Title menu":"Tracked VR entered automatically on the first playable character");
        }
        const bool rigInput=trackedControls&&(cabinControlsReady||detectedMode!=TravelMode::unknown)&&!title&&!loading&&!avatarEditor&&!scriptedDemo
            &&(nativeStatus.active||nativeStatus.pending)&&(!nativeStatus.nativeMenuOpen||idroidFree);
        const bool menuPressed=activeControl("system.idroid")||activeControl("system.pause");
        const bool equipmentHeld=!liveIdroid&&mode!=TravelMode::vehicle&&(pocketHeld||
            controls.value("equipment.open")>(rigControls.equipmentPhase()!=0?.25f:.5f));
        // Quest/Virtual Desktop can report the KHR simple-controller profile
        // for a frame while the Touch face buttons are still available through
        // the isolated fallback bindings. Do not let that profile blip clear
        // an already selected optic or strand a held B equip action.
        const bool binocularMode=mode==TravelMode::onFoot||mode==TravelMode::horse;
        // Retain the selected optic while the requested handheld terminal is
        // opening and has not yet published its UI routing acknowledgement.
        // Rendering/input still require their separate current owner below.
        const bool handheldTerminal=liveIdroid&&controllerFrame.handheldMenus&&!nativeGamepadActive();
        const bool binocularAvailable=(rigInput||handheldTerminal)&&!nativeInput.exclusive&&binocularMode
            &&(!liveIdroid||handheldTerminal)&&!manualToggle&&(!menuPressed||fieldIdroidOpen||uiOnlyIdroid)&&!commandsControls.active()
            &&!equipmentHeld&&rigControls.equipmentPhase()==0;
        const bool wasBinocularSelected=binocularSelected;
        const bool letGoOptic=bodyBinocularHeld&&(!readyHeld||!binocularAvailable);
        binocularSelected=updateBinocularSelection(binocularSelected,activeControl("gameplay.equip_binoculars")||chestOptic.equip,
            activeControl("binoculars.stow")||letGoOptic,binocularAvailable);
        if(chestOptic.equip&&binocularSelected)bodyBinocularHeld=true;
        if(!binocularSelected)bodyBinocularHeld=false;
        controllerFrame.binocularSelected=binocularSelected;
        const bool binocularEquipped=binocularSelected&&!wasBinocularSelected;
        if((physical.buttons[1]>.5f)!=priorBButton){
            priorBButton=physical.buttons[1]>.5f;
            std::ostringstream s;s<<"B input="<<priorBButton<<" mode="<<static_cast<int>(controlContext)
                <<" equip_allowed="<<binocularAvailable<<" right_grip_tracked="<<right
                <<" right_aim_tracked="<<controllerFrame.hands[1].aimTracked<<" left_trigger="<<lt
                <<" picker_phase="<<rigControls.equipmentPhase();log(s.str());
        }
        if(binocularSelected!=priorBinocularSelected){
            priorBinocularSelected=binocularSelected;
            if(binocularSelected)log("Physical binoculars equipped by configured input; selection latched independently of tracking");
            else log(std::string("Physical binoculars stowed: ")+(activeControl("binoculars.stow")?"configured stow input":
                equipmentHeld||rigControls.equipmentPhase()?"equipment selection":commandsControls.active()?"Commands":
                menuPressed?"menu input":!binocularMode?"left binocular-capable travel mode":"left gameplay"));
        }
        // Recenter is its own configured action; R3 remains available for zoom.
        // A binocular equip/stow interaction must never also recenter the
        // scene. Stow the optic first when an intentional recenter is needed.
        const bool binocularInteraction=binocularSelected||wasBinocularSelected
            ||activeControl("gameplay.equip_binoculars")||activeControl("binoculars.stow");
        const bool centerChord=activeControl("system.recenter")&&!binocularInteraction;
        const bool headToggle=manualToggle;
        const uint16_t menuBits=static_cast<uint16_t>((menuPress.sendStart?XINPUT_GAMEPAD_START:0)
            |(cabinHelpConfirm?XINPUT_GAMEPAD_A:0)
            |(activeControl("system.pause")?XINPUT_GAMEPAD_BACK:0));
        const bool utilityCenter=centerChord;
        const bool opticSupport=!liveIdroid&&activeControl("binoculars.support_grip");
        const auto binocularRotation=binocularGripRotation(controls.setting("settings.binocular_pitch_degrees"),
            controls.setting("settings.binocular_yaw_degrees"),controls.setting("settings.binocular_roll_degrees"));
        const float binocularMaxEyeDistance=controls.setting("settings.binocular_max_eye_distance_cm")*.01f;
        const bool opticAvailable=(rigInput||idroidPhysicalCoexist)&&binocularMode&&right
            &&binocularSelected&&(!liveIdroid||idroidPhysicalCoexist)
            &&!commandsControls.active()&&!headToggle
            &&(opticGate.active()||!centerChord)&&stereoTracked;
        if(opticAvailable){
            auto& primary=controllerFrame.hands[1];const auto& support=controllerFrame.hands[0];
            if(const auto raw=solveBinocularPose(support.grip,primary.grip,support.aim,primary.aim,
                support.gripTracked,primary.gripTracked,support.aimTracked,primary.aimTracked,opticSupport,binocularSelected,binocularRotation)){
                const auto steady=opticStabilizer.update(head,primary.grip,*raw,true,now,referenceEpoch,binocularMaxEyeDistance);
                primary.aim=compose(compose(steady,inverse(primary.grip)),primary.aim);primary.grip=steady;
            }else opticStabilizer.reset();
        }else opticStabilizer.reset();
        const auto optic=opticGate.update(head,views,
            controllerFrame.hands[0].grip,controllerFrame.hands[1].grip,
            controllerFrame.hands[0].aim,controllerFrame.hands[1].aim,
            controllerFrame.hands[0].gripTracked,controllerFrame.hands[1].gripTracked,
            controllerFrame.hands[0].aimTracked,controllerFrame.hands[1].aimTracked,
            opticSupport,binocularSelected,opticAvailable,now,referenceEpoch,binocularRotation,binocularMaxEyeDistance);
        controllerFrame.optic=optic;
        // Bounded fit telemetry makes the eye-relief decision auditable from
        // the same LOCAL poses that drive the gate. It stays in the runtime
        // layer so the core contract tests remain dependency-free.
        static uint64_t fitTraceCalls{};
        if(right&&binocularSelected&&optic.pose.tracked&&(++fitTraceCalls%120u)==0u){
            const auto distance=[](Vec3 a,Vec3 b){const auto d=a-b;return std::sqrt(dot(d,d));};
            const auto facing=[](Pose a,Pose b){return dot(rotate(a.orientation,{0,0,-1}),rotate(b.orientation,{0,0,-1}));};
            std::ostringstream message;
            message<<"Optic fit socket="<<binocularOcularCenter.x<<","<<binocularOcularCenter.y<<","<<binocularOcularCenter.z<<" primary=real-ocular"
                <<" leftEye="<<optic.pose.leftEyepiece.position.x<<","<<optic.pose.leftEyepiece.position.y<<","<<optic.pose.leftEyepiece.position.z
                <<" rightEye="<<optic.pose.rightEyepiece.position.x<<","<<optic.pose.rightEyepiece.position.y<<","<<optic.pose.rightEyepiece.position.z
                <<" view0="<<views[0].pose.position.x<<","<<views[0].pose.position.y<<","<<views[0].pose.position.z
                <<" view1="<<views[1].pose.position.x<<","<<views[1].pose.position.y<<","<<views[1].pose.position.z
                <<" distances="<<distance(optic.pose.leftEyepiece.position,views[0].pose.position)<<","<<distance(optic.pose.rightEyepiece.position,views[1].pose.position)
                <<" facing="<<facing(optic.pose.leftEyepiece,views[0].pose)<<","<<facing(optic.pose.rightEyepiece,views[1].pose)
                <<" aligned="<<optic.aligned<<" active="<<optic.active;
            log(message.str());
        }
        controllerFrame.optic.held=optic.pose.tracked&&opticAvailable;
        if(binocularSelected&&controllerFrame.optic.held!=priorOpticTracked)
            log(controllerFrame.optic.held?"Binocular tracking restored; equipped presentation resumed":"Binocular tracking missing; selection retained");
        priorOpticTracked=controllerFrame.optic.held;
        if(optic.active&&!validateBinocularViews(optic,head,views)){
            opticGate.reset();controllerFrame.optic={};
            log("Physical binocular view rejected: invalid tracking");
        }
        const bool center=centerChord;
        if(optic.opened)log("Physical binocular ocular entered eye relief");
        if(optic.closed)log("Physical binoculars left eye relief; physical optic closed");
        if(priorFocused&&headToggle&&!priorHeadToggle){
            // The same chord works at Title and during gameplay. Scene
            // transitions may rebind the camera, but cannot override this choice.
            manualScreenSelected=nativeStatus.active||nativeStatus.pending||nativeStatus.awaitingPlayer;
            headCamera().toggle();
            if(manualScreenSelected)recenterRequested=true;
            log(manualScreenSelected?"Manual presentation: large quad":"Manual presentation: immersive VR");
        }
        priorHeadToggle=headToggle;
        if(priorFocused&&center&&!priorRecenter){recenterRequested=true;headCamera().recenter();}
        if(priorFocused&&center&&!priorRecenter)log("OpenXR recenter chord accepted");
        GamepadSample pad{};
        const auto terms=nativeTermsMenu();
        const auto fallbackMode=nativeSceneInputMode(nativeStatus.nativeMenuOpen||terms.ready(now),scriptedDemo,interactiveLook,
            sceneFallback,liveIdroid&&controllerFrame.handheldMenus&&!gzInput.enabled);
        const bool cinematicPauseNavigation=!nativeInput.exclusive&&!rigInput
            &&fallbackMode==NativeMenuInput::menu&&nativePauseMenuOpen()&&scriptedDemo&&!interactiveLook
            &&controllerFrame.presentationFocused&&!editorInputOwned&&!nativeGamepadActive()
            &&idroidPopup.active&&!*idroidPopup.active;
        if(!cinematicPauseNavigation){
            cinematicMenuNavigation.update({},false,now);publishCinematicMenuDirection(0,0,now);
        }
        const auto bit=[&](bool enabled,WORD mask){if(enabled)pad.buttons|=mask;};
        const auto mappedButton=[&](std::string_view name,WORD mask){bit(activeControl(name),mask);};
        const auto triggerValue=[&](std::string_view name){return static_cast<uint8_t>(controls.value(name)*255);};
        const bool singleIdroidTab=!nativeInput.exclusive&&!rigInput&&idroidFocus
            &&fallbackMode==NativeMenuInput::liveIdroid&&handheldMenuInputReady();
        if(!singleIdroidTab)idroidTabInput.update({},false,now);
        auto move=controls.axis("axes.move",routedPhysical);
        auto navigation=controls.axis("axes.equipment",routedPhysical);
        if(nativeInput.exclusive){
            pad=nativeInput.gamepad;move={};navigation={};
        }else if(!rigInput){
            pad=nativeMenuGamepad(controls,routedPhysical,fallbackMode);
            if(cinematicPauseNavigation)publishCinematicMenuDirection(nativeStatus.activation,
                cinematicMenuNavigation.update(pad,true,now),now);
            if(focusedWeapon)idroidTriggerReleaseRequired=true;
            else if(!controls.bindingChordHeld("menus.left_trigger",physical)
                &&!controls.bindingChordHeld("menus.right_trigger",physical)
                &&physical.buttons[9]<=.09f&&physical.buttons[10]<=.09f)idroidTriggerReleaseRequired=false;
            if(idroidTriggerReleaseRequired&&idroidRouting)pad.leftTrigger=pad.rightTrigger=0;
            if(focusedWeapon){
                // The held right hand belongs to its already-ready firearm,
                // never also to Next Tab. UI trigger queries are gated at
                // their own native consumer; face buttons and sticks remain UI.
                pad.buttons&=~uint16_t{0x200};
                // The independent focus/right-stick chord can still
                // select Next without borrowing the gun's held ready input.
                if(controls.active("idroid.next_tab")
                    &&!(controls.activeInputMask("idroid.next_tab")
                        &controls.heldInputMask("gameplay.ready_weapon",physical)))pad.buttons|=0x200;
                pad.leftTrigger=255;
                pad.rightTrigger=static_cast<uint8_t>(handheldActions.value("gameplay.fire_or_cqc")*255);
                controllerFrame.weaponReady=true;
            }
            if(singleIdroidTab)pad=idroidTabInput.update(pad,true,now);
            move={float(pad.leftX)/32767.f,float(pad.leftY)/32767.f};
            navigation={float(pad.rightX)/32767.f,float(pad.rightY)/32767.f};
        }else if(mode==TravelMode::vehicle){
            mappedButton("vehicle.native_a",XINPUT_GAMEPAD_A);mappedButton("vehicle.native_b",XINPUT_GAMEPAD_B);
            mappedButton("vehicle.weapon_or_call",XINPUT_GAMEPAD_X);mappedButton("vehicle.interact",XINPUT_GAMEPAD_Y);
            mappedButton("vehicle.left_click",XINPUT_GAMEPAD_LEFT_THUMB);mappedButton("vehicle.right_click",XINPUT_GAMEPAD_RIGHT_THUMB);
            pad.leftTrigger=triggerValue("vehicle.brake_reverse");pad.rightTrigger=triggerValue("vehicle.accelerate");
            move=controls.axis("axes.vehicle_steering",routedPhysical);
        }else{
            mappedButton("gameplay.native_a",XINPUT_GAMEPAD_A);
            bit((borrowedIdroid||handUse==IdroidHandUse::reload)?now<borrowedReloadPulseUntil:
                activeControl("gameplay.reload"),XINPUT_GAMEPAD_B);
            mappedButton("gameplay.native_x",XINPUT_GAMEPAD_X);mappedButton("gameplay.interact",XINPUT_GAMEPAD_Y);
            mappedButton("gameplay.native_left_shoulder",XINPUT_GAMEPAD_LEFT_SHOULDER);
            mappedButton("gameplay.native_right_shoulder",XINPUT_GAMEPAD_RIGHT_SHOULDER);
            mappedButton("gameplay.native_right_click",XINPUT_GAMEPAD_RIGHT_THUMB);
            mappedButton("gameplay.native_dpad_up",XINPUT_GAMEPAD_DPAD_UP);mappedButton("gameplay.native_dpad_down",XINPUT_GAMEPAD_DPAD_DOWN);
            mappedButton("gameplay.native_dpad_left",XINPUT_GAMEPAD_DPAD_LEFT);mappedButton("gameplay.native_dpad_right",XINPUT_GAMEPAD_DPAD_RIGHT);
            mappedButton("horse.stance",XINPUT_GAMEPAD_A);mappedButton("horse.reload",XINPUT_GAMEPAD_B);
            mappedButton("horse.gallop",XINPUT_GAMEPAD_X);mappedButton("horse.interact",XINPUT_GAMEPAD_Y);
            mappedButton("horse.left_click",XINPUT_GAMEPAD_LEFT_THUMB);mappedButton("horse.right_click",XINPUT_GAMEPAD_RIGHT_THUMB);
            // The terminal retains the equipment-opening owner. A remapped
            // support/reload chord must not also unfold the wrist picker and
            // cancel right-hand weapon readiness.
            pad.leftTrigger=liveIdroid?0:pocketHeld?255:triggerValue("equipment.open");
            pad.rightTrigger=(!liveIdroid||idroidFree)&&right&&controllerFrame.hands[1].aimTracked?triggerValue("gameplay.fire_or_cqc"):0;
        }
        if(rigInput&&controlContext==ControlContext::equipment){
            mappedButton("equipment.back",XINPUT_GAMEPAD_B);mappedButton("equipment.use",XINPUT_GAMEPAD_A);
            if(rigControls.equipmentPhase()==1){
                navigation={activeControl("equipment.support")?1.f:activeControl("equipment.items")?-1.f:0.f,
                    activeControl("equipment.primary")?1.f:activeControl("equipment.secondary")?-1.f:0.f};
            }
        }
        pad.buttons|=menuBits;
        if(!nativeInput.exclusive&&rigInput){
            if(controllerRigEnabled()&&mode==TravelMode::onFoot&&controllerFrame.playerPosture==PlayerPosture::crouched
               &&!controllerFrame.nativeGamepad&&!nativeStatus.nativeMenuOpen&&!cabinPlay&&!cabinTransit&&!scriptedDemo)
                move=crouchedMoveAxis(move);
            pad.leftX=static_cast<int16_t>(move[0]*32767);pad.leftY=static_cast<int16_t>(move[1]*32767);
            pad.rightX=static_cast<int16_t>(navigation[0]*32767);pad.rightY=static_cast<int16_t>(navigation[1]*32767);
        }
        // Genuine movies suppress locomotion/combat. Authored look lessons
        // retain their required right stick, and Pause retains menu navigation.
        // Apply this to native-button mode too, without suppressing a menu just
        // because its underlying cutscene is still active.
        if(scriptedDemo){
            constrainCinematicInput(pad,fallbackMode);
            const auto lesson=nativeDemoSnapshot();
            const bool headLesson=fallbackMode==NativeMenuInput::cinematicLook&&interactiveLook
                &&lesson.lookLessonKey&&lesson.publishedAtMs&&now>=lesson.publishedAtMs&&now-lesson.publishedAtMs<=250
                &&nativeStatus.active&&stereoTracked&&!editorInputOwned&&!nativeStatus.nativeMenuOpen
                &&!nativeInput.exclusive&&!nativeGamepadActive()&&!manualScreenSelected&&!center&&!headToggle&&!utilityCenter;
            const auto look=hospitalHeadLook.update(head.orientation,headLesson,now,referenceEpoch,lesson.lookLessonKey);
            controllerFrame.headLookLessonKey=headLesson?lesson.lookLessonKey:0;
            if(headLesson){
                if(std::abs(look[0])>std::abs(float(pad.rightX)/32767.f))pad.rightX=static_cast<int16_t>(look[0]*32767.f);
                if(std::abs(look[1])>std::abs(float(pad.rightY)/32767.f))pad.rightY=static_cast<int16_t>(look[1]*32767.f);
            }
            move={float(pad.leftX)/32767.f,float(pad.leftY)/32767.f};
            navigation={float(pad.rightX)/32767.f,float(pad.rightY)/32767.f};
        }else hospitalHeadLook.reset();
        if(utilityCenter||headToggle)pad={};
        const auto weaponTracking=weaponTrackingContinuity.update(
            rigInput&&mode==TravelMode::onFoot&&!nativeInput.exclusive&&!liveIdroid
                &&!binocularSelected&&!commandsControls.active()&&!equipmentHeld
                &&rigControls.equipmentPhase()==0&&!center&&!headToggle&&!utilityCenter,
            activeControl("gameplay.ready_weapon"),right&&controllerFrame.hands[1].aimTracked,
            lastMappedWeaponReady,triggerValue("gameplay.fire_or_cqc")>24,
            nativeStatus.activation,referenceEpoch);
        if(mode==TravelMode::onFoot&&!nativeInput.exclusive&&!weaponTracking.allowAttack)
            pad.rightTrigger=0;
        bool stickNavigation=false;
        bool locomotionAvailable=false;
        // The handheld optic owns zoom and trigger input. Native waypoint
        // placement consumes its aim on the game's marker-update job.
        if(nativeInput.exclusive){
            rigControls.suspend();commandsControls.suspend();opticsControls.reset();opticGate.reset();
            controllerFrame.weaponReady=rigInput&&mode!=TravelMode::vehicle&&pad.leftTrigger>127;
            controllerFrame.vehicleControls=rigInput&&mode==TravelMode::vehicle;
            controllerFrame.nativeActionControls=rigInput&&mode==TravelMode::nativeAction;
            controllerFrame.commandControls=rigInput&&(pad.buttons&XINPUT_GAMEPAD_LEFT_SHOULDER);
            controllerFrame.equipmentCategory=(pad.buttons&1)?1:(pad.buttons&2)?2:(pad.buttons&8)?3:(pad.buttons&4)?4:0;
            controllerFrame.equipmentOpen=controllerFrame.equipmentCategory!=0;
            controllerFrame.allowMotionMelee=controllerFrame.allowAnimalTouch=false;
            stickNavigation=true;
        }else if(rigInput){
            GamepadSample opticPad{menuBits,0,0,pad.leftX,pad.leftY};
            if(activeControl("binoculars.zoom"))opticPad.buttons|=XINPUT_GAMEPAD_RIGHT_THUMB;
            if(activeControl("binoculars.mark"))opticPad.buttons|=XINPUT_GAMEPAD_X;
            if(activeControl("binoculars.clear_mark"))opticPad.rightY=-32767;
            const auto optical=opticsControls.update(binocularSelected?opticPad:pad,binocularMode&&!commandsControls.active()&&!center&&!headToggle,
                binocularSelected,controllerFrame.optic.active);
            if(optical.markRequested&&controllerFrame.optic.pose.ray.tracked)++opticMarkSequence;
            if(optical.clearRequested&&controllerFrame.optic.pose.ray.tracked)++opticClearSequence;
            controllerFrame.opticMarkSequence=opticMarkSequence;
            controllerFrame.opticClearSequence=opticClearSequence;
            const bool intelPressed=binocularSelected&&controllerFrame.optic.active
                &&controllerFrame.optic.pose.ray.tracked&&activeControl("binoculars.intel");
            if(intelPressed&&!opticIntelPressed)++opticIntelSequence;
            opticIntelPressed=intelPressed;
            controllerFrame.opticIntelSequence=opticIntelSequence;
            const auto wasCommands=commandsControls.active();
            GamepadSample commandPad{menuBits,triggerValue(mode==TravelMode::horse?"commands.mounted_keep_open":"commands.keep_open"),
                static_cast<uint8_t>(activeControl("commands.confirm")?255:0),pad.leftX,pad.leftY};
            if(activeControl("commands.open")||activeControl("commands.mounted_open"))commandPad.buttons|=XINPUT_GAMEPAD_X;
            if(activeControl("commands.back"))commandPad.buttons|=XINPUT_GAMEPAD_B;
            const auto commandAxis=controls.axis("axes.commands",routedPhysical);
            commandPad.rightX=static_cast<int16_t>(commandAxis[0]*32767);commandPad.rightY=static_cast<int16_t>(commandAxis[1]*32767);
            const bool carryCombat=mode==TravelMode::onFoot&&right&&controllerFrame.hands[1].aimTracked
                &&!activeControl("gameplay.dive")&&!activeControl("gameplay.stance")&&!activeControl("gameplay.pickup_carry");
            const auto commands=commandsControls.update(commandPad,(mode==TravelMode::onFoot||mode==TravelMode::horse)
                &&!liveIdroid&&!optical.exclusive&&!center&&!headToggle,now,nativeCommandsDrawTime(),
                carryCombat?triggerValue("gameplay.ready_weapon"):0,carryCombat?triggerValue("gameplay.fire_or_cqc"):0);
            if(wasCommands!=commands.active)log("Wrist Commands open="+std::to_string(commands.active));
            controllerFrame.commandControls=commands.active;
            // One hand gets the full lens resolution and 2x/4x power. The
            // other hand is optional physical support, never a zoom unlock.
            const float effectiveMagnification=optical.magnification;
            controllerFrame.magnification=effectiveMagnification;
            if(reportedMagnification!=effectiveMagnification){
                reportedMagnification=effectiveMagnification;log("Stereo magnification="+std::to_string(effectiveMagnification));
            }
            const auto beforePhase=rigControls.equipmentPhase();
            RigInputSample mapped{};
            if(optical.exclusive||commands.exclusive){
                rigControls.reset();mapped.gamepad=optical.exclusive?optical.gamepad:commands.gamepad;
                mapped.weaponReady=!optical.exclusive&&commands.weaponReady;
                // A trigger pressed inside Commands must not become a shot on
                // close. Only an uninterrupted pre-existing CQC hold survives.
                if(commands.exclusive&&!commands.gamepad.rightTrigger)rigControls.requireAttackRelease();
            }else{
                if(handUseAcquired||(handheldGameplayResumed&&uiOnlyIdroid&&readyHeld))rigControls.resumeHandheldHandUse();
                mapped=rigControls.update(pad,activeControl("vehicle.wheel_grip")&&!center&&!headToggle,
                    mode==TravelMode::vehicle?(activeControl("vehicle.right_wheel_grip")||activeControl("vehicle.ready_weapon")):
                        (!liveIdroid||idroidFree)&&((right&&controllerFrame.hands[1].aimTracked)||weaponTracking.retainReady)
                        &&(activeControl("gameplay.ready_weapon")
                            ||(((uiOnlyIdroid&&idroidFree)||borrowedIdroid)&&readyHeld)),mode,
                    now,nativeEquipmentPickerDrawTime(),controllerThrowReady(),
                    activeControl("vehicle.right_wheel_grip"),activeControl("vehicle.ready_weapon"),
                    activeControl("vehicle.equipment_open"));
            }
            if(beforePhase!=rigControls.equipmentPhase())log("Wrist picker phase="+std::to_string(rigControls.equipmentPhase())
                +" category="+std::to_string(rigControls.equipmentCategory()));
            pad=mapped.gamepad;controllerFrame.weaponReady=mapped.weaponReady;
            controllerFrame.supportGrip=activeControl("gameplay.support_grip");
            controllerFrame.vehicleControls=mode==TravelMode::vehicle;
            controllerFrame.nativeActionControls=mode==TravelMode::nativeAction;
            controllerFrame.wheelGrip=activeControl("vehicle.wheel_grip")&&!center&&!headToggle
                &&rigControls.equipmentPhase()==0;
            controllerFrame.rightWheelGrip=mapped.rightWheelGrip&&!center&&!headToggle;
            controllerFrame.vehicleWeaponIntent=mapped.vehicleWeaponIntent&&!center&&!headToggle;
            controllerFrame.allowMotionMelee=!liveIdroid&&controls.setting("settings.motion_melee")!=0;
            controllerFrame.allowAnimalTouch=!liveIdroid&&controls.setting("settings.animal_touch")!=0;
            controllerFrame.equipmentOpen=rigControls.equipmentPhase()!=0;
            controllerFrame.equipmentCategory=rigControls.equipmentPhase()>=2?rigControls.equipmentCategory()+1:0;
            stickNavigation=rigControls.equipmentPhase()!=0||commands.exclusive
                ||(pad.buttons&(XINPUT_GAMEPAD_START|XINPUT_GAMEPAD_BACK));
            // Right-stick browsing owns turning, but it must not steal the
            // left-stick movement already carried by equipment/Commands.
            const bool nativeMenuButton=pad.buttons&(XINPUT_GAMEPAD_START|XINPUT_GAMEPAD_BACK);
            // Stationary on-foot actions retain native A/B/L3 meanings too.
            // Dropping stance here strands the hospital player in STAND when
            // NORMAL_ACTION clears; RigInput already preserves these buttons.
            locomotionAvailable=(mode==TravelMode::onFoot||mode==TravelMode::nativeAction)&&!nativeMenuButton
                &&!center&&!headToggle&&!utilityCenter;
            // Native on-foot movement already consumes the published camera
            // basis. Rotating this stick again doubles physical/snap heading.
        }else if(nativeStatus.nativeMenuOpen||nativeStatus.awaitingPlayer){
            rigControls.suspend();commandsControls.suspend();
            if(idroidPhysicalCoexist&&binocularSelected)controllerFrame.magnification=reportedMagnification;
            else {opticsControls.reset();opticGate.reset();}
        }
        else {rigControls.reset();opticsControls.reset();opticGate.reset();commandsControls.suspend();}
        requestNativeEquipmentPreview(controllerFrame.equipmentOpen&&!controllerFrame.equipmentCategory
            &&rigInput&&!nativeInput.exclusive&&!nativeStatus.nativeMenuOpen);
        const bool glovePickup=field::pickupPressed(nativeStatus.sourcePlayerOwner,nativeStatus.activation,
            referenceEpoch,now,locomotionAvailable&&mode==TravelMode::onFoot&&!nativeInput.exclusive
            &&controlContext==ControlContext::gameplay&&!controllerFrame.equipmentOpen&&!controllerFrame.weaponReady
            &&!controllerFrame.commandControls&&!liveIdroid&&controllerFrame.hands[0].gripTracked
            &&controllerFrame.hands[0].squeeze>.25f);
        if(locomotionAvailable){
            const bool loweringAction=activeControl("gameplay.dive")||activeControl("binoculars.dive")
                ||activeControl("gameplay.stance")||activeControl("binoculars.stance")||activeControl("gameplay.pickup_carry")||glovePickup;
            if(loweringAction)rigControls.requireAttackRelease();
            applyOnFootActions(pad,controllerFrame.weaponReady,{
                activeControl("gameplay.run")||activeControl("binoculars.run"),
                activeControl("gameplay.stance")||activeControl("binoculars.stance"),
                activeControl("gameplay.dive")||activeControl("binoculars.dive"),
                activeControl("gameplay.pickup_carry")||glovePickup,activeControl("gameplay.switch_weapon")});
        }
        if(rigInput&&mode==TravelMode::onFoot&&!stickNavigation&&!binocularSelected)
            commandsControls.observeGameplay(pad,controllerFrame.weaponReady);
        else if(!rigInput||mode!=TravelMode::onFoot||controllerFrame.equipmentOpen||binocularSelected)
            commandsControls.observeGameplay({},false);
        // A configured press spans several XR frames. Count its rising edge,
        // not every active frame (nine frames at 90 Hz wrapped a 3-power sight).
        // Native R3 is not forwarded: it also changes the desktop camera.
        controllerFrame.weaponZoomSequence=weaponZoomInput.update(activeControl("gameplay.zoom"),
            locomotionAvailable&&controllerFrame.weaponReady);
        // Mounted cameras and turrets still belong to the native gamepad
        // right stick. Clearing it here was correct for the on-foot rig,
        // where the head pose owns view motion, but it dropped vertical
        // turret/camera aim for trucks, armored vehicles, and helicopters.
        const bool mounted=mode==TravelMode::horse||mode==TravelMode::vehicle||mode==TravelMode::nativeAction;
        const bool rocketGuidanceInput=rigInput&&!nativeInput.exclusive&&!nativeStatus.nativeMenuOpen
            &&!stickNavigation&&!editorInputOwned&&!controllerFrame.cameraWorldFrozen
            &&!controllerFrame.studio->freezeRequested&&!center&&!headToggle&&!utilityCenter&&rocketFlightOwned;
        if(rigInput&&!nativeInput.exclusive&&!stickNavigation
           &&!mountedViewOwnsRightStick(mode,rigInput,nativeInput.exclusive,stickNavigation))
            {pad.rightX=0;pad.rightY=0;}
        const bool cabinTurning=!switchingTitlePanel&&!controllerFrame.openingNativeMenu&&(controllerFrame.openingPropsActive||cabinPlay||cabinTransit)&&nativeStatus.active
            &&!controllerFrame.cameraWorldFrozen&&!controllerFrame.studio->freezeRequested
            &&(!nativeStatus.nativeMenuOpen||idroidFree)&&!nativeInput.exclusive&&!stickNavigation&&!center&&!headToggle&&!utilityCenter;
        // Menu navigation owns its stick. Use the effective movement binding
        // only when the cabin owns locomotion, as it already does for turning.
        controllerFrame.cabinMove=cabinTurning?controls.axis("axes.move",routedPhysical):std::array<float,2>{};
        const bool cinematicMoving=scriptedDemo&&!interactiveLook&&controllerFrame.cinematicFreeMove&&nativeStatus.active
            &&!editorInputOwned&&!nativeStatus.nativeMenuOpen&&!nativeInput.exclusive&&!nativeGamepadActive()
            &&!controllerFrame.cameraWorldFrozen&&!center&&!headToggle&&!utilityCenter&&priorFocused;
        controllerFrame.cinematicMove=cinematicMoving?controls.axis("axes.move",routedPhysical):std::array<float,2>{};
        const bool turnAvailable=rigInput&&!rocketGuidanceInput&&!cabinTurning&&!nativeInput.exclusive&&!stickNavigation&&!center&&!headToggle&&!utilityCenter
            &&!controllerFrame.cameraWorldFrozen&&!controllerFrame.studio->freezeRequested;
        const auto turnMode=controls.setting("settings.turn_mode");
        const auto smoothAxis=controls.axis("axes.turn",routedPhysical);
        // Mounted locomotion owns a native vehicle/horse heading. An artificial
        // head-camera-only snap decouples that heading from what the rider sees.
        const bool nativeTurn=turnMode==1||(mounted&&turnMode==0);
        const auto smooth=smoothControls.update(smoothAxis[0],smoothAxis[1],turnAvailable&&nativeTurn);
        // Do not convert a mounted camera/turret stick into the on-foot
        // one-shot smooth-turn pulse. Vehicles need both native axes every
        // frame for continuous view and weapon elevation.
        if(turnAvailable&&nativeTurn&&!mounted)pad.rightX=smooth;
        const float turnAxis=activeControl("turn.right")?1.f:activeControl("turn.left")?-1.f:0.f;
        const auto turn=snapControls.update(turnAxis,0,turnAvailable&&turnMode==0&&!mounted)
            *controls.setting("settings.snap_turn_degrees")/30.f;
        if(!priorFocused)cabinTurn.reset();
        const auto cabinYaw=cabinTurn.update(smoothAxis,static_cast<int>(turnMode),
            controls.setting("settings.snap_turn_degrees"),cabinTurning,now,nativeStatus.activation);
        const auto cinematicYaw=cinematicTurn.update(smoothAxis,static_cast<int>(turnMode),
            controls.setting("settings.snap_turn_degrees"),cinematicMoving,now,nativeStatus.activation);
        if(!nativeStatus.active&&!nativeStatus.pending&&!nativeStatus.awaitingPlayer)snapYaw=0;
        if((loading&&!priorLoading)||(cabinPlay!=priorCabinPlay)||(titleCabin!=priorTitleCabin)||(cabinTransit&&!priorCabinTransit))snapYaw=0;
        priorLoading=loading;priorCabinPlay=cabinPlay;priorTitleCabin=titleCabin;priorCabinTransit=cabinTransit;
        if(mounted&&!cabinTurning)snapYaw=0;
        if(turn){snapYaw=std::remainder(snapYaw+turn,6.283185307f);log("Physical snap turn degrees="+std::to_string(-turn*57.2957795f));}
        if(cabinYaw)snapYaw=std::remainder(snapYaw+cabinYaw,6.283185307f);
        if(cinematicYaw)snapYaw=std::remainder(snapYaw+cinematicYaw,6.283185307f);
        controllerFrame.snapYaw=snapYaw;
        if(rigInput&&!nativeInput.exclusive&&!stickNavigation
           &&!center&&!headToggle&&!utilityCenter)
            controllerFrame.vehicleViewInput={float(pad.rightX)/32767.f,float(pad.rightY)/32767.f};
        // Apply LAST: the generic menu mapping otherwise overwrites the zero
        // axes and moves native focus while the user walks around the cabin.
        // The toggle was decoded from the previous owner's sample. Neither
        // that stick nor a simultaneous tape pulse belongs to the new owner.
        const bool neutralPanel=titlePanelRelease.consume(switchingTitlePanel,
            titleCabin&&titleNativeMenu&&!nativeInput.exclusive,pad);
        pad=switchingTitlePanel||neutralPanel?GamepadSample{}:cabinTitleGamepad(pad,controllerFrame.openingSelector,
            openingFrame.pulse==OpeningPulse::confirm&&!utilityCenter&&!headToggle,controllerFrame.openingNativeMenu);
        const bool sendingTape=!switchingTitlePanel&&!nativeInput.exclusive&&titleRack&&!utilityCenter&&!headToggle;
        continueHandoff.observe(nativeStatus,spatialTitle&&stereoTracked&&!switchingTitlePanel,
            sendingTape&&openingFrame.pulse==OpeningPulse::confirm
                &&openingFrame.selection==static_cast<int>(OpeningTapeAction::continueGame),now);
        if(sendingTape){
            if(openingFrame.pulse==OpeningPulse::confirm&&openingFrame.selection>=0
               &&static_cast<size_t>(openingFrame.selection)<openingTapeLabels.size())
                log("Opening tape sent native title confirmation: "+std::string(openingTapeLabels[openingFrame.selection]));
            if(openingFrame.pulse==OpeningPulse::up)pad.buttons=XINPUT_GAMEPAD_DPAD_UP;
            if(openingFrame.pulse==OpeningPulse::down)pad.buttons=XINPUT_GAMEPAD_DPAD_DOWN;
        }
        if(cabinTransit&&!nativeInput.exclusive&&!nativeStatus.nativeMenuOpen){
            // The passenger walks/turns in the tracked cabin. Keep only the
            // native context exit/menu controls; the same sticks must not
            // drive the scripted passenger camera or an on-foot action.
            pad.buttons&=XINPUT_GAMEPAD_Y|XINPUT_GAMEPAD_START|XINPUT_GAMEPAD_BACK;
            pad.leftX=pad.leftY=pad.rightX=pad.rightY=0;
            pad.leftTrigger=pad.rightTrigger=0;controllerFrame.weaponReady=false;
            controllerFrame.equipmentOpen=controllerFrame.commandControls=false;
            controllerFrame.allowMotionMelee=controllerFrame.allowAnimalTouch=false;
        }
        // GZ's native terminal owns navigation and close. TPP's UI-only
        // routing acknowledgment cannot authorize this different native UI.
        if(!gzInput.enabled&&liveIdroid&&controllerFrame.handheldMenus&&!handheldMenuInputReady())
            pad={};
        const bool vehiclePedalInput=rigInput&&mode==TravelMode::vehicle&&!nativeInput.exclusive
            &&!liveIdroid&&!cabinTransit&&!stickNavigation&&!center&&!headToggle&&!utilityCenter;
        const bool vehicleGunInput=vehiclePedalInput&&right&&controllerFrame.hands[1].aimTracked;
        const bool vehicleGunRequest=vehicleGunInput&&controllerFrame.vehicleWeaponIntent;
        const auto vehicleReloadInputs=controls.activeInputMask("vehicle.reload")|controls.retainedInputMask("vehicle.reload")
            |controls.heldInputMask("vehicle.reload",routedPhysical);
        const bool vehicleFire=controls.value("vehicle.fire")>.09f
            &&!(controls.activeInputMask("vehicle.fire")&vehicleReloadInputs);
        publishVehicleWeaponInput(vehicleGunRequest,vehicleGunRequest&&vehicleFire,
            vehicleGunRequest&&activeControl("vehicle.reload"),now,nativeStatus.activation);
        if(vehicleGunInput){
            const auto weapon=vehicleWeaponState();
            controllerFrame.weaponReady=vehicleGunRequest&&weapon.requested&&weapon.ready
                &&handUseRig&&weapon.player==handUseRig->playerOwner
                &&weapon.activation==nativeStatus.activation&&weapon.time&&now>=weapon.time&&now-weapon.time<=150;
        }
        const auto vehicleConsumed=vehicleGunRequest?vehicleWeaponConsumedInputs(controls,routedPhysical):0u;
        if(vehicleGunRequest)pad=vehicleWeaponGamepad(pad,controls,vehicleConsumed);
        const auto pedalAxis=controls.axisInputMask("axes.vehicle_pedals");
        const auto pedalVertical=(pedalAxis&vehicleConsumed)?0.f:controls.axis("axes.vehicle_pedals",routedPhysical)[1];
        if(vehicleGunRequest&&pedalAxis==controls.axisInputMask("axes.equipment"))pad.rightY=0;
        pad=vehiclePedals.update(pad,pedalVertical,
            vehicleGunRequest,vehiclePedalInput);
        if(vehicleGunInput)controllerFrame.vehicleViewInput={float(pad.rightX)/32767.f,float(pad.rightY)/32767.f};
        // Seated stock aim is not a second binocular flow. The physical VR
        // optic has its own input path; ordinary right grip belongs to props.
        if(cabinPlay&&!nativeStatus.nativeMenuOpen&&!binocularSelected&&!nativeInput.exclusive){
            pad.leftTrigger=pad.rightTrigger=0;controllerFrame.weaponReady=false;
        }
        if(controllerFrame.studio&&controllerFrame.studio->inputMask&&!nativeInput.exclusive){
            const auto mask=controllerFrame.studio->inputMask;
            if(mask&1){pad.leftTrigger=0;pad.buttons&=~XINPUT_GAMEPAD_LEFT_SHOULDER;controllerFrame.supportGrip=false;}
            if(mask&2){pad.rightTrigger=0;pad.leftTrigger=0;pad.buttons&=~XINPUT_GAMEPAD_RIGHT_SHOULDER;
                controllerFrame.weaponReady=false;}
            controllerFrame.allowMotionMelee=false;controllerFrame.allowAnimalTouch=false;
        }
        if(controllerFrame.cameraWorldFrozen||controllerFrame.studio->freezeRequested){
            pad={};controllerFrame.cabinMove={};controllerFrame.weaponReady=controllerFrame.supportGrip=false;
            controllerFrame.allowMotionMelee=controllerFrame.allowAnimalTouch=false;
        }
        const auto packetTime=steadyMilliseconds();
        if(editorInputOwned){
            pad={};controllerFrame.cabinMove={};controllerFrame.weaponReady=controllerFrame.supportGrip=false;
            controllerFrame.allowMotionMelee=controllerFrame.allowAnimalTouch=false;
        }
        const bool mountedGripInput=rigInput&&mode==TravelMode::nativeAction&&stationaryWeaponAction(controllerFrame.nativeActionId)&&!nativeInput.exclusive
            &&!nativeStatus.nativeMenuOpen&&!liveIdroid&&!stickNavigation&&!editorInputOwned
            &&!controllerFrame.cameraWorldFrozen&&!controllerFrame.studio->freezeRequested
            &&!center&&!headToggle&&!utilityCenter;
        controllerFrame.mountedHandGrip={mountedGripInput&&controllerFrame.hands[0].gripTracked&&controllerFrame.supportGrip,
            mountedGripInput&&right&&activeControl("gameplay.ready_weapon")};
        if(mountedGripInput)controllerFrame.mountedStickAxes={float(pad.rightX)/32767.f,float(pad.rightY)/32767.f};
        const auto mountedGrip=mountedAimMailbox().read(packetTime);
        const auto heldMountedHands=static_cast<uint8_t>((controllerFrame.mountedHandGrip[0]?1:0)
            |(controllerFrame.mountedHandGrip[1]?2:0));
        if(mountedGripInput&&handUseRig&&mountedGrip.player==handUseRig->playerOwner
           &&mountedGrip.action==controllerFrame.nativeActionId&&mountedGrip.action==handUseRig->mountedWeaponAction
           &&mountedGrip.activation==nativeStatus.activation&&mountedGrip.referenceEpoch==referenceEpoch)
          if(const auto axes=mountedAimForHeldHands(mountedGrip.axes,mountedGrip.hands,heldMountedHands)){
            pad.leftTrigger=255;
            pad.rightX=static_cast<int16_t>((*axes)[0]*32767.f);
            pad.rightY=static_cast<int16_t>((*axes)[1]*32767.f);
            // While holding a handle the stick trims the gun's requested aim.
            // Neither physical aiming nor its stick trim turns the viewer's
            // reference space and feeds barrel movement back into the hand.
            controllerFrame.vehicleViewInput={};
        }
        const auto rocketStick=controls.axis("axes.move",routedPhysical);
        const bool rocketGyro=controls.setting("settings.rocket_arm_gyro")!=0;
        const bool rocketSocketControl=controls.setting("settings.rocket_arm_socket")!=0;
        // The socket and phantom palm come from one solved skin publication.
        // Forearm direction and phantom wrist rotation steer independently.
        // Both physical channels add to fine joystick correction.
        const bool rocketHandTracked=controllerFrame.hands[0].gripTracked&&controllerFrame.hands[0].aimTracked;
        const bool rocketSocketTracked=rocketGuidanceInput&&rocketHandTracked&&handUseRig
            &&handUseRig->rocketArmSocketTracked&&handUseRig->renderedPalmTracked[0];
        const auto rocketTrackingPose=[&](Pose pose){return rocketSocketTracked
            ?compose(handUseRig->headPose,compose(Pose{{0,1,0,0},{}},
                compose(inverse(handUseRig->nativePose),pose))):Pose{};};
        const auto rocketHand=rocketTrackingPose(rocketSocketTracked
            ?rocketArmGuidancePose(handUseRig->rocketArmSocket,handUseRig->renderedPalms[0]):Pose{});
        const auto rocketSocket=rocketTrackingPose(rocketSocketTracked?handUseRig->rocketArmSocket:Pose{});
        const auto socketAxes=rocketSocketSteering.update(rocketArmSocketAim(rocketSocket),
            handUseRig?handUseRig->headPose:Pose{},rocketSocketTracked&&rocketSocketControl,
            handUseRig?handUseRig->playerOwner:nativeStatus.sourcePlayerOwner,nativeStatus.activation,referenceEpoch,
            rocketHandTracked&&rocketSocketControl&&rocketGuidanceInput?now:0,1.f,false);
        const auto rocketAxes=rocketSteering.update(rocketHand,
            handUseRig?handUseRig->headPose:Pose{},rocketSocketTracked&&rocketGyro,
            handUseRig?handUseRig->playerOwner:nativeStatus.sourcePlayerOwner,nativeStatus.activation,referenceEpoch,
            rocketHandTracked&&rocketGyro&&rocketGuidanceInput?now:0,controls.setting("settings.rocket_arm_sensitivity"),
            controls.setting("settings.rocket_arm_wrist_twist")!=0);
        if(rocketGuidanceInput){
            // The native projectile owns the movement stick, never a turn of
            // Snake's VR tracking space. Stick correction adds to the gyro;
            // using or releasing the stick must not silently recenter the hand.
            const auto combined=rocketArmInput(rocketAxes,rocketStick,socketAxes);
            pad.leftX=static_cast<int16_t>(combined[0]*32767.f);
            pad.leftY=static_cast<int16_t>(combined[1]*32767.f);
        }
        const auto& drawHand=controllerFrame.hands[1];
        const bool fieldInput=controllerRigEnabled()&&nativeStatus.active&&priorFocused&&rigInput
            &&stereoTracked&&mode==TravelMode::onFoot&&controlContext==ControlContext::gameplay
            &&drawHand.gripTracked&&!nativeInput.exclusive&&!liveIdroid&&!binocularSelected
            &&!controllerFrame.commandControls&&!controllerFrame.equipmentOpen&&!editorInputOwned
            &&!cabinPlay&&!cabinTransit&&!rocketFlightOwned&&!center&&!headToggle&&!utilityCenter
            &&!loading&&!scriptedDemo&&!nativeStatus.nativeMenuOpen&&!controllerFrame.cameraWorldFrozen
            &&!controllerFrame.studio->freezeRequested&&!(controllerFrame.studio->inputMask&2);
        const bool fieldHand=fieldInput&&!nativeStatus.suspended;
        const bool fieldPoseGap=fieldInput&&shortRigPoseGap(nativeStatus)&&gearBindings&&drawHand.aimTracked
            &&nativeStatus.sourcePlayerOwner!=0&&!firing;

        const bool bodyFrame=gearRig&&pouchSkin->renderedPalmTracked[1];
        const bool gestureFrame=controllerFrame.fieldGear&&accessoryRig&&accessoryRig->drawReference&&accessoryRig->renderedPalmTracked[1];
        const auto localHand=gestureFrame
            ?relativePose(*accessoryRig->drawReference,accessoryRig->renderedPalms[1]).position
            :compose(inverse(recenteredScreen(head,0)),drawHand.grip).position;
        const bool readyGrip=activeControl("gameplay.ready_weapon");
        const auto& leftHand=controllerFrame.hands[0];
        const bool kitAvailable=fieldHand&&fieldContext&&gearBindings&&leftHand.gripTracked
            &&!readyGrip&&!controllerFrame.weaponReady&&!controllerFrame.supportGrip&&!reloadOwnsHand
            &&!handThrow.active()&&!pocketHeld&&!pouchDraw[0].holding()&&!pouchDraw[1].holding()
            &&!handset.ownsHand&&!chestOptic.ownsHand&&!controllerFrame.studio->inputMask
            &&!cabinStudio.ownsHand(0)&&!cabinStudio.ownsHand(1)&&!menuOverlay&&!nativeReserved
            &&!firing&&leftHand.squeeze<.15f&&leftHand.trigger<.1f
            &&drawHand.squeeze<.15f&&drawHand.trigger<.1f&&controllerFrame.hudMode!=HudMode::off;
        KitInteraction kit{};
        const KitSettings switches{bodyDraw.enabled(),static_cast<int>(reloadMode),
            controls.setting("settings.hand_throw")!=0,pickerBound};
        if(!kitAvailable){
            if(fieldPoseGap&&leftHand.gripTracked&&!readyGrip&&!controllerFrame.supportGrip
               &&!menuOverlay&&!nativeReserved&&controllerFrame.hudMode!=HudMode::off)
                wristKit.interruptTouch();
            else wristKit.close();
        }
        else if(contactFrame&&contactFrame->wristPanelTracked&&!contactFrame->menuOpen
              &&contactFrame->controllers.hands[1].indexTipTracked&&contactFrame->renderedPalmTracked[0]
              &&contactFrame->playerOwner==gearOwner&&contactFrame->activation==gearActivation
              &&contactFrame->controllers.referenceEpoch==referenceEpoch
              &&contactFrame->controllers.presentationEpoch==presentationEpoch
              &&packetTime>=contactFrame->sampleTime&&packetTime-contactFrame->sampleTime<=100){
            const auto& source=*contactFrame;
            const auto wrist=trackingPoseFromNative(source.nativePose,source.headPose,source.wristPanel);
            kit=wristKit.update({true,gearOwner,referenceEpoch,source.sampleTime,wrist,source.headPose,
                {source.views[0].pose,source.views[1].pose},source.controllers.hands[1].indexTip,
                switches,liveControls.pending()});
            if(kit.change!=KitKey::none){
                if(saveWristKit(kit.change,kit.value))kit.frame.pending=true;
                else{wristKit.saveFailed(source.sampleTime);kit.frame.saveFailed=true;}
            }
        }else if(!contactFrame&&drawHand.aimTracked){
            kit=wristKit.betweenSamples(packetTime,switches,liveControls.pending());
        }else wristKit.interruptTouch();
        controllerFrame.wristKit=kit.frame;
        controllerFrame.kitPointing=kit.pointing;
        if(kit.frame.page==KitPage::settings||kit.frame.focus==KitKey::open){
            controllerFrame.allowMotionMelee=false;controllerFrame.allowAnimalTouch=false;
            rigControls.requireAttackRelease();
            pad.rightTrigger=0;
        }
        const auto& receiverSkin=accessoryRig;
        const bool exactContact=accessoryAvailable&&(gearRig||receiverGrip)&&fieldHand&&!chestOptic.ownsHand
            &&!nearDevice[1]&&!nearCompartment[1]
            &&receiverSkin&&receiverSkin->renderedPalmTracked[1];
        const bool usePouch=controls.setting("settings.hand_throw")!=0;
        ThrowPocket heldSupport{},selectedSupport{};
        if(loadout&&loadout->currentSupport>=0&&loadout->currentSupport<8)
            selectedSupport={loadout->pockets[loadout->currentSupport],loadout->currentSupport};
        PouchResult pouch;
        std::array<bool,2> pouchOwnsGrip{};
        bool leftPouchPulse{};
        for(size_t side=0;side<2;++side){
            const bool prior=pouchDraw[side].holding();
            const bool allowed=controllerFrame.fieldGear&&gearBindings&&pouchSkin&&(gearRig||prior)
                &&!nearDevice[side]&&rigInput&&!binocularSelected
                &&controllerFrame.hands[side].gripTracked&&pouchSkin->renderedPalmTracked[side]
                &&!(controllerFrame.studio->inputMask&(1u<<side))&&!pouchDraw[1-side].holding()
                &&(side?(!atFirearmMount&&!receiverGrip&&!handThrow.active()&&!chestOptic.ownsHand):(!reloadOwnsHand&&!handset.ownsHand&&!pocketHeld));
            auto part=pouchDraw[side].update(pouchSkin?pouchSkin->pouchContents:PouchContents{},
                allowed?pouchSkin->renderedPalms[side]:Pose{},allowed,side?readyGrip:pocketGrip,packetTime,
                side?0:8,side?8:16);
            if(prior&&!part.held&&!allowed)
                log("Field pouch interrupted side="+std::to_string(side)+" field="+std::to_string(controllerFrame.fieldGear)
                    +" bindings="+std::to_string(gearBindings)+" skin="+std::to_string(bool(pouchSkin))
                    +" studio="+std::to_string(controllerFrame.studio->inputMask));
            if(part.held){
                part.held->hand=side;
                controllerFrame.pouchGrip=part.held;
                if(side)heldSupport={part.held->equipment,static_cast<int>(part.held->index)};
            }
            if(!side)leftPouchPulse=part.pulse;
            pouch.pulse|=side&&part.pulse;
            pouchOwnsGrip[side]=part.ownsGrip;
            if(part.equip&&loadout){
                const auto i=*part.equip;
                if(loadout->pockets[i]==pouchSkin->pouchContents[i].equipment){
                    if(side)heldSupport={loadout->pockets[i],static_cast<int>(i)};
                    requestBodyDraw({side?DrawSlot::support:DrawSlot::item,gearOwner,gearActivation,packetTime,
                        loadout->pockets[i],static_cast<int>(i%8)});
                }
            }
        }
        const bool receiverReady=exactContact&&(receiverSkin->controllers.weaponReady||(receiverSkin->weaponRig.mode&0x04000000u));
        if(receiverPull&&receiverPull->trackingAtContact&&exactContact){
            const auto delta=receiverSkin->controllers.hands[1].grip.position-*receiverPull->trackingAtContact;
            receiverPull->trackingTravel=std::min(.125f,std::sqrt(dot(delta,delta)));
        }
        const auto receiver=receiverContact.update(exactContact&&!pouchOwnsGrip[1]?receiverSkin->mountedReceivers:std::array<MountedReceiver,6>{},
            exactContact?receiverSkin->renderedPalms[1].position:Vec3{},readyGrip,
            exactContact&&receiverSkin->weaponRig.resourceAccepted?(receiverSkin->weaponRig.resourceHandle>>5)&0x7ffu:0,now,receiverReady,
            receiverPull?receiverPull->trackingTravel:0.f);
        if(!readyGrip||!fieldHand){
            if(receiverGrip)cancelBodyDraw(true);
            receiverGrip=false;receiverPull.reset();
        }
        if(receiver.acquired){
            receiverGrip=true;
            receiverPull=ReceiverPull{*receiver.acquired,receiverSkin->renderedPalms[1],packetTime,
                nativeTrackedPose(receiverSkin->nativePose,receiverSkin->headPose,receiverSkin->controllers.hands[1].grip),
                receiverSkin->controllers.hands[1].grip.position,0.f};
        }
        if(receiver.equip)
            requestBodyDraw({receiver.equip->slot,gearOwner,gearActivation,packetTime,receiver.equip->equipment});
        if(receiverPull&&(!receiver.waiting||(!receiverPull->mount.holstered&&packetTime-receiverPull->time>300)))
            receiverPull.reset();
        controllerFrame.receiverPull=receiverPull;
        const auto draw=bodyDraw.update(fieldHand&&!receiverGrip&&gestureFrame
            &&!chestOptic.ownsHand&&!pouchOwnsGrip[1],readyGrip,localHand,nativeStatus.sourcePlayerOwner,referenceEpoch,drawHand.grip.position);
        bool drawPulse=receiver.pulse||chestOptic.pulse||pouch.pulse||kit.pulse;
        if(drawFieldActive&&!fieldHand)cancelBodyDraw(true);
        drawFieldActive=fieldHand;
        if(draw.teach){
            std::string error;
            drawPulse=bodyDraw.savePosition(*draw.teach,localHand,controlsPath,error);
            if(!drawPulse)log("Draw position calibration: "+error);
        }
        if(draw.draw&&!(usePouch&&*draw.draw==DrawSlot::support&&handThrow.active())){
            requestBodyDraw({*draw.draw,nativeStatus.sourcePlayerOwner,nativeStatus.activation,packetTime});
        }
        if(reloadOwnsHand||handset.ownsHand||pocketHeld||pouchOwnsGrip[0]||pouchDraw[0].holding())controllerFrame.supportGrip=false;
        const bool otherDraw=draw.ownsGrip||pouchOwnsGrip[1]||chestOptic.ownsHand;
        if(otherDraw||(receiverGrip&&receiver.waiting)){
            // The native slot can be selected while its gun is still
            // lowered. Preserve the player's Ready grip for that exact
            // gun, without injecting a new press or passing through Fire.
            if(otherDraw||!receiver.allowReady){pad.leftTrigger=0;controllerFrame.weaponReady=false;}
            pad.rightTrigger=0;
            controllerFrame.allowMotionMelee=false;
            rigControls.requireAttackRelease();
        }
        bool handThrowOwnsInput=false;
        if(usePouch&&!draw.teach&&!receiverGrip&&!chestOptic.ownsHand&&(!pouchOwnsGrip[1]||heldSupport.throwable())){
            const HeadCameraSample* throwRig=handUseRig?&*handUseRig:nullptr;
            if(heldSupport.throwable()&&gearRig)throwRig=&*pouchSkin;
            // A skin update can publish the player while omitting the weapon or palm.
            // Bridge only that gap; a positively identified replacement always wins.
            if(!fieldHand||!handThrow.active())throwableContact.reset();
            if(fieldHand&&throwRig&&throwRig->weaponRig.resourceAccepted){
                if((throwRig->weaponRig.flags&0x1c0)!=0x80)throwableContact.reset();
                else if(throwRig->renderedPalmTracked[1]&&throwRig->controllers.hands[1].gripTracked)
                    throwableContact=*throwRig;
            }
            if(handThrow.active()&&throwableContact
               &&(!throwRig||!throwRig->weaponRig.resourceAccepted||!throwRig->renderedPalmTracked[1])
               &&throwableContact->playerOwner==nativeStatus.sourcePlayerOwner&&!throwableContact->menuOpen
               &&throwableContact->controllers.presentationEpoch==controllerFrame.presentationEpoch
               &&idroidHandUseSourceFresh(throwableContact->playerOwner,throwableContact->activation,
                  throwableContact->controllers.referenceEpoch,throwableContact->sampleTime,nativeStatus.activation,referenceEpoch,now))
                throwRig=&*throwableContact;
            const auto& hand=controllerFrame.hands[1];
            const auto reach=localHand-Vec3{.23f,-.53f,.03f};
            const bool atPouch=bodyDraw.enabled()?(bodyFrame&&bodyDraw.atSupport(localHand)):dot(reach,reach)<.19f*.19f;
            const bool contact=throwRig&&throwRig->playerOwner==nativeStatus.sourcePlayerOwner
                &&throwRig->activation==nativeStatus.activation&&throwRig->controllers.referenceEpoch==referenceEpoch
                &&throwRig->renderedPalmTracked[1]&&throwRig->controllers.hands[1].gripTracked;
            uint64_t item{};
            if(contact&&throwRig->weaponRig.resourceAccepted&&(throwRig->weaponRig.flags&0x1c0)==0x80)
                item=throwRig->weaponRig.supportIdentity;
            const auto consumed=consumedHandThrow();
            const auto gesture=handThrow.update({fieldHand&&hand.aimTracked&&nativeStatus.sourcePlayerOwner!=0
                &&(!heldSupport.equipment||(gearRig&&contact)),readyGrip,atPouch&&!pouchOwnsGrip[1],
                nativeStatus.sourcePlayerOwner,referenceEpoch,item,packetTime,hand.grip.position,
                contact&&item&&throwRig->controllers.throwableReleaseItem==item?
                    throwRig->controllers.throwableReleaseId:0,consumed,throwVelocity,heldSupport,selectedSupport,
                    fieldPoseGap});
            drawPulse|=gesture.pulse;
            if(gesture.releaseVelocity&&!handRelease&&contact){
                const auto basis=nativeTrackedPose(throwRig->nativePose,throwRig->headPose,Pose{}).orientation;
                const auto delta=hand.grip.position-throwRig->controllers.hands[1].grip.position;
                handRelease=PointThrow{throwRig->renderedPalms[1].position+rotate(basis,delta),
                    rotate(basis,*gesture.releaseVelocity)};
                log("Hand throw captured swing for native Support "+std::to_string(heldSupport.equipment?
                    heldSupport.equipment:unsigned((item>>37)&0x7ffu)));
            }else if(!gesture.releaseVelocity){
                if(handRelease)log("Hand throw ended support="+std::to_string((item>>37)&0x7ffu)
                    +" selected="+std::to_string(selectedSupport.equipment)+" hand="+std::to_string(fieldHand)
                    +" contact="+std::to_string(contact)+" consumed="+std::to_string(consumed));
                handRelease.reset();
            }
            if(gesture.fire&&gesture.pulse&&handRelease)
                log("Hand throw trigger support="+std::to_string((item>>37)&0x7ffu)
                    +" release="+std::to_string(gesture.releaseId));
            if(gesture.ownsHand){
                handThrowOwnsInput=true;
                if(gesture.selectSupport)pad.buttons|=XINPUT_GAMEPAD_DPAD_RIGHT;
                if(firing||physical.buttons[10]>.1f)mustReleaseFire=true;
                pad.leftTrigger=gesture.ready?255:0;pad.rightTrigger=gesture.fire&&handRelease?255:0;
                controllerFrame.weaponReady=gesture.ready;controllerFrame.allowMotionMelee=false;
                if(gesture.ready&&handRelease){
                    controllerFrame.throwableRelease=handRelease;
                    controllerFrame.throwableReleaseItem=item;
                    controllerFrame.throwableReleaseId=gesture.releaseId;
                }
            }
        }else {handThrow={};handRelease.reset();throwableContact.reset();}
        if(!activeControl("gameplay.fire_or_cqc")&&physical.buttons[10]<.1f)mustReleaseFire=false;
        const bool readyForManual=fieldHand&&!handThrowOwnsInput&&controllerFrame.manualReload&&controllerFrame.weaponReady&&pad.leftTrigger>127;
        bool submittedMagazine=false;
        if(readyForManual){
            if(reload.blockFire||dry){
                if(pad.rightTrigger||physical.buttons[10]>.1f)mustReleaseFire=true;
                pad.rightTrigger=0;
                controllerFrame.allowMotionMelee=false;
            }
            if(reload.submit&&!mustReleaseFire&&!pad.rightTrigger){
                submittedMagazine=true;
                pad.buttons|=XINPUT_GAMEPAD_B;
            }
        }
        const bool keepMagazine=readyForManual&&reloadRig&&controllerFrame.hands[1].gripTracked
            &&contactTime-pouchSkin->sampleTime<=150&&!pad.rightTrigger
            &&pouchSkin->weaponRig.resourceHandle==reloadRig->id.resource;
        controllerFrame.submittedMagazine=reloadHandoff.update(keepMagazine?reloadRig:nullptr,
            submittedMagazine,keepMagazine&&(pouchSkin->weaponRig.mode&0x04000000u),contactTime,lastShot);
        if(mustReleaseFire&&!handThrowOwnsInput&&controlContext==ControlContext::gameplay)pad.rightTrigger=0;
        lastMappedWeaponReady=controllerFrame.weaponReady&&pad.leftTrigger>127;
        const bool trackedGzInput=stereoTracked&&!manualScreenSelected&&!editorInputOwned
            &&!nativeGamepadActive()&&!nativeInput.exclusive&&!binocularSelected;
        gzWeaponHandoff.observe(gzInput,nativeStatus,trackedGzInput&&rigInput,lastMappedWeaponReady,packetTime);
        controllerFrame.contextInteract=rigInput&&!nativeInput.exclusive&&(pad.buttons&XINPUT_GAMEPAD_Y)
            &&(activeControl("gameplay.interact")||activeControl("vehicle.interact"));
        if(!nativeInput.exclusive)idroidMenuPress.observeCabinStart((pad.buttons&XINPUT_GAMEPAD_START)!=0);
        gamepadMailbox().publish(pad,true,packetTime,handThrowOwnsInput||controls.hasPhysicalIntent(physical));
        publishControlInputAudit({controlContext,editorInputOwned?editorPhysical:physical,packetTime,pad.buttons,rigInput,static_cast<int>(mode),
            {pad.leftX,pad.leftY,pad.rightX,pad.rightY},{pad.leftTrigger,pad.rightTrigger}});
        publishNativeFootStopOwner(rigInput&&mode==TravelMode::onFoot&&controlContext==ControlContext::gameplay
            &&nativeStatus.active&&!nativeStatus.suspended?nativeStatus.sourcePlayerOwner:0);
        const auto hapticNow=steadyMilliseconds();
        const auto wheel=wheelMailbox().read(hapticNow);
        const uint8_t holding=rigInput&&controllerFrame.vehicleControls&&wheel.gripped
            ?static_cast<uint8_t>(wheel.hands&((controllerFrame.wheelGrip?1:0)|(controllerFrame.rightWheelGrip?2:0))):0;
        const uint8_t tookWheel=holding&~wheelHeld;wheelHeld=holding;
        const auto tapeContact=openingFrame.bench.hapticMask|(controllerFrame.studio?controllerFrame.studio->hapticMask:0);
        const auto propTouch=openingFrame.bench.touchMask|(controllerFrame.studio?controllerFrame.studio->touchMask:0);
        const auto cabinWeaponContact=takeCabinWeaponHaptics();
        const auto cabinHaptic=rigInput&&controllerFrame.cabinPlay?cabinWeaponContact:0;
        const bool leftGearPulse=handset.pulse||pocket.pulse||leftPouchPulse||reload.pulse||lastShot;
        if(drawPulse||leftGearPulse||tookWheel||binocularEquipped||nativeInput.changed||tapeContact||propTouch||cabinHaptic||pull.hapticMask||hapticNow-hapticAt>=50){
            hapticAt=hapticNow;
            const auto rumble=rumbleMailbox().read(hapticNow);
            for(size_t side=0;side<2;++side){
                const float native=side?rumble.high:rumble.low;
                const float contact=nativeInput.changed?.4f:side&&binocularEquipped?.3f:(tookWheel&(1u<<side))?.25f:0.f;
                const float amplitude=std::clamp(std::max({native,contact,((tapeContact|cabinHaptic)&(1u<<side))?.3f:0.f,
                    ((pull.hapticMask|propTouch)&(1u<<side))?.15f:0.f,side&&drawPulse?.6f:0.f,!side&&leftGearPulse?.35f:0.f}),0.f,.75f);
                XrHapticActionInfo info{XR_TYPE_HAPTIC_ACTION_INFO};info.action=vibration;info.subactionPath=hands[side];
                if(amplitude>0&&controllerFrame.hands[side].gripTracked){
                    XrHapticVibration pulse{XR_TYPE_HAPTIC_VIBRATION};pulse.amplitude=amplitude;
                    pulse.duration=60*1000*1000;pulse.frequency=XR_FREQUENCY_UNSPECIFIED;
                    xrApplyHapticFeedback(handle,&info,reinterpret_cast<const XrHapticBaseHeader*>(&pulse));
                }else xrStopHapticFeedback(handle,&info);
            }
        }
        auto& weaponHand=controllerFrame.hands[1];
        const auto steadyGrip=weaponSmoothing.update(head,weaponHand.grip,
            weaponHand.gripTracked&&controllerFrame.weaponReady&&!handThrowOwnsInput&&!binocularSelected&&!nativeStatus.nativeMenuOpen
                &&!stationaryWeaponAction(controllerFrame.nativeActionId),
            controls.setting("settings.weapon_smoothing_ms"),now,referenceEpoch);
        if(weaponHand.aimTracked)weaponHand.aim=compose(compose(steadyGrip,inverse(weaponHand.grip)),weaponHand.aim);
        weaponHand.grip=steadyGrip;
        priorRecenter=center;priorFocused=true;
    }
    ~Session(){
        controllerTrackingFaultProbe().configure(false);
        log("OpenXR releasing session resources");
        gamepadMailbox().publish({},false,steadyMilliseconds());
        clearBodyTrackingOverride();
        bodyTracker.reset();
        for(auto s:aimSpaces)if(s)xrDestroySpace(s);
        for(auto s:gripSpaces)if(s)xrDestroySpace(s);
        if(view)xrDestroySpace(view);
        if(floor)xrDestroySpace(floor);
        if(local)xrDestroySpace(local);
        if(handle){
            log("OpenXR destroying session");
            xrDestroySession(handle);
            log("OpenXR session destroyed");
        }
        if(actions)xrDestroyActionSet(actions);
    }
};

struct Screen {
    Session& session;
    XrSwapchain handle{XR_NULL_HANDLE};
    std::vector<XrSwapchainImageD3D11KHR> images;
    uint32_t width{},height{},pendingIndex{};
    uint32_t sourceWidth{},sourceHeight{},fixedWidth{},fixedHeight{};
    DXGI_FORMAT sourceFormat{DXGI_FORMAT_UNKNOWN};
    bool pending{},waited{},ready{},blurred{};
    NativeVideoRecorder uploadProof{L"mgs5vr-xr-recording.txt"};
    EyeResampler resampler;
    FrameId copied{};
    explicit Screen(Session& s,uint32_t outputWidth=0,uint32_t outputHeight=0,bool blur=false):session(s),fixedWidth(outputWidth),fixedHeight(outputHeight),blurred(blur){}
    ~Screen(){reset();}
    void reset(){resampler.reset();if(handle)xrDestroySwapchain(handle);handle=XR_NULL_HANDLE;images.clear();pending=waited=ready=false;copied={};}
    void create(D3D11_TEXTURE2D_DESC desc){
        reset();
        width=fixedWidth?fixedWidth:desc.Width;height=fixedHeight?fixedHeight:desc.Height;
        if(width>session.instance.properties.graphicsProperties.maxSwapchainImageWidth
            ||height>session.instance.properties.graphicsProperties.maxSwapchainImageHeight)
            throw std::runtime_error("Game resolution exceeds the OpenXR swapchain limit; reduce game resolution");
        sourceWidth=desc.Width;sourceHeight=desc.Height;sourceFormat=desc.Format;
        uint32_t count=0;xrCheck(xrEnumerateSwapchainFormats(session.handle,0,&count,nullptr),"Enumerate XR formats");
        std::vector<int64_t> formats(count);xrCheck(xrEnumerateSwapchainFormats(session.handle,count,&count,formats.data()),"Read XR formats");
        const bool bgra=sourceFormat==DXGI_FORMAT_B8G8R8A8_UNORM||sourceFormat==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
        const int64_t srgb=bgra?DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
        // The desktop backbuffer contains display-encoded pixels, even when tagged UNORM.
        // Use an sRGB XR swapchain so the compositor decodes those same bytes correctly.
        if(std::find(formats.begin(),formats.end(),srgb)==formats.end())
            throw std::runtime_error("Runtime lacks the matching sRGB theatre format; color conversion is required");
        XrSwapchainCreateInfo ci{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        ci.usageFlags=XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT|XR_SWAPCHAIN_USAGE_SAMPLED_BIT|XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT;
        ci.format=srgb;ci.sampleCount=1;ci.width=width;ci.height=height;ci.faceCount=1;ci.arraySize=1;ci.mipCount=1;
        xrCheck(xrCreateSwapchain(session.handle,&ci,&handle),"Create theatre swapchain");
        xrCheck(xrEnumerateSwapchainImages(handle,0,&count,nullptr),"Count XR images");
        images.assign(count,{XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
        xrCheck(xrEnumerateSwapchainImages(handle,count,&count,reinterpret_cast<XrSwapchainImageBaseHeader*>(images.data())),"Get XR D3D11 textures");
        for(const auto& image:images){
            D3D11_TEXTURE2D_DESC actual{};image.texture->GetDesc(&actual);
            log("XR allocated image "+std::to_string(actual.Width)+"x"+std::to_string(actual.Height)
                +" format="+std::to_string(actual.Format)+" source_format="+std::to_string(sourceFormat)
                +" samples="+std::to_string(actual.SampleDesc.Count)+" mip="+std::to_string(actual.MipLevels)
                +" array="+std::to_string(actual.ArraySize));
        }
        log("Theatre swapchain "+std::to_string(width)+"x"+std::to_string(height));
    }
    bool prepare(ID3D11Texture2D* source,FrameId id,uint32_t sourceSlice=0){
        if(!source||!id.sequence)return false;
        D3D11_TEXTURE2D_DESC desc{};source->GetDesc(&desc);
        if(sourceSlice>=desc.ArraySize)throw std::invalid_argument("Missing native eye texture slice");
        // A new mailbox epoch changes source identity, not the compatible XR
        // texture allocation. copied includes that epoch, so the new source
        // is still copied while the previous complete pair remains available.
        if(!handle||(!fixedWidth&&(desc.Width!=width||desc.Height!=height))||desc.Format!=sourceFormat)create(desc);
        sourceWidth=desc.Width;sourceHeight=desc.Height;
        if(ready&&copied==id)return true;
        if(!pending){
            XrSwapchainImageAcquireInfo ai{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
            xrCheck(xrAcquireSwapchainImage(handle,&ai,&pendingIndex),"Acquire XR image");pending=true;waited=false;
        }
        if(waited)return true;
        // A busy swapchain must not block controller/head sampling for two
        // consecutive 50 ms eye waits. Keep the acquisition and retry next frame.
        XrSwapchainImageWaitInfo wait{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};wait.timeout=0;
        const auto r=xrWaitSwapchainImage(handle,&wait);
        if(r==XR_TIMEOUT_EXPIRED)return false; // Retain acquisition for the next XR frame.
        xrCheck(r,"Wait XR image");
        waited=true;
        return true;
    }
    void copyPrepared(ID3D11Texture2D* source,FrameId id,uint32_t sourceSlice){
        if(ready&&copied==id)return;
        if(!pending||!waited)throw std::logic_error("XR image publication requires a waited acquisition");
        if(!blurred&&sourceWidth==width&&sourceHeight==height)
            session.context->CopySubresourceRegion(images.at(pendingIndex).texture,0,0,0,0,source,sourceSlice,nullptr);
        else resampler.copy(session.context.Get(),source,sourceSlice,images.at(pendingIndex).texture,blurred);
        // Optional private proof of the runtime-owned image while this app
        // still owns its acquired slot. This is separate from the source take.
        if(sourceSlice==1)uploadProof.frame(session.device.Get(),session.context.Get(),images.at(pendingIndex).texture,0,nullptr,id);
    }
    void releasePrepared(FrameId id){
        if(ready&&copied==id)return;
        XrSwapchainImageReleaseInfo release{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        xrCheck(xrReleaseSwapchainImage(handle,&release),"Release XR image");
        pending=waited=false;ready=true;copied=id;
    }
    void upload(ID3D11Texture2D* source,FrameId id,uint32_t sourceSlice=0){
        if(!prepare(source,id,sourceSlice)||(ready&&copied==id))return;
        copyPrepared(source,id,sourceSlice);
        session.context->Flush();
        checkHr(session.device->GetDeviceRemovedReason(),"XR device health");
        releasePrepared(id);
    }
};
void publishStereoScreens(const std::array<Screen*,2>& screens,ID3D11Texture2D* source,FrameId id){
    if(screens[0]->ready&&screens[1]->ready&&screens[0]->copied==id&&screens[1]->copied==id)return;
    for(unsigned eye=0;eye<2;++eye)screens[eye]->copyPrepared(source,id,eye);
    auto& session=screens[0]->session;
    session.context->Flush();
    checkHr(session.device->GetDeviceRemovedReason(),"XR stereo device health");
    for(auto* screen:screens)screen->releasePrepared(id);
}
struct EndFrameGuard {
    XrSession session;
    XrTime time;
    bool ended{};
    ~EndFrameGuard(){if(!ended){XrFrameEndInfo e{XR_TYPE_FRAME_END_INFO};e.displayTime=time;e.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;xrEndFrame(session,&e);}}
};
}

RuntimeProbe probeRuntime(){
    RuntimeProbe result;
    try {
        Instance instance;result.instanceAvailable=true;result.runtime=instance.runtime;
        instance.getSystem();result.headsetAvailable=true;result.system=instance.properties.systemName;
        uint32_t count{};
        xrCheck(xrEnumerateViewConfigurationViews(instance.handle,instance.system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
            0,&count,nullptr),"Count stereo view recommendations");
        if(count!=2)throw std::runtime_error("Runtime did not expose two primary stereo views");
        std::array<XrViewConfigurationView,2> views{{{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}}};
        xrCheck(xrEnumerateViewConfigurationViews(instance.handle,instance.system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
            count,&count,views.data()),"Read stereo view recommendations");
        result.recommendedWidth=std::max(views[0].recommendedImageRectWidth,views[1].recommendedImageRectWidth);
        result.recommendedHeight=std::max(views[0].recommendedImageRectHeight,views[1].recommendedImageRectHeight);
        result.maximumWidth=std::min(views[0].maxImageRectWidth,views[1].maxImageRectWidth);
        result.maximumHeight=std::min(views[0].maxImageRectHeight,views[1].maxImageRectHeight);
    }catch(const std::exception& e){result.error=e.what();}
    return result;
}

RuntimeStats runTheatre(TextureMailbox& source,const TheatreConfig& config,const std::atomic_bool& stop,std::chrono::seconds duration){
    struct DisplayPeriodReset {~DisplayPeriodReset(){reportConsumerDisplayPeriod(0);}} displayPeriodReset;
    reportConsumerDisplayPeriod(0);
    if(!std::isfinite(config.widthMeters)||config.widthMeters<1||config.widthMeters>30
        ||!std::isfinite(config.distanceMeters)||config.distanceMeters<1||config.distanceMeters>30)
        throw std::invalid_argument("Theatre dimensions must be finite values from 1 to 30 meters");
    Instance instance;instance.getSystem();Session session(instance);
    if(!config.controlsPath.empty()){
        session.controlsPath=config.controlsPath;
        std::ifstream file(config.controlsPath);
        if(file){
            const auto errors=session.controls.load(file);
            if(errors.empty())log("Controls loaded: "+config.controlsPath.string());
            else {log("Controls file rejected; using built-in defaults");for(const auto& error:errors)log("Controls: "+error);}
        }else log("Controls file absent; using built-in defaults: "+config.controlsPath.string());
        std::error_code error;
        const auto write=std::filesystem::last_write_time(config.controlsPath,error);
        if(!error)session.observedControlsWrite=session.handledControlsWrite=write;
    }
    session.initialize();
    log("OpenXR runtime="+instance.runtime+" headset="+instance.properties.systemName);
    std::array<XrViewConfigurationView,2> outputViews{{{XR_TYPE_VIEW_CONFIGURATION_VIEW},{XR_TYPE_VIEW_CONFIGURATION_VIEW}}};
    if(instance.runtime=="Meta XR Simulator"){
        uint32_t count{};
        xrCheck(xrEnumerateViewConfigurationViews(instance.handle,instance.system,XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
            2,&count,outputViews.data()),"Read stable simulator eye output");
        if(count!=2||!outputViews[0].recommendedImageRectWidth||!outputViews[0].recommendedImageRectHeight
            ||!outputViews[1].recommendedImageRectWidth||!outputViews[1].recommendedImageRectHeight)
            throw std::runtime_error("Simulator stereo output recommendation is unavailable");
        // The simulator's capture path freezes when its compositor output
        // buffers grow on the first projection layer. Keep its output at the
        // declared eye size; native source rendering can still supersample.
        log("Stable simulator eye output "+std::to_string(outputViews[0].recommendedImageRectWidth)+"x"
            +std::to_string(outputViews[0].recommendedImageRectHeight)+"; native render resolution remains independent");
    }
    ControlsPanelRenderer controlsPanel;Screen controlsScreen(session);uint64_t controlsPanelSequence{};
    NativeTextPanelRenderer textPanel;Screen textScreen(session,1760,640);uint64_t textPanelSequence{};
    NativeCanvasRenderer avatarCanvas;
    TextureConsumer consumer(session.device.Get());Screen screen(session,
        outputViews[0].recommendedImageRectWidth,outputViews[0].recommendedImageRectHeight),
        leftEye(session,outputViews[0].recommendedImageRectWidth,outputViews[0].recommendedImageRectHeight),
        rightEye(session,outputViews[1].recommendedImageRectWidth,outputViews[1].recommendedImageRectHeight),
        frozenLeft(session,outputViews[0].recommendedImageRectWidth,outputViews[0].recommendedImageRectHeight,true),
        frozenRight(session,outputViews[1].recommendedImageRectWidth,outputViews[1].recommendedImageRectHeight,true);RuntimeStats stats;
    NativeVideoRecorder video;
    const std::array<Screen*,2> eyeScreens{&leftEye,&rightEye};
    const std::array<Screen*,2> frozenScreens{&frozenLeft,&frozenRight};
    AcceptedStereoFrame acceptedStereo;
    const auto& eyeFrames=acceptedStereo.eyes();
    std::array<EyeFrame,2> surroundFrames{};
    FrameId surroundImage{};
    FrameId liveImage{};
    uint64_t surroundReferenceEpoch{},surroundCachedAt{};
    bool haveSurround{},surroundTransition{},surroundWithScreen{true},priorNativeMenuOpen{},avatarPanelAnchored{},surroundPanelPending{};
    uint64_t eyeEpoch{},projectionFrames{},emptyStereoFrames{},retainedStereoFrames{};
    uint64_t performanceAt{},windowSubmissions{},windowNewPairs{},windowEmpty{},lastProjectionSource{};
    XrStageDiagnostics stageDiagnostics;
    XrSubmissionTiming submissionTiming;
    uint64_t windowFrames{},windowNoRender{},windowNoTracking{},windowNoLayers{},windowSlowSubmit{};
    uint64_t windowLongRetention{},windowMaxImageAge{},windowCameraTransitions{};
    uint64_t windowDelayedPairs{},windowPendingMenu{},delayedSource{};
    uint64_t lastEmptyLog{};
    bool priorNoLayers{};
    bool priorEmptyStereo{},layoutLogged{};
    Pose screenPose{};bool anchored=false,menuReturnPending=false;
    const auto start=std::chrono::steady_clock::now();
    bool closing=false;
    std::chrono::steady_clock::time_point closeDeadline{};
    while(!session.exiting){
        const auto cycleStart=steadyMilliseconds();
        const auto now=std::chrono::steady_clock::now();
        if(!closing&&(stop.load()||(duration.count()>0&&now-start>=duration))){
            closing=true;closeDeadline=now+std::chrono::seconds(2);
            gamepadMailbox().publish({},false,steadyMilliseconds());
            headCamera().track({},false,steadyMilliseconds());
            if(!session.running)break;
            log("OpenXR requesting session exit");
            const auto result=xrRequestExitSession(session.handle);
            if(result==XR_ERROR_SESSION_NOT_RUNNING)break;
            xrCheck(result,"Request XR session exit");
        }
        session.poll();if(session.exiting||(closing&&!session.running))break;
        if(closing&&now>=closeDeadline){log("OpenXR STOPPING event deadline exceeded");break;}
        if(!session.running){reportConsumerDisplayPeriod(0);std::this_thread::sleep_for(std::chrono::milliseconds(10));continue;}
        XrFrameWaitInfo wi{XR_TYPE_FRAME_WAIT_INFO};XrFrameState frame{XR_TYPE_FRAME_STATE};
        const auto stageWaitStart=XrStageDiagnostics::Clock::now();
        xrCheck(xrWaitFrame(session.handle,&wi,&frame),"Wait XR frame");
        const auto stageWaitDone=XrStageDiagnostics::Clock::now();
        const auto waitDone=steadyMilliseconds();
        XrFrameBeginInfo bi{XR_TYPE_FRAME_BEGIN_INFO};xrCheck(xrBeginFrame(session.handle,&bi),"Begin XR frame");
        EndFrameGuard guard{session.handle,frame.predictedDisplayTime};++stats.frames;
        // Keep paired empty frames until STOPPING; do not publish more native input during exit.
        if(closing){reportConsumerDisplayPeriod(0);continue;}
        reportConsumerDisplayPeriod(frame.predictedDisplayPeriod);
        while(!session.localChanges.empty()&&frame.predictedDisplayTime>=session.localChanges.front().changeTime){
            const auto change=session.localChanges.front();session.localChanges.pop_front();
            if(change.poseValid&&valid(fromXr(change.poseInPreviousSpace)))
                session.referenceFromLocal=compose(session.referenceFromLocal,fromXr(change.poseInPreviousSpace));
            else {session.referenceFromLocal={};++session.referenceChain;}
            session.recenterRequested=true;anchored=false;
            ++session.referenceEpoch;
        }
        XrSpaceLocation head{XR_TYPE_SPACE_LOCATION};
        xrCheck(xrLocateSpace(session.view,session.local,frame.predictedDisplayTime,&head),"Locate headset");
        const auto headFault=headTrackingFaultProbe().mask(steadyMilliseconds());
        if(headFault&1)head.locationFlags&=~validPoseBits;
        const bool tracking=(head.locationFlags&validPoseBits)==validPoseBits&&valid(fromXr(head.pose));
        std::array<XrView,2> views{{{XR_TYPE_VIEW},{XR_TYPE_VIEW}}};
        XrViewLocateInfo locate{XR_TYPE_VIEW_LOCATE_INFO};locate.viewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
        locate.displayTime=frame.predictedDisplayTime;locate.space=session.local;
        XrViewState viewState{XR_TYPE_VIEW_STATE};uint32_t viewCount{};
        xrCheck(xrLocateViews(session.handle,&locate,&viewState,2,&viewCount,views.data()),"Locate native stereo views");
        constexpr auto viewValidBits=XR_VIEW_STATE_ORIENTATION_VALID_BIT|XR_VIEW_STATE_POSITION_VALID_BIT;
        if(headFault&2)viewState.viewStateFlags&=~viewValidBits;
        const bool stereoTracked=viewCount==2&&(viewState.viewStateFlags&viewValidBits)==viewValidBits;
        std::array<EyeView,2> trackedViews{};
        for(size_t n=0;n<2;++n)trackedViews[n]={fromXr(views[n].pose),{views[n].fov.angleLeft,views[n].fov.angleRight,views[n].fov.angleUp,views[n].fov.angleDown}};
        auto trackedHead=fromXr(head.pose);
        const bool wasTitle=session.priorTitleMenu;
        session.syncInput(frame.predictedDisplayTime,trackedHead,trackedViews,tracking&&stereoTracked);
        const bool leavingTrackedTitle=wasTitle&&!session.priorTitleMenu&&tracking&&stereoTracked&&!session.manualScreenSelected;
        session.controllerFrame.physicalFloorTracked=false;
        if(session.floor&&tracking&&!session.controllerFrame.seatedMode&&nativeTravelMode(session.controllerFrame.nativeActionId)==TravelMode::onFoot){
            XrSpaceLocation floor{XR_TYPE_SPACE_LOCATION};
            if(XR_SUCCEEDED(xrLocateSpace(session.floor,session.local,frame.predictedDisplayTime,&floor))
               &&(floor.locationFlags&validPoseBits)==validPoseBits&&valid(fromXr(floor.pose))
               &&rotate(fromXr(floor.pose).orientation,{0,1,0}).y>.99f){
                session.controllerFrame.physicalFloorY=floor.pose.position.y;
                session.controllerFrame.physicalFloorTracked=true;
            }
        }
        if(!stats.haveViews&&tracking&&stereoTracked){
            stats.firstHead=trackedHead;stats.firstViews=trackedViews;stats.haveViews=true;
        }
        session.controllerFrame.referenceChain=session.referenceChain;
        session.controllerFrame.referenceFromLocal=session.referenceFromLocal;
        headCamera().trackStereo(trackedHead,trackedViews,tracking&&stereoTracked,steadyMilliseconds(),session.controllerFrame);
        const auto stageTrackingDone=XrStageDiagnostics::Clock::now();
        const auto trackingDone=steadyMilliseconds();
        if(tracking&&(!anchored||session.recenterRequested)){
            screenPose=recenteredScreen(fromXr(head.pose),config.distanceMeters);anchored=true;session.recenterRequested=false;
        }
        if(!tracking)++stats.trackingInvalidFrames;
        auto channel=source.latest();
        if(channel&&!sameLuid(channel->adapterLuid,session.luid))throw std::runtime_error("Game and headset use different GPUs; shared capture is unavailable");
        const bool fresh=consumer.consume(channel,steadyMilliseconds());
        const auto stageConsumeDone=XrStageDiagnostics::Clock::now();
        const auto consumeDone=steadyMilliseconds();
        if(fresh)++stats.sourceFrames;
        if(eyeEpoch!=consumer.frame().epoch){acceptedStereo.clear();eyeEpoch=consumer.frame().epoch;layoutLogged=false;}
        const auto cameraStatus=headCamera().status();
        const bool leavingMenu=priorNativeMenuOpen&&!cameraStatus.nativeMenuOpen;
        priorNativeMenuOpen=cameraStatus.nativeMenuOpen;
        // Once the player has entered stereo, native loading screens and
        // noninteractive surfaces live in front of the last accepted stereo
        // surroundings. Keep their original eye poses: this is an explicitly
        // frozen scene, not an old frame relabeled as current gameplay.
        const bool plannedLoading=session.controllerFrame.loading&&cameraStatus.reason==HeadCameraStop::sceneUnavailable;
        const bool avatarPanel=session.controllerFrame.avatarEditor&&!session.manualScreenSelected;
        const bool plannedAvatar=avatarPanel&&cameraStatus.reason==HeadCameraStop::sceneUnavailable;
        const bool plannedNativeCanvas=session.controllerFrame.nativeSceneCanvas
            &&cameraStatus.reason==HeadCameraStop::sceneUnavailable;
        // The native fade can precede the loading/editor owner by several
        // frames. Keep only a previously admitted, clear stereo scene across
        // that identified handoff; failed camera/pose transactions still clear it.
        if(plannedLoading||plannedAvatar||plannedNativeCanvas||(haveSurround&&!nativeSceneClear()&&cameraStatus.active&&!cameraStatus.suspended))
            surroundPanelPending=true;
        const bool plannedGap=surroundPanelPending&&cameraStatus.reason==HeadCameraStop::sceneUnavailable;
        if(session.manualScreenSelected
           ||(haveSurround&&surroundReferenceEpoch!=session.referenceEpoch)
           ||(!mayRetainStereoSurround(cameraStatus)&&!plannedLoading&&!plannedAvatar&&!plannedNativeCanvas&&!plannedGap)){
            if(surroundTransition)screenPose=recenteredScreen(trackedHead,config.distanceMeters);
            haveSurround=false;surroundFrames={};surroundTransition=false;surroundPanelPending=false;
        }
        if(session.manualScreenSelected)surroundTransition=false;
        else if(leavingMenu&&haveSurround){
            // Closing Pause can rebind the source epoch/camera between XR
            // samples. Retain its last stereo image until the new gameplay
            // pair arrives, without overlaying an old loading-screen quad.
            surroundTransition=true;surroundWithScreen=false;
        }
        else if(haveSurround&&!cameraStatus.active&&!surroundTransition){
            surroundTransition=true;surroundWithScreen=true;screenPose=recenteredScreen(trackedHead,config.distanceMeters);
        }
        if(surroundTransition&&(plannedLoading||plannedNativeCanvas))surroundWithScreen=true;
        if(avatarPanel){
            if(!avatarPanelAnchored&&tracking&&stereoTracked){
                const float tilt=session.controllerFrame.menuQuadTilt*.00872664626f;
                screenPose=compose(trackedHead,Pose{{std::sin(tilt),0,0,std::cos(tilt)},
                    {0,-.05f,-session.controllerFrame.menuQuadDistance}});
                avatarPanelAnchored=true;
            }
        }else avatarPanelAnchored=false;
        if(cameraStatus.awaitingPlayer)menuReturnPending=true;
        else if(!cameraStatus.active&&!cameraStatus.pending)menuReturnPending=false;
        if(frame.shouldRender&&consumer.frame().sequence){
            // A pending activation has no accepted scene camera yet. Keep the
            // live native startup/menu pixels visible until the first camera
            // is accepted; boot can report an on-foot player before any scene
            // is drawn. An active camera still owns tracking-loss recovery.
            if(!cameraStatus.active){
                auto* pixels=avatarPanel?avatarCanvas.crop(session.device.Get(),session.context.Get(),consumer.texture()):consumer.texture();
                if(pixels)screen.upload(pixels,consumer.frame());acceptedStereo.clear();
                // The first title/cabin activation also starts on this screen.
                // Keep it until the first complete stereo pair is submitted;
                // awaitingPlayer alone only covered returns from native menus.
                menuReturnPending=screen.ready;
            }
            else if(mayAcceptNewStereoPair(cameraStatus)){
                const auto metadata=consumer.eyes();
                const bool trackedPlayer=tracking&&stereoTracked&&session.focused&&!session.manualScreenSelected;
                auto delivery=session.gzInput.enabled
                    ?gzDeliveryOwner(session.gzInput,cameraStatus,session.controllerFrame,trackedPlayer)
                    :trackedDeliveryOwner(cameraStatus,session.controllerFrame,trackedPlayer,false);
                if(acceptedStereo.canAccept(metadata,consumer.frame().epoch,cameraStatus.activation,
                    steadyMilliseconds(),session.referenceEpoch,delivery)){
                    // Acquire/wait BOTH eyes before releasing either new image.
                    // Backpressure retains the preceding complete pair instead
                    // of advancing one swapchain and invalidating that pair.
                    const bool leftReady=leftEye.prepare(consumer.texture(),consumer.frame(),0);
                    const bool rightReady=rightEye.prepare(consumer.texture(),consumer.frame(),1);
                    if(leftReady&&rightReady&&metadata[0].delivery.complete()){
                        // Native updates can run during swapchain acquisition.
                        const auto current=headCamera().status();
                        const bool sameScene=trackedPlayer&&current.activation==cameraStatus.activation;
                        if(session.gzInput.enabled)
                            delivery=gzDeliveryOwner(gzInputState(),current,session.controllerFrame,sameScene);
                        else{
                            const auto menu=nativeMenuOpen();
                            delivery=trackedDeliveryOwner(current,session.controllerFrame,sameScene&&nativeCabinPlay()
                                &&menu&&*menu==current.nativeMenuOpen&&!nativePauseMenuOpen()
                                &&current.nativeIdroidOpen==nativeIdroidOpen(),false);
                        }
                    }
                    const auto acceptedAt=steadyMilliseconds();
                    if(leftReady&&rightReady&&acceptedStereo.accept(metadata,consumer.frame().epoch,cameraStatus.activation,
                            acceptedAt,session.referenceEpoch,delivery)){
                        delayedSource=acceptedAt-metadata[0].sampleTime>freshEyeAgeMs?metadata[0].sourceSequence:0;
                        if(!delayedSource)acceptOpticNativeLightingFrame(metadata);
                        publishStereoScreens(eyeScreens,consumer.texture(),consumer.frame());
                        liveImage=consumer.frame();
                        // The loading panel moved nearer while the frozen scene
                        // was retained. Restore its normal distance before
                        // clearing that state, or a later menu uses theatre
                        // dimensions on the old near plane and crops its edges.
                        if(surroundTransition)screenPose=recenteredScreen(trackedHead,config.distanceMeters);
                        surroundTransition=false;
                        if(nativeSceneClear()&&!session.controllerFrame.loading&&!avatarPanel){
                            surroundPanelPending=false;
                            // These swapchains are independent of live eyes:
                            // retail fades must never overwrite the retained bed.
                            const auto cacheAt=steadyMilliseconds();
                            // A late player image must not add two blur passes
                            // to an already backlogged GPU on every delivery.
                            if(!haveSurround||cacheAt-surroundCachedAt>=(delayedSource?500u:100u)){
                                const bool frozenLeftReady=frozenLeft.prepare(consumer.texture(),consumer.frame(),0);
                                const bool frozenRightReady=frozenRight.prepare(consumer.texture(),consumer.frame(),1);
                                if(frozenLeftReady&&frozenRightReady){
                                    publishStereoScreens(frozenScreens,consumer.texture(),consumer.frame());
                                    surroundFrames=metadata;surroundImage=consumer.frame();haveSurround=true;
                                    surroundReferenceEpoch=session.referenceEpoch;surroundCachedAt=cacheAt;
                                }
                            }
                        }
                    }
                }
            }
        }
        const auto stageUploadDone=XrStageDiagnostics::Clock::now();
        const auto retainedBeforeSubmission=retainedStereoFrames;
        const auto uploadDone=steadyMilliseconds();
        const bool cameraTransition=!session.manualScreenSelected&&anchored&&tracking&&stereoTracked
            &&cameraStatus.active&&!cameraStatus.suspended&&!cameraStatus.nativeMenuOpen
            &&mayRetainStereoSurround(cameraStatus)
            &&acceptedStereo.transitionPresentable(consumer.frame().epoch,cameraStatus.activation,
                cameraStatus.sceneTransitionActivation,session.referenceEpoch,uploadDone);
        XrCompositionLayerQuad quad{XR_TYPE_COMPOSITION_LAYER_QUAD};
        quad.space=session.local;quad.eyeVisibility=XR_EYE_VISIBILITY_BOTH;quad.pose=toXr(screenPose);
        quad.subImage.swapchain=screen.handle;
        quad.subImage.imageRect.extent={static_cast<int32_t>(screen.width),static_cast<int32_t>(screen.height)};
        // Keep the configured distance, but fit automatic native panels into
        // BOTH asymmetric eye frusta. A theatre-wide quad cropped loading
        // prompts even at neutral gaze. Manual screen mode keeps its sizing.
        const float sourceAspect=screen.sourceHeight?static_cast<float>(screen.sourceWidth)/screen.sourceHeight:16.f/9.f;
        float screenWidth=avatarPanel?session.controllerFrame.menuQuadWidth:config.widthMeters;
        if(!session.manualScreenSelected&&(session.controllerFrame.frontEnd||menuReturnPending)){
            float eyeRadius{};
            for(const auto& eye:trackedViews){
                const auto offset=eye.pose.position-trackedHead.position;
                eyeRadius=std::max(eyeRadius,std::sqrt(dot(offset,offset)));
            }
            const float screenDistance=avatarPanel?session.controllerFrame.menuQuadDistance:config.distanceMeters;
            if(const auto fitted=fittedScreenWidth(screenWidth,screenDistance,sourceAspect,
                {trackedViews[0].fov,trackedViews[1].fov},eyeRadius))screenWidth=*fitted;
        }
        quad.size={screenWidth,screenWidth/sourceAspect};
        const auto* layer=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&quad);
        std::array<XrCompositionLayerProjectionView,2> projectionViews{{{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW},{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}}};
        XrCompositionLayerProjection projection{XR_TYPE_COMPOSITION_LAYER_PROJECTION};projection.space=session.local;
        projection.viewCount=2;projection.views=projectionViews.data();
        // Select one complete pair before computing crops. A live fallback
        // must never use the swapchains or poses of an unavailable surround.
        const bool useFrozen=tracking&&surroundTransition&&haveSurround&&frozenLeft.ready&&frozenRight.ready
            &&frozenLeft.copied==surroundImage&&frozenRight.copied==surroundImage;
        const bool liveReady=liveImage.sequence&&leftEye.ready&&rightEye.ready
            &&leftEye.copied==liveImage&&rightEye.copied==liveImage;
        const auto& selectedEyes=useFrozen?surroundFrames:eyeFrames;
        const auto& selectedScreens=useFrozen?frozenScreens:eyeScreens;
        bool regionsValid=true;
        for(size_t n=0;n<2;++n){auto& v=projectionViews[n];const auto& sourceEye=selectedEyes[n];
            const auto* sourceScreen=selectedScreens[n];
            // The centered source covers the full native sky. Select this
            // eye's requested angular region without stretching or changing
            // its rays. Optical zoom is already inside the world-space lens.
            const auto region=eyeImageRegion(sourceEye.view.fov,sourceEye.displayFov,
                sourceScreen->width,sourceScreen->height);
            if(!region){regionsValid=false;continue;}
            v.pose=toXr(sourceEye.view.pose);v.fov={region->fov.left,region->fov.right,
                region->fov.up,region->fov.down};
            v.subImage.swapchain=sourceScreen->handle;
            v.subImage.imageRect.offset={region->x,region->y};
            v.subImage.imageRect.extent={region->width,region->height};
            if(!layoutLogged)log("XR eye "+std::to_string(n)+" image crop="
                +std::to_string(region->x)+","+std::to_string(region->y)+","
                +std::to_string(region->width)+"x"+std::to_string(region->height));
        }
        if(regionsValid)layoutLogged=true;
        XrFrameEndInfo end{XR_TYPE_FRAME_END_INFO};end.displayTime=frame.predictedDisplayTime;end.environmentBlendMode=XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
        const std::array<const XrCompositionLayerBaseHeader*,2> transitionLayers{
            reinterpret_cast<const XrCompositionLayerBaseHeader*>(&projection),
            reinterpret_cast<const XrCompositionLayerBaseHeader*>(&quad)};
        if(frame.shouldRender){
            if(regionsValid&&(useFrozen||(cameraTransition&&!surroundTransition&&liveReady))){
                // A cinematic cut carries only the already uploaded stereo
                // image and its original poses. It never adds a native quad.
                end.layerCount=useFrozen&&surroundWithScreen&&screen.ready?2u:1u;end.layers=transitionLayers.data();
                ++projectionFrames;++retainedStereoFrames;
                if(cameraTransition&&!surroundTransition)++windowCameraTransitions;
            }else if(cameraStatus.active){
                // A runtime/producer stall freezes the last accepted scene;
                // it must not alternate that scene with black every 500 ms.
                // Reproject its ORIGINAL poses/FOVs while ownership is valid.
                // Missing head/view validity also retains this exact pair:
                // invalid current poses never replace its valid source poses.
                // New source admission still requires freshness above, and a
                // reference-space change invalidates the retained coordinates.
                const auto presentAt=steadyMilliseconds();
                const bool freshEyes=readyEyePair(eyeFrames,cameraStatus.activation,presentAt);
                const auto imageTime=std::min(eyeFrames[0].sampleTime,eyeFrames[1].sampleTime);
                const bool trackedHandoff=tracking&&stereoTracked&&anchored&&!surroundTransition
                    &&(session.gzWeaponHandoff.mayRetain(cameraStatus,presentAt,imageTime)
                       ||(session.focused&&!session.manualScreenSelected&&mayRetainGzMap(
                            session.gzInput,cameraStatus,session.controllerFrame,eyeFrames[0],presentAt))
                       ||session.continueHandoff.mayRetain(cameraStatus,presentAt,imageTime));
                if(liveReady&&regionsValid&&(mayReprojectAcceptedStereo(cameraStatus,leavingTrackedTitle)||trackedHandoff)
                   &&acceptedStereo.presentable(consumer.frame().epoch,cameraStatus.activation,presentAt,session.referenceEpoch)){
                    layer=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&projection);end.layerCount=1;end.layers=&layer;++projectionFrames;
                    if(!freshEyes||cameraStatus.suspended)++retainedStereoFrames;
                    menuReturnPending=false;
                }else if(anchored&&screen.ready&&mayPresentPendingMenu(cameraStatus,menuReturnPending,tracking&&stereoTracked)){
                    // Keep the last native menu quad until this return has a
                    // complete new stereo pair. Never use old gameplay eyes or
                    // fall back to a screen after gameplay tracking is lost.
                    end.layerCount=1;end.layers=&layer;++stats.submittedScreens;++windowPendingMenu;
                }
            }else if(tracking&&anchored&&screen.ready){end.layerCount=1;end.layers=&layer;++stats.submittedScreens;}
        }
        XrCompositionLayerQuad controlsQuad{XR_TYPE_COMPOSITION_LAYER_QUAD};
        XrCompositionLayerQuad textQuad{XR_TYPE_COMPOSITION_LAYER_QUAD};
        std::array<const XrCompositionLayerBaseHeader*,4> composedLayers{};
        if(frame.shouldRender&&end.layerCount&&session.controlsEditor.visible()){
            const auto& editor=session.controlsEditor.frame();
            if(auto* pixels=controlsPanel.draw(session.device.Get(),session.context.Get(),editor,session.controlsPath.parent_path())){
                controlsScreen.upload(pixels,{session.presentationEpoch,++controlsPanelSequence});
                if(controlsScreen.ready){
                    controlsQuad.space=session.local;controlsQuad.eyeVisibility=XR_EYE_VISIBILITY_BOTH;
                    controlsQuad.pose=toXr(editor.panel);controlsQuad.size={1.2f,.75f};
                    controlsQuad.subImage.swapchain=controlsScreen.handle;
                    controlsQuad.subImage.imageRect.extent={static_cast<int32_t>(controlsScreen.width),static_cast<int32_t>(controlsScreen.height)};
                    for(uint32_t n=0;n<end.layerCount;++n)composedLayers[n]=end.layers[n];
                    composedLayers[end.layerCount++]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&controlsQuad);
                    end.layers=composedLayers.data();
                }
            }else {session.controlsEditor.close();log("VR controls editor closed: panel pixels unavailable");}
        }
        bool textPanelSubmitted{};
        const auto keyboard=session.controllerFrame.studio;
        if(frame.shouldRender&&end.layerCount&&tracking&&stereoTracked&&session.focused
            &&keyboard&&keyboard->available&&keyboard->keyboardOnly&&nativeProfileMenuActive()){
            if(auto* pixels=textPanel.draw(session.device.Get(),session.context.Get(),*keyboard)){
                textScreen.upload(pixels,{session.presentationEpoch,++textPanelSequence});
                if(textScreen.ready){
                    textQuad.space=session.local;textQuad.eyeVisibility=XR_EYE_VISIBILITY_BOTH;
                    // The 11 x 4 cells cover the same LOCAL key centers and
                    // 43 mm hit targets used by the controller ray test.
                    textQuad.pose=toXr(compose(keyboard->keyboard,Pose{{},{0,-.045f,0}}));
                    textQuad.size={.495f,.18f};textQuad.subImage.swapchain=textScreen.handle;
                    textQuad.subImage.imageRect.extent={static_cast<int32_t>(textScreen.width),static_cast<int32_t>(textScreen.height)};
                    for(uint32_t n=0;n<end.layerCount;++n)composedLayers[n]=end.layers[n];
                    composedLayers[end.layerCount++]=reinterpret_cast<const XrCompositionLayerBaseHeader*>(&textQuad);
                    end.layers=composedLayers.data();textPanelSubmitted=true;
                }
            }
        }
        const auto stageEndFrameStart=XrStageDiagnostics::Clock::now();
        const auto endFrameResult=xrEndFrame(session.handle,&end);
        const auto stageEndFrameDone=XrStageDiagnostics::Clock::now();
        xrCheck(endFrameResult,"Submit XR frame");guard.ended=true;
        publishNativeTextPanel(textPanelSubmitted,session.presentationEpoch,session.referenceEpoch,cameraStatus.activation);
        // xrEndFrame often completes the cache copy/release on the XR device.
        // Return only GPU-complete shared slots before the next xrWaitFrame;
        // delaying this poll until acquisition starves the native producer.
        // This changes neither cached pixels nor their source pose metadata.
        consumer.poll();
        const auto stageSubmitDone=XrStageDiagnostics::Clock::now();
        const auto submitDone=steadyMilliseconds();
        const bool recordedStereo=end.layerCount&&layer==reinterpret_cast<const XrCompositionLayerBaseHeader*>(&projection);
        const bool recordable=!useFrozen&&(recordedStereo?consumer.frame().sequence&&consumer.eyes()[1].sourceSequence==eyeFrames[1].sourceSequence
            :end.layerCount&&consumer.frame().sequence&&!cameraStatus.active&&!cameraStatus.pending);
        video.frame(session.device.Get(),session.context.Get(),recordable?consumer.texture():nullptr,recordedStereo?1u:0u,
            recordedStereo?&consumer.eyes()[1]:nullptr,consumer.frame());
        const auto stageCycleDone=XrStageDiagnostics::Clock::now();
        const auto cycleEnd=steadyMilliseconds();
        // All normal running-session cycles, including menus and missing
        // tracking. Wait isolates xrWaitFrame; other stages include their
        // intervening bookkeeping. Total also includes event polling and
        // optional recording. Counters are diagnostics, not a no-drops gate.
        stageDiagnostics.record({stageWaitDone-stageWaitStart,stageTrackingDone-stageWaitDone,
            stageConsumeDone-stageTrackingDone,stageUploadDone-stageConsumeDone,
            stageSubmitDone-stageUploadDone,stageCycleDone-now},frame.predictedDisplayPeriod);
        bool submittedProjection{},submittedQuad{};
        for(uint32_t index=0;index<end.layerCount;++index){
            submittedProjection|=end.layers[index]->type==XR_TYPE_COMPOSITION_LAYER_PROJECTION;
            submittedQuad|=end.layers[index]->type==XR_TYPE_COMPOSITION_LAYER_QUAD;
        }
        submissionTiming.record(
            std::chrono::duration_cast<std::chrono::nanoseconds>(stageEndFrameStart-stageUploadDone).count(),
            std::chrono::duration_cast<std::chrono::nanoseconds>(stageEndFrameDone-stageEndFrameStart).count(),
            frame.predictedDisplayPeriod,end.layerCount,submittedProjection,submittedQuad,
            retainedStereoFrames!=retainedBeforeSubmission);
        ++windowFrames;
        if(!frame.shouldRender)++windowNoRender;
        else if(!tracking)++windowNoTracking;
        const bool noLayers=frame.shouldRender&&!end.layerCount;
        if(noLayers)++windowNoLayers;
        if(submitDone-uploadDone>100)++windowSlowSubmit;
        if(recordedStereo&&uploadDone>=eyeFrames[0].sampleTime){
            const auto age=uploadDone-eyeFrames[0].sampleTime;
            windowMaxImageAge=std::max(windowMaxImageAge,age);
            if(age>500)++windowLongRetention;
        }
        // Cover every presentation mode, including Pause/loading and tracking
        // loss. The stereo-only counter below cannot see those blank frames.
        // Record the transition, with a bounded reminder during a long gap.
        if(noLayers&&(!priorNoLayers||submitDone-lastEmptyLog>=1000)){
            lastEmptyLog=submitDone;
            const auto& selected=selectedEyes;
            log("XR no layers frame="+std::to_string(stats.frames)
                +" head_flags="+std::to_string(head.locationFlags)+" view_flags="+std::to_string(viewState.viewStateFlags)
                +" head_fault="+std::to_string(headFault)
                +" active="+std::to_string(cameraStatus.active)+" pending="+std::to_string(cameraStatus.pending)
                +" suspended="+std::to_string(cameraStatus.suspended)+" reason="+std::to_string(static_cast<int>(cameraStatus.reason))
                +" rig_reject="+std::to_string(cameraStatus.rigRejectFlags)+" rig_age_ms="+std::to_string(cameraStatus.rigAgeMs)
                +" anchored="+std::to_string(anchored)+" screen="+std::to_string(screen.ready)
                +" surround="+std::to_string(haveSurround)+","+std::to_string(surroundTransition)
                +" regions="+std::to_string(regionsValid)+" eyes="+std::to_string(leftEye.ready)+","+std::to_string(rightEye.ready)
                +" source="+std::to_string(selected[0].sourceSequence)+","+std::to_string(selected[1].sourceSequence)
                +" age_before_submit_ms="+std::to_string(uploadDone>=selected[0].sampleTime?uploadDone-selected[0].sampleTime:0)
                +" epoch="+std::to_string(eyeEpoch)+" activation="+std::to_string(cameraStatus.activation)
                +" source_activation="+std::to_string(selected[0].activation)
                +" menu_generation="+std::to_string(cameraStatus.menuGeneration)
                +" source_menu="+std::to_string(selected[0].delivery.menuGeneration)
                +" source_tagged="+std::to_string(selected[0].delivery.complete())
                +" source_handset="+std::to_string(selected[0].delivery.handheld)
                +" handset="+std::to_string(cameraStatus.nativeIdroidOpen)
                +" gz_field="+std::to_string(session.gzInput.menu&&!session.gzInput.menu->idroid&&!session.gzInput.menu->pause)
                +" gz_owner="+std::to_string(session.gzInput.playerOwner&&session.gzInput.playerOwner==cameraStatus.sourcePlayerOwner
                    &&session.gzInput.camera==cameraStatus.sourceCamera)
                +" live_pair="+std::to_string(liveReady)
                +" scene_transition="+std::to_string(cameraStatus.sceneTransitionActivation));
        }
        priorNoLayers=noLayers;
        if(cycleEnd-cycleStart>100)log("XR slow frame ms: wait="+std::to_string(waitDone-cycleStart)
            +" tracking="+std::to_string(trackingDone-waitDone)+" consume="+std::to_string(consumeDone-trackingDone)
            +" upload="+std::to_string(uploadDone-consumeDone)+" submit="+std::to_string(submitDone-uploadDone)
            +" recording="+std::to_string(cycleEnd-submitDone));
        const bool emptyStereo=frame.shouldRender&&tracking&&cameraStatus.active&&!end.layerCount;
        if(!performanceAt)performanceAt=cycleEnd;
        if(cameraStatus.active&&frame.shouldRender){
            ++windowSubmissions;
            if(emptyStereo)++windowEmpty;
            if(end.layerCount&&layer==reinterpret_cast<const XrCompositionLayerBaseHeader*>(&projection)
               &&eyeFrames[0].sourceSequence!=lastProjectionSource){
                ++windowNewPairs;lastProjectionSource=eyeFrames[0].sourceSequence;
                if(lastProjectionSource==delayedSource)++windowDelayedPairs;
            }
        }
        if(cycleEnd-performanceAt>=5000){
            const double seconds=static_cast<double>(cycleEnd-performanceAt)/1000.0;
            stageDiagnostics.report();
            try{log(submissionTiming.summary());}catch(...){}
            submissionTiming={};
            log("XR presentation frames="+std::to_string(windowFrames)+" no_render="+std::to_string(windowNoRender)
                +" no_tracking="+std::to_string(windowNoTracking)+" no_layers="+std::to_string(windowNoLayers)
                +" slow_submit="+std::to_string(windowSlowSubmit)+" retained_over_500ms="+std::to_string(windowLongRetention)
                +" max_image_age_ms="+std::to_string(windowMaxImageAge)
                +" delayed_pairs="+std::to_string(windowDelayedPairs)
                +" pending_menu_frames="+std::to_string(windowPendingMenu)
                +" camera_transition_frames="+std::to_string(windowCameraTransitions));
            if(windowSubmissions)log("XR performance runtime_hz="+std::to_string(frame.predictedDisplayPeriod>0?1e9/static_cast<double>(frame.predictedDisplayPeriod):0)
                +" submissions_fps="+std::to_string(static_cast<double>(windowSubmissions)/seconds)
                +" new_pairs_fps="+std::to_string(static_cast<double>(windowNewPairs)/seconds)
                +" repeated_or_empty="+std::to_string(windowSubmissions-windowNewPairs)+" empty="+std::to_string(windowEmpty));
            performanceAt=cycleEnd;windowSubmissions=windowNewPairs=windowEmpty=0;
            windowFrames=windowNoRender=windowNoTracking=windowNoLayers=windowSlowSubmit=0;
            windowLongRetention=windowMaxImageAge=windowCameraTransitions=windowDelayedPairs=windowPendingMenu=0;
        }
        if(emptyStereo){
            ++emptyStereoFrames;
            if(!priorEmptyStereo){
                const auto tick=steadyMilliseconds();
                log("XR stereo waiting: suspended="+std::to_string(cameraStatus.suspended)+" regions="+std::to_string(regionsValid)
                    +" source="+std::to_string(eyeFrames[0].sourceSequence)+","+std::to_string(eyeFrames[1].sourceSequence)
                    +" age_ms="+std::to_string(tick>=eyeFrames[0].sampleTime?tick-eyeFrames[0].sampleTime:0)
                    +" activation="+std::to_string(cameraStatus.activation));
            }
        }
        priorEmptyStereo=emptyStereo;
        if(stats.frames%300==0)log("XR frames="+std::to_string(stats.frames)+" theatre submissions="+std::to_string(stats.submittedScreens)
            +" projection submissions="+std::to_string(projectionFrames)+" captured frames="+std::to_string(stats.sourceFrames)
            +" empty stereo="+std::to_string(emptyStereoFrames)+" retained stereo="+std::to_string(retainedStereoFrames));
    }
    log("OpenXR frame loop stopped; releasing graphics resources");
    return stats;
}
}
