#pragma once
#include "core.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace mgs5vr {
struct ThrowPocket {
    unsigned equipment{};
    int slot{-1};
    bool operator==(const ThrowPocket&) const = default;
    bool throwable() const {
        // Native throwable inventory families. Never turn a placement,
        // a medicine or an unknown pocket into an attack. The live model
        // must also be the same selected Support item with the throw flag.
        if(slot<0||slot>=8)return false;
        const auto group=[&](unsigned a,unsigned b){return equipment>=a&&equipment<=b;};
        return group(349,355)||group(357,361)||group(364,366)||group(368,370)
            ||group(372,375)||group(377,379)||group(382,384)||group(387,389);
    }
};
struct HandThrowInput {
    bool eligible{},grip{},atPouch{};
    uint64_t owner{},epoch{},item{},ms{};
    Vec3 hand{};
    uint64_t publishedRelease{},consumedRelease{};
    std::optional<Vec3> linearVelocity;
    ThrowPocket pocket{},selected{};
    bool poseGap{};
};
struct HandThrowOutput {
    bool ownsHand{},selectSupport{},ready{},fire{};
    std::optional<Vec3> releaseVelocity;
    uint64_t releaseId{};
    bool pulse{};
};
class HandThrow {
public:
    // During inspection the pouch still owns the hand and can accept a return.
    bool active() const { return phase_!=Phase::idle&&phase_!=Phase::pocket; }
    HandThrowOutput update(const HandThrowInput& input){
        const bool continuous=previous_.eligible&&input.owner==previous_.owner
            &&input.epoch==previous_.epoch&&input.ms>=previous_.ms&&input.ms-previous_.ms<=100;
        // A slot change can publish the camera before its skin. Only a swing
        // already captured at a specific pocket can wait for that join. Keep
        // the last tracked timestamp as the deadline, never extend it by
        // polling, and never pass Ready or Fire through a missing pose.
        if(input.poseGap&&continuous&&pocket_.throwable()&&!input.grip&&!triggerAt_
           &&(phase_==Phase::matching||phase_==Phase::released)
           &&(phase_==Phase::matching||((!input.item||input.item==item_)
                 &&(!input.selected.equipment||input.selected==pocket_)))){
            readyAt_=0;
            return {true,false,false,false,velocity_,since_};
        }
        const auto previous=previous_;
        previous_=input;
        if(!continuous||!input.eligible||input.poseGap){
            if(input.poseGap)previous_.eligible=false;
            clear();return {};
        }
        if(!active()&&input.grip&&input.pocket.throwable()){
            if(phase_!=Phase::pocket||input.pocket!=pocket_){
                clear();phase_=Phase::pocket;pocket_=input.pocket;since_=input.ms;
            }
            remember(input);
            return {};
        }
        if(phase_==Phase::pocket){
            // A slow release outside the pouch is still just a selection.
            // Do not reuse a swing if the hand returned, the outfit changed
            // or the item was dropped during acquisition.
            if(input.grip||input.pocket!=pocket_||input.ms-since_<180){
                clear();return {};
            }
            remember(input);
            if(!swing(input,true)){clear();return {};}
            phase_=Phase::matching;since_=input.ms;
        }
        if(phase_==Phase::matching){
            if(input.grip||input.ms-since_>900){clear();return {};}
            // RequestBodyDraw has already selected this exact subindex.
            // Keep the original release point during the native slot change.
            // No Ready or Fire goes to the previously equipped weapon.
            if(pocket_!=input.selected||((input.item>>37)&0x7ffu)!=pocket_.equipment)
                return {true,false,false,false,velocity_,since_};
            item_=input.item;phase_=Phase::released;
        }
        bool pulse=false;
        if(phase_==Phase::idle){
            if(!input.grip||previous.grip||!input.atPouch)return {};
            phase_=input.item?Phase::held:Phase::selecting;
            since_=input.ms;item_=input.item;
            pulse=true;
        }
        if(phase_==Phase::selecting){
            if(!input.grip||input.ms-since_>1200){clear();return {};}
            if(input.ms-since_<100)return {true,true,false,false,{},0,pulse};
            if(!input.item)return {true};
            item_=input.item;phase_=Phase::held;
        }
        if(input.item!=item_||(pocket_.equipment&&(input.grip||input.selected!=pocket_))){clear();return {};}
        if(phase_==Phase::held){
            if(!samples_)remember(previous);
            remember(input);
            if(input.grip)return {true,false,true,false,{},0,pulse};
            if(!swing(input,false)){clear();return {true};}
            phase_=Phase::released;since_=input.ms;
        }
        const auto elapsed=input.ms-since_;
        if(input.consumedRelease==since_||elapsed>=1600){clear();return {};}
        // The native animation can request the projectile several game frames
        // after the trigger edge. Keep its trajectory until that exact launch.
        if(pocket_.equipment&&!readyAt_)readyAt_=input.ms+180;
        if(!triggerAt_&&input.ms>=readyAt_&&input.publishedRelease==since_){
            triggerAt_=input.ms;pulse=true;
        }
        const bool fire=triggerAt_&&input.ms-triggerAt_<110;
        return {true,false,true,fire,velocity_,since_,pulse};
    }
private:
    enum class Phase {idle,pocket,matching,selecting,held,released};
    // XR can deliver the same pose on several polls, followed by a new pose
    // only a millisecond later. Measure the swing over actual elapsed time.
    struct Sample {uint64_t ms{};Vec3 hand{};};
    void remember(const HandThrowInput& input){
        while(samples_&&(samples_==history_.size()||input.ms-history_[first_].ms>75)){
            first_=(first_+1)%history_.size();
            --samples_;
        }
        if(samples_){
            auto& last=history_[(first_+samples_-1)%history_.size()];
            if(last.ms==input.ms){last.hand=input.hand;return;}
        }
        history_[(first_+samples_)%history_.size()]={input.ms,input.hand};
        ++samples_;
    }
    bool swing(const HandThrowInput& input,bool fromPocket){
        const auto& start=history_[first_];
        const auto span=input.ms-start.ms;
        if(span<12)return false;
        const auto travel=input.hand-start.hand;
        if(fromPocket&&dot(travel,travel)<.045f*.045f)return false;
        velocity_=travel*(1000.f/float(span));
        const auto speed2=dot(velocity_,velocity_);
        const float minimum=fromPocket?1.20f:.35f;
        if(!std::isfinite(speed2)||speed2<minimum*minimum||speed2>15.f*15.f)return false;
        // Predicted OpenXR velocity follows the wrist through release. Only
        // use it when the measured displacement agrees in speed and direction.
        // Missing, stale, stationary or reversed samples cannot create motion.
        if(input.linearVelocity){
            const auto v=*input.linearVelocity;
            const auto v2=dot(v,v),along=dot(v,velocity_);
            if(v2>speed2*.25f&&v2<speed2*3.f&&v2<=225.f&&along>0&&along*along>v2*speed2*.55f)
                velocity_=velocity_*.55f+v*.45f;
        }
        return true;
    }
    void clear(){phase_=Phase::idle;item_=readyAt_=triggerAt_=0;pocket_={};velocity_={};first_=samples_=0;}
    std::array<Sample,24> history_{};
    size_t first_{},samples_{};
    Phase phase_{};
    HandThrowInput previous_{};
    uint64_t since_{},item_{},triggerAt_{},readyAt_{};
    ThrowPocket pocket_{};
    Vec3 velocity_{};
};
}
