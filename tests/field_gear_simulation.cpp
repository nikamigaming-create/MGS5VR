#include "mgs5vr/field_gear.hpp"
#include "mgs5vr/arm_ik.hpp"
#include "mgs5vr/manual_reload.hpp"
#include "mgs5vr/optic_rig.hpp"
#include "mgs5vr/stereo.hpp"
#include "../src/retail_model.hpp"
#include "../src/cabin_models.hpp"
#include "../src/pouch_models.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace mgs5vr;
namespace {
constexpr Pose vrAxes{{0,1,0,0},{}};
constexpr std::array<unsigned,16> inventory{374,349,378,361,395,384,354,422,0,485,451,492,459,460,483,484};
float norm(Vec3 v){return std::sqrt(dot(v,v));}
float distance(Pose a,Pose b){return norm(a.position-b.position);}
Pose shift(float x,float y,float z){return {{},{x,y,z}};}
Pose turn(Vec3 axis,float angle){
    const auto p=axis*std::sin(.5f*angle);
    return {{p.x,p.y,p.z,std::cos(.5f*angle)},{}};
}
Pose sample(Pose parent,Vec3 point){return compose(parent,Pose{{},point});}
int step,checks;
float maximumDrift{},previousChestDrift{},minimumPistolGap=1.f;
void verify(bool pass,const char* reason){
    ++checks;
    if(!pass){
        std::cerr<<"Field gear, sample "<<step<<" failed: "<<reason<<", maximum join error "<<maximumDrift*1000.f<<" mm\n";
        std::exit(1);
    }
}
void coincident(Pose actual,Pose expected,const char* reason){
    const auto d=distance(actual,expected);
    maximumDrift=std::max(maximumDrift,d);
    verify(valid(actual)&&valid(expected)&&d<.0015f&&std::abs(compose(inverse(actual),expected).orientation.w)>.99999f,reason);
}
// Animate in a pelvis-local frame, as the native IK pass does. Move the
// solved joints once into FOX world. The measurement input deliberately
// disagrees with the authored chest twist on alternate trajectories.
GearSkeleton skeleton(Pose root,float lean,float roll,float twist,float squat,bool measured){
    const auto tilt=compose(turn({0,0,1},roll),compose(turn({1,0,0},lean),turn({0,1,0},twist)));
    const ArmPose spine{shift(0,.003f,0),sample(tilt,{0,.265f,.028f}),sample(tilt,{0,.435f,0})};
    const auto trackingBasis=compose(tilt,turn({0,1,0},.4f));
    const auto measuredPoint=[&](Vec3 v){return sample(trackingBasis,v).position;};
    TrackedUpperBody track{measuredPoint({0,.265f,.028f}),measuredPoint({0,.435f,0}),
        {measuredPoint({.19f,.38f,0}),measuredPoint({-.19f,.38f,0})},
        {measuredPoint({.24f,.11f,.05f}),measuredPoint({-.24f,.11f,.05f})}};
    const auto fit=solveSpine(spine,spine.wrist,nullptr,measured?&track:nullptr);
    verify(fit.has_value(),"native spine solve");
    const auto chest=compose(root,fit->pose.elbow);
    const auto leg=[&](float side){
        const auto hip=compose(shift(side*.093f,-.038f,0),turn({1,0,0},-squat));
        const auto knee=compose(sample(hip,{0,-.421f,0}),turn({1,0,0},squat*1.83f+.12f));
        const auto ankle=sample(knee,{0,-.414f,0});
        const auto result=solveGroundedLeg({hip,knee,ankle},ankle);
        verify(result&&result->scale==1.f,"native leg scale");
        const auto& p=result->leg.pose;
        verify(std::abs(distance(p.shoulder,p.elbow)-.421f)<.0001f
            &&std::abs(distance(p.elbow,p.wrist)-.414f)<.0001f,"thigh and shin lengths");
        return p;
    };
    const auto left=leg(1),right=leg(-1);
    const GearLegs legs{compose(root,left.shoulder),compose(root,right.shoulder),compose(root,right.elbow).position};
    return {chest,sample(chest,{0,.110f,0}).position,.375f,root,legs,leatherJacketGarment};
}
void testSkin(const GearSkeleton& bones,float yaw,float pitch){
    const auto layout=fitFieldGear(bones,inventory);
    verify(layout&&layout->holster&&layout->cargoPockets,"admit complete jacket");
    const auto& kit=*layout;
    const auto palm=compose(kit.contents[7].world,compose(turn({0,1,0},yaw),turn({1,0,0},pitch)));
    for(auto [id,bar]:std::array<std::pair<unsigned,Vec3>,3>{{
          {417,{0,.005f,.204f}},{421,{0,.010f,.209f}},{425,{0,.023f,.206f}}}}){
        for(unsigned grade=0;grade<3;++grade){
            const auto grip=supportHandleInPalm(id+grade);
            verify(grip.has_value(),"support mesh missing handle");
            const auto carried=compose(palm,*grip);
            coincident(sample(carried,bar),compose(palm,Pose{{-.5f,.5f,.5f,.5f},{-.025f,-.025f,-.002f}}),
                       "carry bar lost the moving palm");
            verify(relativePose(palm,carried).position.y<-.215f,"support disk crossed wrist");
        }
    }
    const auto& legs=*bones.legs;
    const auto chest=compose(Pose{bones.chest.orientation,bones.clavicleCenter},vrAxes);
    coincident(kit.binocular,sample(chest,{.07f,-.12f,-.14f}),"optic must inherit fitted chest");
    coincident(kit.idroid,sample(chest,{-.19f,-.16f,-.14f}),"left terminal must inherit fitted chest");
    coincident(kit.belt,compose(*bones.pelvis,vrAxes),"pelvis-mounted belt must not inherit reaching shoulder or head yaw");
    const Pose upright{kit.drawReference.orientation,bones.clavicleCenter};
    previousChestDrift=std::max(previousChestDrift,distance(kit.idroid,sample(upright,{-.19f,-.16f,-.14f})));
    const auto hg=fitSidearm(*kit.holster);
    coincident(compose(hg.receiver,gripInSidearm),hg.grip,"pistol mesh-to-contact join");
    std::array<MountedReceiver,6> guns{};
    guns[2]={hg.grip,42,875,DrawSlot::sidearm,true};
    const auto target=[&](size_t side,Pose p){
        return nearestGear(side,p.position,kit.contents,guns,side?kit.binocular:kit.idroid,side?binocularPrimarySocket:Vec3{});
    };
    const auto hmd=compose(compose(shift(.31f,1.62f,-.22f),turn({0,1,0},yaw)),turn({1,0,0},pitch));
    const auto eyes=compose(sample(bones.chest,{0,.24f,.11f}),turn({1,0,0},-pitch));
    const auto xrRoundTrip=[&](Pose mount){
        const auto local=trackingPoseFromNative(eyes,hmd,mount);
        coincident(nativeTrackedPose(eyes,hmd,local),mount,"LOCAL grip to FOX world");
        for(float offset:{-.032f,.032f}){
            const auto eye=compose(hmd,shift(offset,0,0));
            const auto worldEye=nativeEyePose(eyes,hmd,eye);
            const auto relative=compose(inverse(eye),local);
            coincident(compose(worldEye,compose(vrAxes,relative)),mount,"left/right reference space mismatch");
        }
    };
    for(size_t i=0;i<kit.contents.size();++i){
        const auto& item=kit.contents[i];
        verify(item.equipment==inventory[i],"native subindex continuity");
        if(!item.equipment)continue;
        const size_t hand=i<8?1:0;
        const auto thigh=hand?legs.rightThigh:legs.leftThigh;
        coincident(item.world,sample(thigh,{hand?-.105f:.105f,i%8<4?-.10f:-.19f,-.052f+.044f*(i%4)}),
            "garment-local slot moved");
        if(hand)minimumPistolGap=std::min(minimumPistolGap,distance(item.world,hg.grip));
        for(float offset:{-.014f,0.f,.014f}){
            const auto pick=target(hand,sample(item.world,{0,0,offset}));
            verify(pick.kind==GearKind::compartment&&pick.index==i,"adjacent compartment or holster stole pickup");
        }
        xrRoundTrip(item.world);
    }
    const auto binocularGrip=sample(kit.binocular,binocularPrimarySocket);
    xrRoundTrip(hg.grip);xrRoundTrip(binocularGrip);xrRoundTrip(kit.idroid);
    verify(target(1,hg.grip).kind==GearKind::receiver&&target(0,hg.grip).kind!=GearKind::receiver,"right pistol grip");
    verify(target(1,binocularGrip).kind==GearKind::device&&target(0,kit.idroid).kind==GearKind::device,"device contact");
    const auto other=[&]{
        auto suit=bones;suit.garment=0;
        return fitFieldGear(suit,inventory);
    }();
    verify(other&&!other->cargoPockets,"unknown outfit cannot inherit jacket pockets");
    coincident(other->belt,kit.belt,"unknown fitted outfit keeps the actual pelvis");
}
// The low field crouch is not a standing rig with bent knees. Its native
// eyes are only 775 mm above ground. An earlier replay of idealized legs
// never produced the 8 mm hip/ankle height gap seen on the actual LZ.
void testFieldNeck(){
    // Field eye, lumbar and HMD travel at the right thigh. Exercise both
    // the player-height convention and a moving tracked neck in FOX axes.
    const Vec3 travel{.165f,0,-.113f},lumbar{.008f,-.547f,.124f};
    const Pose eye{vrAxes.orientation,travel};
    const auto neutral=sample(eye,{0,-.158f,-.091f});
    const float reach=.457f;
    const Vec3 downRight{.098f,-.983f,.157f};
    const auto tilted=articulatedFieldNeck(neutral,eye,lumbar,reach,downRight,travel);
    verify(tilted.position.x<eye.position.x-.065f,"collar stayed under the leaning eye");
    coincident(articulatedFieldNeck(neutral,eye,lumbar,reach,{0,0,-1},{}),neutral,"level gaze with no lean");
    coincident(articulatedFieldNeck(neutral,eye,lumbar,.32f,downRight,travel),neutral,"unreachable spine");
    const auto eyeOffset=relativePose(neutral,eye);
    for(int i=-16;i<=16;++i)for(int j=0;j<=16;++j){
        const auto yaw=turn({0,1,0},i*.19635f),pitch=turn({1,0,0},j*.09817f);
        const auto gaze=rotate(compose(yaw,pitch).orientation,{0,0,1});
        TrackedUpperBody measured{};
        measured.neck=neutral.position+Vec3{-.06f,0,.012f};
        for(bool tracked:{false,true}){
            const auto p=articulatedFieldNeck(neutral,eye,lumbar,reach,gaze,travel,tracked?&measured:nullptr);
            verify(valid(p)&&norm(p.position-lumbar)<reach+.0001f,"spine overreach");
            verify(std::abs(distance(p,eye)-distance(neutral,eye))<.0001f,"stretched neck");
            verify(distance(compose(p,eyeOffset),eye)<.0001f,"eye pivot drift");
            if(tracked)verify(p.position.x<neutral.position.x-.024f,"lost tracking contribution");
        }
    }
}
void testStanceAtEye(){
    constexpr Vec3 up{0,1,0};
    float leastSupport=2.f,worstMotion=0.f,worstPitch=1.f;
    const auto down=turn({1,0,0},1.3927f);
    const auto oldLift=(nativeEyeFromHead-rotate(down.orientation,nativeEyeFromHead)).y;
    verify(oldLift>.175f&&oldLift<.177f,"reproduce measured old crouch waist lift");
    for(bool crouch:{false,true}){
        const Vec3 pelvis=crouch?Vec3{.021f,-.200f,-.610f}:Vec3{-.008f,-.608f,-.124f};
        std::array<ArmPose,2> gait{};
        for(size_t side=0;side<2;++side){
            const float x=side?-1.f:1.f;
            const auto hip=Pose{{},pelvis+Vec3{x*.095f,-.088f,0}};
            const auto ankle=crouch?(side?shift(-.100f,-.665f,-.410f):shift(.089f,-.573f,-.846f)):
                shift(x*.100f,-1.486f,-.085f);
            const auto knee=sample(hip,{0,-.429f,0});
            const auto leg=solveArm({hip,knee,sample(knee,{0,-.440f,0})},ankle,{x*.15f,0,1});
            verify(leg&&!leg->reachClamped,"measured gait reaches each ankle");
            gait[side]=leg->pose;
        }
        std::array<Pose,2> planted{};
        Vec3 plantedWaist{};
        for(const auto travel:std::array<Vec3,8>{{{},{-.2f,0,0},{.2f,0,.09f},{0,0,.15f},{0,0,-.22f},{0,0,-.7f},
                                                {-.28f,0,-.105f},{.28f,0,-.105f}}}){
            const Pose delta{{},travel};
            auto legs=gait;
            for(auto& leg:legs)for(auto* p:{&leg.shoulder,&leg.elbow,&leg.wrist})*p=compose(delta,*p);
            const auto fit=fieldPostureAtEye(pelvis+travel,travel,up,crouch,legs,travel);
            verify(fit.has_value(),"admit measured stance");
            coincident(compose(fit->body,delta),Pose{fit->body.orientation,travel},"keep measured eye pivot");
            const auto waist=sample(fit->body,pelvis+travel).position;
            if(norm(travel)==0)plantedWaist=waist;
            if(crouch&&std::abs(travel.x)>.27f){
                const auto offset=waist-plantedWaist;
                verify(std::hypot(offset.x,offset.z)<.05f,"lateral lean must not push the crouched waist away");
            }
            for(size_t i=0;i<2;++i){
                auto& leg=legs[i];
                const Pose foot{leg.wrist.orientation,leg.wrist.position+fit->footShift};
                if(norm(travel)==0)planted[i]=foot;
                coincident(foot,planted[i],"lean moved planted ankle");
                for(auto* p:{&leg.shoulder,&leg.elbow,&leg.wrist})*p=compose(fit->body,*p);
                const auto solved=solveGroundedLeg(leg,foot);
                verify(solved&&solved->scale==1.f,"fit leg without changes of scale");
                leg=solved->leg.pose;
                verify(std::abs(distance(leg.shoulder,leg.elbow)-.429f)<.0001f
                    &&std::abs(distance(leg.elbow,leg.wrist)-.440f)<.0001f,"preserve measured thigh and shin");
                if(!solved->leg.reachClamped)coincident(leg.wrist,foot,"reachable ankle joins foot contact");
            }
            const float support=legs[1].shoulder.position.y-legs[1].wrist.position.y;
            leastSupport=std::min(leastSupport,support);
            verify(support>.235f,"waist folded onto planted boot");
            const auto well=thighHolster(legs[0].shoulder.position,legs[1].shoulder.position,legs[1].elbow.position);
            verify(well.has_value(),"thigh frame survives loaded crouch");
            const auto axis=rotate(well->orientation,up);
            worstPitch=std::min(worstPitch,axis.y);
            if(axis.y<=-.4f)std::cerr<<"stance "<<crouch<<" travel "<<travel.x<<","<<travel.z
                <<" hip "<<legs[1].shoulder.position.y<<","<<legs[1].shoulder.position.z
                <<" knee "<<legs[1].elbow.position.y<<","<<legs[1].elbow.position.z
                <<" ankle "<<legs[1].wrist.position.y<<","<<legs[1].wrist.position.z<<" up "<<axis.y<<"\n";
            verify(axis.y>-.40f,"inverted opening above folded ankle");
            const auto grip=fitSidearm(*well).grip;
            BodyHeadingState heading;
            const RigContinuityKey key{1,2,3,4,5};
            const auto origin=shift(93.0534f,314.143f,242.925f);
            const auto yaw=turn(up,-1.8399f);
            const auto root=compose(origin,yaw);
            for(unsigned j=0;j<=48;++j){
                ++step;
                const auto look=compose(turn(up,j*6.2831853f/48.f),turn({1,0,0},.85f+.75f*std::sin(j*.06545f)));
                const auto view=compose(root,compose(delta,look));
                const auto facing=heading.update(yaw.orientation,view.orientation,false,1000+j*11,key,
                    std::nullopt,rotate(view.orientation,{0,0,1}).y>=-.25f);
                verify(facing.has_value(),"retain anchored torso yaw at steep gaze");
                const Pose localHead=compose(vrAxes,compose(compose(delta,look),vrAxes));
                const auto weapon=compose(Pose{*facing,origin.position},grip);
                const auto xr=trackingPoseFromNative(view,localHead,weapon);
                const auto parked=compose(vrAxes,grip);
                worstMotion=std::max(worstMotion,distance(xr,parked));
                coincident(xr,parked,"gaze moved holster");
                for(float side:{-.032f,.032f}){
                    const auto eye=sample(localHead,{side,0,0});
                    coincident(compose(nativeEyePose(view,localHead,eye),compose(vrAxes,relativePose(eye,xr))),
                        weapon,"measured grip in both eyes");
                }
            }
        }
    }
    std::cout<<"Field posture: minimum support drop "<<leastSupport*1000.f
        <<" mm, lowest opening up component "<<worstPitch<<", gaze drift "<<worstMotion*1000.f<<" mm.\n";
}
void testHolsterLook(){
    // Free-play crouch in XR local metres, leaning over the right thigh.
    // Use the measured upper spine direction and separate eye positions.
    const Pose chest=shift(.109f,-.141f,.496f);
    const Vec3 neck{.176f,-.094f,.272f},shoulder{.312f,-.254f,.266f};
    const Vec3 eye{.280f,0,.105f},halfIpd{-.0327f,0,.00436f},grip{.344f,-.314f,.592f};
    const std::array<Vec3,2> eyes{eye-halfIpd,eye+halfIpd};
    const auto look=(grip-eye)*(1.f/norm(grip-eye));
    const auto far=holsterView(chest,neck,shoulder,eyes,{0,0,-1},grip,true,false);
    coincident(far.chest,chest,"forward sight must not turn collar");
    verify(!far.elbowBias,"no elbow change outside inspection");
    const auto upright=holsterView(chest,neck,shoulder,eyes,look,grip,false,false);
    coincident(upright.chest,chest,"standing gaze keeps torso");
    // Natural downward glance, 26 degrees from vertical towards the thigh,
    // rather than a camera forced to centre a target behind the wearer.
    const Vec3 glance{.004f,-.899f,.438f};
    const auto glanceFit=holsterView(chest,neck,shoulder,eyes,glance,grip,true,false);
    verify(glanceFit.elbowBias>.95f,"crouch sleeve opens before the grip reaches lens centre");
    {
        const Pose pivot=shift(.137f,-.188f,.217f);
        const ArmPose arm{shift(.276f,-.262f,.248f),shift(.280f,-.308f,-.034f),shift(.468f,-.457f,-.098f)};
        const Vec3 mounted{.286f,-.353f,.570f};
        const auto fitted=holsterClavicle(pivot,arm,arm.wrist,eyes,mounted,glanceFit.elbowBias);
        const auto after=compose(compose(fitted,inverse(pivot)),arm.shoulder);
        verify(std::abs(distance(after,pivot)-distance(arm.shoulder,pivot))<.0001f
            &&distance(after,arm.shoulder)<.059f,"anatomical clavicle arc");
        for(auto origin:eyes){
            const auto ray=mounted-origin;
            const auto gap=[&](Vec3 p){
                const auto d=p-origin;
                return norm(d-ray*std::clamp(dot(d,ray)/dot(ray,ray),0.f,1.f));
            };
            verify(gap(after.position)>gap(arm.shoulder.position)+.024f,"both eyes gain sleeve clearance");
        }
        coincident(holsterClavicle(pivot,arm,arm.wrist,eyes,mounted,0),pivot,"no motion on forward look");
        const auto extended=shift(.276f,-.262f,.88f);
        coincident(holsterClavicle(pivot,arm,extended,eyes,mounted,1),pivot,"never sacrifice a tracked reach");
    }
    for(bool tracked:{false,true}){
        const auto result=holsterView(chest,neck,shoulder,eyes,look,grip,true,tracked);
        const auto fit=compose(result.chest,inverse(chest));
        verify(result.elbowBias>.99f&&norm(sample(fit,neck).position-neck)<.0001f,"neck stays on axis");
        const auto end=sample(fit,shoulder).position;
        verify(std::abs(norm(end-chest.position)-norm(shoulder-chest.position))<.0001f,"shoulder length");
        for(auto origin:eyes){
            const auto ray=grip-origin;
            const auto clearance=[&](Vec3 q){
                float best=1.f;
                for(int i=0;i<=100;++i){
                    auto d=chest.position+(q-chest.position)*(i*.01f)-origin;
                    best=std::min(best,norm(d-ray*std::clamp(dot(d,ray)/dot(ray,ray),0.f,1.f)));
                }
                return best;
            };
            verify(clearance(end)>clearance(shoulder)+(tracked?.012f:.045f),"both eyes clear more of the grip");
        }
        if(tracked)verify(norm(end-shoulder)<.055f,"bounded tracked collar change");
    }
}
void testDraws(){
    std::array<MountedReceiver,6> guns{};
    ReceiverContact pistol;
    std::array<PouchDraw,16> pockets{};
    std::array<DeviceHolster,2> devices{};
    std::optional<ReceiverPull> pull;
    for(int t=0;t<=32;++t){
        ++step;
        const auto now=static_cast<uint64_t>(100+15*t);
        const float phase=t*.13f;
        const Pose root=compose(shift(612.f+phase,.94f-.17f*std::sin(phase),-833.f),turn({0,1,0},phase));
        const auto fit=fitFieldGear(skeleton(root,.45f,.12f*std::cos(phase),phase*.2f,.55f,true),inventory);
        verify(fit&&fit->holster,"moving outfit unavailable");
        const auto gun=fitSidearm(*fit->holster);
        guns[2]={gun.grip,42,875,DrawSlot::sidearm,true};
        const float lift=t<20?0.f:t<=25?.045f:.115f;
        const auto palm=sample(gun.grip,{.01f,lift,0});
        const auto intent=pistol.update(guns,palm.position,t>0,871,now,false);
        verify(bool(intent.acquired)==(t==1)&&bool(intent.equip)==(t==26),"partial pull must follow the moving thigh");
        if(intent.acquired)pull=ReceiverPull{*intent.acquired,palm,now};
        if(pull){
            const auto actual=carriedSidearm(*pull,guns[2],palm);
            verify(actual.has_value(),"partial draw ownership");
            coincident(compose(*actual,gripInSidearm),sample(palm,{-.01f,0,0}),"pistol must keep palm offset while rotating");
            auto replacement=guns[2];replacement.equipment=876;
            verify(!carriedSidearm(*pull,replacement,palm),"same pointer with different weapon");
        }
        for(size_t h=0;h<2;++h){
            const auto mount=h?fit->binocular:fit->idroid;
            const auto socket=h?binocularPrimarySocket:Vec3{};
            const auto devicePalm=sample(mount,socket+Vec3{0,lift,0});
            const auto event=devices[h].update(1,mount,socket,devicePalm,t>0,now);
            verify(event.equip==(t==26)&&event.ownsHand==(t>0),"chest movement must not cause device draw");
            if(event.palmFromDevice)
                coincident(compose(devicePalm,*event.palmFromDevice),sample(mount,{0,lift,0}),"device followed a different hand");
        }
        for(size_t i=0;i<inventory.size();++i){
            if(!inventory[i])continue;
            const auto& item=fit->contents[i];
            const auto itemPalm=sample(item.world,{0,t==32&&i%2==0?0.f:lift,0});
            const auto event=pockets[i].update(fit->contents,itemPalm,true,t>0&&t<32,now,i<8?0:8,i<8?8:16);
            if(t>0&&t<32)verify(event.held&&event.held->index==i&&event.held->equipment==inventory[i],"acquire exact stack once");
            if(t==32&&i%2)verify(event.equip&&*event.equip==i,"select current subindex on release clear");
            else verify(!event.equip,"return inside original pocket must not consume or select");
        }
    }
}
void testGuide(){
    const auto start=compose(shift(1120.f,.8f,543.f),turn({0,1,0},-.4f));
    const auto gun=fitSidearm(start);
    MountedReceiver mount{gun.grip,42,875,DrawSlot::sidearm,true,geistReceiver};
    const auto grasp=sample(gun.grip,{.019f,.007f,0});
    const auto raw=sample(grasp,{.007f,0,-.008f});
    const ReceiverPull pull{mount,grasp,120,raw};
    for(float travel:{0.f,.045f,.112f}){
        auto measured=pull;measured.trackingTravel=travel;
        auto relocated=start;relocated.position.y-=.14f;
        const auto guide=guideSidearm(measured,relocated,raw);
        verify(guide&&std::abs(guide->lift-travel)<.0001f,"native drop cannot complete a partial draw");
        std::array<MountedReceiver,6> receivers{};
        receivers[2]=mount;
        ReceiverContact contact;
        contact.update(receivers,grasp.position,false,871,1);
        verify(contact.update(receivers,grasp.position,true,871,35).acquired.has_value(),"acquire before drop");
        receivers[2].world=fitSidearm(relocated).grip;
        const auto event=contact.update(receivers,grasp.position,true,871,50,false,travel);
        verify(bool(event.equip)==(travel>.08f),"require controller travel as well as visible travel");
    }
    for(float crouch:{0.f,.65f,1.47f})for(int mode=0;mode<5;++mode){
        ReceiverContact contact;
        std::array<MountedReceiver,6> guns{};
        guns[2]=mount;
        contact.update(guns,grasp.position,false,871,100);
        verify(contact.update(guns,grasp.position,true,871,120).acquired.has_value(),"hand on the grip");
        bool sent=false;
        for(int i=0;i<25;++i){
            const auto t=i/24.f;
            const auto well=compose(compose(start,shift(.16f*t,-.15f*t,.23f*t)),
                compose(turn({0,1,0},t*2.6f),turn({1,0,0},-t*crouch)));
            const auto current=fitSidearm(well);
            guns[2].world=current.grip;
            auto hand=compose(well,relativePose(start,raw));
            hand=compose(hand,turn({0,0,1},t*1.1f));
            const float travel=t*.12f;
            if(mode==1)hand.position=hand.position+rotate(well.orientation,{travel,0,0});
            if(mode==2)hand.position=hand.position+rotate(well.orientation,{0,-travel,0});
            if(mode==3)hand.position=hand.position+rotate(well.orientation,{0,travel,0});
            if(mode==4)hand.position.y+=travel;
            const auto guide=guideSidearm(pull,well,hand);
            verify(guide&&std::abs(guide->lift-(mode>=3?travel:0.f))<.0006f,
                "walking, yaw, wrist rotation or pushing into the well cannot extract the pistol");
            const auto mesh=carriedSidearm(pull,guns[2],guide->palm);
            verify(mesh.has_value(),"guided sidearm lost its fitted mesh");
            coincident(*mesh,guide->receiver,"solved palm-to-mesh axial closure");
            coincident(relativePose(*mesh,guide->palm),relativePose(gun.receiver,grasp),"moving grip contact");
            const auto event=contact.update(guns,guide->palm.position,true,871,135+i*15,false);
            if(event.equip){
                verify(!sent&&mode>=3&&travel>=.079f&&travel<=.086f,"early or repeated native handoff");
                sent=true;
            }
        }
        verify(sent==(mode>=3),"only the axial and upward draws request Ready");
    }
}
void testFallback(){
    auto body=skeleton({},0,0,0,0,false);
    const auto jacket=fitFieldGear(body,inventory);
    body.pelvis.reset();
    const auto arms=fitFieldGear(body,inventory);
    verify(arms&&!arms->cargoPockets&&arms->holster,"arms-only legacy reach");
    body.legs.reset();
    const auto noLegs=fitFieldGear(body,inventory);
    verify(noLegs&&!noLegs->holster&&!noLegs->cargoPockets,"missing legs cannot create a floating gun");
    body.chest.position.x=std::numeric_limits<float>::quiet_NaN();
    verify(!fitFieldGear(body,inventory),"invalid pose");
    auto invalid=jacket->contents;
    PouchDraw pouch;
    const auto palm=invalid[4].world;
    pouch.update(invalid,palm,true,false,20);
    verify(pouch.update(invalid,palm,true,true,35).held.has_value(),"grab stack before loadout switch");
    invalid[4].equipment=777;
    verify(!pouch.update(invalid,palm,true,true,40).held&&!pouch.update(invalid,sample(palm,{0,0,.25f}),true,false,55).equip,
        "loadout replacement while carrying");
    std::array<MountedReceiver,6> guns{};
    guns[1]={palm,99,873,DrawSlot::back,false};
    auto pick=nearestGear(1,palm.position,invalid,guns,palm,{});
    verify(pick.kind==GearKind::receiver&&pick.index==1,"an exact tie has one deterministic owner");
    guns[1].world.position.x+=.03f;
    pick=nearestGear(1,palm.position,invalid,guns,sample(palm,{0,.02f,0}),{});
    verify(pick.kind==GearKind::compartment&&pick.index==4,"nearest pocket beats accessory and firearm");
    pick=nearestGear(1,sample(palm,{0,.02f,0}).position,invalid,guns,sample(palm,{0,.02f,0}),{});
    verify(pick.kind==GearKind::device,"actual device socket beats a nearby pocket");
}
}

void simulateFieldGear(){
    for(const auto id:inventory)if(id!=422)verify(!supportHandleInPalm(id),"unrelated item received carry bar");
    coincident(pocketMesh({},422),turn({1,0,0},1.57079633f),"stowed disk axes");
    coincident(pocketMesh({},395),turn({1,0,0},1.57079633f),"stowed rectangular pack axes");
    coincident(pocketMesh({},349),{},"pocket magazine axes");
    // Rear leg during the crouched Ready transition at the field LZ.
    // The ankle cleared the ground while the knee was still below it.
    for(float side:{-1.f,1.f})for(int i=-12;i<=12;++i){
        const ArmPose native{shift(side*.109f,-.669f,.135f),shift(side*.369f,-.956f,.319f),
            shift(side*.200f,-.567f,.433f)};
        const float angle=i*.013f;
        const ArmSurface floor{{0,-.775f,.319f},{0,std::cos(angle),std::sin(angle)},.074f};
        const auto before=solveGroundedLeg(native,native.wrist);
        verify(before&&dot(before->leg.pose.elbow.position-floor.point,floor.normal)<0,"reproduce knee through ground");
        const auto after=solveGroundedLeg(native,native.wrist,&floor,{side,0,0});
        verify(after&&after->scale==1.f,"grounded knee at fixed scale");
        const auto& p=after->leg.pose;
        verify(dot(p.elbow.position-floor.point,floor.normal)>=floor.clearance-.0001f,"knee pad above ground");
        verify(p.elbow.position.x*side>0,"knee outside pelvis");
        verify(std::abs(distance(p.shoulder,p.elbow)-distance(native.shoulder,native.elbow))<.0001f
            &&std::abs(distance(p.elbow,p.wrist)-distance(native.elbow,native.wrist))<.0001f,"no leg extension");
        coincident(p.wrist,native.wrist,"kneeling foot stays planted");
    }
    for(int place=0;place<3;++place)for(int pose=0;pose<6;++pose)
    for(int tracked=0;tracked<2;++tracked)for(int i=0;i<48;++i){
        ++step;
        const float angle=i*6.2831853f/48.f;
        const Vec3 origin=std::array<Vec3,3>{{{0,1,0},{-740.f,.72f,1399.f},{2114.f,81.f,-1962.f}}}[place];
        const auto root=compose(Pose{{},origin},compose(turn({0,1,0},angle),turn({0,0,1},.14f*std::sin(angle))));
        const float lean=std::array{0.f,.12f,.48f,.9f,1.38f,-.22f}[pose];
        const float squat=std::array{.04f,.35f,1.10f,1.41f,-.19f,.08f}[pose];
        const auto body=skeleton(root,lean,.18f*std::sin(angle),.46f*std::cos(angle),squat,tracked!=0);
        testSkin(body,angle*3.f,.92f*std::sin(angle));
    }
    testFieldNeck();testStanceAtEye();testHolsterLook();testDraws();testGuide();testFallback();
    std::cout<<"Field gear 3D: "<<step<<" poses, "<<checks<<" checks. Maximum join error "
             <<1000.f*maximumDrift<<" mm. Previous upright terminal offset up to "
             <<1000.f*previousChestDrift<<" mm. Minimum pocket to pistol grip spacing "
             <<1000.f*minimumPistolGap<<" mm.\n";
}

namespace {
struct Tri {
    Vec3 v[3],lo,hi;
    Vec3 edge(int i)const{return v[(i+1)%3]-v[i];}
};
Vec3 cross3(Vec3 a,Vec3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
template<class Mesh> std::vector<Tri> triangles(const Mesh& mesh,Pose pose){
    std::vector<Tri> result;
    for(size_t i=0;i<mesh.indices.size();i+=3){
        Tri t{};
        for(int j=0;j<3;++j){
            const auto p=mesh.vertices[mesh.indices[i+j]].position;
            const auto v=sample(pose,{p[0],p[1],p[2]}).position;
            t.v[j]=v;
            if(!j)t.lo=t.hi=v;
            else{
                t.lo={std::min(t.lo.x,v.x),std::min(t.lo.y,v.y),std::min(t.lo.z,v.z)};
                t.hi={std::max(t.hi.x,v.x),std::max(t.hi.y,v.y),std::max(t.hi.z,v.z)};
            }
        }
        if(norm(cross3(t.edge(0),t.edge(1)))>1e-11f)result.push_back(t);
    }
    return result;
}
// Intersect time intervals on all triangle separating axes. The receiver
// translates along the local throat axis, without stepping over thin walls.
bool crossesWell(const std::vector<Tri>& gun,const std::vector<Tri>& shell,float lift){
    for(const auto& a:gun)for(const auto& b:shell){
        if(a.lo.x>b.hi.x||a.hi.x<b.lo.x||a.lo.z>b.hi.z||a.hi.z<b.lo.z||
           a.lo.y>b.hi.y||a.hi.y+lift<b.lo.y)continue;
        double enter=0,leave=1;
        const auto separated=[&](Vec3 n){
            const double v=double(n.y)*lift;
            const auto limits=[&](const Tri& t){
                const float x=dot(n,t.v[0]),y=dot(n,t.v[1]),z=dot(n,t.v[2]);
                return std::pair{std::min({x,y,z}),std::max({x,y,z})};
            };
            const auto [a0,a1]=limits(a);
            const auto [b0,b1]=limits(b);
            if(std::abs(v)<1.e-18)return a1<b0||b1<a0;
            const double begin=(b0-a1)/v,end=(b1-a0)/v;
            enter=std::max(enter,std::min(begin,end));leave=std::min(leave,std::max(begin,end));
            return enter>leave;
        };
        const auto an=cross3(a.edge(0),a.edge(1)),bn=cross3(b.edge(0),b.edge(1));
        if(separated(an)||separated(bn))continue;
        bool apart=false;
        for(int i=0;i<3&&!apart;++i){
            apart=separated(cross3(an,a.edge(i)))||separated(cross3(bn,b.edge(i)));
            for(int j=0;j<3&&!apart;++j)apart=separated(cross3(a.edge(i),b.edge(j)));
        }
        if(!apart)return true;
    }
    return false;
}
}

// Slice the actual handle across the index, middle, ring and little finger.
// An origin in the centre of the base leaves no bar inside the cupped hand.
void checkSupportHandles(const char* directory){
    if(!directory)return;
    unsigned inspected=0;
    for(unsigned id:{417u,422u,425u}){
        const auto path=std::filesystem::path(directory)/std::filesystem::path(pouchAsset(id).model).filename();
        if(!std::filesystem::exists(path))continue;
        std::string error;
        const auto mesh=retail::readRetailFmdl(path,error);
        verify(mesh.has_value(),"could not load owned support mesh");
        const auto tris=triangles(*mesh,*supportHandleInPalm(id));
        for(float z:{-.036f,-.014f,.008f,.029f}){
            const Vec3 at{-.025f,-.025f,z};
            float lo=1.f,hi=-1.f;
            for(const auto& tri:tris){
                const auto a=tri.v[0],ab=tri.v[1]-a,ac=tri.v[2]-a;
                const float det=cross3(ab,ac).x;
                if(std::abs(det)<1e-10f)continue;
                const float u=cross3(at-a,ac).x/det,v=cross3(ab,at-a).x/det;
                if(u<0||v<0||u+v>1)continue;
                const float dx=(a+ab*u+ac*v).x-at.x;
                lo=std::min(lo,dx);hi=std::max(hi,dx);
            }
            verify(lo<0&&hi>0&&lo>-.013f&&hi<.013f,"carry bar missing or body intersects fingers");
        }
        ++inspected;
    }
    if(inspected)std::cout<<inspected<<" owned support handles spanned all four finger positions.\n";
}

void checkHolsters(const char* directory){
    size_t inspected=0,failed=0;
    for(const auto& profile:holsterProfiles()){
        const auto holster=compose(shift(32,1.15f,-413),turn({0,1,0},2.7f));
        const auto fitted=fitSidearm(holster,profile.code);
        coincident(fitted.grip,sample(fitted.receiver,profile.grip),"receiver-specific hand placement");
        verify(sidearmProfile(profile.code)==&profile,"unique sidearm profile");
        verify(profile.width>=.9f&&profile.width<=2.5f&&profile.depth>=.9f&&profile.depth<=2.5f,"sized liner");
        const MountedReceiver mount{fitted.grip,151,875,DrawSlot::sidearm,true,profile.code};
        ReceiverPull input{};
        input.mount=mount;
        input.controllerAtContact=input.palmAtContact=fitted.grip;
        const auto to=compose(holster,compose(shift(0,.044f,0),fitSidearm({},profile.code).grip));
        const auto guide=guideSidearm(input,holster,to);
        verify(guide&&std::abs(guide->lift-.044f)<.00025f,"partial lift on fitted rails");
        const auto posed=carriedSidearm(input,mount,guide->palm);
        verify(bool(posed),"sidearm followed hand");
        coincident(*posed,guide->receiver,"guided receiver and shell disagreement");
        if(!directory)continue;
        const auto name=std::filesystem::path(profile.path).filename();
        const auto path=std::filesystem::path(directory)/name;
        std::string error;
        const auto gun=retail::readRetailFmdl(path,error,-1,true);
        if(!gun)std::cerr<<name<<": "<<error<<"\n";
        verify(gun&&gun->sha256==profile.digest,"unexpected receiver model");
        const auto shell=triangles(cabin_model::pistolHolster(profile.width,profile.depth),{});
        bool hit=false;
        for(float x:{0.f,-.002f,.002f})for(float z:{0.f,-.002f,.002f})
            if(!hit&&crossesWell(triangles(*gun,compose(shift(x,0,z),profile.seat())),shell,.125f)){
                hit=true;std::cerr<<"Blocked well "<<name<<" offset "<<x<<","<<z<<"\n";
            }
        if(profile.code==geistReceiver){
            // The extended magazine from the field loadout follows the
            // receiver through the identical sweep, including the heel.
            const auto* ammo=findAmmo(0x84a0acda5bd490c9ull);
            verify(ammo&&ammo->feed==Feed::magazine,"field magazine");
            const auto mag=retail::readRetailFmdl(std::filesystem::path(directory)
                /std::filesystem::path(ammo->path).filename(),error,-1,true);
            verify(mag&&mag->sha256==ammo->digest,"field magazine model");
            const auto socket=compose(profile.seat(),shift(0,-.01207f,-.047f));
            for(float x:{0.f,-.002f,.002f})for(float z:{0.f,-.002f,.002f})
                verify(!crossesWell(triangles(*mag,compose(shift(x,0,z),socket)),shell,.125f),
                    "extended magazine clipped the holster");
            const auto lamp=retail::readRetailFmdl(std::filesystem::path(directory)
                /std::filesystem::path(lightFL01Path).filename(),error,-1,true);
            verify(lamp&&lamp->sha256==lightFL01Digest,"fitted FL01 model");
            const auto rail=compose(profile.seat(),shift(0,.014f,.073f));
            const auto channel=triangles(cabin_model::pistolHolster(profile.width,profile.depth,true),{});
            verify(crossesWell(triangles(*lamp,rail),shell,.125f),"standard well should block light");
            for(float x:{0.f,-.002f,.002f})for(float z:{0.f,-.002f,.002f}){
                const auto travel=shift(x,0,z);
                verify(!crossesWell(triangles(*lamp,compose(travel,rail)),channel,.125f),
                    "light clipped the channel");
                verify(!crossesWell(triangles(*mag,compose(travel,socket)),channel,.125f),
                    "extended magazine clipped the light-bearing holster");
                verify(!crossesWell(triangles(*gun,compose(travel,profile.seat())),channel,.125f),
                    "receiver clipped the light-bearing holster");
            }
            std::cout<<"HG10, extended magazine and rail light cleared the light-bearing holster.\n";
        }
        if(hit)++failed;
        ++inspected;
    }
    verify(!failed,"fitted holster sweep");
    if(inspected)std::cout<<inspected<<" owned sidearm receivers cleared 125 mm sweeps with 2 mm offsets.\n";
}

// Optional private inspection with the same loader as the VR renderer.
// Report only aggregate fit measurements. CI requires no game files.
void checkSidearmFit(const char* file){
    std::string error;
    const auto gun=retail::readRetailFmdl(file,error,-1,true);
    if(!gun){std::cerr<<error<<"\n";std::exit(1);}
    const auto fitted=fitSidearm({});
    const auto shell=triangles(cabin_model::pistolHolster(),{});
    const auto receiver=triangles(*gun,fitted.receiver);
    verify(!shell.empty()&&!receiver.empty(),"missing holster or pistol geometry");
    verify(!crossesWell(receiver,shell,.08f),"receiver intersects well on axial draw");
    for(float x:{-.002f,0.f,.002f})for(float z:{-.002f,0.f,.002f})
        verify(!crossesWell(triangles(*gun,compose(shift(x,0,z),fitted.receiver)),shell,.125f),
               "receiver clearance at mouth");
    verify(crossesWell(triangles(*gun,compose(shift(.015f,0,0),fitted.receiver)),shell,.08f),
           "displaced receiver must hit shell");
    std::cout<<"Owned sidearm cleared the full 125 mm axial sweep with 2 mm lateral and depth offsets.\n";
}
