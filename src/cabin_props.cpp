#include "mgs5vr/cabin_props.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace mgs5vr {
namespace {
constexpr Quat flat{-.70710678f,0,0,.70710678f};
constexpr float pullRange=2.6f;
constexpr Vec3 cabinMin{-.95f,-2.70f,-1.34f},cabinMax{.95f,0,2.4f};
Pose rigid(Pose pose){
    auto& q=pose.orientation;
    const double n=std::sqrt(double(q.x)*q.x+double(q.y)*q.y+double(q.z)*q.z+double(q.w)*q.w);
    if(std::isfinite(n)&&n>.5)q={float(q.x/n),float(q.y/n),float(q.z/n),float(q.w/n)};
    return pose;
}
Vec3 extent(Pose pose){
    const auto x=rotate(pose.orientation,{1,0,0}),y=rotate(pose.orientation,{0,1,0}),z=rotate(pose.orientation,{0,0,1});
    return {std::abs(x.x)*cabinTapeHalf.x+std::abs(y.x)*cabinTapeHalf.y+std::abs(z.x)*cabinTapeHalf.z,
            std::abs(x.y)*cabinTapeHalf.x+std::abs(y.y)*cabinTapeHalf.y+std::abs(z.y)*cabinTapeHalf.z,
            std::abs(x.z)*cabinTapeHalf.x+std::abs(y.z)*cabinTapeHalf.y+std::abs(z.z)*cabinTapeHalf.z};
}
float distanceBox(Vec3 point,const CabinTape& tape){
    const auto p=compose(inverse(tape.pose),Pose{{},point}).position;
    const Vec3 delta{std::max(0.f,std::abs(p.x)-cabinTapeHalf.x),
        std::max(0.f,std::abs(p.y)-cabinTapeHalf.y),std::max(0.f,std::abs(p.z)-cabinTapeHalf.z)};
    return dot(delta,delta);
}
float length(Vec3 p){return std::sqrt(dot(p,p));}
// Conservative approximation in the same measured room coordinates used
// by the loose props. Raised support surfaces and the hull limit the pull.
bool clearCabinPath(Vec3 from,Vec3 to,Vec3 half={}){
    const auto delta=to-from;
    if(dot(delta,delta)>16.f)return false;
    const auto steps=std::max(1,static_cast<int>(std::ceil(length(delta)/.025f)));
    for(int i=0;i<=steps;++i){
        const auto p=from+delta*(static_cast<float>(i)/static_cast<float>(steps));
        if(p.x<cabinMin.x+half.x-.003f||p.x>cabinMax.x-half.x+.003f
            ||p.z<cabinMin.z+half.z-.003f||p.z>cabinMax.z-half.z+.003f
            ||p.y<cabinNativeSupportHeight(p)+half.y-.021f)return false;
    }
    return true;
}
float aimDistance(Pose aim,const CabinPullTarget& prop){
    const auto local=compose(inverse(prop.pose),aim);
    const auto v=rotate(local.orientation,{0,0,-1});
    const std::array<float,3> p{local.position.x,local.position.y,local.position.z};
    const std::array<float,3> d{v.x,v.y,v.z};
    const std::array<float,3> h{prop.half.x+.035f,prop.half.y+.035f,prop.half.z+.035f};
    float first=0,last=pullRange;
    constexpr float miss=std::numeric_limits<float>::infinity();
    for(size_t axis=0;axis<3;++axis){
        if(std::abs(d[axis])<.0001f){
            if(std::abs(p[axis])>h[axis])return miss;
            continue;
        }
        const float a=(-h[axis]-p[axis])/d[axis],b=(h[axis]-p[axis])/d[axis];
        first=std::max(first,std::min(a,b));last=std::min(last,std::max(a,b));
        if(first>last)return miss;
    }
    return first;
}
Vec3 cross(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
Vec3 angularVelocity(Quat before,Quat after,float dt){
    auto q=compose(Pose{after,{}},inverse(Pose{before,{}})).orientation;
    if(q.w<0)q={-q.x,-q.y,-q.z,-q.w};
    const float s=std::sqrt(std::max(0.f,1-q.w*q.w));
    return s<.0001f||dt<=0?Vec3{}:Vec3{q.x,q.y,q.z}*(2*std::acos(std::clamp(q.w,-1.f,1.f))/(s*dt));
}
Vec3 limit(Vec3 p,float maximum){const float n=length(p);return n>maximum?p*(maximum/n):p;}
Vec3 inverseInertia(Pose pose,Vec3 impulse){
    const auto local=rotate(inverse(pose).orientation,impulse);const auto h=cabinTapeHalf;
    const Vec3 response{local.x/(cabinTapeMass*(h.y*h.y+h.z*h.z)/3),
        local.y/(cabinTapeMass*(h.x*h.x+h.z*h.z)/3),local.z/(cabinTapeMass*(h.x*h.x+h.y*h.y)/3)};
    return rotate(pose.orientation,response);
}
Quat turn(Quat q,Vec3 angular,float dt){
    const float speed=length(angular);if(speed<.001f)return q;
    const float angle=speed*dt*.5f,s=std::sin(angle)/speed;
    return rigid(compose(Pose{{angular.x*s,angular.y*s,angular.z*s,std::cos(angle)},{}},Pose{q,{}})).orientation;
}
Quat blendRotation(Quat a,Quat b,float t){
    const float dotq=a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;
    if(dotq<0)b={-b.x,-b.y,-b.z,-b.w};
    Quat q{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,a.z+(b.z-a.z)*t,a.w+(b.w-a.w)*t};
    const float n=std::sqrt(q.x*q.x+q.y*q.y+q.z*q.z+q.w*q.w);
    return n>.0001f?Quat{q.x/n,q.y/n,q.z/n,q.w/n}:b;
}
// Separating-axis contact for real tape OBBs. Keep the minimum-penetration
// normal, including edge/edge axes, so tilted or stacked tapes cannot overlap.
bool contact(const CabinTape& a,const CabinTape& b,Vec3& normal,float& penetration,Vec3 bHalf=cabinTapeHalf){
    const std::array<Vec3,3> aa{rotate(a.pose.orientation,{1,0,0}),rotate(a.pose.orientation,{0,1,0}),rotate(a.pose.orientation,{0,0,1})};
    const std::array<Vec3,3> bb{rotate(b.pose.orientation,{1,0,0}),rotate(b.pose.orientation,{0,1,0}),rotate(b.pose.orientation,{0,0,1})};
    const std::array<float,3> h{cabinTapeHalf.x,cabinTapeHalf.y,cabinTapeHalf.z},bh{bHalf.x,bHalf.y,bHalf.z};
    const auto delta=b.pose.position-a.pose.position;penetration=100;
    const auto axis=[&](Vec3 n){
        const float len=length(n);if(len<.0001f)return true;n=n*(1/len);
        float radius{};for(size_t i=0;i<3;++i)radius+=h[i]*std::abs(dot(aa[i],n))+bh[i]*std::abs(dot(bb[i],n));
        const float d=dot(delta,n),overlap=radius-std::abs(d);if(overlap<=0)return false;
        if(overlap<penetration){penetration=overlap;normal=n*(d<0?-1.f:1.f);}return true;
    };
    for(const auto n:aa)if(!axis(n))return false;
    for(const auto n:bb)if(!axis(n))return false;
    for(const auto aAxis:aa)for(const auto bAxis:bb){
        const Vec3 n{aAxis.y*bAxis.z-aAxis.z*bAxis.y,aAxis.z*bAxis.x-aAxis.x*bAxis.z,aAxis.x*bAxis.y-aAxis.y*bAxis.x};
        if(!axis(n))return false;
    }
    return true;
}
bool dynamic(const CabinTape& tape){return tape.hand<0&&tape.state!=CabinTapeState::seated&&tape.state!=CabinTapeState::ejecting&&tape.state!=CabinTapeState::presented;}
void playerContact(CabinTape& tape,const CabinLayout& layout){
    CabinTape player;player.pose=layout.player;Vec3 normal{};float penetration{};
    if(contact(tape,player,normal,penetration,cabinNativePlayerHalf)){
        tape.pose.position=tape.pose.position-normal*(penetration+.0001f);
        const float into=dot(tape.velocity,normal);if(into>0)tape.velocity=tape.velocity-normal*(1.12f*into);
    }
}
void supportContacts(CabinTape& tape,const CabinLayout& layout){
        CabinTape support;support.pose=layout.seat;Vec3 normal{};float penetration{};
        if(contact(tape,support,normal,penetration,layout.seatHalf)){
            tape.pose.position=tape.pose.position-normal*(penetration+.0001f);
            const float into=dot(tape.velocity,normal);if(into>0)tape.velocity=tape.velocity-normal*(1.12f*into);
        }
}
Quat seatedRotation(Quat relative) noexcept {
    const auto axis=rotate(relative,{1,0,0});
    const auto face=rotate(relative,{0,0,1});
    return face.z<0?(axis.x<0?Quat{0,1,0,0}:Quat{1,0,0,0})
                   :(axis.x<0?Quat{0,0,1,0}:Quat{});
}
float ramp(float value) noexcept {
    const float x=std::clamp(value,0.f,1.f);
    return x*x*(3.f-2.f*x);
}
void placeHeldTape(CabinTape& tape,Pose pose,const CabinLayout& layout,bool allowGuide) noexcept {
    tape.pose=rigid(pose);
    tape.state=CabinTapeState::held;
    if(allowGuide){
        const auto relative=compose(inverse(layout.slot),tape.pose);
        const auto normal=rotate(relative.orientation,{0,0,1});
        const auto longAxis=rotate(relative.orientation,{1,0,0});
        const auto p=relative.position;
        const float agreement=std::min(std::abs(normal.z),std::abs(longAxis.x));
        const bool aligned=std::abs(p.x)<.040f&&p.y>-.092f&&p.y<.045f
            &&std::abs(p.z)<.090f&&agreement>.76f;
        if(aligned){
            // Taper all correction to zero at every entry boundary. The hand
            // still supplies depth. Never roll a sideways tape into the deck.
            const float capture=ramp((.040f-std::abs(p.x))/.016f)
                *ramp((.045f-std::abs(p.y))/.018f)*ramp((.052f-std::abs(p.z))/.034f)
                *ramp((agreement-.76f)/.13f);
            const auto angle=blendRotation(relative.orientation,seatedRotation(relative.orientation),.58f*capture);
            const float lateral=1-.83f*capture;
            tape.pose=compose(layout.slot,Pose{angle,{p.x*lateral,p.y*lateral,p.z}});
            tape.state=CabinTapeState::guiding;
            return;
        }
    }
    const auto e=extent(tape.pose);
    const auto p=compose(inverse(layout.seat),tape.pose).position;
    if(std::abs(p.x)<layout.seatHalf.x&&std::abs(p.z)<layout.seatHalf.z&&p.y+e.y>-layout.seatHalf.y)
        tape.pose.position.y=std::max(tape.pose.position.y,layout.seat.position.y+layout.seatHalf.y+e.y);
    playerContact(tape,layout);
}
}
bool cabinTapeAtLatch(const CabinTape& tape,const CabinLayout& layout) noexcept {
    if(tape.state!=CabinTapeState::guiding)return false;
    const auto relative=compose(inverse(layout.slot),tape.pose);
    return std::abs(relative.position.x)<.021f&&std::abs(relative.position.y)<.030f
        &&std::abs(relative.position.z)<.035f
        &&std::abs(rotate(relative.orientation,{0,0,1}).z)>.89f
        &&std::abs(rotate(relative.orientation,{1,0,0}).x)>.89f;
}
void joinCabinTape(CabinTape& tape,const CabinBenchFrame& bench,Pose solvedPalm) noexcept {
    if(tape.hand<0||tape.hand>1||tape.state==CabinTapeState::pulling||!valid(solvedPalm))return;
    const auto& grip=bench.grips[tape.hand];
    const auto solvedGrip=compose(solvedPalm,inverse(grip.palmInGrip));
    placeHeldTape(tape,compose(solvedGrip,grip.tapeInGrip),bench.layout,grip.allowGuide);
}
CabinTapeContact cabinTapeContact(const CabinBenchFrame& bench,size_t side,Pose input,Pose solved) noexcept {
    if(side>=bench.grips.size()||!valid(input)||!valid(solved))return {};
    for(size_t i=0;i<bench.tapes.size();++i){
        const auto& tape=bench.tapes[i];
        if(tape.hand!=static_cast<int>(side)||tape.state==CabinTapeState::pulling)continue;
        const auto target=compose(input,bench.grips[side].palmInGrip);
        return {compose(solved,inverse(target)),bench.grips[side].acquiredAt,static_cast<int>(i),
            cabinTapeAtLatch(tape,bench.layout)};
    }
    return {};
}
std::optional<CabinPropId> CabinPullGesture::update(Pose grip,Pose aim,float squeeze,bool available,
    std::span<const CabinPullTarget> props,uint64_t now,bool& lockPulse){
    lockPulse=false;
    if(!available||!valid(grip)||!valid(aim)||!std::isfinite(squeeze)
        ||(last_&&(now<=last_||now-last_>120))) *this={};
    last_=now;
    if(!available||!valid(grip)||!valid(aim)||!std::isfinite(squeeze))return {};
    if(squeeze<=.25f){armed_=true;target_.reset();return {};}
    if(!target_&&armed_&&squeeze>.55f){
        armed_=false;
        float closest=pullRange;
        for(const auto& prop:props){
            const auto delta=prop.pose.position-grip.position;
            if(!valid(prop.pose)||length(delta)<.24f||length(delta)>pullRange)continue;
            const auto hit=aimDistance(aim,prop);
            if(hit>=closest||!clearCabinPath(aim.position,prop.pose.position))continue;
            closest=hit;target_=prop.id;
            back_=delta*(-1.f/length(delta));
        }
        if(target_){start_=grip.position;started_=now;lockPulse=true;}
        return {};
    }
    if(!target_)return {};
    const auto prop=std::find_if(props.begin(),props.end(),[&](const auto& p){return p.id==*target_;});
    const auto delta=grip.position-start_;
    const float back=dot(delta,back_);
    const auto sideways=delta-back_*back;
    if(prop==props.end()||now-started_>420||back<-.07f||dot(sideways,sideways)>.12f*.12f){
        target_.reset();return {};
    }
    if(back<.105f||back<.60f*static_cast<float>(now-started_)*.001f)return {};
    const auto result=target_;
    target_.reset();
    return clearCabinPath(grip.position,prop->pose.position)?result:std::nullopt;
}
void CabinPullFlight::begin(Vec3 position,uint64_t now,uint64_t scene) noexcept{
    origin=position;started=last=now;generation=scene;duration=0;
}
CabinPullStep CabinPullFlight::advance(Vec3& position,Vec3 catchPosition,Vec3 half,
    uint64_t now,uint64_t scene) noexcept{
    if(!scene||scene!=generation||now<last||now-last>120||length(catchPosition-origin)>pullRange+.25f)
        return CabinPullStep::blocked;
    last=now;
    if(duration==0)duration=std::clamp(length(catchPosition-origin)*.18f,.22f,.46f);
    const float t=std::min(1.f,static_cast<float>(now-started)*.001f/duration);
    const float blend=t*t*(3-2*t);
    auto next=origin+(catchPosition-origin)*blend;
    next.y+=.18f*4*t*(1-t);
    if(!clearCabinPath(position,next,half))return CabinPullStep::blocked;
    position=next;
    return t>=1.f?CabinPullStep::caught:CabinPullStep::flying;
}
void containCabinProp(Vec3& point,Vec3& velocity,Vec3 half) noexcept{
    const auto x=std::clamp(point.x,cabinMin.x+half.x,cabinMax.x-half.x);
    const auto y=std::min(point.y,cabinMax.y-half.y);
    const auto z=std::clamp(point.z,cabinMin.z+half.z,cabinMax.z-half.z);
    if(x!=point.x&&velocity.x*(point.x-x)>0)velocity.x=0;
    if(y!=point.y&&velocity.y>0)velocity.y=0;
    if(z!=point.z&&velocity.z*(point.z-z)>0)velocity.z=0;
    point.x=x;point.y=y;point.z=z;
}
CabinLayout nativeCabinLayout(Pose origin,uint64_t generation) noexcept{
    CabinLayout layout{};if(!valid(origin)||!generation)return layout;
    origin=uprightOrigin(rigid(origin));
    const auto fromWorld=inverse(origin);
    const auto local=[&](Vec3 p,Quat q=Quat{}){return compose(fromWorld,Pose{q,p+Vec3{0,1200,0}});};
    layout.room=local({});
    // The rear brown seat beside the existing iDroid/player case. Measured
    // uth0_intr0 cushion triangles span X +/- .259, Z [-1.257,-.878].
    layout.seat=local(cabinNativeSeat.position);
    // Existing mesh 10/11 player on the case: no second player is rendered.
    const auto playerRotation=compose(Pose{{0,-.608761429f,0,.793353340f},{}},Pose{flat,{}}).orientation;
    layout.player=local(cabinNativePlayer,playerRotation);
    layout.slot=cabinCarrierPose(layout.player,1);
    layout.eject=local({.619f,-2.178f,-1.087f}).position;
    layout.board=local(cabinNativeBoard.position,cabinNativeBoard.orientation);
    layout.floor=1197.30f-origin.position.y;
    layout.generation=generation;layout.verified=true;return layout;
}
CabinLayout cabinDefaultLayout() noexcept{
    // Recorded native title camera, converted to the OpenXR prop basis.
    return nativeCabinLayout(Pose{{0,.371772f,0,.928324f},{.213f,1198.17f,.106f}},1);
}
CabinBox cabinBench() noexcept{const auto l=cabinDefaultLayout();return {l.seat.position,l.seatHalf};}
Pose cabinPlayerPose() noexcept{return cabinDefaultLayout().player;}
Pose cabinSlotPose() noexcept{return cabinDefaultLayout().slot;}
Pose cabinCarrierPose(Pose player,float lidOpen) noexcept{
    // Same measured hinge and angle as the existing native cover. The cassette
    // rests against its inside face and follows it into the compartment.
    const float angle=-1.308996939f*std::clamp(lidOpen,0.f,1.f);
    const Pose hinge{{},{0,.040f,.0161394f}};
    const Pose turn{{std::sin(angle*.5f),0,0,std::cos(angle*.5f)},{}};
    return compose(player,compose(hinge,compose(turn,
        compose(inverse(hinge),Pose{{},{0,0,.004f}}))));
}
Vec3 cabinEjectButton() noexcept{return cabinDefaultLayout().eject;}
std::array<Pose,6> tapeHomes(const CabinLayout& layout) noexcept{
    std::array<Pose,6> result{};
    for(size_t i=0;i<6;++i){
        const Vec3 p{(static_cast<float>(i%3)-1)*.13f,0,-1.0675f+(i<3?-.085f:.085f)};
        const float height=cabinNativeSupportHeight(p);
        result[i]=compose(layout.room,Pose{flat,{p.x,height+cabinTapeHalf.z+.004f,p.z}});
    }
    return result;
}
float cabinNativeSupportHeight(Vec3 p) noexcept{
    float height=-2.70f;
    // Four measured cushion facets, approximated by their two slopes. The
    // case on the neighbouring seat and the folded side seat remain supports.
    if(std::abs(p.x)<=.259f&&p.z>=-1.257f&&p.z<=-.878f)
        height=-2.338f+std::max(std::abs(p.x)*.097f,
            (p.z>=-1.0675f?(p.z+1.0675f)*.154f:(-1.0675f-p.z)*.132f));
    if(p.x>=.343f&&p.x<=.857f&&p.z>=-1.243f&&p.z<=-.840f)height=std::max(height,-2.2122f);
    if(p.x>=-.925f&&p.x<=-.523f&&p.z>=-.814f&&p.z<=.747f)height=std::max(height,-2.3957f);
    return height;
}
std::array<Pose,6> cabinTapeHomes() noexcept{
    return tapeHomes(cabinDefaultLayout());
}
void CabinProps::reset() noexcept{*this=CabinProps{};}
void CabinProps::step(float dt){
    const auto& layout=frame_.layout;
    for(auto& tape:frame_.tapes){
        if(!dynamic(tape))continue;
        const auto before=tape.pose.position;const auto priorExtent=extent(tape.pose);
        tape.velocity.y-=9.81f*dt;
        tape.pose.position=tape.pose.position+tape.velocity*dt;
        tape.pose.orientation=turn(tape.pose.orientation,tape.angularVelocity,dt);
        const auto e=extent(tape.pose);const auto p=tape.pose.position;
        const auto roomPoint=compose(inverse(layout.room),Pose{{},p}).position;
        const float surface=cabinNativeSupportHeight(roomPoint)+layout.room.position.y;
        const float floor=before.y-priorExtent.y>=surface-.02f?surface:layout.floor;
        if(p.y-e.y<floor){
            tape.pose.position.y=floor+e.y;
            // The support force acts at the lowest corner/edge. Its moment
            // tips a released tilted cassette until a broad face settles.
            Vec3 support{};const std::array<float,3> h{cabinTapeHalf.x,cabinTapeHalf.y,cabinTapeHalf.z};
            const std::array<Vec3,3> axes{rotate(tape.pose.orientation,{1,0,0}),rotate(tape.pose.orientation,{0,1,0}),rotate(tape.pose.orientation,{0,0,1})};
            for(size_t i=0;i<3;++i)if(std::abs(axes[i].y)>.0001f)support=support-axes[i]*(h[i]*(axes[i].y<0?-1.f:1.f));
            const Vec3 up{0,1,0};const float closing=(tape.velocity+cross(tape.angularVelocity,support)).y;
            if(closing<0){
                const float response=1/cabinTapeMass+cross(inverseInertia(tape.pose,cross(support,up)),support).y;
                const float impulse=-1.12f*closing/response;
                tape.velocity.y+=impulse/cabinTapeMass;
                tape.angularVelocity=limit(tape.angularVelocity+inverseInertia(tape.pose,cross(support,up*impulse)),12.f);
            }
            const float friction=std::max(0.f,1.f-9.f*dt);
            tape.velocity.x*=friction;tape.velocity.z*=friction;tape.angularVelocity=tape.angularVelocity*friction;
            if(length(tape.velocity)<.025f&&length(tape.angularVelocity)<.08f){tape.velocity={};tape.angularVelocity={};tape.state=CabinTapeState::resting;}
        }else tape.state=CabinTapeState::falling;
        playerContact(tape,layout);
        supportContacts(tape,layout);
        // Cabin-contained props remain recoverable on the native floor.
        auto roomPose=compose(inverse(layout.room),tape.pose);const auto roomExtent=extent(roomPose);
        const auto beforeClamp=roomPose.position;
        auto roomVelocity=rotate(inverse(layout.room).orientation,tape.velocity);
        containCabinProp(roomPose.position,roomVelocity,roomExtent);
        // Bound only the translation that actually hit a wall. Repeatedly
        // round-tripping a resting orientation through inverse(room) and room
        // accumulates float quaternion error until a flat tape starts tipping.
        if(roomPose.position.x!=beforeClamp.x||roomPose.position.y!=beforeClamp.y||roomPose.position.z!=beforeClamp.z){
            tape.pose.position=compose(layout.room,Pose{{},roomPose.position}).position;
            tape.velocity=rotate(layout.room.orientation,roomVelocity);
        }
    }
    for(unsigned iteration=0;iteration<3;++iteration)for(size_t i=0;i<6;++i)for(size_t j=i+1;j<6;++j){
        auto& a=frame_.tapes[i];auto& b=frame_.tapes[j];const bool da=dynamic(a),db=dynamic(b);
        if(!da&&!db)continue;
        Vec3 normal{};float penetration{};if(!contact(a,b,normal,penetration))continue;
        const float wa=da?1.f/cabinTapeMass:0,wb=db?1.f/cabinTapeMass:0,total=wa+wb;
        if(da)a.pose.position=a.pose.position-normal*(penetration*wa/total);
        if(db)b.pose.position=b.pose.position+normal*(penetration*wb/total);
        const float closing=dot(b.velocity-a.velocity,normal);
        if(closing<0){const float impulse=-1.12f*closing/total;
            if(da)a.velocity=a.velocity-normal*(impulse*wa);
            if(db)b.velocity=b.velocity+normal*(impulse*wb);}
    }
}
CabinBenchFrame CabinProps::update(const std::array<CabinHand,2>& hands,uint64_t now,CabinLayout layout,
    const CabinPullInput& pull,const CabinTapeContacts& contacts,bool playEnabled){
    if(initialized_&&layout.verified&&layout.generation!=frame_.layout.generation)reset();
    if(!initialized_){
        layout.room=rigid(layout.room);layout.seat=rigid(layout.seat);layout.player=rigid(layout.player);
        layout.slot=rigid(layout.slot);layout.board=rigid(layout.board);
        initialized_=true;frame_.layout=layout;frame_.player=layout.player;const auto homes=tapeHomes(layout);
        for(size_t i=0;i<6;++i)frame_.tapes[i].pose=rigid(homes[i]);
        for(size_t side=0;side<2;++side){
            grabbed_[side]=hands[side].grip>.55f;triggered_[side]=hands[side].trigger>.68f;
            grabArmed_[side]=hands[side].tracked&&valid(hands[side].pose)&&hands[side].grip<=.25f;
        }
    }
    const float dt=lastTime_&&now>=lastTime_?std::min(.05f,static_cast<float>(now-lastTime_)*.001f):0;
    // Physics may use bounded substeps; throw velocity must use the actual
    // sampling interval. A stale/duplicate/backwards sample is not a throw.
    const float motionDt=lastTime_&&now>lastTime_&&now-lastTime_<=150
        ?static_cast<float>(now-lastTime_)*.001f:0;
    lastTime_=now;frame_.hovered=frame_.activated=-1;frame_.ejectPressed=false;frame_.blocked=false;
    frame_.hapticMask=frame_.touchMask=0;
    frame_.nearTape={-1,-1};
    frame_.nearEject=frame_.nearPlay=frame_.playPressed=false;
    frame_.playTravel=std::max(0.f,frame_.playTravel-dt/.16f);
    frame_.ejectTravel=std::max(0.f,frame_.ejectTravel-dt/.16f);
    frame_.layout.slot=cabinCarrierPose(frame_.player,frame_.lidOpen);
    const auto slot=frame_.layout.slot;
    for(size_t side=0;side<2;++side){
        const auto& hand=hands[side];const bool tracked=hand.tracked&&valid(hand.pose);
        if(!tracked)grabArmed_[side]=false;
        else if(hand.grip<=.25f)grabArmed_[side]=true;
        const bool gripping=tracked&&(hand.grip>(grabbed_[side]?.25f:.55f));
        const bool trigger=tracked&&hand.trigger>(triggered_[side]?.32f:.68f);
        const bool triggerPress=trigger&&!triggered_[side];
        // Record edges before the pull path can return early. A held
        // trigger must not become an Eject press when tracking resumes.
        grabbed_[side]=gripping;
        triggered_[side]=!tracked||trigger;
        auto& grip=frame_.grips[side];
        const auto takeTape=[&](CabinTape& tape){
            tape.hand=static_cast<int>(side);
            tape.state=CabinTapeState::held;
            grip={compose(inverse(hand.pose),tape.pose),now,false};
            palmSeen_[side]=false;
            atLatch_[side]=false;
            proximity_[side]=-1;
            rawHeldPose_[side]=tape.pose;
        };
        const bool fingerTracked=tracked&&hand.indexTipTracked;
        const auto fingerDelta=rotate(inverse(frame_.layout.room).orientation,hand.indexTip-frame_.layout.eject);
        const bool fingerContact=fingerTracked&&std::abs(fingerDelta.x)<.018f
            &&std::abs(fingerDelta.z)<.018f&&fingerDelta.y>-.008f&&fingerDelta.y<.020f;
        const bool fingerPress=fingerContact&&!buttonContact_[side];
        // Returning from another input owner with the finger still on Eject
        // is not a new contact. Wait for a tracked clearance sample.
        if(!tracked||fingerContact)buttonContact_[side]=true;
        else if(fingerTracked&&(std::abs(fingerDelta.x)>.024f||std::abs(fingerDelta.z)>.024f
            ||fingerDelta.y<-.014f||fingerDelta.y>.028f))buttonContact_[side]=false;
        int held=-1;for(size_t i=0;i<6;++i)if(frame_.tapes[i].hand==static_cast<int>(side))held=static_cast<int>(i);
        if(!playEnabled||!fingerTracked||gripping||held>=0||trigger)playApproach_[side]=false;
        if(held>=0){
            auto& tape=frame_.tapes[static_cast<size_t>(held)];
            if(tape.state==CabinTapeState::pulling){
                const auto toRoom=inverse(frame_.layout.room);
                auto local=compose(toRoom,tape.pose);
                const auto destination=compose(toRoom,compose(hand.pose,Pose{{},{0,0,-.045f}})).position;
                auto result=CabinPullStep::blocked;
                if(gripping&&hand.trigger<=.25f)
                    result=pullFlight_[side].advance(local.position,destination,extent(local),now,pull.generation);
                if(result!=CabinPullStep::blocked){
                    CabinTape next=tape,player;
                    next.pose.position=compose(frame_.layout.room,Pose{{},local.position}).position;
                    player.pose=frame_.player;
                    Vec3 normal{};float penetration{};
                    if(contact(next,player,normal,penetration,{.0555f,.047f,.0162f}))result=CabinPullStep::blocked;
                    else tape.pose.position=next.pose.position;
                }
                if(result==CabinPullStep::blocked){
                    tape.hand=-1;tape.state=CabinTapeState::falling;
                }else if(result==CabinPullStep::caught){
                    takeTape(tape);
                    pullNeedsClear_[side]=length(slot.position-tape.pose.position)<.15f;
                    frame_.hapticMask|=uint8_t(1u<<side);
                }
                continue;
            }
            const auto& contact=contacts[side];
            const bool matched=contact.tape==held&&contact.acquiredAt==grip.acquiredAt&&valid(contact.correction);
            if(matched)palmSeen_[side]=true;
            if(tracked){const auto next=rigid(compose(hand.pose,grip.tapeInGrip));
                if(motionDt>0){tape.velocity=limit((next.position-rawHeldPose_[side].position)*(1/motionDt),3.f);
                    tape.angularVelocity=limit(angularVelocity(rawHeldPose_[side].orientation,next.orientation,motionDt),12.f);}
                else {tape.velocity={};tape.angularVelocity={};}
                // Slot guidance and collision resolution below may move the
                // displayed tape. Never feed those corrections into the next
                // hand velocity or impulse against neighbouring cassettes.
                rawHeldPose_[side]=next;
                const bool carrierOccupied=std::any_of(frame_.tapes.begin(),frame_.tapes.end(),[](const auto& other){
                    return other.state==CabinTapeState::presented||other.state==CabinTapeState::ejecting;
                });
                const auto display=matched?compose(contact.correction,next):next;
                if(length(slot.position-display.position)>.15f)pullNeedsClear_[side]=false;
                grip.allowGuide=frame_.inserted<0&&!carrierOccupied&&frame_.lidOpen>.8f&&!pullNeedsClear_[side];
                const bool wasGuiding=tape.state==CabinTapeState::guiding;
                placeHeldTape(tape,display,frame_.layout,grip.allowGuide);
                const bool latched=cabinTapeAtLatch(tape,frame_.layout);
                if(latched&&!atLatch_[side])frame_.hapticMask|=uint8_t(1u<<side);
                atLatch_[side]=latched;
                if(tape.state==CabinTapeState::guiding){
                    if(!wasGuiding)frame_.touchMask|=uint8_t(1u<<side);
                    frame_.hovered=held;
                }
            }
            if(!gripping){
                tape.hand=-1;
                grip={};
                const auto relative=compose(inverse(slot),tape.pose);
                // When matched, display/tape.pose already incorporates the
                // solved palm correction, so atLatch(tape,relative) reflects
                // the current solved palm without one-frame contact.atLatch lag.
                const bool visible=matched?true:(!palmSeen_[side]&&contact.tape<0);
                if(tracked&&visible&&cabinTapeAtLatch(tape,frame_.layout)&&frame_.inserted<0){
                    frame_.inserted=held;tape.state=CabinTapeState::seated;insertionOffset_=relative;
                    seatedOrientation_[static_cast<size_t>(held)]=seatedRotation(relative.orientation);
                    tape.velocity={};
                    tape.angularVelocity={};
                    insertionTime_=0;activationSent_=false;frame_.lidOpen=1;
                    frame_.hapticMask|=uint8_t(1u<<side);
                }else {tape.state=CabinTapeState::falling;if(!tracked){tape.velocity={};tape.angularVelocity={};}}
            }
        }else if(gripping&&grabArmed_[side]){
            int nearest=-1;float distance=.04f*.04f;
            const auto request=pull.take[side];
            if(request&&request->kind==CabinPropKind::tape&&request->index<frame_.tapes.size()){
                auto& tape=frame_.tapes[request->index];
                if(tape.hand<0&&(tape.state==CabinTapeState::resting||tape.state==CabinTapeState::falling)){
                    tape.hand=static_cast<int>(side);tape.state=CabinTapeState::pulling;
                    tape.velocity=tape.angularVelocity={};
                    const auto local=compose(inverse(frame_.layout.room),tape.pose);
                    pullFlight_[side].begin(local.position,now,pull.generation);
                    grabArmed_[side]=false;
                }
            }
            for(size_t i=0;!request&&i<6;++i){const auto& tape=frame_.tapes[i];if(tape.hand>=0||tape.state==CabinTapeState::seated||tape.state==CabinTapeState::ejecting)continue;
                const float d=distanceBox(hand.pose.position,tape);if(d<distance){distance=d;nearest=static_cast<int>(i);}}
            if(nearest>=0){auto& tape=frame_.tapes[static_cast<size_t>(nearest)];
                const bool wasPresented=tape.state==CabinTapeState::presented;
                takeTape(tape);frame_.hovered=nearest;
                pullNeedsClear_[side]=wasPresented;
                grabArmed_[side]=false;tape.velocity={};tape.angularVelocity={};
                frame_.hapticMask|=uint8_t(1u<<side);}
        }
        if(tracked&&held<0&&!gripping){
            float best=.04f*.04f;
            for(size_t i=0;i<frame_.tapes.size();++i){
                const auto& tape=frame_.tapes[i];
                if(tape.hand>=0||tape.state==CabinTapeState::seated||tape.state==CabinTapeState::ejecting)continue;
                const auto d=distanceBox(hand.pose.position,tape);
                if(d<best){best=d;frame_.nearTape[side]=static_cast<int>(i);}
            }
            if(frame_.nearTape[side]>=0)frame_.hovered=frame_.nearTape[side];
            if(frame_.nearTape[side]>=0&&frame_.nearTape[side]!=proximity_[side])
                frame_.touchMask|=uint8_t(1u<<side);
            proximity_[side]=frame_.nearTape[side];
            const auto delta=hand.pose.position-frame_.layout.eject;
            const auto play=compose(frame_.player,Pose{{},cabinPlayKey}).position;
            const float ejectDistance=std::min(dot(delta,delta),fingerTracked?dot(fingerDelta,fingerDelta):1.f);
            const auto playDelta=hand.pose.position-play;
            const auto playTip=rotate(inverse(frame_.player).orientation,hand.indexTip-play);
            const bool overKey=playEnabled&&fingerTracked&&std::abs(playTip.x)<.018f&&std::abs(playTip.y)<.012f
                &&playTip.z>-.009f&&playTip.z<.044f;
            if(!overKey)playApproach_[side]=false;
            else if(!trigger&&playTip.z>.015f)playApproach_[side]=true;
            const bool poke=playApproach_[side]&&playTip.z<=.004f;
            const bool nearPlay=playEnabled&&frame_.inserted>=0&&activationSent_&&!fingerContact
                &&(overKey||(dot(playDelta,playDelta)<.032f*.032f&&ejectDistance>=.04f*.04f));
            const bool nearEject=frame_.inserted>=0&&!nearPlay&&ejectDistance<.05f*.05f;
            frame_.nearPlay|=nearPlay;frame_.nearEject|=nearEject;
            if(nearPlay&&(triggerPress||poke)){
                frame_.playPressed=true;frame_.playTravel=1;playApproach_[side]=false;
                frame_.hapticMask|=uint8_t(1u<<side);
            }
            if((fingerPress||(triggerPress&&nearEject))&&frame_.inserted>=0){
                auto& tape=frame_.tapes[static_cast<size_t>(frame_.inserted)];tape.state=CabinTapeState::ejecting;
                frame_.inserted=-1;ejectionTime_=frame_.lidOpen*.25f;frame_.ejectPressed=true;frame_.ejectTravel=1;
                frame_.hapticMask|=uint8_t(1u<<side);
            }
        }else proximity_[side]=-1;
    }
    if(frame_.inserted>=0){
        insertionTime_+=dt;frame_.lidOpen=std::max(0.f,1-insertionTime_/.25f);
        const auto index=static_cast<size_t>(frame_.inserted);
        const float t=std::clamp(insertionTime_/.25f,0.f,1.f);
        frame_.tapes[index].pose=compose(cabinCarrierPose(frame_.player,frame_.lidOpen),
            Pose{blendRotation(insertionOffset_.orientation,seatedOrientation_[index],t),insertionOffset_.position*(1.f-t)});
        if(insertionTime_>=.28f&&!activationSent_){frame_.activated=frame_.inserted;activationSent_=true;}
    }
    for(size_t i=0;i<frame_.tapes.size();++i){auto& tape=frame_.tapes[i];if(tape.state==CabinTapeState::ejecting){
        ejectionTime_+=dt;const float t=std::min(1.f,ejectionTime_/.25f);
        frame_.lidOpen=t;tape.pose=compose(cabinCarrierPose(frame_.player,t),Pose{seatedOrientation_[i],{}});
        // Eject presents the cassette in the carrier until it is taken by hand.
        // It is not a spring-launched loose prop.
        if(t>=1){tape.state=CabinTapeState::presented;tape.velocity={};tape.angularVelocity={};}
    }}
    frame_.layout.slot=cabinCarrierPose(frame_.player,frame_.lidOpen);
    // Fixed small steps keep release throws from tunnelling through the support.
    for(float remaining=dt;remaining>0;){const float h=std::min(remaining,1.f/120.f);step(h);remaining-=h;}
    return frame_;
}
}
