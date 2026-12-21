#include "mgs5vr/cabin_studio.hpp"
#include "mgs5vr/arm_ik.hpp"
#include <algorithm>
#include <cmath>
#include <atomic>
#include <chrono>
#include <mutex>
#include <limits>

namespace mgs5vr {
namespace {
std::mutex freezeMutex;
CameraFreezeRequest freezeRequest{};
std::atomic<StudioFreeze> freezeStatus{StudioFreeze::live};
std::atomic_bool freezeOwned{};
constexpr Quat flat{-.70710678f,0,0,.70710678f};
constexpr std::array<std::string_view,44> keys{
    "Q","W","E","R","T","Y","U","I","O","P","7",
    "A","S","D","F","G","H","J","K","L","8","9",
    "Z","X","C","V","B","N","M",".",",","5","6",
    "SPACE","BACK","CLEAR","DONE","0","1","2","3","4","-","TRASH"};
bool near(Vec3 a,Vec3 b,float radius){const auto delta=a-b;return dot(delta,delta)<radius*radius;}
float surfaceDistance(Pose object,Vec3 half,Vec3 point){
    const auto local=compose(inverse(object),Pose{{},point}).position;
    const Vec3 outside{std::max(0.f,std::abs(local.x)-half.x),
        std::max(0.f,std::abs(local.y)-half.y),std::max(0.f,std::abs(local.z)-half.z)};
    return dot(outside,outside);
}
Pose rigid(Pose pose){
    auto& q=pose.orientation;const auto length=std::sqrt(static_cast<double>(q.x)*q.x+static_cast<double>(q.y)*q.y
        +static_cast<double>(q.z)*q.z+static_cast<double>(q.w)*q.w);
    if(std::isfinite(length)&&length>.5)q={static_cast<float>(q.x/length),static_cast<float>(q.y/length),
        static_cast<float>(q.z/length),static_cast<float>(q.w/length)};
    return pose;
}
Pose blendPaperPickup(Pose start,Pose target,float t){
    t=std::clamp(t,0.f,1.f);
    auto a=start.orientation,b=target.orientation;
    if(a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w<0)b={-b.x,-b.y,-b.z,-b.w};
    return rigid(Pose{{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t,
                       a.z+(b.z-a.z)*t,a.w+(b.w-a.w)*t},
                      start.position+(target.position-start.position)*t});
}
void settle(Pose& pose,Vec3& velocity,float dt,Vec3 half,
    float support=-std::numeric_limits<float>::infinity()){
    const float speed=std::sqrt(dot(velocity,velocity));
    if(speed>3.f)velocity=velocity*(3.f/speed);
    do {
        const auto before=pose.position;
        const float step=std::min(dt,1.f/120.f);
        velocity.y-=9.81f*step;
        pose.position=pose.position+velocity*step;
        containCabinProp(pose.position,velocity,half);
        const float surface=cabinNativeSupportHeight(pose.position);
        float floor=std::max(surface,support);
        if(surface>cabinNativeSupportHeight(before)+.08f&&before.y-half.y<surface){
            // A prop hitting the side of a seat falls beside it.
            pose.position.x=before.x;pose.position.z=before.z;
            velocity.x=velocity.z=0;
            floor=std::max(cabinNativeSupportHeight(before),support);
        }
        if(pose.position.y-half.y<floor){
            pose.position.y=floor+half.y;
            velocity.y=velocity.y<-.12f?-velocity.y*.08f:0;
            velocity.x*=std::max(0.f,1-12*step);velocity.z*=std::max(0.f,1-12*step);
        }
        dt-=step;
    }while(dt>0);
}
Vec3 paperExtent(Pose pose,Vec3 half){
    const auto x=rotate(pose.orientation,{1,0,0}),y=rotate(pose.orientation,{0,1,0}),z=rotate(pose.orientation,{0,0,1});
    return {std::abs(x.x)*half.x+std::abs(y.x)*half.y+std::abs(z.x)*half.z,
        std::abs(x.y)*half.x+std::abs(y.y)*half.y+std::abs(z.y)*half.z,
        std::abs(x.z)*half.x+std::abs(y.z)*half.y+std::abs(z.z)*half.z};
}
void settleCamera(Pose& pose,Vec3& velocity,float dt){
    const auto half=paperExtent(pose,studioCameraHalf);
    settle(pose,velocity,dt,half);
    const auto delta=pose.position-studioCameraHome;
    // The grip is 107 mm off centre. A gentle return of either hand to
    // the camera's resting spot should guide the case onto its feet.
    // The pad and free drops on the seat are outside this short guide.
    const auto bottom=pose.position.y-half.y;
    const auto surface=studioCameraHome.y-studioCameraHalf.y;
    if(bottom<surface-.005f||bottom>surface+.080f)return;
    if(std::abs(delta.x)<.145f&&std::abs(delta.z)<.094f&&std::abs(pose.orientation.w)>.93f
       &&dot(velocity,velocity)<.40f*.40f){
        const Pose home{{},studioCameraHome};
        const auto t=1.f-std::exp(-20.f*dt);
        pose=blendPaperPickup(pose,home,t);
        pose.position.y=std::max(pose.position.y,surface+paperExtent(pose,studioCameraHalf).y);
        velocity={};
        if(near(home.position,pose.position,.0005f)&&std::abs(pose.orientation.w)>.99999f)pose=home;
        return;
    }
    // Reserve the player and its hinged door even when a loose camera
    // comes to rest from the other side. Use the rotated camera bounds.
    const auto relative=pose.position-cabinNativePlayer;
    constexpr float reach=.966f*cabinNativePlayerHalf.y+.259f*cabinNativePlayerHalf.x;
    constexpr float depth=.966f*cabinNativePlayerHalf.x+.259f*cabinNativePlayerHalf.y;
    const float x=half.x+reach+.006f-std::abs(relative.x);
    const float z=half.z+depth+.006f-std::abs(relative.z);
    if(x<=0||z<=0)return;
    if(x<=z){
        pose.position.x+=std::copysign(x,relative.x);
        if(velocity.x*relative.x<=0)velocity.x=0;
    }else{
        pose.position.z+=std::copysign(z,relative.z);
        if(velocity.z*relative.z<=0)velocity.z=0;
    }
    containCabinProp(pose.position,velocity,half);
}
constexpr float inkFaceZ=.001f;
Vec3 paperSupportExtent(const StudioPaper& paper){
    auto half=studioPaperHalf(paper.photo!=0);
    // The ink quad sits 1 mm above the paper centre, outside the thinner
    // backing mesh. Include it so an upper backing cannot cut through ink.
    half.z=std::max(half.z,inkFaceZ);
    return paperExtent(paper.pose,half);
}

// Preview and release share this one fit. A small edge overhang can slide
// inwards, but a sideways or backwards sheet has to be turned by hand.
std::optional<Pose> pinPlacement(const CabinStudioFrame& frame,const StudioPaper& sheet,Pose visible){
    const auto local=compose(inverse(cabinNativeBoard),visible);
    const auto half=studioPaperHalf(sheet.photo!=0);
    const auto limit=cabinBoardHalf-half;
    const auto p=local.position;
    if(std::abs(p.x)>limit.x+.018f||std::abs(p.y)>limit.y+.018f
        ||p.z<-.045f||p.z>.055f||rotate(local.orientation,{0,0,1}).z<.75f)return {};
    Vec3 fit{std::clamp(p.x,-limit.x,limit.x),std::clamp(p.y,-limit.y,limit.y),.003f};
    for(const auto& other:frame.papers){
        if(other.id==sheet.id||!other.pinned||other.field)continue;
        const auto q=compose(inverse(cabinNativeBoard),other.pose).position;
        const auto h=studioPaperHalf(other.photo!=0);
        if(std::abs(fit.x-q.x)<half.x+h.x&&std::abs(fit.y-q.y)<half.y+h.y)
            fit.z=std::max(fit.z,q.z+h.z+half.z+.0004f);
    }
    return compose(cabinNativeBoard,Pose{{},fit});
}

struct MarkerContact {
    StudioPaper* paper{};
    StudioPoint point{};
    float z{};
    float distance() const {return std::abs(z-inkFaceZ);}
};

MarkerContact markerContact(CabinStudioFrame& frame,const std::array<Pose,2>& correction){
    if(frame.markerHand<0)return {};
    const auto tip=compose(compose(correction[frame.markerHand],frame.marker),Pose{{},{0,0,-studioMarkerHalf.z}}).position;
    MarkerContact pinned,loose;
    for(auto& paper:frame.papers){
        const auto pose=paper.hand<0?paper.pose:compose(correction[paper.hand],paper.pose);
        const auto p=compose(inverse(pose),Pose{{},tip}).position;
        const auto half=studioPaperHalf(paper.photo!=0);
        if(std::abs(p.x)>half.x||std::abs(p.y)>half.y)continue;
        // Notes and photos share the same +Z ink face. Board sheets face
        // into the room, so the smallest signed tip Z is the exposed layer,
        // even when the tip has gone slightly through it. Test the reach
        // limit after choosing that layer to avoid writing through a stack.
        const MarkerContact hit{&paper,{.5f+p.x/(2*half.x),.5f-p.y/(2*half.y)},p.z};
        auto& best=paper.pinned?pinned:loose;
        const float score=paper.pinned?hit.z:hit.distance();
        const float previous=paper.pinned?best.z:best.distance();
        if(!best.paper||score<previous||(score==previous&&paper.id>best.paper->id))best=hit;
    }
    if(std::abs(pinned.z)>.015f)pinned={};
    if(std::abs(loose.z)>.015f)loose={};
    return loose.paper&&(!pinned.paper||loose.distance()<=pinned.distance())?loose:pinned;
}

uint32_t writeMarker(CabinStudioFrame& frame,uint32_t writingPaper,const std::array<Pose,2>& correction){
    const auto hit=markerContact(frame,correction);
    if(!hit.paper)return 0;
    auto& paper=*hit.paper;
    const auto& strokes=paper.ink->strokes;
    const bool begin=writingPaper!=paper.id||strokes.empty();
    if(begin&&strokes.size()>=128)return 0;
    if(!begin){
        const auto& points=strokes.back().points;
        if(points.size()>=1024||(!points.empty()&&std::hypot(hit.point.u-points.back().u,
            hit.point.v-points.back().v)<=.002f))return paper.id;
    }
    size_t total{};
    for(const auto& stroke:strokes)total+=stroke.points.size();
    if(total>=8192)return 0;
    auto ink=std::make_shared<StudioInk>(*paper.ink);
    if(begin)ink->strokes.emplace_back();
    ink->strokes.back().points.push_back(hit.point);
    ++ink->revision;paper.ink=std::move(ink);++frame.revision;
    return paper.id;
}
}
void requestCameraFreeze(bool requested,uint64_t activation,uint64_t referenceEpoch) noexcept{
    try{std::lock_guard lock(freezeMutex);
        const bool changed=requested!=freezeRequest.requested;
        const auto now=static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count());
        freezeRequest={requested,activation,referenceEpoch,now};
        if(changed&&requested&&!freezeOwned.load())freezeStatus.store(StudioFreeze::pending);
    }catch(...){}
}
CameraFreezeRequest cameraFreezeRequest() noexcept{std::lock_guard lock(freezeMutex);return freezeRequest;}
void acknowledgeCameraFreeze(StudioFreeze status,bool owned) noexcept{freezeOwned.store(owned);freezeStatus.store(status);}
StudioFreeze cameraFreezeState() noexcept{return freezeStatus.load();}
bool cameraWorldFrozen() noexcept{return freezeOwned.load();}
Vec3 studioPaperHalf(bool photo) noexcept{return photo?Vec3{.044f,.0535f,.0007f}:Vec3{.038f,.038f,.0006f};}
static Pose studioPinchContact(size_t side,float thumbCurl,float indexCurl) noexcept{
    // Native left cinematic locals and right live palette agree on these
    // chain lengths and mirrored X offsets. Use the same curl as the skin.
    const float sign=side?-1.f:1.f;
    const auto chain=[&](unsigned finger,float curl){
        const std::array<Vec3,3> offsets=finger==0
            ?std::array<Vec3,3>{{{sign*.008f,-.009f,.026f},{sign*.043f,-.019f,.008f},{sign*.030f,-.011f,0}}}
            :std::array<Vec3,3>{{{sign*.087f,.018f,.029f},{sign*.043f,0,0},{sign*.027f,0,0}}};
        Pose result{};
        for(unsigned j=0;j<3;++j)result=compose(result,Pose{*fingerJointRotation(side!=0,finger,j,curl),offsets[j]});
        return result;
    };
    const auto thumb=chain(0,thumbCurl),index=chain(1,indexCurl);
    const auto palm=*anatomicalGrip(Pose{},{sign*.087f,.018f,.029f},{sign*.078f,.012f,-.037f});
    const auto unit=[](Vec3 v){return v*(1/std::sqrt(dot(v,v)));};
    const auto cross=[](Vec3 a,Vec3 b){return Vec3{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};};
    const auto z=unit(thumb.position-index.position);
    auto x=rotate(palm.orientation,{0,0,side?-1.f:1.f});x=unit(x-z*dot(x,z));
    const auto y=cross(z,x),p=(thumb.position+index.position)*.5f;
    const auto contact=*nativeAffinePose({x.x,x.y,x.z,0,y.x,y.y,y.z,0,z.x,z.y,z.z,0,p.x,p.y,p.z,1});
    return compose(inverse(palm),contact);
}
Pose studioPaperContact(size_t side) noexcept{
    return studioPinchContact(side,studioPaperThumbCurl,studioPaperIndexCurl);
}
static Pose edgePalm(Pose sheet,Vec3 half,size_t side,Pose contact) noexcept{
    const float sign=side?1.f:-1.f;
    const Pose edge{{0,0,sign*.5f,.866025404f},{sign*(half.x-.006f),-half.y+.012f,0}};
    return compose(compose(sheet,edge),inverse(contact));
}
Pose studioPaperPalmTransition(Pose grip,Pose sheet,bool photo,size_t side,float blend) noexcept{
    // Move the palm onto the sheet. Rotating the sheet onto a fixed pinch
    // would flip the player's chosen face and invalidate the board preview.
    const auto palm=edgePalm(sheet,studioPaperHalf(photo),side,studioPaperContact(side));
    return blendPaperPickup(grip,palm,blend);
}
Pose studioTapePalmInGrip(const CabinTapeGrip& grip,size_t side,uint64_t now) noexcept{
    if(!grip.acquiredAt||now<=grip.acquiredAt)return {};
    // Retain the grabbed face/edge. Work entirely in the *original* tracked
    // grip, so rolling the wrist or entering the carrier cannot switch sides.
    auto face=grip.tapeInGrip;
    if(inverse(face).position.z<-.003f)face=compose(face,Pose{{0,1,0,0},{}});
    const auto at=inverse(face).position;
    if((side?at.x:-at.x)<-.016f||(std::abs(at.x)<=.016f&&at.y>.014f))
        face=compose(face,Pose{{0,0,1,0},{}});
    const auto contact=studioPinchContact(side,studioPaperThumbCurl,studioTapeIndexCurl);
    const float t=std::min(1.f,static_cast<float>(now-grip.acquiredAt)/220.f);
    return blendPaperPickup({},edgePalm(face,cabinTapeHalf,side,contact),t*t*(3-2*t));
}
Pose studioMarkerGrip(size_t side) noexcept{
    const auto pinch=studioPinchContact(side,studioMarkerThumbCurl,studioMarkerIndexCurl);
    // The shaft follows anatomical -Z, toward the index side of either hand.
    // Seat the 12 mm barrel between thumb/index, 25 mm behind its -80 mm tip,
    // instead of burying the barrel at the palm centre.
    return Pose{{},pinch.position+Vec3{0,0,.080f-.025f}};
}
Pose studioCameraPalm(Pose camera,size_t side) noexcept{
    // Anatomical -Y points to the knuckles and -Z to the index finger.
    // In lens space the knuckles reach forward and the index sits above
    // the other three fingers. Turn out 13 degrees to clear the grip ribs.
    const Pose forward{{.70710678f,0,0,.70710678f},{}};
    const Pose handle{{0,side?-.11320321f:.11320321f,0,.99357186f},
        side?studioCameraRightGrip:studioCameraLeftGrip};
    return compose(camera,compose(handle,forward));
}
Quat studioCameraThumb(size_t side,size_t joint) noexcept{
    // The rear thumb rest is above the textured barrel. Oppose the base
    // across the top edge, then bend the tip over it, mirrored per wrist.
    const float sign=side?1.f:-1.f;
    if(joint==0)return compose(Pose{{0,0,-sign*.190809f,.981627f},{}},
        Pose{{0,sign*.422618f,0,.906308f},{}}).orientation;
    if(joint==1)return {0,-sign*.5f,0,.866025404f};
    return {0,-sign*.087156f,0,.996195f};
}
Pose studioCameraPalmTransition(Pose grip,Pose camera,size_t side,float blend) noexcept{
    return blendPaperPickup(grip,studioCameraPalm(camera,side),blend);
}
std::optional<Pose> studioFieldCameraHolster(Pose pelvis,Pose rightHip) noexcept{
    if(!valid(pelvis)||!valid(rightHip))return {};
    const auto hip=compose(inverse(pelvis),rightHip).position;
    // The admitted Snake chain places the right hip on native -X. Reject a
    // foreign/mirrored anchor instead of putting the camera inside the body.
    if(hip.x>=-.015f||hip.x<-.25f||std::abs(hip.y)>.25f||std::abs(hip.z)>.2f)return {};
    // The first anatomical-eye review showed the rear-side placement buried
    // behind Snake's belt. Keep the camera outside that captured silhouette,
    // toward the front of the hip, while retaining its native hip height.
    const Vec3 offset{std::min(-.35f,hip.x-studioCameraHalf.x),hip.y,hip.z+.04f};
    return rigid(compose(pelvis,Pose{{0,1,0,0},offset}));
}
void joinStudioBody(CabinStudioFrame& frame,Pose pelvis,Pose rightHip){
    frame.fieldCameraHolster.reset();
    if(!frame.available||frame.cabin)return;
    frame.fieldCameraHolster=studioFieldCameraHolster(pelvis,rightHip);
    if(!frame.fieldCameraHolster||frame.cameraHand>=0)return;
    const auto correction=compose(*frame.fieldCameraHolster,inverse(frame.camera));
    frame.camera=*frame.fieldCameraHolster;
    // Only the currently offered field output follows its camera. Persistent
    // cabin copies and held papers retain their own existing object poses.
    for(auto& paper:frame.papers)if(paper.field&&paper.hand<0)
        paper.fieldPose=compose(correction,paper.fieldPose);
}
std::string_view studioKey(size_t index) noexcept{return index<keys.size()?keys[index]:std::string_view{};}
Pose studioKeyPose(Pose keyboard,size_t index) noexcept{
    return compose(keyboard,Pose{{},{(static_cast<float>(index%11)-5)*.045f,
        (.5f-static_cast<float>(index/11))*.045f,0}});
}
Pose studioEditorKeyPose(const CabinStudioFrame& frame,size_t index) noexcept{
    if(!frame.confirmPaper)return studioKeyPose(frame.keyboard,index);
    return compose(frame.keyboard,Pose{{},{index==33?-.128f:.128f,-.090f,0}});
}
Pose studioControlPose(Pose camera,StudioControl control) noexcept{
    const auto index=static_cast<unsigned>(control);
    return compose(camera,Pose{{},{index%2?.029f:-.029f,-.025f-.019f*(index/2),.041f}});
}
std::string_view studioControlLabel(StudioControl control) noexcept{
    constexpr std::array<std::string_view,6> labels{"BACK","NEXT","PRINT","DELETE","LIVE","FREEZE"};
    const auto index=static_cast<size_t>(control);return index<labels.size()?labels[index]:std::string_view{};
}
bool studioControlEnabled(const CabinStudioFrame& frame,StudioControl control) noexcept {
    if(frame.confirmPhoto)return control==StudioControl::erase||control==StudioControl::live;
    switch(control){
    case StudioControl::back:case StudioControl::next:case StudioControl::erase:return frame.selectedPhoto!=0;
    case StudioControl::print:return frame.selectedPhoto&&!frame.capacityReached;
    case StudioControl::freeze:return frame.freezeSupported;
    case StudioControl::live:return true;
    default:return false;
    }
}
Pose studioFeedPose(float feed) noexcept {
    auto pose=studioCameraPrintPose;
    // The leading 18 mm are already clear of the rollers on the first
    // publication. The other end stays inside the actual housing.
    const float t=std::clamp(feed,0.f,1.f);
    pose.position.z+=.088f*(1.f-t*t*(3.f-2.f*t));
    return pose;
}
std::string studioWristHint(const CabinStudioFrame& frame){
    if(!frame.available)return {};
    if(frame.confirmPaper)return "KEEP OR DELETE THIS COPY?\nPOINT AND PRESS TRIGGER";
    if(frame.editor>=0)return "TAP A KEY OR AIM AND PRESS TRIGGER\nUSE THE CHECK MARK TO FINISH";
    const auto held=std::find_if(frame.papers.begin(),frame.papers.end(),[](const auto& p){return p.hand>=0;});
    if(frame.markerHand>=0)
        return std::string(frame.markerHand==0?"LEFT":"RIGHT")
            +" TRIGGER AND PEN TIP TO WRITE\n"
            +(held!=frame.papers.end()&&frame.cabin
                ?"RELEASE ON THE BOARD TO PIN"
                :"RELEASE GRIP TO PUT THE PEN DOWN");
    if(held!=frame.papers.end())
        return std::string(held->photo?"HOLD GRIP TO CARRY THE PHOTO\n":"PICK UP THE PEN TO WRITE\n")
            +(frame.cabin?"PLACE ON BOARD + RELEASE GRIP TO PIN":"RELEASE GRIP TO STORE IN THE CABIN");
    if(frame.cameraHand>=0){
        if(frame.confirmPhoto)return "KEEP OR DELETE THIS PHOTO?\nPRINTED COPIES ARE KEPT";
        if(frame.review)return "BROWSE WITH THE ARROWS\nPRINT A COPY OR RETURN TO LIVE VIEW";
        return std::string(frame.cameraHand==0?"LEFT":"RIGHT")
            +" TRIGGER TO TAKE A PHOTO\nARROWS OPEN THE GALLERY";
    }
    return {};
}
bool sameStudioObject(const CabinStudioFrame& a,const CabinStudioFrame& b,size_t side) noexcept {
    if(side>=2||((a.pullingMask|b.pullingMask)&(1u<<side)))return false;
    const int hand=static_cast<int>(side);
    if(a.cameraHand==hand)return b.cameraHand==hand;
    if(a.markerHand==hand)return b.markerHand==hand;
    for(const auto& p:a.papers)if(p.hand==hand)
        return std::any_of(b.papers.begin(),b.papers.end(),[&](const auto& q){return p.id==q.id&&q.hand==hand;});
    return false;
}
void joinStudioHands(CabinStudioFrame& frame,const std::array<Pose,2>& inputGrips,
    const std::array<Pose,2>& renderedPalms,const std::array<bool,2>& tracked){
    if(!frame.available)return;
    for(size_t side=0;side<2;++side){
        if((frame.pullingMask&(1u<<side))||!tracked[side]||!valid(inputGrips[side])||!valid(renderedPalms[side]))continue;
        const auto correction=compose(renderedPalms[side],inverse(inputGrips[side]));
        frame.palmCorrection[side]=correction;
        const auto roomCorrection=compose(inverse(frame.roomTracking),compose(correction,frame.roomTracking));
        if(frame.cameraHand==static_cast<int>(side)){
            frame.camera=compose(correction,frame.camera);
            frame.shutterPose=compose(frame.camera,studioCameraLens);
            for(auto& paper:frame.papers)if(paper.hand<0){
                if(paper.field)paper.fieldPose=compose(correction,paper.fieldPose);
                else if(paper.id==frame.outputPaper)paper.pose=compose(roomCorrection,paper.pose);
            }
        }
        if(frame.markerHand==static_cast<int>(side))frame.marker=compose(roomCorrection,frame.marker);
        for(auto& paper:frame.papers)if(paper.hand==static_cast<int>(side)){
            if(paper.field)paper.fieldPose=compose(correction,paper.fieldPose);
            else paper.pose=compose(roomCorrection,paper.pose);
        }
    }
}
void CabinStudio::restore(std::vector<StudioPaper> papers){
    StudioCollection collection;collection.papers=std::move(papers);
    for(const auto& paper:collection.papers)if(paper.photo&&std::find(collection.photos.begin(),collection.photos.end(),paper.photo)==collection.photos.end())
        collection.photos.push_back(paper.photo);
    restore(std::move(collection));
}
void CabinStudio::restore(StudioCollection collection){
    writingPaper_=0;
    frame_.outputPaper=0;
    auto& papers=collection.papers;
    if(papers.size()>studioPaperLimit)papers.resize(studioPaperLimit);
    frame_.papers.clear();
    for(auto& paper:papers)if(paper.id&&valid(paper.pose)&&paper.ink){
        paper.hand=-1;paper.field=false;paper.velocity={};nextId_=std::max(nextId_,paper.id+1);frame_.papers.push_back(std::move(paper));}
    frame_.photos.clear();
    for(const auto photo:collection.photos)if(photo&&frame_.photos.size()<studioPhotoLimit
        &&std::find(frame_.photos.begin(),frame_.photos.end(),photo)==frame_.photos.end())frame_.photos.push_back(photo);
    frame_.selectedPhoto=std::find(frame_.photos.begin(),frame_.photos.end(),collection.selectedPhoto)!=frame_.photos.end()
        ?collection.selectedPhoto:frame_.photos.empty()?0:frame_.photos.back();
}
void CabinStudio::print(uint64_t photo,bool field,uint64_t now){
    if(!photo||frame_.papers.size()>=studioPaperLimit)return;
    // Each copy owns its ID, location and ink. It is never a gallery entry.
    for(auto& p:frame_.papers)if(p.field&&p.hand<0)p.field=false;
    StudioPaper paper{};paper.id=nextId_++;paper.photo=photo;paper.field=field;
    feedStart_=now;frame_.filmFeed=0;
    paper.fieldPose=compose(frame_.camera,studioFeedPose(0));
    paper.pose=field?Pose{flat,studioPrintHome+Vec3{0,.0015f*static_cast<float>(frame_.papers.size()),0}}
        :compose(inverse(frame_.roomTracking),paper.fieldPose);
    frame_.outputPaper=paper.id;
    paper.ink=std::make_shared<const StudioInk>();frame_.papers.push_back(std::move(paper));++frame_.revision;
}
void CabinStudio::control(StudioControl button,uint64_t now){
    if(button==StudioControl::erase){
        if(!frame_.selectedPhoto)return;
        if(frame_.confirmPhoto!=frame_.selectedPhoto){frame_.confirmPhoto=frame_.selectedPhoto;return;}
        const auto selected=std::find(frame_.photos.begin(),frame_.photos.end(),frame_.selectedPhoto);
        if(selected!=frame_.photos.end()){
            const auto index=static_cast<size_t>(selected-frame_.photos.begin());frame_.photos.erase(selected);
            frame_.selectedPhoto=frame_.photos.empty()?0:frame_.photos[std::min(index,frame_.photos.size()-1)];
            ++frame_.revision;
        }
        frame_.confirmPhoto=0;frame_.review=true;return;
    }
    frame_.confirmPhoto=0;
    if(button==StudioControl::back||button==StudioControl::next){
        frame_.review=true;
        if(!frame_.photos.empty()){
            const auto selected=std::find(frame_.photos.begin(),frame_.photos.end(),frame_.selectedPhoto);
            const auto index=selected==frame_.photos.end()?0:static_cast<size_t>(selected-frame_.photos.begin());
            frame_.selectedPhoto=frame_.photos[button==StudioControl::back?(index?index-1:0):std::min(index+1,frame_.photos.size()-1)];
            ++frame_.revision;
        }
    }else if(button==StudioControl::print)print(frame_.selectedPhoto,!frame_.cabin,now);
    else if(button==StudioControl::live)frame_.review=false;
    else if(button==StudioControl::freeze&&frame_.freezeSupported){
        frame_.freezeRequested=!frame_.freezeRequested;
        frame_.freezeState=frame_.freezeRequested?StudioFreeze::pending:StudioFreeze::live;
    }
}
bool CabinStudio::fingerPress(size_t side,int target,float depth,bool trigger) noexcept{
    // Arm only above the same key. Sliding sideways, closing on a Trigger
    // edge or regaining tracking in the pressed position is harmless.
    if(target!=tipTarget_[side]||trigger||buttonHeld_[side])buttonArmed_[side]=false;
    tipTarget_[side]=target;
    if(target<0||trigger||buttonHeld_[side])return false;
    if(depth>.014f)buttonArmed_[side]=true;
    if(!buttonArmed_[side]||depth>.003f)return false;
    buttonArmed_[side]=false;
    return true;
}
void CabinStudio::type(size_t key,uint64_t now){
    const auto found=std::find_if(frame_.papers.begin(),frame_.papers.end(),[&](const auto& p){
        return p.hand>=0&&p.id==static_cast<uint32_t>(frame_.editor);
    });
    if(found==frame_.papers.end()){frame_.editor=-1;frame_.confirmPaper=0;return;}
    frame_.pressedKey=static_cast<int>(key);keyUntil_=now+125;
    if(frame_.confirmPaper){
        if(key==43&&found->id==frame_.confirmPaper){
            releaseAfterPaperDelete_[found->hand]=true;
            frame_.papers.erase(found);frame_.editor=-1;frame_.confirmPaper=0;++frame_.revision;
        }else if(key==33)frame_.confirmPaper=0;
        frame_.hoverKey=frame_.pressedKey=-1;
        return;
    }
    const auto text=keys[key];
    if(text=="TRASH"){
        frame_.confirmPaper=found->id;frame_.hoverKey=frame_.pressedKey=-1;
        return;
    }
    if(text=="DONE"){frame_.editor=-1;return;}
    auto ink=std::make_shared<StudioInk>(*found->ink);
    if(text=="CLEAR")ink->text.clear();
    else if(text=="BACK"){if(!ink->text.empty())ink->text.pop_back();}
    else if(ink->text.size()<studioTextLimit)ink->text+=text=="SPACE"?" ":text;
    ++ink->revision;found->ink=ink;++frame_.revision;
}
std::shared_ptr<const CabinStudioFrame> CabinStudio::update(bool allowed,bool cabin,Pose head,Pose room,
    const std::array<StudioHand,2>& hands,uint64_t now,uint64_t newPhoto,bool freezeSupported,StudioFreeze freeze,
    std::optional<Pose> fieldCameraHolster,const CabinPullInput& pull){
    frame_.available=allowed;frame_.cabin=cabin;frame_.roomTracking=room;
    frame_.fieldCameraHolster=allowed&&!cabin&&fieldCameraHolster&&valid(*fieldCameraHolster)
        ?fieldCameraHolster:std::nullopt;
    // Round trips through a native cabin's tolerance-accepted quaternion must
    // not accumulate scale in a resting prop, then invalidate its palm solve.
    frame_.camera=rigid(frame_.camera);frame_.marker=rigid(frame_.marker);
    for(auto& paper:frame_.papers){paper.pose=rigid(paper.pose);paper.fieldPose=rigid(paper.fieldPose);}
    const auto priorNearby=frame_.nearby;
    const auto priorPin=frame_.pinTarget;
    const auto priorHover=frame_.hoverControl;
    const auto priorKey=frame_.hoverKey;
    frame_.nearby={};frame_.pinTarget={};frame_.writingOn=0;frame_.paperGripBlend={};
    frame_.touchMask=frame_.hapticMask=frame_.inputMask=0;frame_.hoverKey=frame_.hoverControl=-1;
    if(!allowed||now>=pressedUntil_)frame_.pressedControl=-1;
    if(!allowed||now>=keyUntil_)frame_.pressedKey=-1;
    frame_.shutterDown=false;
    frame_.filmFeed=frame_.outputPaper&&now>=feedStart_
        ?std::min(1.f,static_cast<float>(now-feedStart_)/420.f):1.f;
    frame_.cameraCandidateMask=0;
    frame_.capacityReached=frame_.papers.size()>=studioPaperLimit;
    frame_.freezeSupported=freezeSupported;frame_.freezeState=freeze;
    if(!freezeSupported||frame_.cameraHand<0||freeze==StudioFreeze::unavailable)frame_.freezeRequested=false;
    // Physics may cap a step, but hand velocity must use the real sample
    // interval. A stall is not a fast throw; a lost interval cannot supply one.
    const float elapsed=last_&&now>last_?static_cast<float>(now-last_)*.001f:0;
    const float motionDt=elapsed>0&&elapsed<=.15f?elapsed:0;
    const float dt=std::min(.05f,elapsed);last_=now;
    if(!initialized_){initialized_=true;frame_.camera=compose(room,Pose{{},studioCameraHome});frame_.marker={{},studioMarkerHome};
        for(size_t i=0;i<2;++i){squeezed_[i]=hands[i].squeeze>.55f;triggered_[i]=hands[i].trigger>.65f;}}
    if(!allowed){
        writingPaper_=0;
        buttonArmed_={};buttonHeld_={};tipTarget_={-1,-1};
        if(cabin&&frame_.cameraHand>=0){droppedCamera_=compose(inverse(room),frame_.camera);cameraDropped_=true;}
        if(cabin&&frame_.markerHand>=0)markerDropped_=true;
        frame_.editor=-1;frame_.cameraHand=frame_.markerHand=-1;frame_.outputPaper=0;frame_.pullingMask=0;
        cameraContact_={};
        cameraVelocity_=markerVelocity_={};
        frame_.freezeRequested=false;frame_.confirmPhoto=0;frame_.confirmPaper=0;
        for(auto& paper:frame_.papers){paper.hand=-1;paper.field=false;paper.velocity={};}
        for(size_t i=0;i<2;++i){squeezed_[i]=hands[i].squeeze>.55f;triggered_[i]=hands[i].trigger>.65f;
            releaseAfterPaperDelete_[i]=true;triggerReleaseRequired_[i]=true;}
        return std::make_shared<const CabinStudioFrame>(frame_);}
    if(frame_.cameraHand<0){
        if(cabin)frame_.camera=compose(room,cameraDropped_?droppedCamera_:Pose{{},studioCameraHome});
        else {
            cameraDropped_=false;
            if(frame_.fieldCameraHolster)frame_.camera=*frame_.fieldCameraHolster;
            else {const auto forward=rotate(head.orientation,{0,0,-1});const float yaw=std::atan2(-forward.x,-forward.z);
                frame_.camera=compose(Pose{{0,std::sin(yaw*.5f),0,std::cos(yaw*.5f)},head.position},Pose{{},{.27f,-.40f,.08f}});}
        }
    }
    if(newPhoto&&newPhoto!=processedPhoto_&&std::find(frame_.photos.begin(),frame_.photos.end(),newPhoto)==frame_.photos.end()
        &&frame_.photos.size()<studioPhotoLimit){
        frame_.photos.push_back(newPhoto);frame_.lastPhoto=frame_.selectedPhoto=newPhoto;
        frame_.review=false;frame_.confirmPhoto=0;++frame_.revision;print(newPhoto,!cabin,now);
    }
    if(newPhoto)processedPhoto_=newPhoto;
    if(cabin)for(auto& paper:frame_.papers)if(paper.field){paper.field=false;paper.hand=-1;}
    bool marking=false;
    std::array<Pose,2> corrections{};
    // Place the device or held sheet before its opposite hand can operate
    // the controls. Both hands now hit-test against one tracking sample.
    const bool rightSheet=std::any_of(frame_.papers.begin(),frame_.papers.end(),[](const auto& p){return p.hand==1;});
    const size_t first=frame_.cameraHand==1||(frame_.cameraHand<0&&rightSheet)?1:0;
    for(size_t order=0;order<2;++order){
        const size_t side=first^order;
        const auto& hand=hands[side];const bool tracking=hand.tracked&&valid(hand.grip);
        if(tracking&&valid(hand.palmCorrection))
            corrections[side]=compose(inverse(room),compose(hand.palmCorrection,room));
        const bool squeeze=tracking&&hand.squeeze>(squeezed_[side]?.25f:.55f);
        if(!tracking&&(squeezed_[side]||triggered_[side])){
            releaseAfterPaperDelete_[side]=true;triggerReleaseRequired_[side]=true;
        }
        if(tracking&&hand.trigger<=.32f){triggerReleaseRequired_[side]=false;buttonHeld_[side]=false;}
        const bool trigger=tracking&&hand.trigger>(triggered_[side]?.32f:.65f);
        const bool edge=trigger&&!triggered_[side]&&!triggerReleaseRequired_[side];
        if(tracking&&!squeeze)releaseAfterPaperDelete_[side]=false;
        const auto local=compose(inverse(room),hand.grip);
        auto paperIt=std::find_if(frame_.papers.begin(),frame_.papers.end(),[&](const auto& p){return p.hand==static_cast<int>(side);});
        const bool hasPaper=paperIt!=frame_.papers.end();
        const auto handMask=static_cast<uint8_t>(1u<<side);
        if(buttonHeld_[side])frame_.inputMask|=handMask;
        const bool hasCamera=frame_.cameraHand==static_cast<int>(side);
        const bool hasMarker=frame_.markerHand==static_cast<int>(side);
        if(!hasCamera&&!hasMarker&&!hasPaper)frame_.pullingMask&=~handMask;
        if(frame_.pullingMask&handMask){
            auto& prop=hasCamera?droppedCamera_:hasMarker?frame_.marker:paperIt->pose;
            const auto half=hasCamera?studioCameraHalf:hasMarker?studioMarkerHalf:studioPaperHalf(paperIt->photo!=0);
            const auto catchPose=compose(local,hasPaper?studioPaperContact(side):Pose{{},{0,0,-.045f}});
            auto result=CabinPullStep::blocked;
            if(cabin&&squeeze&&hand.trigger<=.25f)
                result=pullFlight_[side].advance(prop.position,catchPose.position,paperExtent(prop,half),now,pull.generation);
            if(hasCamera)frame_.camera=compose(room,droppedCamera_);
            if(result!=CabinPullStep::flying)frame_.pullingMask&=~handMask;
            if(result==CabinPullStep::blocked){
                if(hasCamera){frame_.cameraHand=-1;cameraDropped_=cabin;}
                else if(hasMarker){frame_.markerHand=-1;markerDropped_=true;}
                else {paperIt->hand=-1;++frame_.revision;}
                releaseAfterPaperDelete_[side]=true;
            }else if(result==CabinPullStep::caught){
                if(hasCamera){
                    cameraPickupAttachment_[side]=compose(inverse(hand.grip),frame_.camera);
                    attachment_[side]=cameraPickupAttachment_[side];
                    attachment_[side].position=rotate(attachment_[side].orientation,
                        (side?studioCameraRightGrip:studioCameraLeftGrip)*-1.f);
                    cameraPreviousGrip_[side]=hand.grip;cameraPickupTime_[side]=now;frame_.cameraGripBlend=0;
                }else if(hasMarker){
                    markerPickupAttachment_[side]=compose(inverse(local),prop);
                    attachment_[side]=studioMarkerGrip(side);
                    markerPreviousGrip_[side]=local;markerPickupTime_[side]=now;
                }else{
                    paperPickupAttachment_[side]=attachment_[side]=compose(inverse(local),prop);
                    paperPreviousGrip_[side]=local;paperPickupTime_[side]=now;
                }
                frame_.hapticMask|=handMask;
            }
            frame_.inputMask|=handMask;
            squeezed_[side]=squeeze;triggered_[side]=trigger;
            continue;
        }
        if(const auto request=pull.take[side];request&&cabin&&squeeze&&!releaseAfterPaperDelete_[side]
           &&!hasCamera&&!hasMarker&&!hasPaper){
            const auto kind=request->kind;
            Pose target{};
            bool acquired=false;
            if(kind==CabinPropKind::camera&&frame_.cameraHand<0){
                frame_.cameraHand=static_cast<int>(side);cameraVelocity_={};
                target=droppedCamera_=compose(inverse(room),frame_.camera);acquired=true;
            }else if(kind==CabinPropKind::marker&&frame_.markerHand<0){
                frame_.markerHand=static_cast<int>(side);markerVelocity_={};
                target=frame_.marker;acquired=true;
            }else if(kind==CabinPropKind::paper){
                const auto paper=std::find_if(frame_.papers.begin(),frame_.papers.end(),[&](const auto& p){
                    return p.id==request->index&&p.hand<0&&!p.pinned&&!p.field&&p.id!=frame_.outputPaper;
                });
                if(paper!=frame_.papers.end()){
                    paper->hand=static_cast<int>(side);paper->velocity={};target=paper->pose;acquired=true;
                }
            }
            if(acquired){
                pullFlight_[side].begin(target.position,now,pull.generation);
                frame_.pullingMask|=handMask;frame_.inputMask|=handMask;
            }
            squeezed_[side]=squeeze;triggered_[side]=trigger;
            continue;
        }
        const float mountedCameraDistance=surfaceDistance(frame_.camera,studioCameraHalf,hand.grip.position);
        // The field camera already has a source-bound body mount. Contact
        // cues precede pickup; a short hand drift retains one second to grab.
        // Cabin table props retain their established handling policy.
        const auto cameraContact=cameraContact_[side].update(1,
            !cabin&&tracking&&frame_.fieldCameraHolster.has_value()&&frame_.cameraHand<0
                &&!hasPaper&&frame_.markerHand!=static_cast<int>(side),
            mountedCameraDistance<.035f*.035f,mountedCameraDistance<.15f*.15f,squeeze,now);
        if(cameraContact.pulse)frame_.hapticMask|=uint8_t(1u<<side);
        if(cameraContact.item)frame_.cameraCandidateMask|=uint8_t(1u<<side);
        if(tracking&&!squeeze&&frame_.cameraHand>=0&&!(frame_.pullingMask&(1u<<frame_.cameraHand))&&!hasPaper
                &&frame_.cameraHand!=static_cast<int>(side)
                &&frame_.markerHand!=static_cast<int>(side)){
            const auto camera=compose(hands[frame_.cameraHand].palmCorrection,frame_.camera);
            int aimed=-1,touched=-1;
            float depth=0;
            for(size_t i=0;i<static_cast<size_t>(StudioControl::count);++i){
                const auto button=static_cast<StudioControl>(i);
                const auto pose=studioControlPose(camera,button);
                if(hand.indexTipTracked){
                    const auto tip=compose(inverse(pose),Pose{{},hand.indexTip}).position;
                    if(std::abs(tip.x)<studioControlHalf.x&&std::abs(tip.y)<.009f
                        &&tip.z>=-.012f&&tip.z<=.045f){
                        touched=static_cast<int>(i);depth=tip.z;
                    }
                }
                if(hand.aimTracked&&valid(hand.aim)&&intersectPanel(
                    Panel{pose,studioControlHalf.x*2,studioControlHalf.y*2,1,1},hand.aim,.8f))
                    aimed=static_cast<int>(i);
            }
            const bool poke=fingerPress(side,touched,depth,trigger);
            frame_.hoverControl=touched>=0?touched:aimed;
            if(frame_.hoverControl>=0){
                frame_.inputMask|=handMask;
                const auto button=static_cast<StudioControl>(frame_.hoverControl);
                const bool enabled=studioControlEnabled(frame_,button);
                if(priorHover!=frame_.hoverControl&&enabled)frame_.touchMask|=handMask;
                if(edge)buttonHeld_[side]=true;
                if(enabled&&(edge||(poke&&button!=StudioControl::erase))){
                    control(button,now);frame_.hapticMask|=handMask;
                    frame_.pressedControl=frame_.hoverControl;pressedUntil_=now+145;
                }
            }
        }else if(frame_.editor<0||!tracking||squeeze||hasPaper||hasCamera||hasMarker){
            buttonArmed_[side]=false;tipTarget_[side]=-1;
        }
        if(frame_.cameraHand==static_cast<int>(side)){
            frame_.inputMask|=uint8_t(1u<<side);
            if(tracking){const float blend=now>=cameraPickupTime_[side]
                    ?std::min(1.f,static_cast<float>(now-cameraPickupTime_[side])/300.f):0.f;
                const auto contact=blendPaperPickup(cameraPickupAttachment_[side],attachment_[side],blend);
                const auto next=compose(hand.grip,contact);
                // Handle alignment is not a throw: measure hand movement at
                // the same blend fraction, just as for picked-up paper.
                cameraVelocity_=motionDt>0?(next.position-compose(cameraPreviousGrip_[side],contact).position)*(1/motionDt):Vec3{};
                cameraPreviousGrip_[side]=hand.grip;frame_.camera=next;frame_.cameraGripBlend=blend;}
            else cameraVelocity_={};
            frame_.shutterDown=squeeze&&trigger&&!frame_.review&&!frame_.confirmPhoto;
            if(squeeze&&edge&&(!lastShot_||(now>=lastShot_&&now-lastShot_>1000))
                &&frame_.photos.size()<studioPhotoLimit&&!frame_.review&&!frame_.confirmPhoto){
                lastShot_=now;frame_.shutter=now;frame_.shutterPose=compose(frame_.camera,studioCameraLens);
                buttonHeld_[side]=true;frame_.hapticMask|=uint8_t(1u<<side);}
            if(!squeeze){frame_.cameraHand=-1;cameraDropped_=cabin;frame_.freezeRequested=false;
                if(cabin)droppedCamera_=compose(corrections[side],compose(inverse(room),frame_.camera));
                if(!cabin&&frame_.fieldCameraHolster){frame_.camera=*frame_.fieldCameraHolster;cameraVelocity_={};}
                frame_.confirmPhoto=0;cameraVelocity_=rotate(inverse(room).orientation,cameraVelocity_);
                for(auto& p:frame_.papers)if(p.field&&p.hand<0)p.field=false;}
        }else if(frame_.markerHand==static_cast<int>(side)){
            frame_.inputMask|=uint8_t(1u<<side);
            if(tracking){const float blend=now>=markerPickupTime_[side]
                    ?std::min(1.f,static_cast<float>(now-markerPickupTime_[side])/300.f):0.f;
                const auto contact=blendPaperPickup(markerPickupAttachment_[side],attachment_[side],blend);
                const auto next=compose(local,contact);
                // Contact correction is not a throw; measure only actual hand motion.
                markerVelocity_=motionDt>0?(next.position-compose(markerPreviousGrip_[side],contact).position)*(1/motionDt):Vec3{};
                markerPreviousGrip_[side]=local;frame_.marker=next;}
            else markerVelocity_={};
            marking=trigger&&squeeze&&cabin;
            if(!squeeze){frame_.marker=compose(corrections[side],frame_.marker);frame_.markerHand=-1;markerDropped_=true;}
        }else if(hasPaper){
            frame_.inputMask|=uint8_t(1u<<side);
            auto& paperPose=paperIt->field?paperIt->fieldPose:paperIt->pose;
            if(tracking){
                // The pickup pose is already expressed in the owning hand's
                // space, so deliberate hand movement is never smoothed away.
                // Only the contact correction eases in over 300 ms.
                const float blend=now>=paperPickupTime_[side]
                    ?std::min(1.f,static_cast<float>(now-paperPickupTime_[side])/300.f):0.f;
                const auto grip=paperIt->field?hand.grip:local;
                frame_.paperGripBlend[side]=blend;
                const auto contact=blendPaperPickup(paperPickupAttachment_[side],attachment_[side],blend);
                const auto next=compose(grip,contact);
                // The contact easing is not a physical throw. Measure only
                // hand translation/rotation at the same contact fraction.
                paperIt->velocity=motionDt>0?(next.position-compose(paperPreviousGrip_[side],contact).position)*(1/motionDt):Vec3{};
                paperPreviousGrip_[side]=grip;paperPose=next;}
            else paperIt->velocity={};
            const auto visible=compose(corrections[side],paperIt->pose);
            if(tracking&&cabin&&!paperIt->field){
                frame_.pinTarget[side]=pinPlacement(frame_,*paperIt,visible);
                if(frame_.pinTarget[side]&&!priorPin[side])frame_.touchMask|=handMask;
            }
            if(!squeeze){
                paperIt->hand=-1;
                if(!paperIt->field)paperIt->pose=visible;
                if(frame_.pinTarget[side]){
                    paperIt->pose=*frame_.pinTarget[side];frame_.pinTarget[side].reset();
                    paperIt->pinned=true;paperIt->velocity={};frame_.hapticMask|=uint8_t(1u<<side);}
                if(paperIt->field)paperIt->field=false;
                if(frame_.editor==static_cast<int>(paperIt->id)){frame_.editor=-1;frame_.confirmPaper=0;}
                ++frame_.revision;
            }
        }else if(tracking&&frame_.editor<0&&frame_.hoverControl<0&&!releaseAfterPaperDelete_[side]
            &&(cabin||!squeezed_[side])){
            StudioPaper* selected{};float paperDistance=.035f*.035f;
            for(auto& paper:frame_.papers){if(paper.hand>=0||(!cabin&&!paper.field))continue;
                const auto grip=paper.field?hand.grip:local;
                const auto touch=compose(grip,studioPaperContact(side));
                const auto pose=paper.field?paper.fieldPose:paper.pose;
                const auto half=studioPaperHalf(paper.photo!=0);
                auto distance=surfaceDistance(pose,half,grip.position);
                // A fingertip pinch requires the sheet between the fingers,
                // not merely somewhere near the extended contact point.
                // Preserve the existing forgiving palm pickup on loose props.
                const auto normal=rotate(pose.orientation,{0,0,1});
                const auto pinchNormal=rotate(touch.orientation,{0,0,1});
                const auto tipDistance=surfaceDistance(pose,half,touch.position);
                if(std::abs(dot(normal,pinchNormal))>.85f&&tipDistance<.015f*.015f)
                    distance=std::min(distance,tipDistance);
                if(distance<paperDistance){paperDistance=distance;selected=&paper;}}
            const auto cameraDistance=frame_.cameraHand<0
                ?surfaceDistance(frame_.camera,studioCameraHalf,hand.grip.position):100.f;
            const auto markerDistance=cabin&&frame_.markerHand<0
                ?surfaceDistance(frame_.marker,studioMarkerHalf,local.position):100.f;
            // Dropping a camera beside the pad can put the paper inside
            // its forgiving pickup margin. Compare actual surfaces before
            // offering either the hover cue or ownership of the grip.
            const auto pinchPoint=compose(local,studioPaperContact(side)).position;
            const bool padInReach=cabin&&!selected&&frame_.papers.size()<studioPaperLimit
                &&(near(local.position,studioNotesHome,.055f)||near(pinchPoint,studioNotesHome,.055f));
            const Pose pad{flat,studioNotesHome};
            const auto noteHalf=studioPaperHalf(false);
            const float padDistance=padInReach?std::min(surfaceDistance(pad,noteHalf,local.position),
                surfaceDistance(pad,noteHalf,pinchPoint)):100.f;
            const bool peel=padInReach&&padDistance<=cameraDistance&&padDistance<=markerDistance;
            const bool cameraPickup=cabin||!frame_.fieldCameraHolster
                ?!peel&&cameraDistance<.035f*.035f&&cameraDistance<paperDistance&&cameraDistance<=markerDistance
                :cameraContact.grab&&!selected;
            const bool markerPickup=!peel&&markerDistance<.035f*.035f&&markerDistance<paperDistance;
            if(!squeeze){
                auto& target=frame_.nearby[side];
                if(cameraPickup)target=CabinPropId{CabinPropKind::camera,0};
                else if(markerPickup)target=CabinPropId{CabinPropKind::marker,0};
                else if(selected)target=CabinPropId{CabinPropKind::paper,selected->id};
                else if(peel)target=CabinPropId{CabinPropKind::notes,0};
                if(target&&target!=priorNearby[side])frame_.touchMask|=handMask;
            }else if(cameraPickup){
                frame_.cameraHand=static_cast<int>(side);cameraDropped_=false;
                attachment_[side]=rigid(compose(inverse(hand.grip),frame_.camera));
                cameraPickupAttachment_[side]=attachment_[side];cameraPreviousGrip_[side]=hand.grip;
                cameraPickupTime_[side]=now;frame_.cameraGripBlend=0;cameraVelocity_={};
                // Retain the picked-up orientation and place the authored side
                // handle in the palm, leaving the lens and rear finder visible.
                attachment_[side].position=rotate(attachment_[side].orientation,
                    (side?studioCameraRightGrip:studioCameraLeftGrip)*-1.f);
                frame_.inputMask|=uint8_t(1u<<side);}
            else if(markerPickup){
                frame_.markerHand=static_cast<int>(side);markerDropped_=false;
                markerPickupAttachment_[side]=rigid(compose(inverse(local),frame_.marker));
                markerPreviousGrip_[side]=local;markerPickupTime_[side]=now;markerVelocity_={};
                attachment_[side]=studioMarkerGrip(side);
            }
            else if(selected||cabin){
                if(peel){
                    StudioPaper paper{};paper.id=nextId_++;paper.pose={flat,studioNotesHome};paper.ink=std::make_shared<const StudioInk>();
                    frame_.papers.push_back(std::move(paper));selected=&frame_.papers.back();++frame_.revision;
                }
                if(selected){selected->hand=static_cast<int>(side);selected->pinned=false;
                    selected->velocity={};
                    if(selected->id==frame_.outputPaper)frame_.outputPaper=0;
                    const auto grip=selected->field?hand.grip:local;
                    auto& paperPose=selected->field?selected->fieldPose:selected->pose;
                    paperPickupAttachment_[side]=rigid(compose(inverse(grip),paperPose));
                    paperPreviousGrip_[side]=grip;
                    paperPickupTime_[side]=now;
                    // Preserve the orientation and grab point the player
                    // actually chose. Only a genuinely nearby, aligned pinch
                    // gets a small correction onto the paper surface.
                    attachment_[side]=paperPickupAttachment_[side];
                    const auto half=studioPaperHalf(selected->photo!=0);
                    const auto pinch=studioPaperContact(side);
                    const auto normal=rotate(attachment_[side].orientation,{0,0,1});
                    const auto pinchNormal=rotate(pinch.orientation,{0,0,1});
                    if(std::abs(dot(normal,pinchNormal))>.85f){
                        const auto localPinch=compose(inverse(attachment_[side]),Pose{{},pinch.position}).position;
                        const Vec3 surface{std::clamp(localPinch.x,-half.x,half.x),
                            std::clamp(localPinch.y,-half.y,half.y),0};
                        const auto correction=pinch.position-compose(attachment_[side],Pose{{},surface}).position;
                        if(dot(correction,correction)<.015f*.015f)
                            attachment_[side].position=attachment_[side].position+correction;
                    }
                }
            }
            if(frame_.cameraHand==static_cast<int>(side)||frame_.markerHand==static_cast<int>(side)
                ||std::any_of(frame_.papers.begin(),frame_.papers.end(),[&](const auto& p){return p.hand==static_cast<int>(side);})){
                frame_.hapticMask|=uint8_t(1u<<side);frame_.inputMask|=uint8_t(1u<<side);}
        }
        // The free index and pointing ray use the same plane as the label.
        // Contact wins over a ray passing through a different key behind it.
        if(frame_.hoverControl<0&&frame_.cameraHand!=static_cast<int>(side)&&frame_.markerHand!=static_cast<int>(side)
            &&!hasPaper&&tracking&&!squeeze){
            const bool aiming=hand.aimTracked&&valid(hand.aim);
            const auto aim=aiming?compose(inverse(room),hand.aim):Pose{};
            if(frame_.editor>=0){
                frame_.inputMask|=handMask;
                const auto tip=hand.indexTipTracked
                    ?compose(inverse(compose(room,frame_.keyboard)),Pose{{},hand.indexTip}).position:Vec3{};
                const auto half=frame_.confirmPaper?studioChoiceHalf:studioKeyHalf;
                int touched=-1,aimed=-1;
                for(size_t key=0;key<keys.size();++key){
                    if(frame_.confirmPaper&&key!=33&&key!=43)continue;
                    const auto pose=studioEditorKeyPose(frame_,key);
                    if(hand.indexTipTracked&&tip.z>-.014f&&tip.z<.045f){
                        const auto keyOffset=compose(inverse(frame_.keyboard),pose).position;
                        if(std::abs(tip.x-keyOffset.x)<half.x&&std::abs(tip.y-keyOffset.y)<half.y)
                            touched=static_cast<int>(key);
                    }
                    if(aiming&&intersectPanel(Panel{pose,half.x*2,half.y*2,1,1},aim,1.5f))
                        aimed=static_cast<int>(key);
                }
                const int target=touched<0?-1:touched+(frame_.confirmPaper?200:100);
                const bool poke=fingerPress(side,target,tip.z,trigger);
                frame_.hoverKey=touched>=0?touched:aimed;
                if(frame_.hoverKey>=0){
                    if(priorKey!=frame_.hoverKey)frame_.touchMask|=handMask;
                    // The trash button and the second, irreversible choice
                    // always require two distinct Trigger edges.
                    if(edge||(poke&&frame_.hoverKey!=43)){
                        if(edge)buttonHeld_[side]=true;
                        type(static_cast<size_t>(frame_.hoverKey),now);
                        frame_.hapticMask|=handMask;
                    }
                }
            }else if(edge&&aiming){
                for(const auto& paper:frame_.papers){
                    if(paper.hand<0||(frame_.pullingMask&(1u<<paper.hand)))continue;
                    const auto half=studioPaperHalf(paper.photo!=0);
                    const auto pose=paper.field?compose(hands[paper.hand].palmCorrection,paper.fieldPose)
                        :compose(corrections[paper.hand],paper.pose);
                    if(intersectPanel(Panel{pose,half.x*2,half.y*2,1,1},paper.field?hand.aim:aim,1.2f)){
                        frame_.editor=static_cast<int>(paper.id);buttonHeld_[side]=true;frame_.hapticMask|=handMask;
                        frame_.confirmPaper=0;
                        const auto localHead=compose(inverse(room),head);
                        frame_.keyboard=compose(localHead,Pose{{},{0,-.08f,-.55f}});frame_.inputMask|=handMask;break;
                    }
                }
            }
        }
        squeezed_[side]=squeeze;triggered_[side]=trigger;
    }
    // A left marker must see this sample's right-hand sheet, just as a
    // right marker sees the left-hand sheet. Contact belongs to one paper.
    const auto written=marking?writeMarker(frame_,writingPaper_,corrections):0;
    if(written&&written!=writingPaper_&&frame_.markerHand>=0)
        frame_.touchMask|=uint8_t(1u<<frame_.markerHand);
    frame_.writingOn=writingPaper_=written;
    frame_.capacityReached=frame_.papers.size()>=studioPaperLimit;
    if(cabin){
        if(cameraDropped_&&frame_.cameraHand<0){
            settleCamera(droppedCamera_,cameraVelocity_,dt);
            frame_.camera=rigid(compose(room,droppedCamera_));}
        if(markerDropped_&&frame_.markerHand<0)
            settle(frame_.marker,markerVelocity_,dt,paperExtent(frame_.marker,studioMarkerHalf));
        // Settle lower sheets first so a print stack has physical thickness.
        // Previously every copy fell onto the same seat plane and overlapped.
        std::vector<StudioPaper*> loose;
        for(auto& paper:frame_.papers)if(paper.hand<0&&!paper.pinned){
            if(paper.id==frame_.outputPaper){
                paper.pose=compose(inverse(room),compose(frame_.camera,studioFeedPose(frame_.filmFeed)));
                paper.velocity={};
            }else loose.push_back(&paper);
        }
        std::stable_sort(loose.begin(),loose.end(),[](const auto* a,const auto* b){return a->pose.position.y<b->pose.position.y;});
        for(size_t i=0;i<loose.size();++i){
            auto& paper=*loose[i];const auto half=paperSupportExtent(paper);
            float support=-std::numeric_limits<float>::infinity();
            const auto next=paper.pose.position+paper.velocity*dt;
            for(size_t j=0;j<i;++j){
                const auto& below=*loose[j];
                if(std::abs(rotate(below.pose.orientation,{0,0,1}).y)<=.98f)continue;
                const auto extent=paperSupportExtent(below);
                const auto delta=next-below.pose.position;
                if(std::abs(delta.x)<half.x+extent.x&&std::abs(delta.z)<half.z+extent.z
                   &&paper.pose.position.y>=below.pose.position.y-extent.y)
                    support=std::max(support,below.pose.position.y+extent.y);
            }
            settle(paper.pose,paper.velocity,dt,half,support);
            const float floor=std::max(cabinNativeSupportHeight(paper.pose.position),support);
            if(paper.pose.position.y-half.y<=floor+.002f&&paper.velocity.y<.15f){
                // A thin sheet cannot remain balanced indefinitely on an edge.
                // Tip toward its nearer face, without imposing a new heading,
                // and keep its lowest corner on the supporting surface.
                const auto normal=rotate(paper.pose.orientation,{0,0,1});
                const float side=normal.y<0?-1.f:1.f;
                const Vec3 axis{-normal.z*side,0,normal.x*side};
                const float length=std::hypot(axis.x,axis.z);
                if(length>.00001f){
                    const float tilt=std::atan2(length,std::abs(normal.y));
                    const float angle=tilt*(tilt<.002f?1.f:1.f-std::exp(-dt/.12f));
                    const float sine=std::sin(angle*.5f)/length;
                    const Quat turn{axis.x*sine,0,axis.z*sine,std::cos(angle*.5f)};
                    paper.pose.orientation=compose(Pose{turn,{}},paper.pose).orientation;
                    const auto extent=paperSupportExtent(paper);
                    paper.pose.position.y=floor+extent.y;
                    settle(paper.pose,paper.velocity,0,extent,support);
                    if(tilt<.002f)++frame_.revision;
                }
            }
        }
    }else {
        for(auto& paper:frame_.papers)if(paper.field&&paper.hand<0)
            paper.fieldPose=compose(frame_.camera,studioFeedPose(frame_.filmFeed));
        cameraDropped_=false;
    }
    return std::make_shared<const CabinStudioFrame>(frame_);
}
}
