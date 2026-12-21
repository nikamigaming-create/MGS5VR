#include "mgs5vr/manual_reload.hpp"
#include "../src/retail_model.hpp"
#include "../src/cabin_models.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <cstring>
#include <fstream>
#include <set>
#include <vector>

using namespace mgs5vr;
namespace {
using Phase=ReloadPhase;
int checks{},cases{};
float maxDeviation{};
std::string_view runningGun,runningAmmo;
void test(bool accepted,const char* problem){
    ++checks;
    if(!accepted){
        std::cerr<<"Manual reload failure, "<<runningGun<<" / "<<runningAmmo<<", "<<problem<<" at "<<checks<<"\n";
        std::exit(1);
    }
}
float len(Vec3 v){return std::sqrt(dot(v,v));}
Pose shift(Pose p,Vec3 v){p.position=p.position+v;return p;}
Pose turn(Vec3 axis,float angle){
    const auto v=axis*std::sin(angle*.5f);
    return {{v.x,v.y,v.z,std::cos(angle*.5f)},{}};
}
void joined(Pose actual,Pose target){
    const float error=len(actual.position-target.position);
    maxDeviation=std::max(error,maxDeviation);
    test(error<.001f&&std::abs(relativePose(actual,target).orientation.w)>.99999f,"visible attachment drift");
}
struct Scenario {
    ManualReload gesture;
    ReloadIdentity id;
    Pose origin,weapon,socket,palm;
    ReloadRig rig;
    uint64_t now=1500;
    int rounds,mode;
    int submissions{};
    bool previous{},dry{};
    void fit(){
        const auto next=fitReload(id,origin,weapon,socket,palm,gesture.state());
        test(bool(next),"profile and socket accepted");
        rig=*next;
    }
    ReloadResult step(Pose hand,bool grip,bool firing=false){
        now+=16;
        palm=hand;
        fit();
        const auto r=gesture.update({&rig,palm,now,now-6,rounds,mode,grip,firing,dry});
        if(dry&&!r.chambered){
            test(r.blockFire&&!r.submit,"dry reload cannot fire or request an early top-off");
            if(r.state.ownsGrip||r.state.withdrawn)test(r.usesHand(),"physical magazine keeps the offhand");
        }
        if(r.chambered)dry=false;
        if(r.state.ownsGrip){
            const auto curls=reloadFingerCurls(r.state);
            for(float v:curls)test(v>=0&&v<=1,"individual finger travel");
            if(r.state.phase==Phase::moving)test(curls[0]>curls[4]&&curls[1]>curls[3],"pinch tab with free little finger");
            if(r.state.phase==Phase::pulling&&rig.type==ReloadAction::handle)
                test(curls[1]>curls[4]&&curls[2]>curls[3],"hook on charging handle");
        }
        if(!previous&&r.submit)++submissions;
        previous=r.submit;
        fit();
        return r;
    }
    void expect(Phase phase){
        if(gesture.state().phase!=phase)
            std::cerr<<"expected "<<reloadPhaseName(phase)<<" observed "<<reloadPhaseName(gesture.state().phase)<<" ";
        test(gesture.state().phase==phase,"wrong phase");
    }
    void moveTab(){
        const auto hand=rig.tab;
        const auto end=shift(hand,rotate(origin.orientation,{-.092f,-.035f,.101f}));
        step(hand,false);
        test(step(hand,true).state.ownsGrip,"grab tab");
        expect(Phase::moving);
        step(end,true);joined(rig.tab,end);
        test(step(end,false).park,"release parks new offset");
        expect(Phase::idle);
        joined(rig.tab,end);
    }
    void extract(){
        if(!rig.mustExtract)return;
        const auto hand=rig.well;
        step(hand,false);step(hand,true);expect(Phase::extracting);
        const auto end=shift(hand,rig.feedAxis*(-rig.seatingDepth));
        step(end,true);expect(Phase::holdingOld);
        test(rig.hideAttached&&rig.loose,"only one extracted magazine");
        joined(*rig.loose,shift(rig.magazine,rig.feedAxis*(-rig.seatingDepth)));
        step(rig.spareGrip,true);
        test(!step(rig.spareGrip,false).submit,"pouch return cannot reload");
        expect(Phase::empty);
    }
    void action(bool opening=false){
        const auto start=rig.action;
        const float sign=opening?1.f:rig.openFirst?-1.f:1.f;
        const auto full=shift(start,rig.pullAxis*(rig.stroke*sign));
        test(len(full.position-rig.stop.position)<.0006f,"marker is at end of the actual opening or closing stroke");
        step(start,false);
        test(canCycleAt(rig,gesture.state(),start),"trigger only available at mechanism");
        step(start,true);expect(Phase::pulling);
        // Move the gun and both hands: a common translation must not cycle.
        const auto delta=rig.pullAxis*.10f;
        weapon=shift(weapon,delta);
        step(shift(start,delta),true);
        test(gesture.state().stroke<.014f,"receiver space, not tracking space");
        weapon=shift(weapon,delta*-1);
        step(shift(start,rig.pullAxis*(rig.stroke*sign*.44f)),true);
        test(!step(start,false).submit,"partial stroke cannot count");
        expect(opening?Phase::idle:Phase::needAction);
        step(start,true);expect(Phase::pulling);
        const auto sideways=shift(start,rotate(weapon.orientation,rig.type==ReloadAction::cylinder?Vec3{0,.15f,0}:Vec3{.15f,0,0}));
        step(sideways,true);
        test(!step(sideways,false).submit,"releasing off axis cannot submit");
        expect(opening?Phase::idle:Phase::needAction);
        step(start,true);
        for(int i=0;i<7;++i)step(sideways,true);
        expect(opening?Phase::idle:Phase::needAction);
        step(start,false);step(start,true);
        step(sideways,true);step(sideways,true);
        test(gesture.state().stroke<.01f,"a lateral glitch is not a pull");
        const auto& receiver=*findReceiver(id.receiver);
        for(float f:{.125f,.25f,.50f,.75f}){
            const auto action=reloadArticulation(receiver,sign<0?1.f-f:f);
            const auto point=compose(compose(weapon,action),Pose{{},receiver.contact});
            step(point,true);expect(Phase::pulling);
            test(std::abs(gesture.state().stroke-f)<.013f,"palm and posed part follow the same curve");
        }
        step(full,true);expect(Phase::returning);
        test(gesture.state().stroke>.98f,"mechanism travelled");
        const bool manual=rig.type==ReloadAction::bolt||rig.type==ReloadAction::pump;
        if(manual){
            test(!step(full,false).submit,"non-spring return cannot be skipped");
            step(start,false);step(start,true);step(full,true);step(start,true);
        }
        const bool automatic=dry&&rounds>0;
        const auto result=step(manual?start:full,false);
        test(result.chambered!=opening,"opening and closing differ");
        test(result.submit==(!opening&&!automatic),"only an unfilled weapon sends a reload input");
        expect(opening?Phase::empty:automatic?Phase::idle:Phase::submitted);
    }
    void insert(){
        const auto start=rig.spareGrip;
        step(start,false);
        test(step(start,true).pulse,"magazine pickup feedback");
        expect(Phase::lifting);
        step(shift(start,rotate(origin.orientation,{0,.12f,0})),true);
        expect(Phase::carrying);
        // Reconstruct the hand pose by binding the actual held model,
        // not a generic point at the wrist or controller origin.
        const auto target=compose(rig.magazine,inverse(gesture.state().palmFromAmmo));
        step(target,true);expect(Phase::carrying);
        const auto mouth=shift(target,rig.feedAxis*(-rig.seatingDepth));
        step(compose(mouth,turn({1,0,0},3.141593f)),true);expect(Phase::carrying);
        const auto side=rotate(weapon.orientation,{1,0,0});
        step(shift(mouth,side*.16f),true);expect(Phase::carrying);
        step(mouth,true);expect(Phase::guided);
        joined(*rig.loose,shift(rig.magazine,rig.feedAxis*(-rig.seatingDepth)));
        step(shift(mouth,side*.12f),true);expect(Phase::carrying);
        step(mouth,true);expect(Phase::guided);
        const auto near=shift(target,rig.feedAxis*(-rig.seatingDepth*.45f)+side*.013f);
        step(near,true);expect(Phase::guided);
        joined(*rig.loose,shift(rig.magazine,rig.feedAxis*(-rig.seatingDepth*.45f)));
        test(step(target,true).pulse,"seat click");expect(Phase::seated);
        test(!rig.loose&&!rig.hideAttached,"single native magazine after seating");
        test(!step(target,true,true).submit,"fire cannot commit a reload");
        test(!step(target,false,true).submit,"trigger must release before commit");
        const bool automatic=dry&&rounds>0;
        const bool cycle=rig.openFirst||(rig.type!=ReloadAction::tube&&(dry||!rounds||mode==2));
        test(step(target,false).submit!=cycle,"tactical versus empty");
        expect(cycle?Phase::needAction:Phase::submitted);
        if(cycle)action();
        for(int i=0;i<62;++i)step(target,false);
        test(submissions==(automatic?0:1),"exactly one reload, including a native automatic refill");
        expect(Phase::idle);
    }
    void followThrough(){
        rig.gunInWrist=shift(turn({1,0,0},.24f),{.03f,.05f,-.04f});
        rig.barrelInGrip={0,0,-1};
        ReloadHandoff transfer;
        test(!transfer.update(&rig,false,true,now),"ordinary reload and equip stay native");
        const auto anchor=transfer.update(&rig,true,false,now);
        test(bool(anchor)==rig.mustExtract,"only a committed detachable magazine can stay seated");
        if(!anchor)return;
        auto next=rig;
        ++next.id.ammoModel;
        test(!holdSeatedMagazine(next,*anchor),"replacement magazine takes ownership");
        auto mismatch=transfer;
        test(!mismatch.update(&next,false,true,now+10),"model switch retires submitted grip");
        auto lost=transfer;
        test(!lost.update(nullptr,false,true,now+10)&&!lost.update(&rig,false,true,now+20),"lost tracking");
        auto late=transfer;
        test(!late.update(&rig,false,true,now+151),"stale pose");
        late=transfer;
        for(int dt=50;dt<=350;dt+=50)test(bool(late.update(&rig,dt<125,false,now+dt)),"pending reload");
        test(!late.update(&rig,false,true,now+351),"late switch cannot reuse a rejected pulse");
        const auto initial=compose(weapon,inverse(rig.gunInWrist));
        for(int i=1;i<=26;++i){
            const auto active=transfer.update(&rig,false,true,now+80*i);
            test(active.has_value(),"native settling");
            const auto wrist=compose(initial,shift(turn({0,1,0},i*.023f),{i*.005f,.015f,-i*.003f}));
            const auto gun=compose(wrist,active->gunInWrist);
            auto display=fitReload(id,origin,gun,socket,palm,{});
            test(display&&holdSeatedMagazine(*display,*active)&&display->loose&&display->hideAttached
                 &&display->spareVisible,"single magazine at live receiver, spare in pouch");
            joined(*display->loose,compose(gun,socket));
            const auto blocked=gesture.update({&*display,display->well,now+80*i,now+80*i-1,rounds,mode,true,false});
            test(!blocked.submit&&!blocked.state.ownsGrip&&!canCycleAt(*display,blocked.state,display->action),
                 "no new input from visual handoff");
        }
        auto stuck=transfer;
        for(int dt=2180;dt<4000;dt+=100)stuck.update(&rig,false,true,now+dt);
        test(!stuck.update(&rig,false,true,now+4001),"stuck native animation expires");
        test(!transfer.update(&rig,false,false,now+2110)&&!transfer.update(&rig,false,true,now+2140),
             "first end retires grip and keeps subsequent native cycle");
    }
};
const ReceiverProfile& receiverFor(std::string_view name){
    for(const auto& r:reloadReceivers())if(r.name==name)return r;
    test(false,"missing receiver");std::abort();
}
const AmmoProfile& ammoFor(std::string_view name){
    for(const auto& a:reloadAmmunition())if(a.path.ends_with(std::string(name)+".fmdl"))return a;
    test(false,"missing ammo");std::abort();
}
struct Combination {std::string_view gun;Vec3 socket;std::vector<std::string_view> magazines;};
const Combination combinations[]{
#include "reload_combinations.inc"
};
Scenario create(std::string_view gun,std::string_view mag,float yaw,int rounds,int mode){
    runningGun=gun;runningAmmo=mag;
    const auto& r=receiverFor(gun);
    const auto& a=ammoFor(mag);
    Scenario s{};
    s.id={0x16d21u,r.code,a.code,27,41};
    s.origin=shift(turn({0,1,0},yaw),{1920.71f,155.82f,-1881.37f});
    s.weapon=compose(s.origin,compose(Pose{{0,1,0,0},{.127f,-.26f,-.35f}},
        compose(turn({1,0,0},.27f),turn({0,0,1},yaw*.20f))));
    const auto fit=std::find_if(std::begin(combinations),std::end(combinations),
        [&](const Combination& c){return c.gun==gun;});
    test(fit!=std::end(combinations),"receiver socket missing");
    s.socket.position=fit->socket;
    if(standaloneLauncher(r.code)){
        const auto feed=std::find_if(launcherFeeds().begin(),launcherFeeds().end(),
            [&](const LauncherFeed& f){return f.receiver==r.code&&f.ammo==a.code;});
        test(feed!=launcherFeeds().end(),"launcher barrel binding");
        s.id.ammoModel=0;s.id.barrelModel=51;s.id.barrel=feed->barrel;
        test(s.id.hasFeed(),"launcher requires its child");
    }
    s.rounds=rounds;s.mode=mode;
    s.step(s.origin,false);
    return s;
}
void checkJoints(const ReceiverProfile& gun,const char* directory,std::string_view model={}){
    const auto root=shift(compose(turn({0,1,0},2.25f),turn({1,0,0},-.4f)),{1961,-117,-1877});
    test(gun.joints.empty()==(gun.action==ReloadAction::none||gun.action==ReloadAction::tube),"joint coverage");
    test(gun.joints.size()<=12,"complete motion group fits");
    std::set<uint32_t> named;
    for(const auto& j:gun.joints){
        test(named.insert(j.name).second&&j.name!=0xf08b256eu,"unique moving joint");
        const auto published=compose(root,Pose{{},j.bind});
        test(!posedReloadJoint(gun,j.name,root,published,0.f),"resting action stays native");
        test(!posedReloadJoint(gun,j.name,root,shift(published,{.027f,0,0}),1.f),"reject native motion");
        test(!posedReloadJoint(gun,0xf08b256eu,root,published,1.f),"never move root");
        for(float f:{.20f,.47f,.88f,1.f}){
            const auto next=posedReloadJoint(gun,j.name,root,published,f);
            test(bool(next),"named joint publication");
            joined(*next,compose(compose(root,reloadArticulation(gun,f)),Pose{{},j.bind}));
            if(f==1.f&&len(next->position-published.position)>.005f)
                test(!posedReloadJoint(gun,j.name,root,*next,f),"no accumulated travel");
        }
    }
    if(!directory||(gun.joints.empty()&&model.empty()))return;
    const auto path=std::filesystem::path(directory)/(std::string(model.empty()?gun.name:model)+".fmdl");
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    test(file&&file.tellg()>1024&&file.tellg()<16*1024*1024,"receiver size");
    std::vector<char> bytes(static_cast<size_t>(file.tellg()));
    file.seekg(0);file.read(bytes.data(),static_cast<std::streamsize>(bytes.size()));
    test(file&&std::memcmp(bytes.data(),"FMDL",4)==0,"receiver format");
    const auto at=[&]<class T>(size_t p,T*){
        T value{};
        test(p<=bytes.size()-sizeof(T),"within model");
        std::memcpy(&value,bytes.data()+p,sizeof(T));
        return value;
    };
    const auto word=[&](size_t p){return at(p,static_cast<uint16_t*>(nullptr));};
    const auto dword=[&](size_t p){return at(p,static_cast<uint32_t*>(nullptr));};
    const auto section=[&](uint16_t id){
        for(size_t i=0;i<dword(32);++i){
            const size_t entry=64+8*i;
            if(word(entry)==id)return std::pair<size_t,size_t>{word(entry+2),size_t(dword(40))+dword(entry+4)};
        }
        test(false,"missing section");
        return std::pair<size_t,size_t>{};
    };
    const auto [count,bones]=section(0);
    const auto [n,names]=section(22);
    size_t verified=0;
    for(size_t i=1;i<count;++i){
        const auto entry=bones+48*i;
        const auto key=word(entry);
        test(key<n,"joint name in model");
        const auto hash=dword(names+8*key);
        for(const auto& joint:gun.joints)if(joint.name==hash){
            const auto absolute=at(entry+32,static_cast<Vec3*>(nullptr));
            test(len(absolute-joint.bind)<.0001f,"moving joint at authored location");
            ++verified;
        }
    }
    test(verified==gun.joints.size(),"all moving joints verified in model");
}
void dryCases(){
    auto s=create("sr00_main0_def","am01_main2_def",-.61f,1,1);
    const uint32_t resource=s.id.resource;
    EmptyChamber chamber;
    test(!chamber.observe(s.rig,0,true,1),"already empty on draw");
    test(!chamber.observe(s.rig,1,false,501)&&!chamber.observe(s.rig,0,false,580),"external count change");
    test(!chamber.observe(s.rig,1,true,600)&&!chamber.observe(s.rig,0,false,1100),"stale trigger");
    test(!chamber.observe(s.rig,1,true,1200)&&chamber.observe(s.rig,0,false,1400),"last shot");
    test(!chamber.observe(s.rig,0,false,1420)&&chamber.pending(resource),"one dry edge");
    test(!chamber.pending(resource+1),"dry status is specific to one resource");
    auto replacement=s.rig;
    ++replacement.id.gunModel;
    auto switched=chamber;
    test(!switched.observe(replacement,8,false,1550)&&!switched.pending(resource),"reused resource with replacement model");
    auto cancelled=chamber;
    cancelled.reset();
    test(!cancelled.pending(resource),"shortcut or owner change");
    s.rig.gunInWrist=turn({1,0,0},.24f);
    s.rig.barrelInGrip={0,0,-1};
    ReloadHandoff handoff;
    for(int i=0;i<=26;++i){
        const auto anchor=handoff.update(&s.rig,false,i>=6,1400+i*100,i==0);
        test(anchor&&anchor->autoRefill,"SR00 delayed native reload retained");
        auto active=s.rig;
        test(holdSeatedMagazine(active,*anchor)&&active.autoRefill&&!active.seatedCopy&&active.loose
            &&active.spareVisible&&active.hideAttached,"dry handoff remains interactive");
        joined(*active.loose,active.magazine);
        active=s.rig;
        active.hideAttached=true;
        active.loose=shift(active.magazine,active.feedAxis*-.05f);
        const auto expected=*active.loose;
        test(holdSeatedMagazine(active,*anchor)&&active.loose,"carry during automatic reload");
        joined(*active.loose,expected);
    }
    test(!handoff.update(&s.rig,false,false,4080),"release visual support after native settle");
    test(!chamber.observe(s.rig,8,false,4100)&&chamber.pending(resource),"automatic refill does not unlock firing");
    test(!chamber.observe(s.rig,8,true,18000)&&chamber.pending(resource),"stow and redraw");
    test(!chamber.observe(s.rig,9,false,19000)&&!chamber.pending(resource),"a new conventional reload clears the obligation");
    for(int mode:{1,2})for(int refill:{0,1,2}){
        auto gun=create("sr00_main0_def","am01_main2_def",-.38f,0,mode);
        gun.dry=true;
        if(refill==1)gun.rounds=8;
        const auto blocked=gun.step(gun.rig.well,false,true);
        test(blocked.blockFire&&blocked.state.dry&&!blocked.usesHand(),"withhold shot without dropping support");
        gun.extract();
        if(refill==2)gun.rounds=8;
        gun.insert();
        test(!gun.dry&&!gun.step(gun.palm,false,true).blockFire,"released after chambering");
    }
}
void quickInsertion(const Combination& pair,std::string_view mag){
    auto s=create(pair.gun,mag,1.32f,1,1);
    EmptyChamber dry;
    test(!dry.observe(s.rig,1,true,101)&&dry.observe(s.rig,0,false,149)
        &&!dry.observe(s.rig,6,false,500)&&dry.pending(s.id.resource),"last round followed by native refill");
    s.dry=true;s.rounds=6;
    if(!s.rig.mustExtract){
        s.rig.gunInWrist=turn({1,0,0},.24f);
        s.rig.barrelInGrip={0,0,-1};
        ReloadHandoff bridge;
        const auto anchor=bridge.update(&s.rig,false,false,s.now,true);
        const auto spare=s.rig.loose;
        test(anchor&&holdSeatedMagazine(s.rig,*anchor)&&s.rig.autoRefill&&!s.rig.hideAttached&&spare
            &&s.rig.loose,"preserve one round at the pouch");
        joined(*s.rig.loose,*spare);
        s.fit();
    }
    if(s.rig.openFirst)s.action(true);
    s.extract();
    const auto start=s.rig.spareGrip;
    s.step(start,false);s.step(start,true);
    s.step(shift(start,{0,.12f,0}),true);s.expect(Phase::carrying);
    const auto target=compose(s.rig.magazine,inverse(s.gesture.state().palmFromAmmo));
    const auto mouth=shift(target,s.rig.feedAxis*(-s.rig.seatingDepth));
    const auto outside=shift(mouth,s.rig.feedAxis*-.045f);
    const auto lateral=rotate(s.weapon.orientation,{1,0,0});
    s.step(shift(mouth,lateral*.055f),true);
    s.step(shift(target,lateral*.055f),true);s.expect(Phase::carrying);
    s.step(outside,true);s.expect(Phase::carrying);
    auto stale=s;
    stale.now+=90;stale.step(target,true);stale.expect(Phase::carrying);
    auto missed=s;
    missed.step(shift(target,lateral*.10f),false);
    test(!missed.submissions&&!missed.gesture.state().ownsGrip,"lateral release cancels");
    auto partial=s;
    const auto off=shift(mouth,lateral*.017f);
    partial.step(off,true);partial.expect(Phase::guided);
    joined(*partial.rig.loose,compose(off,partial.gesture.state().palmFromAmmo));
    partial.step(off,false);
    test(!partial.submissions&&!partial.gesture.state().ownsGrip,"release at mouth cancels");
    // The palm opens on the last sample of a fast insertion. A common
    // displacement of the body and gun must not affect the swept test.
    const Vec3 shiftBoth{.039f,-.009f,.018f};
    s.weapon=shift(s.weapon,shiftBoth);
    s.now+=35;
    s.step(shift(target,shiftBoth),false);s.expect(Phase::seated);
    s.step(s.palm,false);
    if(s.rig.type!=ReloadAction::tube){s.expect(Phase::needAction);s.action();}
    s.expect(Phase::idle);
    test(!s.dry&&!s.submissions,"no B pulse after native refill");
}
void negativeCases(){
    auto s=create("hg10_main0_def","hg10_ammo2_def",2.5f,0,1);
    const auto hand=s.rig.well;
    s.step(hand,true);s.expect(Phase::extracting);
    s.id.ammoModel++;
    test(!s.step(hand,true).state.ownsGrip,"reused equipment ID");
    s.expect(Phase::idle);
    s.step(hand,false);s.step(hand,true);s.expect(Phase::extracting);
    s.rounds++;
    s.step(hand,true);s.expect(Phase::idle);
    s.step(hand,false);s.step(hand,true);
    const auto stale=s.gesture.update({&s.rig,hand,s.now+500,s.now,0,1,true});
    test(!stale.blockFire&&!stale.submit&&!stale.state.ownsGrip,"stale skin cancellation");
    s.step(hand,true);s.expect(Phase::idle);
    s.step(hand,false);s.step(hand,true,true);s.expect(Phase::idle);
    s.mode=0;
    s.step(hand,false);s.step(hand,true);s.expect(Phase::idle);
    s.mode=1;s.rounds=-1;
    s.step(hand,false);s.step(hand,true);s.expect(Phase::idle);
    auto id=s.id;id.ammo=0;
    test(!fitReload(id,s.origin,s.weapon,s.socket,hand,s.gesture.state()),"unsupported ammo");
    test(!fitReload(s.id,s.origin,s.weapon,Pose{{},{0,0,10}},hand,s.gesture.state()),"reject wrong socket");
    s=create("ar01_main1_def","am10_main3_def",.5f,8,2);
    s.extract();
    const auto grip=s.rig.spareGrip;
    const auto held=s.rig;
    ReloadPresentation old=s.gesture.state();
    old.phase=Phase::holdingOld;
    old.palmFromAmmo=relativePose(grip,held.spare);
    test(!fitReload(s.id,s.origin,s.weapon,s.socket,grip,old)->spareVisible,"avoid overlapping returned magazines");
    test(fitReload(s.id,s.origin,s.weapon,s.socket,shift(grip,{0,.18f,0}),old)->spareVisible,
        "the floating pouch stays loaded until the player draws the spare");
    // A high, off-centre grab must not teleport or self-lift the magazine.
    const auto high=shift(grip,rotate(s.origin.orientation,{.034f,.049f,.013f}));
    s.step(high,false);s.step(high,true);s.expect(Phase::lifting);
    joined(*s.rig.loose,s.rig.spare);
    for(int i=0;i<8;++i)s.step(high,true);
    s.expect(Phase::lifting);
    const auto raised=shift(high,rotate(s.origin.orientation,{0,.063f,0}));
    s.step(raised,true);s.expect(Phase::carrying);
    const auto center=compose(*s.rig.loose,Pose{{},findAmmo(s.id.ammo)->grip});
    test(len(center.position-raised.position)<.001f,"magazine centred under curled fingers");
    s.step(raised,false);s.expect(Phase::empty);
    s.step(grip,true);s.step(grip,false);s.expect(Phase::empty);
    s.step(grip,true);s.step(shift(grip,{0,.15f,0}),true);
    s.step(grip,false);s.expect(Phase::empty);
    s.insert();
}
}
void simulateReloads(const char* directory){
    std::set<uint64_t> unique;
    size_t meshCount=0,enclosed=0;
    for(const auto& gun:reloadReceivers()){
        runningGun=gun.name;
        if(!standaloneLauncher(gun.code))checkJoints(gun,directory);
        test(unique.insert(gun.code).second,"duplicate receiver code");
        if(gun.action!=ReloadAction::none&&gun.action!=ReloadAction::tube)
            test(gun.stroke>=.03f&&gun.stroke<.2f,"mechanism range");
    }
    for(const auto& feed:launcherFeeds()){
        const auto& gun=*findReceiver(feed.receiver);
        checkJoints(gun,directory,feed.model);
        test(unique.insert(feed.barrel).second,"duplicate launcher barrel");
        const auto socket=launcherSocket(feed,Pose{{},feed.mount});
        test(socket.has_value(),"accept live under-barrel socket");
        test(!launcherSocket(feed,Pose{{},feed.mount+Vec3{.01f,0,0}}),"reject shifted under-barrel socket");
        test(!findLauncherFeed(receiverFor("ar01_main0_def").code,feed.barrel),"never replace a rifle's magazine");
        auto s=create(gun.name,feed.front?"am14_main0_def":"am05_main0_def",.79f,1,1);
        joined(*socket,s.socket);
        s.id.barrel=feed.barrel;s.fit();
        auto changed=s.id;
        changed.barrel=0;
        test(!fitReload(changed,s.origin,s.weapon,s.socket,s.palm,{}),"missing barrel cannot load");
        changed=s.id;changed.ammo=feed.front?ammoFor("am05_main0_def").code:ammoFor("am14_main0_def").code;
        test(!fitReload(changed,s.origin,s.weapon,s.socket,s.palm,{}),"wrong shell cannot load");
        test((dot(s.rig.feedAxis,rotate(s.weapon.orientation,{0,0,1}))<-.99f)==feed.front,"inward feed");
        test(s.rig.openFirst!=feed.front&&!s.rig.mustExtract,"only sliding tube needs opening");
        EmptyChamber dry;
        test(!dry.observe(s.rig,1,true,600)&&dry.observe(s.rig,0,true,640),"last shot");
        ++s.rig.id.barrelModel;
        test(!dry.observe(s.rig,1,false,690)&&!dry.pending(s.id.resource),"new barrel retires old action");
        s.step(s.origin,false);
        if(s.rig.openFirst)s.action(true);
        s.insert();
    }
    for(const auto& m:reloadAmmunition()){
        test(unique.insert(m.code).second,"duplicate mag code");
        test(std::abs(len(m.axis)-1.f)<.002f&&m.seatingDepth>0,"feed dimensions");
        const auto dock=cabin_model::reloadDock(m.pouch);
        const auto dryDock=cabin_model::reloadDock(m.pouch,true);
        test(dryDock.indices.size()>dock.indices.size()&&dryDock.indices.size()%3==0,"raised dry markers");
        for(auto i:dryDock.indices)if(i>=dryDock.vertices.size())test(false,"invalid dry pouch mesh");
        test(dock.vertices.size()>100&&dock.indices.size()%3==0,"pouch geometry");
        for(auto index:dock.indices)if(index>=dock.vertices.size())test(false,"invalid pouch mesh");
        if(directory){
            const auto file=std::filesystem::path(directory)/std::filesystem::path(m.path).filename();
            std::string error;
            const auto mesh=retail::readRetailFmdl(file,error,-1,true);
            if(!mesh)std::cerr<<file<<' '<<error<<"\n";
            test(mesh&&mesh->sha256==m.digest,"expected exact owned mesh");
            test(mesh->indices.size()>=3&&!mesh->vertices.empty(),"renderable magazine");
            const Vec3 half{(mesh->max[0]-mesh->min[0])*.5f,(mesh->max[1]-mesh->min[1])*.5f,
                (mesh->max[2]-mesh->min[2])*.5f};
            test(len(m.halfSize-half)<.0002f,"carrier dimensions from actual part");
            const auto fitted=cabin_model::fitDock(m,mesh->min[2],mesh->max[2]);
            const auto wrap=cabin_model::reloadDock(fitted,true);
            test(!wrap.indices.empty()&&wrap.vertices.size()<16384,"bounded fitted webbing mesh");
            for(auto index:wrap.indices)if(index>=wrap.vertices.size())test(false,"invalid wrap mesh");
            if(fitted.enclosed)++enclosed;
            float nearest=1;
            for(const auto& v:mesh->vertices){
                const auto p=v.position;
                const auto at=Vec3{p[0],p[1],p[2]}-m.grip;
                nearest=std::min(nearest,len(at));
                test(-at.x>-.001f-m.pouch.left+.005f&&-at.x<m.pouch.right-.004f
                    &&at.y>-m.pouch.bottom+.004f,"spare clears both rails and the base");
                test(!fitted.enclosed||std::abs(-at.z-fitted.centerZ)<fitted.depth-.008f,
                    "spare clears the entire fabric rim during vertical extraction");
            }
            if(nearest>.26f)std::cerr<<file<<" nearest vertex "<<nearest<<"\n";
            test(nearest<=.26f,"grab on mesh");
            ++meshCount;
        }
    }
    for(const auto& entry:combinations)for(const auto mag:entry.magazines){
        quickInsertion(entry,mag);
        for(float yaw:{-3.05f,-.5f,.12f,1.5f,3.13f})for(int variant:{0,1,2}){
            auto s=create(entry.gun,mag,yaw,variant?5:0,variant==2?2:1);
            s.moveTab();
            if(s.rig.openFirst)s.action(true);
            s.extract();
            s.insert();
            s.followThrough();
            ++cases;
        }
    }
    dryCases();negativeCases();
    std::cout<<"Manual reload simulation: "<<cases<<" reloads across "<<std::size(combinations)
        <<" feed-compatible receivers, "<<checks<<" checks, peak attachment error "<<maxDeviation*1000.f
        <<" mm, "<<meshCount<<" owned meshes read, "<<enclosed<<" wrapped pouches\n";
}
