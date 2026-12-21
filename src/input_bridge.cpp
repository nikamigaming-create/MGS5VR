#include "mgs5vr/input_bridge.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
namespace mgs5vr {
float FootReleaseStop::movementScale(uintptr_t owner,bool eligible,bool moving,uint64_t time,float distance) noexcept{
    if(!eligible||!owner){*this={};return 1.f;}
    if(owner!=owner_){*this={};owner_=owner;}
    if(moving){lastMove_=time;release_=0;carry_=0;return 1.f;}
    if(!release_&&lastMove_&&time>=lastMove_&&time-lastMove_<=100)release_=time;
    if(!release_||time<release_||time-release_>900||!(distance>0.f))return 1.f;
    constexpr float maximumCarry=.065f;
    const auto admitted=std::min(distance,std::max(0.f,maximumCarry-carry_));
    carry_+=admitted;
    return admitted/distance;
}
namespace { std::atomic_bool loadingPromptConfirm{},physicalGamepad{}; }
bool nativeGamepadActive() noexcept{return physicalGamepad.load();}
void setNativeGamepadActive(bool active) noexcept{physicalGamepad.store(active);}
bool gamepadHasIntent(GamepadSample p) noexcept{
    return p.buttons||p.leftTrigger>30||p.rightTrigger>30
        ||std::abs(int(p.leftX))>7849||std::abs(int(p.leftY))>7849
        ||std::abs(int(p.rightX))>8689||std::abs(int(p.rightY))>8689;
}
bool GamepadOwnership::update(bool connected,GamepadSample native,bool xrAvailable,bool xrIntent) noexcept{
    if(!connected)native_=false;
    else if(!connected_||!xrAvailable||gamepadHasIntent(native))native_=true;
    else if(xrIntent&&!priorXrIntent_)native_=false;
    connected_=connected;priorXrIntent_=xrAvailable&&xrIntent;
    return native_;
}
void applyOnFootActions(GamepadSample& sample,bool& weaponReady,OnFootActions actions){
    constexpr uint16_t run=0x0040,stance=0x1000,carry=0x2000,diveOrSwitch=0x4000;
    if(actions.run)sample.buttons|=run;
    if(actions.dive||actions.stance||actions.pickupCarry){
        sample.leftTrigger=sample.rightTrigger=0;
        weaponReady=false;
        // A simultaneous down-stick/click should dive, not request two stances.
        if(actions.dive)sample.buttons|=diveOrSwitch;
        else if(actions.stance)sample.buttons|=stance;
        else sample.buttons|=carry;
    }else if(actions.switchWeapon&&weaponReady){
        sample.buttons|=diveOrSwitch;
    }
}
std::array<float,2> crouchedMoveAxis(std::array<float,2> stick) noexcept {
    const float magnitude=std::hypot(stick[0],stick[1]);
    constexpr float precisionStart=.35f,precisionEnd=.55f,normalGait=.80f;
    if(magnitude<=precisionStart||magnitude>=normalGait)return stick;
    // Keep the native movement threshold reachable. In the live game .31
    // failed to start crouched movement and .35 moved, so soften the range
    // above .35 without sending an early stop or changing the stick bearing.
    constexpr float precisionOutput=.37f;
    const float mapped=magnitude<precisionEnd
        ?std::lerp(precisionStart,precisionOutput,(magnitude-precisionStart)/(precisionEnd-precisionStart))
        :std::lerp(precisionOutput,normalGait,(magnitude-precisionEnd)/(normalGait-precisionEnd));
    const float scale=mapped/magnitude;
    return {stick[0]*scale,stick[1]*scale};
}
float SnapTurn::update(float x,float y,bool available){
    if(!available||!std::isfinite(x)||!std::isfinite(y)){armed_=false;return 0;}
    if(std::abs(x)<.35f&&std::abs(y)<.35f){armed_=true;return 0;}
    if(std::abs(y)>=.7f&&std::abs(y)>=std::abs(x)){armed_=false;return 0;}
    if(!armed_||std::abs(x)<.7f||std::abs(x)<=std::abs(y))return 0;
    armed_=false;
    // FOX camera forward/right are +Z/-X: right is a negative world-Y turn.
    return x>0?-.523598776f:.523598776f;
}
int16_t NativeSmoothTurn::update(float x,float y,bool available){
    if(!available||!std::isfinite(x)||!std::isfinite(y)){armed_=false;return 0;}
    if(std::abs(x)<.18f&&std::abs(y)<.18f){armed_=true;return 0;}
    if(std::abs(y)>=.7f&&std::abs(y)>=std::abs(x)){armed_=false;return 0;}
    if(!armed_||std::abs(x)<.18f)return 0;
    return static_cast<int16_t>(std::clamp(x,-1.f,1.f)*32767);
}
bool mountedViewOwnsRightStick(TravelMode mode,bool rigInput,bool nativeExclusive,bool stickNavigation) noexcept{
    return rigInput&&!nativeExclusive&&!stickNavigation
        &&(mode==TravelMode::horse||mode==TravelMode::vehicle||mode==TravelMode::nativeAction);
}
TravelMode travelModeFromPlayerStatus(const std::array<uint32_t,5>& flags,uint16_t ridden,uint16_t nativeAction) noexcept{
    const auto status=[&](unsigned bit){return (flags[bit/32]&(1u<<(bit%32)))!=0;};
    if(status(37))return TravelMode::unknown;
    if(status(26))return TravelMode::vehicle;
    if(status(25))return TravelMode::horse;
    // D-Walker sets neither ON_VEHICLE nor ON_HORSE and retains its entry
    // stance. Keep walking/weapon button meanings, with native mounted aim;
    // car pedals and steering-wheel remapping do not apply to this mount.
    if(walkerGearMounted(ridden))return TravelMode::nativeAction;
    // BEHIND clears NORMAL_ACTION too, but wall cover still uses the player's
    // handheld gun and physical aim. Treating it as a stationary weapon drops
    // that rig and routes the right stick into native action aiming.
    const bool operatorPosture=status(4)||(status(5)&&stationaryWeaponAction(nativeAction));
    if(!status(7)&&operatorPosture&&status(145)&&!status(90)&&!status(134)
       &&!status(87)&&!status(88)&&!status(83)&&!status(58)&&!status(56)&&!status(59))
        return TravelMode::nativeAction;
    return TravelMode::onFoot;
}
LocomotionInput RigLocomotion::update(GamepadSample sample,bool available,uint64_t time){
    constexpr uint16_t sprint=0x0040,dive=0x4000,stance=0x1000;
    if(time<lastTime_)suspend();
    lastTime_=time;
    if(!available){
        armed_=false;direction_=0;pulseUntil_=0;clickReleaseRequired_=true;
        return {sample,false};
    }
    const bool click=(sample.buttons&sprint)!=0;
    sample.buttons&=~sprint;
    if(!click)clickReleaseRequired_=false;
    if(click&&!clickReleaseRequired_)sample.buttons|=dive;
    const int sx=sample.rightX,sy=sample.rightY;
    const bool neutral=std::abs(sx)<11468&&std::abs(sy)<11468;
    if(neutral&&time>=pulseUntil_){armed_=true;direction_=0;}
    if(armed_&&std::abs(sy)>22937&&std::abs(sy)>std::abs(sx)){
        direction_=sy>0?1:-1;armed_=false;pulseUntil_=time+100;
    }
    const bool held=direction_&&sy*direction_>14745&&std::abs(sy)>std::abs(sx);
    const bool active=direction_&&(held||time<pulseUntil_);
    if(active)sample.buttons|=direction_>0?sprint:stance;
    if(!active)direction_=0;
    // Stance changes must not become the native aiming-mode A action.
    if(active&&direction_<0)sample.leftTrigger=0;
    return {sample,active&&direction_<0};
}
WheelSample WheelSteering::update(Pose tracked,Pose contact,bool available,bool squeeze,uint64_t time,uint64_t epoch,
                                 Vec3 forward,float fullLockDegrees,float initialAxis){
    if(!available||!valid(tracked)||!valid(contact)||!epoch){reset();held_=squeeze;return {};}
    if(time<time_||epoch!=epoch_){reset();held_=squeeze;}
    time_=time;epoch_=epoch;
    if(!squeeze){held_=gripped_=false;return {};}
    const auto separation=tracked.position-contact.position;
    bool engaged{};
    if(!held_&&dot(separation,separation)<.04f&&valid(Pose{{},forward})&&std::abs(dot(forward,forward)-1)<.01f){
        gripped_=engaged=true;start_=tracked;axis_=forward;
        initialAxis_=std::isfinite(initialAxis)?std::clamp(initialAxis,-1.f,1.f):0.f;
        fullLockRadians_=std::clamp(std::isfinite(fullLockDegrees)?fullLockDegrees:35.f,15.f,90.f)*.01745329252f;
    }
    held_=true;
    const auto travel=tracked.position-start_.position;
    if(dot(travel,travel)>.36f)gripped_=false;
    if(!gripped_)return {};
    auto rotation=compose(Pose{tracked.orientation,{}},inverse(Pose{start_.orientation,{}})).orientation;
    if(rotation.w<0)rotation={-rotation.x,-rotation.y,-rotation.z,-rotation.w};
    // Signed twist in LOCAL around the forward axis captured at acquisition.
    // Engine +Z versus XR -Z cannot invert steering; subsequent head turns
    // cannot rotate the steering basis. Grip pitch does not create a singularity.
    const float angle=2*std::atan2(dot(Vec3{rotation.x,rotation.y,rotation.z},axis_),rotation.w);
    const float axis=std::clamp(initialAxis_+angle/fullLockRadians_,-1.f,1.f);
    return {std::abs(axis)<.035f?0.f:axis,true,engaged,time};
}
void WheelMailbox::publish(WheelSample sample){std::lock_guard lock(mutex_);sample_=sample;}
WheelSample WheelMailbox::read(uint64_t time) const{std::lock_guard lock(mutex_);return time>=sample_.time&&time-sample_.time<=100?sample_:WheelSample{};}
WheelMailbox& wheelMailbox(){static WheelMailbox box;return box;}
void MountedAimMailbox::publish(MountedAimSample sample){std::lock_guard lock(mutex_);sample_=sample;}
MountedAimSample MountedAimMailbox::read(uint64_t time) const{
    std::lock_guard lock(mutex_);
    return time>=sample_.time&&time-sample_.time<=100?sample_:MountedAimSample{};
}
MountedAimMailbox& mountedAimMailbox(){static MountedAimMailbox box;return box;}
void RumbleMailbox::publish(RumbleSample sample){std::lock_guard lock(mutex_);sample_=sample;}
RumbleSample RumbleMailbox::read(uint64_t time) const{std::lock_guard lock(mutex_);return time>=sample_.time&&time-sample_.time<=250?sample_:RumbleSample{};}
RumbleMailbox& rumbleMailbox(){static RumbleMailbox box;return box;}
BinocularInput BinocularHold::update(bool available,bool pressed,uint64_t time){
    constexpr uint64_t holdMilliseconds=300,nativePulseMilliseconds=100;
    if(time<lastTime_)suspend();
    lastTime_=time;
    if(!available){
        if(pressed_)releaseRequired_=pressed;
        pressed_=longSent_=selected_=false;nativeUntil_=0;wasAvailable_=false;
        if(!pressed)releaseRequired_=false;
        return {false,pressed&&!releaseRequired_};
    }
    if(!wasAvailable_){
        wasAvailable_=true;releaseRequired_=pressed;
    }
    if(releaseRequired_){
        if(pressed)return {};
        releaseRequired_=false;
    }
    if(pressed&&!pressed_){
        pressed_=true;longSent_=selected_;pressedAt_=time;nativeUntil_=0;
        if(selected_)selected_=false;
    }
    if(pressed&&pressed_&&!longSent_&&time-pressedAt_>=holdMilliseconds){
        selected_=true;longSent_=true;
    }
    if(!pressed&&pressed_){
        if(!longSent_&&time-pressedAt_<holdMilliseconds)nativeUntil_=time+nativePulseMilliseconds;
        pressed_=longSent_=false;
    }
    return {selected_,time<nativeUntil_};
}
OpticsInput RigOptics::update(GamepadSample raw,bool available,bool held,bool atEye){
    (void)atEye;
    constexpr uint16_t click=0x0080,x=0x4000,menus=0x0030;
    if(!available){
        const bool wasActive=active_||releaseRequired_;
        reset();
        releaseRequired_=wasActive;
    }
    held=held&&available;
    const bool pressed=raw.buttons&click;
    const bool markPressed=held&&(raw.rightTrigger>127||(raw.buttons&x));
    const bool freshMark=markPressed&&!priorMark_;
    priorMark_=markPressed;
    if(held){
        if(std::abs(int(raw.rightX))<6000&&std::abs(int(raw.rightY))<6000)clearArmed_=true;
        const bool clear=clearArmed_&&raw.rightY< -22000&&-int(raw.rightY)>std::abs(int(raw.rightX));
        if(clear)clearArmed_=false;
        if(pressed&&!priorClick_)power_=(power_+1)%2;
        active_=true;releaseRequired_=false;priorClick_=pressed;
        // Retail RB enters an authored camera/animation mode and moves the
        // player's eye anchor. Physical eye relief must not enter that mode;
        // native scanner/intel integration needs its own hand-ray adapter.
        raw.buttons=static_cast<uint16_t>(raw.buttons&menus);
        raw.leftTrigger=raw.rightTrigger=0;raw.rightY=0;
        return {raw,power_?4.f:2.f,true,false,freshMark,clear};
    }
    if(active_)releaseRequired_=true;
    active_=false;priorClick_=pressed;clearArmed_=false;
    if(releaseRequired_){
        const bool neutral=!(raw.buttons&~menus)&&raw.leftTrigger<=24&&raw.rightTrigger<=24;
        releaseRequired_=!neutral;
        if(!neutral)return {GamepadSample{static_cast<uint16_t>(raw.buttons&menus),0,0,raw.leftX,raw.leftY,raw.rightX,0},1,true,false};
    }
    return {raw};
}
CommandsInput RigCommands::update(GamepadSample raw,bool available,uint64_t time,uint64_t drawTime,
                                  uint8_t heldAim,uint8_t heldCqc){
    if(time<lastTime_){reset();releaseRequired_=true;}
    lastTime_=time;
    const bool chord=raw.leftTrigger>127&&(raw.buttons&0x4000);
    const bool freshChord=chord&&!priorChord_;
    priorChord_=chord;
    const bool confirm=raw.rightTrigger>127||(raw.buttons&0x0080);
    const bool neutral=std::abs(int(raw.rightX))<6000&&std::abs(int(raw.rightY))<6000;
    const auto menus=static_cast<uint16_t>(raw.buttons&0x0030);
    carryAim_=carryAim_&&heldAim>24;
    carryCqc_=carryCqc_&&heldCqc>24&&heldAim<=24;
    if(!available||menus)carryAim_=carryCqc_=priorAim_=priorCqc_=false;
    const auto continuing=[&](uint16_t buttons,bool active){
        return CommandsInput{GamepadSample{buttons,static_cast<uint8_t>(carryAim_?heldAim:0),
            static_cast<uint8_t>(carryCqc_?heldCqc:0),raw.leftX,raw.leftY},active,true,carryAim_};
    };
    if(!available&&active_){active_=false;releaseRequired_=true;}
    if(releaseRequired_){
        if(!raw.buttons&&raw.leftTrigger<=24&&raw.rightTrigger<=24&&neutral)releaseRequired_=false;
        return continuing(menus,false);
    }
    if(!available)return {raw};
    if(freshChord&&!active_){
        active_=true;openedAt_=time;confirmHeld_=confirm;stickBlocked_=true;confirmUntil_=0;confirmed_=false;
        carryAim_=priorAim_&&heldAim>127;
        carryCqc_=!priorAim_&&priorCqc_&&heldCqc>24&&heldAim<=24;
    }
    if(!active_)return {raw};
    if(raw.leftTrigger<64||(raw.buttons&0x2000)||menus){
        active_=false;releaseRequired_=true;confirmUntil_=0;
        return continuing(menus,false);
    }
    const bool ready=drawTime>openedAt_&&time>=drawTime&&time-drawTime<=150;
    if(!ready)stickBlocked_=true;
    else if(neutral)stickBlocked_=false;
    if(ready&&!stickBlocked_&&confirm&&!confirmHeld_&&!confirmed_){confirmUntil_=time+100;confirmed_=true;}
    confirmHeld_=confirm;
    auto result=continuing(static_cast<uint16_t>(0x0100|((ready&&time<confirmUntil_)?0x0080:0)),true);
    // Native Call resolves direction and R3 in the same input packet. Keep
    // the selection through its bounded confirm pulse, then consume it even
    // if the user keeps holding the stick after the native menu disappears.
    if(ready&&!stickBlocked_&&(!confirmed_||time<confirmUntil_)){result.gamepad.rightX=raw.rightX;result.gamepad.rightY=raw.rightY;}
    return result;
}
MotionStrike MotionMelee::update(Pose head,Pose hand,bool available,uint64_t time,uint64_t epoch,bool weapon){
    MotionStrike result;
    if(!available||!valid(head)||!valid(hand)||!epoch){reset();return result;}
    // Keep a fixed LOCAL orientation while subtracting head translation. Head
    // rotation by itself must not sweep a stationary controller through targets.
    const auto relative=hand.position-head.position;
    if(!primed_||epoch!=epoch_||time<=previousTime_||time-previousTime_>80){
        reset();previous_=relative;previousContact_=hand.position;previousTime_=time;epoch_=epoch;primed_=true;return result;
    }
    const float seconds=float(time-previousTime_)/1000.f;
    const auto delta=relative-previous_;const float distance=std::sqrt(dot(delta,delta));
    const float speed=distance/seconds;
    const auto physical=hand.position-previousContact_;
    const auto previous=previous_;previous_=relative;previousContact_=hand.position;previousTime_=time;
    const float reach=std::sqrt(dot(relative,relative));
    if(distance>.3f||speed>8.f||reach>(weapon?1.9f:1.15f)||reach<.12f){moving_=striking_=false;latched_=true;return result;}
    if(speed<.45f){moving_=striking_=false;if(time>=cooldownUntil_)latched_=false;return result;}
    const auto forward=rotate(head.orientation,{0,0,-1});
    const bool inFront=dot(relative,forward)>.08f;
    // Forward jabs and downward strikes toward a nearby grounded target both
    // qualify. Return strokes and sweeping across the wrist menu do not.
    const bool outbound=dot(delta,relative)>0&&inFront;
    if(!outbound){moving_=striking_=false;return result;}
    if(striking_){
        if(time-startedAt_>260||speed<.8f){striking_=false;return result;}
        return {true,false,1,head.position+previous,hand.position};
    }
    if(latched_||time<cooldownUntil_)return {false,false,time<cooldownUntil_?1.f:0.f};
    // A head-only duck must not turn a stationary fist into a downward strike.
    if(dot(physical,physical)<seconds*seconds*.8f*.8f){moving_=false;return result;}
    if(!moving_){if(speed<1.15f)return result;moving_=true;start_=previous;startedAt_=time;}
    const auto stroke=relative-start_;
    if(time-startedAt_>260){moving_=false;return result;}
    result.curl=1;
    if(speed>=1.3f&&dot(stroke,stroke)>=.0225f){
        result.strike=result.started=true;result.start=head.position+previous;result.end=hand.position;
        moving_=false;striking_=latched_=true;cooldownUntil_=time+300;
    }
    return result;
}
GamepadSample RigEquipment::update(GamepadSample sample,bool modifier,bool allowOptics,uint64_t time,uint64_t pickerDrawTime){
    constexpr uint16_t a=0x1000,b=0x2000,x=0x4000,y=0x8000,leftClick=0x0040,rightClick=0x0080;
    constexpr uint16_t categories[]{0x0001,0x0002,0x0008,0x0004};
    if(time<lastTime_)reset();
    lastTime_=time;
    const int sx=sample.rightX,sy=sample.rightY;
    const bool neutral=std::abs(sx)<12000&&std::abs(sy)<12000;
    if(neutral&&!wasNeutral_)neutralSince_=time;
    wasNeutral_=neutral;
    const bool centered=neutral&&time-neutralSince_>=80;
    blockedButtons_&=sample.buttons;
    const bool freshUse=(sample.buttons&(a|rightClick))&&!(blockedButtons_&(a|rightClick));
    const bool freshBack=(sample.buttons&b)&&!(blockedButtons_&b);
    if(centered)blockedStick_=false;
    if(modifier&&!active_){
        blockedStick_=true;categoryChosen_=false;waitBrowseNeutral_=true;
        browseLatched_=false;candidateDirection_=-1;useUntil_=0;
    }
    if(modifier){
        blockedButtons_|=sample.buttons&(a|b|x|y|leftClick|rightClick);
        if(sample.buttons&x)sample.buttons|=0x0100;
        if(allowOptics&&(sample.buttons&y))sample.buttons|=0x0200;
        sample.buttons&=~(a|b|x|y|leftClick|rightClick|0x000f);
        sample.rightX=sample.rightY=0;
        if(active_&&freshBack){
            categoryChosen_=false;blockedStick_=!centered;waitBrowseNeutral_=true;
            browseLatched_=false;candidateDirection_=-1;useUntil_=0;
        }
        if(!blockedStick_){
            if(!categoryChosen_){
                if(std::max(std::abs(sx),std::abs(sy))>19660){
                    category_=std::abs(sx)>std::abs(sy)?(sx>0?2u:3u):(sy>0?0u:1u);
                    categoryChosen_=true;waitBrowseNeutral_=true;openedAt_=time;useUntil_=0;
                }
            }else{
                // The expanded native description must have rendered after this
                // category request. Equip/stow animations can defer it; never
                // send early navigation to the gameplay camera in that interval.
                const bool ready=pickerDrawTime>openedAt_&&time>=pickerDrawTime&&time-pickerDrawTime<=150;
                if(!ready){waitBrowseNeutral_=true;browseLatched_=false;candidateDirection_=-1;useUntil_=0;}
                else if(waitBrowseNeutral_){
                    if(centered){waitBrowseNeutral_=false;candidateDirection_=-1;}
                }else if(neutral){
                    if(centered){browseLatched_=false;candidateDirection_=-1;}
                }else if(browseLatched_){
                    sample.rightX=browseX_;sample.rightY=browseY_;
                }else if(std::max(std::abs(sx),std::abs(sy))>19660){
                    // The item picker is an eight-direction radial layout.
                    // One settled flick chooses one card, including diagonals;
                    // thumb wobble cannot select another until centered again.
                    const int direction=(static_cast<int>(std::lround(std::atan2(static_cast<double>(sy),sx)*4/3.141592653589793))+8)%8;
                    if(direction!=candidateDirection_){candidateDirection_=direction;directionSince_=time;}
                    if(time-directionSince_>=60){
                        constexpr int16_t axes[8][2]{{30000,0},{23170,23170},{0,30000},{-23170,23170},
                            {-30000,0},{-23170,-23170},{0,-30000},{23170,-23170}};
                        browseX_=axes[direction][0];browseY_=axes[direction][1];browseLatched_=true;
                        sample.rightX=browseX_;sample.rightY=browseY_;
                    }
                }else candidateDirection_=-1;
            }
        }
        // Holding the trigger alone must not quick-equip the previous category.
        if(categoryChosen_)sample.buttons|=categories[category_];
        if(category_==3&&categoryChosen_&&!waitBrowseNeutral_&&active_&&freshUse)useUntil_=time+100;
    }else{
        useUntil_=0;
        if(active_&&!neutral)blockedStick_=true;
        if(blockedStick_)sample.rightX=sample.rightY=0;
    }
    sample.buttons&=~blockedButtons_;
    if(modifier&&time<useUntil_)sample.buttons|=rightClick;
    active_=modifier;
    return sample;
}
RigInputSample RigInput::update(GamepadSample raw,bool leftGrip,bool rightGrip,TravelMode mode,uint64_t time,uint64_t pickerDrawTime,bool throwing,
                               bool rightWheelRequested,bool vehicleWeaponRequested,bool vehicleEquipmentRequested){
    // Stationary actions keep the existing on-foot button meanings. Treating
    // them as a vehicle handoff cancels held Y midway through native entry.
    // Their camera axes are owned separately by mountedViewOwnsRightStick.
    if(mode==TravelMode::nativeAction){mode=TravelMode::onFoot;throwing=false;}
    if(mode==TravelMode::unknown){releaseRequired_=true;wristMode_=false;vehicleRight_=VehicleRight::released;equipment_.reset();return {};}
    if(mode!=mode_){
        if(mode_!=TravelMode::unknown)releaseRequired_=true;
        mode_=mode;wristMode_=false;vehicleRight_=VehicleRight::released;equipment_.reset();
    }
    if(releaseRequired_){
        if(raw.buttons||raw.leftTrigger>24||raw.rightTrigger>24||leftGrip||rightGrip||vehicleEquipmentRequested
           ||std::abs(static_cast<int>(raw.leftX))>6000||std::abs(static_cast<int>(raw.leftY))>6000
           ||std::abs(static_cast<int>(raw.rightX))>6000||std::abs(static_cast<int>(raw.rightY))>6000)return {};
        releaseRequired_=false;
    }
    if(mode==TravelMode::vehicle){
        if(vehicleEquipmentRequested){
            // A deliberately configured picker chord owns its controls before
            // wheel/weapon acquisition. It cannot also press a pedal or fire
            // the vehicle's armament, including RigEquipment's ordinary X/LB.
            vehicleRight_=rightGrip?VehicleRight::unavailable:VehicleRight::released;
            vehiclePedalsReleaseRequired_=true;
            raw.leftX=raw.leftY=0;raw.leftTrigger=raw.rightTrigger=0;
            raw=equipment_.update(raw,true,false,time,pickerDrawTime);
            raw.buttons&=~uint16_t{0x0300};
            return {raw};
        }
        raw=equipment_.update(raw,false,false,time,pickerDrawTime);
        if(raw.leftTrigger<=24&&raw.rightTrigger<=24)vehiclePedalsReleaseRequired_=false;
        if(vehiclePedalsReleaseRequired_)raw.leftTrigger=raw.rightTrigger=0;
        const auto wheel=wheelMailbox().read(time);
        if(!rightGrip)vehicleRight_=VehicleRight::released;
        else if(vehicleRight_==VehicleRight::released)
            vehicleRight_=rightWheelRequested&&(wheel.nearHands&2)?VehicleRight::wheel:
                vehicleWeaponRequested?VehicleRight::weapon:VehicleRight::unavailable;
        const bool rightWheel=rightGrip&&vehicleRight_==VehicleRight::wheel;
        const bool weaponIntent=rightGrip&&vehicleRight_==VehicleRight::weapon;
        if(wheel.gripped&&((leftGrip&&(wheel.hands&1))||(rightWheel&&(wheel.hands&2))))
            raw.leftX=static_cast<int16_t>(wheel.axis*32767);
        // A squeeze has one owner until release. Pulling a held hand away
        // from the wheel cannot draw a gun, and right grip never opens the
        // equipment popup unless its separate picker binding owns input.
        // A firearm adapter must consume the separate
        // intent; it is not fabricated by sending driving pedals as
        // on-foot aim/fire. Native vehicle attack/call stays on X.
        if(raw.buttons&0x4000){raw.buttons&=~0x4000;raw.buttons|=0x0100;}
        return {raw,false,rightWheel,weaponIntent};
    }
    const bool modifier=raw.leftTrigger>(wristMode_?64:127);
    wristMode_=modifier;
    if(raw.rightTrigger<=24)fireReleaseRequired_=false;
    if(modifier&&raw.rightTrigger>24)fireReleaseRequired_=true;
    const bool ready=rightGrip&&!modifier;
    // Grenade elevation comes from the tracked aim pose. Keep horizontal body
    // turning, but do not also steer the trajectory with native camera pitch.
    if(ready&&throwing)raw.rightY=0;
    raw.leftTrigger=ready?255:0;
    if(modifier||fireReleaseRequired_)raw.rightTrigger=0;
    // The Action Type trigger also performs CQC and throws carried bodies
    // while the weapon is lowered. Let the native action state choose it.
    // The VR trigger is only the physical hold gesture. Equipment_.update
    // sends the native D-pad category request after the user chooses one;
    // do not turn the trigger itself into Left Shoulder, which is TPP's
    // separate Call/buddy menu and made the wrong native tiles appear.
    return {equipment_.update(raw,modifier,false,time,pickerDrawTime),ready};
}
uint16_t MenuButton::update(bool pressed,bool active,uint64_t time,bool recenterModifier){
    recentered_=false;
    if(!active||time<lastTime_){
        held_=false;longSent_=false;pulse_=0;releaseRequired_=pressed;lastTime_=time;return 0;
    }
    lastTime_=time;
    if(releaseRequired_){if(!pressed)releaseRequired_=false;return 0;}
    if(pressed&&!held_){held_=true;longSent_=false;pressedAt_=time;}
    if(pressed&&held_&&!longSent_&&recenterModifier){
        recentered_=true;longSent_=true;pulse_=0;
    }
    if(pressed&&held_&&!longSent_&&time-pressedAt_>=550){
        pulse_=0x0020;pulseUntil_=time+100;longSent_=true;
    }
    if(!pressed&&held_){
        if(!longSent_){pulse_=0x0010;pulseUntil_=time+100;}
        held_=false;
    }
    if(time>=pulseUntil_)pulse_=0;
    return pulse_;
}
void GamepadMailbox::publish(GamepadSample sample,bool active,uint64_t time,bool intent){
    std::lock_guard guard(mutex_);sample_=sample;active_=active;intent_=intent;connected_=connected_||active;timestamp_=time;
}
void GamepadMailbox::publishExternal(GamepadSample sample,bool active,uint64_t time){
    std::lock_guard guard(mutex_);
    constexpr size_t maxExternalEvents=64;
    if(externalQueue_.size()>=maxExternalEvents)externalQueue_.pop_front();
    externalQueue_.push_back({sample,time,active});
    connected_=connected_||active;
}
std::optional<GamepadSample> GamepadMailbox::read(uint64_t time,bool* freshActive,bool* intent) const {
    std::lock_guard guard(mutex_);
    if(freshActive)*freshActive=false;
    if(intent)*intent=false;
    if(!connected_)return {};
    if(externalCurrentValid_&&externalCurrentDelivered_&&!externalQueue_.empty()){
        externalCurrent_=externalQueue_.front();externalQueue_.pop_front();
        externalCurrentDelivered_=false;
    }
    if(!externalCurrentValid_&&!externalQueue_.empty()){
        externalCurrent_=externalQueue_.front();externalQueue_.pop_front();
        externalCurrentValid_=true;externalCurrentDelivered_=false;
    }
    if(externalCurrentValid_){
        if(time<externalCurrent_.timestamp||time-externalCurrent_.timestamp>400){
            externalCurrentValid_=externalCurrentDelivered_=false;
        }else{
            externalCurrentDelivered_=true;
            if(freshActive)*freshActive=true;
            if(intent)*intent=true;
            return externalCurrent_.active?externalCurrent_.sample:GamepadSample{};
        }
    }
    if(!active_||time<timestamp_||time-timestamp_>250)return GamepadSample{};
    if(freshActive)*freshActive=true;
    if(intent)*intent=intent_;
    return sample_;
}
GamepadMailbox& gamepadMailbox(){static GamepadMailbox box;return box;}
void requestLoadingPromptConfirm() noexcept{loadingPromptConfirm.store(true,std::memory_order_release);}
bool consumeLoadingPromptConfirm() noexcept{return loadingPromptConfirm.exchange(false,std::memory_order_acq_rel);}
uint64_t steadyMilliseconds(){return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());}
}
