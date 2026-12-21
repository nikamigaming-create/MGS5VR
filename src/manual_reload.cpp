#include "mgs5vr/manual_reload.hpp"
#include <algorithm>
#include <cmath>

namespace mgs5vr {
namespace {
#include "reload_profiles.inc"
using Phase=ReloadPhase;
using Touch=ReloadTouch;
using Action=ReloadAction;
float length2(Vec3 delta){return dot(delta,delta);}
Vec3 unit(Vec3 vector){return vector*(1.f/std::sqrt(length2(vector)));}
Vec3 limitPouch(Vec3 value){
    return {std::clamp(value.x,-.52f,.38f),std::clamp(value.y,-.72f,-.24f),std::clamp(value.z,-.47f,-.11f)};
}
Pose offset(Pose pose,Vec3 delta){pose.position=pose.position+delta;return pose;}
Pose local(Pose pose,Vec3 delta){return compose(pose,Pose{{},delta});}
// Match the visible contact through the arc. A bolt also turns sideways
// during the first fifth of its travel. Only its rearward component can
// complete the stroke, so twisting the wrist in place cannot chamber.
std::optional<float> actionProgress(const ReloadRig& rig,Vec3 delta,bool closing){
    const auto* r=findReceiver(rig.id.receiver);
    if(!r||rig.stroke<.001f)return {};
    const auto home=closing?local(reloadArticulation(*r,1.f),r->contact).position:r->contact;
    const auto target=home+delta;
    float t{};
    if(r->action==Action::hinge){
        float nearest=10.f;
        auto a=home;
        constexpr int segments=8;
        for(int i=1;i<=segments;++i){
            const auto u=float(i)/segments;
            const auto b=local(reloadArticulation(*r,closing?1.f-u:u),r->contact).position;
            const auto ab=b-a;
            const float along=std::clamp(dot(ab,target-a)/length2(ab),0.f,1.f);
            const float distance=length2(target-(a+ab*along));
            if(distance<nearest){nearest=distance;t=(float(i-1)+along)/segments;}
            a=b;
        }
    }else{
        const float along=r->action==Action::bolt?-delta.z/r->stroke:
            dot(rotate(rig.gun.orientation,delta),rig.pullAxis)*(closing?-1.f:1.f)/rig.stroke;
        t=std::clamp(along,0.f,1.f);
    }
    const auto point=local(reloadArticulation(*r,closing?1.f-t:t),r->contact).position;
    const float slack=r->action==Action::bolt?.073f:std::clamp(.034f+rig.stroke*.24f,.043f,.063f);
    if(length2(target-point)>slack*slack)return {};
    return t;
}
// Keep the captured finger contact through the mouth of the well. Blend
// about the hand, not the model origin (far above a long magazine's heel).
Pose alignFeed(Pose held,Pose rail,Vec3 grip,float slide,float depth){
    const float u=std::clamp((depth-slide)/(.50f*depth),0.f,1.f);
    if(u>=1.f)return rail;
    if(u<=0.f)return held;
    const auto t=u*u*(3.f-2.f*u);
    const auto a=local(held,grip),b=local(rail,grip);
    auto q=relativePose(a,b).orientation;
    const float s=q.w<0?-t:t;
    q={s*q.x,s*q.y,s*q.z,1.f-t+s*q.w};
    const float k=1.f/std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
    auto joined=compose(a,Pose{{q.x*k,q.y*k,q.z*k,q.w*k},{}});
    joined.position=a.position+(b.position-a.position)*t;
    return local(joined,grip*-1.f);
}
bool holds(Phase phase){
    return phase==Phase::moving||phase==Phase::extracting||phase==Phase::lifting||phase==Phase::carrying
        ||phase==Phase::guided||phase==Phase::seated||phase==Phase::pulling||phase==Phase::returning
        ||phase==Phase::holdingOld;
}
Touch contact(const ReloadRig& rig,const ReloadPresentation& state,Vec3 palm){
    if(state.phase==Phase::submitted)return {};
    Touch best{};
    float nearest=1;
    const auto admit=[&](Touch kind,Pose target,float radius){
        const float d=length2(target.position-palm)/(radius*radius);
        if(d<nearest){best=kind;nearest=d;}
    };
    if(state.phase==Phase::needAction||(!state.actionOpen&&rig.openFirst)){
        admit(Touch::action,rig.action,.079f);
        if(state.phase==Phase::needAction)return best;
    }
    if(state.phase==Phase::idle||state.phase==Phase::empty){
        admit(Touch::tab,rig.tab,.062f);
        if((!rig.openFirst||state.actionOpen)&&(!rig.mustExtract||state.withdrawn))admit(Touch::spare,rig.spareGrip,.077f);
        if(rig.mustExtract&&!state.withdrawn)admit(Touch::well,rig.well,.062f);
    }
    return best;
}
}
std::span<const ReceiverProfile> reloadReceivers(){return receivers;}
std::span<const AmmoProfile> reloadAmmunition(){return ammunition;}
std::span<const LauncherFeed> launcherFeeds(){return launchers;}
bool standaloneLauncher(uint64_t receiver){
    for(const auto& item:launchers)if(item.receiver==receiver)return true;
    return false;
}
const LauncherFeed* findLauncherFeed(uint64_t receiver,uint64_t barrel){
    for(const auto& item:launchers)if(item.receiver==receiver&&item.barrel==barrel)return &item;
    return nullptr;
}
std::optional<Pose> launcherSocket(const LauncherFeed& feed,Pose mount){
    if(!valid(mount)||length2(mount.position-feed.mount)>.003f*.003f
       ||std::abs(mount.orientation.w)<.99999f)return {};
    return local(mount,feed.socket);
}
bool ReloadIdentity::hasFeed() const {
    if(!standaloneLauncher(receiver))return ammoModel&&!barrelModel&&!barrel;
    const auto* feed=findLauncherFeed(receiver,barrel);
    return feed&&feed->ammo==ammo&&barrelModel&&!ammoModel;
}
const ReceiverProfile* findReceiver(uint64_t code){
    for(const auto& item:receivers)if(item.code==code)return &item;
    return nullptr;
}
const AmmoProfile* findAmmo(uint64_t code){
    for(const auto& item:ammunition)if(item.code==code)return &item;
    return nullptr;
}
Pose reloadArticulation(const ReceiverProfile& receiver,float fraction){
    if(!std::isfinite(fraction)||fraction<=0.f)return {};
    const float t=std::min(fraction,1.f);
    if(receiver.action==Action::cylinder)return {{},{receiver.stroke*t,0,0}};
    if(receiver.action==Action::breech)return {{},{0,0,receiver.stroke*t}};
    if(receiver.action==Action::hinge){
        // Named hinge locations in the three break-action receiver families.
        const Vec3 pivot=receiver.name.starts_with("sg02")?Vec3{0,.033f,.087f}:
            receiver.name.starts_with("hg09")?Vec3{0,.032f,.046f}:Vec3{0,.011f,.077f};
        const float angle=t*.39f;
        const Quat rotation{std::sin(angle),0,0,std::cos(angle)};
        return {rotation,pivot-rotate(rotation,pivot)};
    }
    if(receiver.action==Action::bolt){
        const float angle=-.52f*std::min(1.f,t*5.f);
        const Vec3 pivot{0,receiver.contact.y,receiver.contact.z};
        const Quat rotation{0,0,std::sin(angle),std::cos(angle)};
        return {rotation,pivot-rotate(rotation,pivot)+Vec3{0,0,-receiver.stroke*t}};
    }
    return {{},{0,0,-receiver.stroke*t}};
}
std::optional<Pose> posedReloadJoint(const ReceiverProfile& receiver,uint32_t name,
                                    Pose root,Pose published,float fraction){
    if(!name||!valid(root)||!valid(published)||!std::isfinite(fraction)||fraction<=0)return {};
    for(const auto& joint:receiver.joints){
        if(joint.name!=name)continue;
        const auto rest=relativePose(root,published);
        if(length2(rest.position-joint.bind)>.004f*.004f||std::abs(rest.orientation.w)<.9998f)return {};
        // FOX stores the joint position in the palette, not a delta from bind.
        // Rebuild it absolutely each time so repeated callbacks cannot drift.
        const auto frame=compose(reloadArticulation(receiver,fraction),Pose{{},joint.bind});
        return compose(root,frame);
    }
    return {};
}
std::string_view reloadPhaseName(ReloadPhase phase){
    constexpr std::string_view labels[]{"idle","moving","extracting","empty","lifting","carrying","guided",
        "seated","need_action","pulling","returning","submitted","holding_old"};
    return labels[static_cast<unsigned>(phase)];
}
std::string_view reloadActionName(ReloadAction action){
    constexpr std::string_view labels[]{"none","slide","handle","bolt","pump","cylinder","hinge","tube","breech"};
    return labels[static_cast<unsigned>(action)];
}

std::array<float,5> reloadFingerCurls(const ReloadPresentation& state){
    // Thumb, index, middle, ring and little finger. A small latch or
    // charging handle sits in the fingertips. The rest of the hand must
    // clear the receiver. A slide takes a wider overhand grip.
    if(state.phase==Phase::moving)return {.72f,.76f,.50f,.34f,.31f};
    if(state.phase==Phase::pulling||state.phase==Phase::returning){
        const auto* receiver=findReceiver(state.id.receiver);
        if(receiver&&receiver->action==Action::slide)return {.60f,.64f,.67f,.62f,.54f};
        if(receiver&&(receiver->action==Action::pump||receiver->action==Action::breech))return {.58f,.65f,.73f,.74f,.76f};
        return {.72f,.83f,.76f,.54f,.45f};
    }
    const auto* ammo=findAmmo(state.id.ammo);
    if(ammo&&(ammo->feed==Feed::shell||ammo->feed==Feed::projectile)&&ammo->halfSize.x<.019f)
        return {.76f,.81f,.68f,.48f,.43f};
    const float extra=ammo?std::clamp((ammo->halfSize.x-.016f)*3.8f,-.045f,.19f):0.f;
    return {.56f-extra*.5f,.67f-extra,.75f-extra,.79f-extra,.81f-extra};
}

std::optional<ReloadRig> fitReload(ReloadIdentity id,Pose reference,Pose gun,Pose magSocket,
                                  Pose palm,const ReloadPresentation& current){
    const auto* receiver=findReceiver(id.receiver);
    const auto* ammo=findAmmo(id.ammo);
    if(!receiver||!ammo||!id.resource||!id.gunModel||!id.hasFeed()||!valid(reference)||!valid(gun)
       ||!valid(magSocket)||!valid(palm)||!valid(Pose{{},current.pouchPosition})||receiver->action==Action::none
       ||length2(magSocket.position)>1.6f||length2(reference.position-gun.position)>2.25f)return {};
    const bool same=id==current.id;
    ReloadRig rig{};
    rig.reference=reference;rig.gun=gun;rig.id=id;
    rig.type=receiver->action;
    rig.openFirst=rig.type==Action::hinge||rig.type==Action::cylinder||rig.type==Action::breech;
    rig.mustExtract=ammo->feed==Feed::magazine||ammo->feed==Feed::belt||ammo->feed==Feed::drum;
    // Derive both ends from the very same moving joint used for the skin.
    // Measure in receiver space to retain precision far from world zero.
    const auto open=reloadArticulation(*receiver,1.f);
    const auto closedHandle=Pose{{},receiver->contact},openHandle=local(open,receiver->contact);
    const auto travel=openHandle.position-closedHandle.position;
    const bool closing=same&&rig.openFirst&&current.actionOpen;
    rig.action=compose(gun,closing?openHandle:closedHandle);
    rig.stop=compose(gun,closing?closedHandle:openHandle);
    rig.stroke=std::sqrt(length2(travel));
    if(rig.stroke>.001f)rig.pullAxis=rotate(gun.orientation,travel*(1.f/rig.stroke));
    rig.magazine=compose(closing?compose(gun,open):gun,magSocket);
    const auto* feed=findLauncherFeed(id.receiver,id.barrel);
    rig.feedAxis=unit(rotate(rig.magazine.orientation,ammo->axis))*(feed&&feed->front?-1.f:1.f);
    rig.seatingDepth=ammo->seatingDepth;
    rig.well=local(rig.magazine,ammo->grip);
    // The tab is on the left edge and below the rim. A straight pull on a
    // magazine never selects the handle even when the user looks down.
    rig.pouch=local(reference,limitPouch(current.pouchPosition));
    rig.tab=local(rig.pouch,{-ammo->pouch.left-.034f,-.041f,.005f});
    rig.spareGrip=compose(rig.pouch,Pose{{0,1,0,0},{}});
    rig.spare=local(rig.spareGrip,ammo->grip*-1.f);
    if(!same){rig.loose=rig.spare;return rig;}
    const auto phase=current.phase;
    rig.hideAttached=rig.mustExtract&&(current.withdrawn||phase==Phase::extracting);
    if(phase==Phase::lifting||phase==Phase::carrying||phase==Phase::holdingOld)rig.loose=compose(palm,current.palmFromAmmo);
    else if(phase==Phase::guided||phase==Phase::extracting){
        const auto rail=offset(rig.magazine,rig.feedAxis*(-current.slide));
        rig.loose=phase==Phase::guided?alignFeed(compose(palm,current.palmFromAmmo),rail,
            ammo->grip,current.slide,rig.seatingDepth):rail;
    }
    else if(phase==Phase::idle||phase==Phase::moving||phase==Phase::empty)rig.loose=rig.spare;
    if(rig.loose&&(phase==Phase::extracting||phase==Phase::holdingOld)){
        const auto heel=local(*rig.loose,ammo->grip);
        rig.spareVisible=length2(heel.position-rig.spareGrip.position)>.085f*.085f;
    }
    return rig;
}
bool EmptyChamber::observe(const ReloadRig& rig,int rounds,bool firing,uint64_t now){
    if(rig.type==Action::none||!rig.id.resource||!rig.id.gunModel||!rig.id.hasFeed()||rounds<0){
        reset();return false;
    }
    // Never infer an empty chamber from a draw, a replacement assembly,
    // or from inspecting a gun that's already empty. A change to a second
    // positive count is a new native action, including a conventional top-up.
    if(id_!=rig.id||now<last_||(pending_&&rounds_>0&&rounds!=rounds_))reset();
    if(firing)trigger_=now;
    const bool lastShot=rounds_>0&&rounds==0&&now-last_<=300&&trigger_&&now-trigger_<=400;
    pending_|=lastShot;
    id_=rig.id;last_=now;rounds_=rounds;
    return lastShot;
}
std::optional<ReloadGrip> ReloadHandoff::update(const ReloadRig* live,bool submitted,bool manipulating,uint64_t now,
                                                bool lastShot){
    // Native reload and an ordinary weapon switch can set the same bit.
    // Only bridge the first cycle after a manual B pulse or observed last
    // shot. The SR00 starts auto reload ~600 ms after the count reaches 0.
    // No world pose, inventory change, fire permission or extra input.
    const bool dryCycle=lastShot||(grip_&&grip_->autoRefill);
    if(!live||live->type==Action::none||(!live->mustExtract&&!dryCycle)
       ||!live->id.resource||!live->id.hasFeed()||!live->id.gunModel
       ||(grip_&&(live->id!=grip_->id||now<last_||now-last_>150||now-began_>4000
          ||(!engaged_&&now-began_>(grip_->autoRefill?1600u:350u))||(engaged_&&!manipulating)))){
        reset();return {};
    }
    if(!grip_&&(submitted||lastShot)&&!live->seatedCopy&&!live->autoRefill&&!manipulating&&valid(live->gunInWrist)
       &&length2(live->barrelInGrip)>.99f&&length2(live->barrelInGrip)<1.01f){
        grip_=ReloadGrip{live->id,live->gunInWrist,live->barrelInGrip,lastShot};
        began_=now;
    }
    if(grip_){last_=now;engaged_|=manipulating;}
    return grip_;
}
bool holdSeatedMagazine(ReloadRig& rig,const ReloadGrip& grip){
    if(rig.id!=grip.id||!valid(rig.magazine)||rig.type==Action::none)return false;
    if(!rig.mustExtract){
        // A tube or chamber has no detachable magazine to replace. Keep the
        // live action and the hand's single loose round throughout auto-refill.
        if(!grip.autoRefill)return false;
        rig.autoRefill=true;
        return true;
    }
    // Unlike a completed top-up, an automatic refill starts with the old
    // magazine in the well. Let the hand take it and keep the spare visible.
    if(grip.autoRefill){
        if(!rig.hideAttached){
            rig.spareVisible=rig.loose.has_value();
            rig.loose=rig.magazine;
        }
        rig.autoRefill=rig.hideAttached=true;
        return true;
    }
    rig.seatedCopy=rig.hideAttached=rig.spareVisible=true;
    rig.loose=rig.magazine;
    return true;
}
bool canCycleAt(const ReloadRig& rig,const ReloadPresentation& state,Pose palm){
    return !rig.seatedCopy&&rig.id==state.id&&valid(palm)&&contact(rig,state,palm.position)==Touch::action;
}
void ManualReload::reset(){
    current_={};current_.pouchPosition=parked_;
    approach_.reset();
    last_=began_=submitUntil_=offAxisSince_=0;rounds_=-1;mode_=0;armed_=extended_=false;
}
void ManualReload::configure(Vec3 position){
    parked_=valid(Pose{{},position})?limitPouch(position):defaultAmmoPouch;
    reset();
}
ReloadResult ManualReload::update(const ReloadInput& in){
    ReloadResult result{};
    auto& state=current_;
    const auto* rig=in.rig;
    if(!rig||rig->seatedCopy||!valid(in.palm)||in.mode<1||in.mode>2||in.rounds<0||in.now<in.sample
       ||in.now-in.sample>(holds(state.phase)?300u:150u)){
        reset();result.state=state;return result;
    }
    // A native refill can arrive during extraction. It must neither cancel
    // the player's hand nor convert an empty reload to a tactical top-off.
    const int chamberRounds=in.dry?0:in.rounds;
    if(in.mode!=mode_||state.id!=rig->id||rounds_!=chamberRounds||in.now<last_||in.now-last_>350
       ||(began_&&in.now-began_>30000)){
        reset();mode_=in.mode;rounds_=chamberRounds;state.id=rig->id;
    }
    state.dry=in.dry;
    last_=in.now;
    const bool pressed=in.grip&&armed_&&!in.firing;
    armed_=!in.grip;
    const auto resting=[&](){return state.withdrawn||state.actionOpen?Phase::empty:Phase::idle;};
    const auto phase=[&](Phase next){
        approach_.reset();
        state.phase=next;result.pulse=true;
        if(!began_||next==Phase::idle)began_=next==Phase::idle?0:in.now;
    };
    const auto submit=[&](){
        result.chambered=true;
        state.stroke=0;state.actionOpen=false;state.dry=false;
        if(in.dry&&(in.rounds>0||rig->autoRefill)){
            // The game owns the rounds and has already begun its reload.
            // A second B would take an extra round or start another action.
            phase(Phase::idle);return;
        }
        phase(Phase::submitted);submitUntil_=in.now+125;
    };
    const auto previous=state.touch;
    state.touch=contact(*rig,state,in.palm.position);
    result.pulse=state.touch!=Touch::none&&state.touch!=previous;
    if(pressed&&state.touch!=Touch::none){
        switch(state.touch){
        case Touch::tab:
            start_=relativePose(rig->reference,in.palm).position-state.pouchPosition;
            phase(Phase::moving);break;
        case Touch::spare:
            state.palmFromAmmo=relativePose(in.palm,rig->spare);
            pickupOffset_=state.palmFromAmmo.position;
            state.slide=0;phase(Phase::lifting);break;
        case Touch::well:
            start_=relativePose(rig->gun,in.palm).position;
            state.slide=0;phase(Phase::extracting);break;
        case Touch::action:
            start_=relativePose(rig->gun,in.palm).position;
            state.stroke=0;extended_=false;offAxisSince_=0;phase(Phase::pulling);break;
        default:break;
        }
    }
    const auto handDelta=[&](){
        // Both contacts are relative to the receiver. Moving or turning both
        // hands together never cycles a bolt, even kilometres from the origin.
        return rotate(rig->gun.orientation,relativePose(rig->gun,in.palm).position-start_);
    };
    switch(state.phase){
    case Phase::moving:
        state.pouchPosition=limitPouch(relativePose(rig->reference,in.palm).position-start_);
        if(!in.grip){
            result.park=length2(state.pouchPosition-parked_)>.0001f;
            parked_=state.pouchPosition;phase(resting());
        }
        break;
    case Phase::extracting:{
        const auto delta=handDelta();
        const float slide=-dot(delta,rig->feedAxis);
        if(length2(delta+rig->feedAxis*slide)>.10f*.10f||slide<-.04f){phase(resting());break;}
        state.slide=std::clamp(slide,0.f,rig->seatingDepth+.04f);
        if(state.slide>=rig->seatingDepth*.85f){
            state.withdrawn=true;
            state.palmFromAmmo=relativePose(in.palm,offset(rig->magazine,rig->feedAxis*(-state.slide)));
            phase(in.grip?Phase::holdingOld:Phase::empty);
        }else if(!in.grip)phase(resting());
        break;
    }
    case Phase::holdingOld:
        if(!in.grip)phase(Phase::empty);
        break;
    case Phase::lifting:
    case Phase::carrying:
    case Phase::guided:{
        const auto* ammo=findAmmo(state.id.ammo);
        if(!ammo||(!in.grip&&state.phase==Phase::lifting)){phase(resting());break;}
        if(state.phase==Phase::lifting){
            // Keep first contact continuous even at the lip of the grab zone.
            // As the hand clears the pouch, centre the profiled grip inside it.
            // Measure lift from the original contact, never from this correction.
            const auto rotation=state.palmFromAmmo.orientation;
            const auto captured=compose(in.palm,Pose{rotation,pickupOffset_});
            const auto lifted=relativePose(rig->spareGrip,local(captured,ammo->grip)).position;
            const float t=std::clamp(std::max(lifted.y/.043f,std::sqrt(length2(lifted))/.105f),0.f,1.f);
            const float weight=t*t*(3.f-2.f*t);
            state.palmFromAmmo.position=pickupOffset_*(1.f-weight)-rotate(rotation,ammo->grip)*weight;
            if(t>=1.f)phase(Phase::carrying);
            break;
        }
        const auto held=compose(in.palm,state.palmFromAmmo);
        const auto mount=relativePose(rig->magazine,held);
        const auto delta=ammo->grip-local(mount,ammo->grip).position;
        const auto* feed=findLauncherFeed(state.id.receiver,state.id.barrel);
        const auto axis=ammo->axis*(feed&&feed->front?-1.f:1.f);
        const float gap=dot(delta,axis);
        const auto radial=delta-axis*gap;
        const float radial2=length2(radial);
        const float alignment=dot(rotate(mount.orientation,ammo->axis),ammo->axis);
        const bool round=ammo->feed==Feed::shell||ammo->feed==Feed::projectile;
        const float rotation=round?1.f:std::abs(mount.orientation.w);
        // Different feeds need different clearances. A straight pouch lift
        // beside the rifle (55 mm off-centre) previously latched the magazine.
        const float radius=std::clamp(.027f+ammo->halfSize.x*.55f,.030f,.046f);
        const float seat=radius*.78f;
        const float depth=rig->seatingDepth;
        const bool aligned=alignment>.83f&&rotation>.925f;
        const bool atSeat=gap<=std::min(.019f,depth*.26f)&&gap>=-.031f&&radial2<seat*seat
            &&alignment>.86f&&rotation>.94f;
        if(state.phase==Phase::carrying){
            // At low frame rates a genuine push can cross the entire mouth
            // between two poses. Require a short, inward, aligned segment.
            // Merely appearing at the final pose never counts as insertion.
            bool crossed=false;
            if(aligned&&approach_&&in.sample>approach_->sample&&in.sample-approach_->sample<=90
               &&approach_->gap>=depth&&gap<depth&&gap>=-.031f&&radial2<radius*radius){
                const float travel=approach_->gap-gap;
                const auto side=radial-approach_->radial;
                const auto edge=approach_->radial+side*((approach_->gap-depth)/travel);
                const auto maxStep=.0055f*float(in.sample-approach_->sample);
                crossed=length2(edge)<radius*radius&&length2(side)<.49f*travel*travel
                    &&travel*travel+length2(side)<=maxStep*maxStep;
            }
            if(crossed&&atSeat){
                state.slide=0;state.withdrawn=false;phase(Phase::seated);
            }else if(!in.grip)phase(resting());
            else if(crossed||(aligned&&gap>depth*.61f&&gap<depth+.034f&&radial2<radius*radius)){
                state.slide=std::max(gap,0.f);state.withdrawn=rig->mustExtract;phase(Phase::guided);
            }else if(aligned&&gap>=depth&&gap<depth+.16f&&radial2<4.f*radius*radius)
                approach_=Approach{in.sample,gap,radial};
            else approach_.reset();
        }else if(atSeat){
            state.slide=0;state.withdrawn=false;phase(Phase::seated);
        }else if(!in.grip)phase(resting());
        else if(gap>depth+.069f||gap<-.04f||radial2>2.56f*radius*radius||alignment<.68f||rotation<.84f){
            phase(Phase::carrying);
        }else{
            state.slide=std::max(gap,0.f);
        }
        break;
    }
    case Phase::seated:
        if(!in.grip&&!in.firing){
            if(rig->openFirst||(rig->type!=Action::tube&&(chamberRounds==0||in.mode==2)))phase(Phase::needAction);
            else submit();
        }
        break;
    case Phase::needAction:break;
    case Phase::pulling:
    case Phase::returning:{
        const auto progress=actionProgress(*rig,relativePose(rig->gun,in.palm).position-start_,state.actionOpen);
        const bool returnByHand=rig->type==Action::bolt||rig->type==Action::pump;
        if(!progress){
            // A fast reach can straddle two skin publications. Hold the last
            // valid position through a brief excursion, never count an invalid
            // sample as travel or accept a release outside the guide.
            if(!offAxisSince_)offAxisSince_=in.now;
            if(in.grip&&in.now-offAxisSince_<75)break;
            state.stroke=0;
            phase(rig->openFirst&&!state.actionOpen?Phase::idle:Phase::needAction);
            break;
        }
        offAxisSince_=0;
        state.stroke=*progress;
        if(!extended_&&state.stroke>=.87f){extended_=true;phase(Phase::returning);}
        const bool complete=extended_&&(!returnByHand||state.stroke<.22f);
        if(!in.grip&&!in.firing){
            state.stroke=0;
            if(!complete)phase(rig->openFirst&&!state.actionOpen?Phase::idle:Phase::needAction);
            else if(rig->openFirst&&!state.actionOpen){state.actionOpen=true;phase(Phase::empty);}
            else submit();
        }
        break;
    }
    case Phase::submitted:
        if(in.now>=submitUntil_+650)phase(Phase::idle);
        break;
    default:break;
    }
    state.ownsGrip=holds(state.phase);
    result.blockFire=state.dry||(state.phase!=Phase::idle&&state.phase!=Phase::moving);
    result.submit=state.phase==Phase::submitted&&in.now<submitUntil_&&!in.firing;
    result.state=state;
    return result;
}
}
