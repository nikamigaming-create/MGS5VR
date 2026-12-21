#include "mgs5vr/opening_selector.hpp"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <atomic>

namespace mgs5vr {
namespace {
// The six *visible* rows on the English retail title were observed alongside
// the native action IDs. ID 5 in that layout is the GZ import, not Online.
// Never infer either ambiguous action from its row in an unknown table.
uint8_t actionForTape(const OpeningNativeFocus& focus,int tape) noexcept {
    constexpr std::array<uint8_t,6> retail{2,5,6,4,7,8};
    constexpr std::array<uint8_t,6> alternate{2,3,5,4,7,8};
    if(tape<0||tape>=static_cast<int>(retail.size()))return 0;
    if(tape!=1&&tape!=2)return retail[tape];
    if(focus.count!=retail.size())return 0;
    if(std::equal(retail.begin(),retail.end(),focus.actions.begin()))return retail[tape];
    if(std::equal(alternate.begin(),alternate.end(),focus.actions.begin()))return alternate[tape];
    return 0;
}
bool directTape(int tape) noexcept {
    return tape==static_cast<int>(OpeningTapeAction::continueGame)
        ||tape==static_cast<int>(OpeningTapeAction::options);
}
}

std::array<Vec3,7> openingPropOffsets() noexcept {
    // The native title camera's LOCAL basis is also the physical cabin basis.
    // Keep the rack on the authored bench, below and beyond the face plane so
    // the tapes remain room props while the Continue target stays reachable.
    std::array<Vec3,7> offsets{};offsets[0]=cabinPlayerPose().position;
    const auto homes=cabinTapeHomes();for(size_t i=0;i<6;++i)offsets[i+1]=homes[i].position;
    return offsets;
}

std::array<float,7> openingPropScales() noexcept {
    return {{1,1,1,1,1,1,1}};
}

bool openingCabinEnabled() noexcept {
    static const auto ini=[] {
        std::array<wchar_t,32768> module{};
        const auto length=GetModuleFileNameW(nullptr,module.data(),static_cast<DWORD>(module.size()));
        if(!length||length>=module.size())return std::filesystem::path{};
        return std::filesystem::path(module.data()).parent_path()/L"mgs5vr.ini";
    }();
    static std::atomic_bool enabled{};
    static std::atomic_uint64_t checked{};
    const auto now=GetTickCount64();auto prior=checked.load();
    if(!ini.empty()&&(!prior||now-prior>=500)&&checked.compare_exchange_strong(prior,now))
        enabled.store(GetPrivateProfileIntW(L"opening",L"interactive_cabin",0,ini.c_str())==1);
    return enabled.load();
}

bool openingPropsAvailable() noexcept {
    if(!openingCabinEnabled())return false;
    try{
        std::array<wchar_t,32768> module{};
        const auto length=GetModuleFileNameW(nullptr,module.data(),static_cast<DWORD>(module.size()));
        if(!length||length>=module.size())return false;
        const auto root=std::filesystem::path(module.data()).parent_path();
        const auto configured=[&](const wchar_t* key,const wchar_t* fallback){
            std::array<wchar_t,32768> value{};
            const auto count=GetPrivateProfileStringW(L"opening",key,fallback,value.data(),
                static_cast<DWORD>(value.size()),(root/L"mgs5vr.ini").c_str());
            if(!count||count>=value.size())return std::filesystem::path{};
            std::filesystem::path path(value.data());return path.is_absolute()?path:root/path;
        };
        return std::filesystem::is_regular_file(configured(L"cassette_fmdl",
                   L"retail-assets\\Assets\\tpp\\item\\cct\\Scenes\\cct0_main1_def.fmdl"))
            &&std::filesystem::is_regular_file(configured(L"cassette_diffuse_dds",
                   L"retail-assets\\Assets\\tpp\\item\\cct\\Pictures\\cct0_main1_def_c00_bsm.dds"));
    }catch(...){return false;}
}

void OpeningSelector::cancelRoute() noexcept {
    cancelled_=true;
    phase_=Phase::idle;
    target_=-1;
    targetAction_=0;
    confirmUntil_=0;
    routeUntil_=pulseUntil_=focusLostAt_=0;direction_=OpeningPulse::none;
}

void OpeningSelector::reset() noexcept {
    cancelRoute();
    cancelled_=false;
    initialized_=false;
    origin_={};
    props_.reset();
}

OpeningSelectorFrame OpeningSelector::update(bool title,bool assetsAvailable,bool dogAvailable,Pose head,
    const std::array<TrackedHand,2>& hands,uint64_t now,std::optional<Pose> anchoredOrigin,
    OpeningNativeFocus focus,CabinLayout layout,const CabinPullInput& pull,const CabinTapeContacts& contacts){
    OpeningSelectorFrame frame{};
    if(!title||!assetsAvailable){
        reset();
        return frame;
    }
    if(!valid(head)){cancelRoute();return frame;}
    if(!focus.ready||focus.count>focus.actions.size()||focus.row>=focus.count){
        focus={};
        if(phase_!=Phase::idle){
            frame.blocked=true;
            cancelRoute();
        }else if(!focusLostAt_){
            focusLostAt_=now;
        }else if(now>=focusLostAt_&&now-focusLostAt_>=250){
            cancelRoute();
        }
    }else focusLostAt_=0;
    if(!initialized_){
        initialized_=true;
        origin_=uprightOrigin(head);
    }
    if(anchoredOrigin&&valid(*anchoredOrigin))origin_=*anchoredOrigin;
    frame.active=true;
    frame.origin=origin_;
    // A mesh on disk is not a native D-Dog.  Petting is owned by
    // animal_interaction.cpp and is accepted only when TppBuddyDog2 exposes
    // real bones.  This selector must never turn an authored pose into a
    // claimed pet or gate Continue on a synthetic state.
    (void)dogAvailable;
    frame.continueReady=focus.ready&&std::find(focus.actions.begin(),focus.actions.begin()+focus.count,2)
        !=focus.actions.begin()+focus.count;

    std::array<CabinHand,2> cabinHands{};
    for(size_t side=0;side<2;++side){const auto& hand=hands[side];
        cabinHands[side]={compose(inverse(origin_),hand.grip),hand.gripTracked,hand.squeeze,hand.trigger,
            compose(inverse(origin_),Pose{{},hand.indexTip}).position,hand.indexTipTracked};}
    frame.bench=props_.update(cabinHands,now,layout,pull,contacts,phase_==Phase::armed);
    if(frame.bench.inserted<0)cancelled_=false;
    const int hovered=frame.bench.hovered;
    if(phase_==Phase::idle&&frame.bench.activated>=0){
        const int inserted=frame.bench.activated;
        const auto code=actionForTape(focus,inserted);
        if(cancelled_||!focus.ready||!code||std::find(focus.actions.begin(),focus.actions.begin()+focus.count,code)
           ==focus.actions.begin()+focus.count){
            frame.bench.blocked=frame.blocked=true;
            frame.selection=inserted;
            frame.action=static_cast<OpeningTapeAction>(inserted);
            return frame;
        }
        target_=inserted;targetAction_=code;
        // Import, Online, Delete and Quit are never executed by dropping a
        // tape. A fresh press on PLAY asks to see that choice on the native
        // panel. The game's own confirmation remains entirely user-driven.
        phase_=directTape(inserted)?Phase::navigate:Phase::armed;
        routeUntil_=now+5000;
    }

    if(phase_!=Phase::idle&&(frame.bench.inserted!=target_||!focus.ready
        ||actionForTape(focus,target_)!=targetAction_)){
        frame.blocked=true;cancelRoute();
    }
    if(phase_==Phase::armed){
        frame.bench.playReady=true;
        if(frame.bench.playPressed){
            phase_=Phase::navigate;routeUntil_=now+5000;
            frame.bench.playReady=false;
        }
    }
    if(phase_==Phase::navigate||phase_==Phase::release){
        if(now>=routeUntil_||frame.bench.inserted!=target_){
            frame.blocked=true;cancelRoute();
        }else if(phase_==Phase::release){
            // Let the native input see a release, and observe the resulting
            // focus before generating another edge. Retry if a pulse was missed.
            if(now>=pulseUntil_+140&&(focus.row!=priorRow_||now>=pulseUntil_+400))phase_=Phase::navigate;
        }else if(pulseUntil_&&now<pulseUntil_)frame.pulse=direction_;
        else {
            const auto end=focus.actions.begin()+focus.count;
            const auto desired=std::find(focus.actions.begin(),end,targetAction_);
            if(desired==end){frame.blocked=true;cancelRoute();}
            else if(focus.row==static_cast<size_t>(desired-focus.actions.begin())){
                if(directTape(target_)){phase_=Phase::confirm;confirmUntil_=now+160;}
                else {frame.showNativeChoice=true;cancelRoute();}
            }else{
                priorRow_=focus.row;direction_=focus.row<desired-focus.actions.begin()?OpeningPulse::down:OpeningPulse::up;
                pulseUntil_=now+80;frame.pulse=direction_;phase_=Phase::release;
            }
        }
        if(phase_==Phase::release&&now<pulseUntil_)frame.pulse=direction_;
    }

    frame.selection=phase_==Phase::idle?hovered:target_;
    if(frame.selection>=0)frame.action=static_cast<OpeningTapeAction>(frame.selection);
    if(phase_==Phase::confirm){
        if(now<confirmUntil_&&focus.ready&&focus.actions[focus.row]==targetAction_
           &&frame.bench.inserted==target_)frame.pulse=OpeningPulse::confirm;
        else cancelRoute();
    }
    frame.bench.blocked=frame.bench.inserted>=0&&cancelled_&&phase_==Phase::idle;
    return frame;
}

OpeningSelectorFrame OpeningSelector::updateCabin(bool active,Pose head,
    const std::array<TrackedHand,2>& hands,uint64_t now,std::optional<Pose> anchoredOrigin,CabinLayout layout,
    const CabinPullInput& pull,const CabinTapeContacts& contacts){
    OpeningSelectorFrame frame{};
    cancelRoute();
    if(!active||!valid(head))return frame;
    if(!initialized_){
        initialized_=true;
        origin_=uprightOrigin(head);
    }
    frame.cabinActive=true;
    if(anchoredOrigin&&valid(*anchoredOrigin))origin_=*anchoredOrigin;
    frame.origin=origin_;
    std::array<CabinHand,2> cabinHands{};
    for(size_t side=0;side<2;++side){const auto& hand=hands[side];
        cabinHands[side]={compose(inverse(origin_),hand.grip),hand.gripTracked,hand.squeeze,hand.trigger,
            compose(inverse(origin_),Pose{{},hand.indexTip}).position,hand.indexTipTracked};}
    frame.bench=props_.update(cabinHands,now,layout,pull,contacts);
    frame.selection=frame.bench.hovered;
    return frame;
}

}
