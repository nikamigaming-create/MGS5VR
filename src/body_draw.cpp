#include "mgs5vr/body_draw.hpp"
#include "mgs5vr/field_gear.hpp"
#include "mgs5vr/controls_editor.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <mutex>

namespace mgs5vr {
namespace {
std::mutex drawMutex;
std::array<std::optional<PendingDraw>,2> pendingDraws; // 0 = left hand (item), 1 = right hand (firearms/support)
FieldLoadout loadout;
constexpr std::array slotNames{"hip","back","sidearm","support"};
constexpr std::array axisNames{"x","y","z"};
std::string coordinateKey(size_t slot,size_t axis){
    return std::string("settings.draw_")+slotNames[slot]+"_"+axisNames[axis]+"_cm";
}
}
void requestBodyDraw(PendingDraw draw){
    std::lock_guard lock(drawMutex);
    pendingDraws[draw.slot==DrawSlot::item?0:1]=draw;
}
std::optional<PendingDraw> takeBodyDraw(){
    std::lock_guard lock(drawMutex);
    for(auto& slot:pendingDraws){
        if(slot){std::optional<PendingDraw> result;result.swap(slot);return result;}
    }
    return {};
}
void cancelBodyDraw(bool rightHandOnly){
    std::lock_guard lock(drawMutex);
    pendingDraws[1].reset();
    if(!rightHandOnly)pendingDraws[0].reset();
}
PouchResult PouchDraw::update(const PouchContents& contents,Pose palm,bool available,bool grip,uint64_t now,size_t first,size_t end){
    PouchResult result;
    available=available&&valid(palm);
    if(!available||(last_&&now<last_)){
        held_.reset();pulled_=false;candidate_=contents.size();
        contact_.update(0,false,false,false,grip,now);
    }
    last_=now;
    if(!available)return result;
    size_t nearest=contents.size(),previous=contents.size();
    float best=compartmentReach*compartmentReach;
    for(size_t i=first;i<std::min(end,contents.size());++i){
        if(!contents[i].equipment||!valid(contents[i].world))continue;
        const auto d=palm.position-contents[i].world.position;
        const auto distance=dot(d,d);
        if(i==candidate_&&distance<=.15f*.15f)previous=i;
        if(distance<best){nearest=i;best=distance;}
    }
    const size_t chosen=nearest<contents.size()?nearest:previous;
    const bool touching=nearest<contents.size();
    const bool withinReach=chosen<contents.size();
    const uint64_t key=withinReach?(uint64_t(contents[chosen].equipment)<<8)|(chosen+1):0;
    const auto contact=contact_.update(key,withinReach,touching,withinReach,grip,now);
    candidate_=contact.item?static_cast<size_t>((contact.item&0xffu)-1):contents.size();
    if(!held_&&contact.grab&&withinReach){
        held_=PouchGrip{chosen,contents[chosen].equipment,relativePose(palm,contents[chosen].world)};
        grabbedAt_=now;
        pulled_=false;
    }
    result.pulse=!held_&&contact.pulse;
    if(!held_)return result;
    const auto& entry=contents[held_->index];
    if(entry.equipment==held_->equipment&&valid(entry.world)){
        auto carry=*held_;
        const float t=std::min(1.f,static_cast<float>(now-grabbedAt_)/150.f);
        carry.closed=t*t*(3.f-2.f*t);
        carry.palmFromItem.position=carry.palmFromItem.position*(1.f-carry.closed);
        const auto item=compose(palm,carry.palmFromItem);
        const auto offset=item.position-entry.world.position;
        const auto distance=dot(offset,offset);
        if(distance>.10f*.10f)pulled_=true;
        result.ownsGrip=true;
        if(grip){
            result.held=carry;
            // Close around the object from the actual contact pose over the
            // same interval as the fingers. Keep the captured wrist orientation.
            return result;
        }
        if(pulled_&&distance>.075f*.075f)result.equip=held_->index;
    }
    held_.reset();pulled_=false;
    return result;
}
DeviceDraw DeviceHolster::update(uintptr_t owner,std::optional<Pose> mount,Vec3 socket,Pose palm,bool grip,uint64_t now){
    if(owner_!=owner){*this={};owner_=owner;}
    const bool available=owner&&mount&&valid(*mount)&&valid(palm);
    const auto local=available?relativePose(*mount,palm).position:Vec3{};
    const auto delta=local-socket;
    const float distance=dot(delta,delta);
    const auto contact=contact_.update(owner,available,distance<deviceReach*deviceReach,distance<.15f*.15f,grip,now);
    if(!grip||!available){inPalm_.reset();requested_.reset();}
    if(requested_&&(now<*requested_||now-*requested_>500))inPalm_.reset();
    if(contact.grab){
        inPalm_=relativePose(palm,*mount);
        startInMount_=local;
    }
    DeviceDraw result{contact.pulse,false,inPalm_.has_value(),inPalm_};
    if(inPalm_){
        const auto pull=local-startInMount_;
        if(!requested_&&dot(pull,pull)>=.08f*.08f){result.equip=true;requested_=now;}
    }
    return result;
}
std::optional<Pose> pulledReceiver(const ReceiverPull& pull,Pose palm,Pose nativeMount,uint64_t now){
    if(!pull.mount.model||!valid(pull.mount.world)||!valid(pull.palmAtContact)||!valid(palm)||!valid(nativeMount)
        ||now<pull.time||now-pull.time>300)return {};
    const auto source=relativePose(pull.mount.world,nativeMount);
    if(dot(source.position,source.position)>.06f*.06f||std::abs(source.orientation.w)<.985f)return {};
    return compose(palm,relativePose(pull.palmAtContact,pull.mount.world));
}
void publishFieldLoadout(FieldLoadout next){
    std::lock_guard lock(drawMutex);
    loadout=next;
}
std::optional<FieldLoadout> fieldLoadout(uintptr_t owner,uint64_t activation,uint64_t now){
    std::lock_guard lock(drawMutex);
    if(!owner||owner!=loadout.owner||activation!=loadout.activation||now<loadout.time||now-loadout.time>500)return {};
    return loadout;
}
ReceiverGrab ReceiverContact::update(const std::array<MountedReceiver,6>& mounts,Vec3 palm,bool grip,
                                     unsigned equipped,uint64_t now,bool weaponReady,float trackingTravel){
    const MountedReceiver* nearest=nullptr;
    float best=receiverReach*receiverReach;
    const MountedReceiver* previous=nullptr;
    for(const auto& mount:mounts){
        if(!mount.model||!mount.equipment||!valid(mount.world))continue;
        const auto delta=mount.world.position-palm;
        const auto d=dot(delta,delta);
        if(mount.model==candidate_&&d<=.16f*.16f)previous=&mount;
        if(d<best){nearest=&mount;best=d;}
    }
    const auto* item=nearest?nearest:previous;
    const auto contact=contact_.update(item?item->model:0,item!=nullptr,nearest!=nullptr,item!=nullptr,grip,now);
    candidate_=contact.item;
    ReceiverGrab result;
    result.pulse=contact.pulse;
    if(!grip){pending_=0;rejected_=false;holstered_.reset();}
    if(contact.grab&&item){
        result.acquired=*item;
        if(item->holstered){
            holstered_=*item;
            contactInMount_=relativePose(item->world,Pose{{},palm}).position;
        }else result.equip=*item;
    }
    if(holstered_){
        const auto mount=std::find_if(mounts.begin(),mounts.end(),[&](const MountedReceiver& current){
            return current.holstered&&current.model==holstered_->model&&current.equipment==holstered_->equipment
                &&current.modelCode==holstered_->modelCode&&valid(current.world);
        });
        if(mount==mounts.end()){
            holstered_.reset();
        }else{
            const auto movement=relativePose(mount->world,Pose{{},palm}).position-contactInMount_;
            // The calibrated receiver has +Z pointing down the well.
            const bool pulled=sidearmProfile(mount->modelCode)?-movement.z>=.08f:dot(movement,movement)>=.08f*.08f;
            // A shift in the native crouch can sweep the thigh past a
            // stationary hand. Require real controller travel as well.
            if(pulled&&trackingTravel>=.075f){result.equip=*mount;holstered_.reset();}
        }
    }
    if(result.equip){
        pending_=result.equip->equipment;
        pressedAt_=now;
    }
    if(pending_){
        if(now<pressedAt_||now-pressedAt_>700){pending_=0;rejected_=true;}
        else if(equipped==pending_){
            result.allowReady=true;
            if(weaponReady)pending_=0;
        }
    }
    result.waiting=pending_||rejected_||result.acquired||result.equip||holstered_;
    return result;
}
void BodyDraw::configure(const ControlBindings& controls){
    enabled_=controls.setting("settings.body_draw")!=0;
    teach_=static_cast<int>(controls.setting("settings.teach_draw_position"));
    for(size_t i=0;i<positions_.size();++i){
        positions_[i]={controls.setting(coordinateKey(i,0))*.01f,controls.setting(coordinateKey(i,1))*.01f,
                       controls.setting(coordinateKey(i,2))*.01f};
    }
    reset();
}
void BodyDraw::reset(){
    armed_=pressed_=false;pending_.reset();neutralSlot_.reset();neutralGrip_.reset();pullGrip_.reset();owner_=epoch_=0;
}
std::optional<DrawSlot> BodyDraw::nearest(Vec3 position) const{
    float best=.13f*.13f;
    std::optional<DrawSlot> slot;
    for(size_t i=0;i<positions_.size();++i){
        const auto delta=position-positions_[i];
        const float distance=dot(delta,delta);
        if(distance<best){best=distance;slot=static_cast<DrawSlot>(i);}
    }
    return slot;
}
bool BodyDraw::atSupport(Vec3 position) const{return nearest(position)==DrawSlot::support;}
float BodyDraw::firearmDistanceSquared(Vec3 position) const{
    float best=1.f;
    for(size_t i=0;i<3;++i){
        const auto d=position-positions_[i];
        best=std::min(best,dot(d,d));
    }
    return best;
}
DrawGesture BodyDraw::update(bool eligible,bool grip,Vec3 position,uint64_t owner,uint64_t epoch,
                             std::optional<Vec3> trackedGrip){
    if(!eligible||!owner||(!enabled_&&!teach_)){reset();return {};}
    if(owner_!=owner||epoch_!=epoch){reset();owner_=owner;epoch_=epoch;}
    if(!grip){
        armed_=true;pressed_=false;pending_.reset();pullGrip_.reset();
        neutralSlot_=nearest(position);neutralPalm_=position;neutralGrip_=trackedGrip;
        return {};
    }
    if(!armed_)return {};
    if(!pressed_){
        pressed_=true;
        if(teach_){armed_=false;return {{},static_cast<DrawSlot>(teach_-1),true};}
        pending_=nearest(position);start_=position;
        // Native Ready can take the palm onto the previously selected long
        // gun on the squeeze frame. Keep the preceding holster contact only
        // if the actual controller is still there. Require a physical pull.
        pullGrip_=trackedGrip;
        if(neutralSlot_&&neutralGrip_&&trackedGrip){
            const auto moved=*trackedGrip-*neutralGrip_;
            if(dot(moved,moved)<.06f*.06f){
                pending_=neutralSlot_;start_=neutralPalm_;pullGrip_=neutralGrip_;
            }
        }
    }
    if(!pending_)return {};
    const auto distance=position-start_;
    if(pullGrip_&&trackedGrip){
        const auto travel=*trackedGrip-*pullGrip_;
        if(dot(travel,travel)<.08f*.08f)return {{},{},true};
    }
    if(dot(distance,distance)<.08f*.08f)return {{},{},true};
    const auto selected=pending_;pending_.reset();
    return {selected,{},true};
}
bool BodyDraw::savePosition(DrawSlot slot,Vec3 position,const std::filesystem::path& path,std::string& error){
    const size_t i=static_cast<size_t>(slot);
    const std::array values{position.x,position.y,position.z};
    for(float v:values)if(!std::isfinite(v)||std::abs(v)>1.2f){error="Outside draw range";return false;}
    for(size_t n=0;n<positions_.size();++n){
        const auto delta=position-positions_[n];
        if(n!=i&&dot(delta,delta)<.16f*.16f){error="Draw positions must be at least 16 cm apart";return false;}
    }
    std::ifstream file(path,std::ios::binary);
    if(!file){error="Could not read the current controls file";return false;}
    const std::string baseline{std::istreambuf_iterator<char>{file},{}};
    file.close();
    auto next=replaceControlBinding(baseline,"settings.teach_draw_position","0");
    next=replaceControlBinding(std::move(next),"settings.body_draw","1");
    for(size_t axis=0;axis<3;++axis)
        next=replaceControlBinding(std::move(next),coordinateKey(i,axis),std::to_string(std::lround(values[axis]*100)));
    if(!saveControlBinding(path,baseline,next,error))return false;
    positions_[i]=position;teach_=0;enabled_=true;
    return true;
}
}
