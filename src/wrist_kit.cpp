#include "mgs5vr/wrist_kit.hpp"
#include "mgs5vr/stereo.hpp"
#include <algorithm>
#include <cmath>

namespace mgs5vr {
KitRectangle kitButton(KitKey key){
    if(key==KitKey::open)return {0,0,768,208};
    if(key==KitKey::close)return {1020,10,1186,130};
    if(key<KitKey::holsters||key>KitKey::throwing)return {};
    const int y=148+(int(key)-int(KitKey::holsters))*137;
    return {734,y,1158,y+116};
}
Panel kitPanel(KitPage page,Pose wrist,Pose head){
    // The elbow end of the skin can face away from one eye. Keep the tab
    // above the native ammunition strip in the same plane as its popup,
    // anchored to the solved wrist even when that forearm is strongly rolled.
    if(page==KitPage::tab)
        return {{head.orientation,wrist.position+rotate(head.orientation,{-.018f,.111f,.013f})},
            .133f,.036f,768,208};
    if(page!=KitPage::settings)return {};
    // Follow the forearm while keeping the switch faces parallel to the
    // viewer. Local +Z is out of the glass, towards the fingertip.
    return {{head.orientation,wrist.position+rotate(head.orientation,{.036f,.161f,0})},
        .312f,.208f,kitWidth,kitHeight};
}
void WristKit::interruptTouch(){
    target_=KitKey::none;approachAt_=0;
    retracted_=pressed_=false;pointing_=0;
}
void WristKit::close(){
    interruptTouch();
    page_=KitPage::hidden;
    raisedAt_=time_=errorUntil_=0;
}
KitInteraction WristKit::betweenSamples(uint64_t now,KitSettings settings,bool pending){
    // The input thread can poll during a skin swap. The renderer still
    // uses its own joined wrist and eyes. Never replay an event or move
    // the deadline forward while waiting for the next real index tip.
    KitInteraction out;
    if(!time_||now<time_||now-time_>55){interruptTouch();return out;}
    out.frame={page_,KitKey::none,settings,false,pending,now<errorUntil_};
    out.pointing=pointing_;
    return out;
}
KitInteraction WristKit::update(const KitInput& in){
    KitInteraction out;
    if(!in.available||!in.owner||!in.time||!valid(in.wrist)||!valid(in.head)||!valid(Pose{{},in.tip})
       ||!panelFacesBothEyes(in.wrist,in.eyes)){
        close();return out;
    }
    if(owner_!=in.owner||epoch_!=in.epoch||in.time<time_||in.time-time_>170)close();
    else if(in.time-time_>55)interruptTouch();
    owner_=in.owner;epoch_=in.epoch;time_=in.time;
    const bool open=page_==KitPage::settings;
    const auto delta=in.wrist.position-in.head.position;
    const float distance=std::sqrt(dot(delta,delta));
    const float facing=-dot(rotate(in.wrist.orientation,{0,0,1}),delta);
    const float forward=dot(rotate(in.head.orientation,{0,0,-1}),delta);
    if(distance<.19f||distance>.91f||delta.y<(open?-.48f:-.40f)||delta.y>.24f
       ||facing<(open?.26f:.52f)*distance||forward<(open?.38f:.73f)*distance){
        close();return out;
    }
    if(!raisedAt_)raisedAt_=in.time;
    if(in.time-raisedAt_<120)return out;
    if(!open)page_=KitPage::tab;
    if(in.settings.reload)preferred_=in.settings.reload;
    const auto panel=kitPanel(page_,in.wrist,in.head);
    if(!panelFacesBothEyes(panel.pose,in.eyes)){close();return out;}
    const auto p=relativePose(panel.pose,Pose{{},in.tip}).position;
    // Fold the three trailing fingers as the tip approaches the panel.
    // The index itself remains tracked, so posing the hand cannot press it.
    const float distanceToFace=std::max({std::abs(p.x)-panel.widthMeters*.5f,
        std::abs(p.y)-panel.heightMeters*.5f,std::abs(p.z)});
    const float reach=std::clamp((.175f-distanceToFace)/.12f,0.f,1.f);
    pointing_=out.pointing=reach*reach*(3.f-2.f*reach);
    const float x=(.5f+p.x/panel.widthMeters)*panel.pixelWidth;
    const float y=(.5f-p.y/panel.heightMeters)*panel.pixelHeight;
    const auto inside=[&](KitKey key){
        const auto r=kitButton(key);
        return x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom;
    };
    KitKey hot{};
    if(p.z>=-.029f&&p.z<=.105f){
        if(!open&&inside(KitKey::open))hot=KitKey::open;
        if(open){
            if(inside(KitKey::close))hot=KitKey::close;
            else if(!in.pending)for(auto k:{KitKey::holsters,KitKey::reload,KitKey::chamber,KitKey::throwing})
                if(inside(k)&&(k!=KitKey::chamber||in.settings.reload))hot=k;
        }
    }
    // A held finger, sideways brush, tracking recovery inside a control or
    // carrying the open gesture into the next page cannot generate a tap.
    if(p.z>.032f){retracted_=true;pressed_=false;}
    if(target_!=hot){target_=hot;approachAt_=0;}
    if(hot!=KitKey::none&&retracted_&&p.z>.012f&&!approachAt_)approachAt_=in.time;
    if(p.z<=.009f&&retracted_){
        retracted_=false;
        if(hot!=KitKey::none&&approachAt_&&in.time-approachAt_>=12&&p.z>=-.022f){
            out.pulse=pressed_=true;
            if(hot==KitKey::open||hot==KitKey::close){
                page_=open?KitPage::tab:KitPage::settings;
                hot=target_=KitKey::none;pressed_=false;
            }else{
                out.change=hot;
                switch(hot){
                case KitKey::holsters:out.value=!in.settings.holsters;break;
                case KitKey::reload:out.value=in.settings.reload?0:preferred_;break;
                case KitKey::chamber:out.value=in.settings.reload==1?2:1;break;
                case KitKey::throwing:out.value=!in.settings.throwing;break;
                default:break;
                }
            }
        }
        approachAt_=0;
    }
    out.frame={page_,hot,in.settings,pressed_&&hot!=KitKey::none,in.pending,in.time<errorUntil_};
    return out;
}
}
