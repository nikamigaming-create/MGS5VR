#include "cabin_models.hpp"
#include "mgs5vr/cabin_studio.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <utility>

namespace mgs5vr::cabin_model {
namespace {
// Author in millimetres. The player, the grip sockets and the lens stay in
// their measured coordinate systems. No scaled world matrix is needed.
constexpr float pi=std::numbers::pi_v<float>;
constexpr uint32_t ivory=0xffdfd8c4, bone=0xfff3eedb, graphite=0xff252a2c,
    rubber=0xff171b1e, edge=0xff40494b, iron=0xff60696b, nickel=0xffbec4bb,
    black=0xff090f13, amber=0xfff3ad3d, vermilion=0xffcf4529, mint=0xff7ee2c6;
struct Finish {uint32_t rgb;float gloss;};
constexpr Finish plastic(uint32_t color){return {color,.15f};}
constexpr Finish metal(uint32_t color){return {color,.67f};}
constexpr Finish fabric(uint32_t color){return {color,.034f};}
struct Node {Vec3 p,n;};
using Loop=std::vector<Node>;
Vec3 unit(Vec3 v){return v*(1.f/std::sqrt(dot(v,v)));}
class Tooling {
    Mesh result_;
    Pose basis_{};
    uint16_t add(Node node,Finish material){
        auto& colors=result_.palette;
        const auto found=std::find(colors.begin(),colors.end(),material.rgb);
        const auto index=found-colors.begin();
        if(found==colors.end())colors.push_back(material.rgb);
        if(result_.vertices.size()>=65535)throw std::length_error("Cabin mesh index limit");
        const auto p=(basis_.position+rotate(basis_.orientation,node.p))*.001f;
        const auto n=rotate(basis_.orientation,node.n);
        result_.vertices.push_back({{p.x,p.y,p.z},{n.x,n.y,n.z},
            {static_cast<float>(index)+.5f,material.gloss},{}});
        return static_cast<uint16_t>(result_.vertices.size()-1);
    }
    void tri(uint16_t a,uint16_t b,uint16_t c){result_.indices.insert(result_.indices.end(),{a,b,c});}
    void band(const Loop& a,const Loop& b,Finish material,float tilt=0){
        // Rings go counterclockwise from the right edge, from -Z to +Z.
        const auto first=static_cast<uint16_t>(result_.vertices.size());
        for(size_t i=0;i<a.size();++i){
            const auto n=unit(a[i].n+Vec3{0,0,tilt});
            add({a[i].p,n},material);add({b[i].p,n},material);
        }
        for(size_t i=0;i<a.size();++i){
            const auto u=static_cast<uint16_t>(first+2*i);
            const auto v=static_cast<uint16_t>(first+2*((i+1)%a.size()));
            tri(u,v,u+1);tri(v,v+1,u+1);
        }
    }
    void cap(const Loop& ring,Vec3 center,Finish material,bool front){
        const Vec3 normal{0,0,front?-1.f:1.f};
        const auto mid=add({center,normal},material);
        for(const auto& point:ring)add({point.p,normal},material);
        for(size_t i=0;i<ring.size();++i){
            const auto j=static_cast<uint16_t>(mid+1+i);
            const auto k=static_cast<uint16_t>(mid+1+(i+1)%ring.size());
            if(front)tri(mid,k,j);else tri(mid,j,k);
        }
    }
public:
    void basis(Pose value){basis_=value;}
    // A row of short raised threads on the outward face of a webbing band.
    void stitch(float left,float right,float y,float z,float side,Finish material){
        const Vec3 n{0,0,side};
        for(float x=left+2;x<right-2;x+=5.f){
            const auto i=add({{x-1.6f,y-.42f,z},n},material);
            add({{x+1.6f,y-.42f,z},n},material);
            add({{x-1.6f,y+.42f,z},n},material);
            add({{x+1.6f,y+.42f,z},n},material);
            if(side>0){tri(i,i+1,i+2);tri(i+2,i+1,i+3);}
            else{tri(i,i+2,i+1);tri(i+2,i+3,i+1);}
        }
    }
    // A hollow loft. Progress along local Z, then roll the rim into the
    // inside surface. The muzzle end stays open for drainage.
    void holsterWell(bool lightChannel){
        const auto section=[lightChannel](float z,float width,float back,float front,float radius,bool inside=false){
            // FL01 runs below the trigger guard, right through the open
            // muzzle end. Widen only the front corners. The mounting plate,
            // rear tension rails and receiver alignment stay put.
            if(lightChannel)front+=front<50?56.f:38.f;
            Loop loop;
            for(int corner=0;corner<4;++corner){
                const float x=(corner==0||corner==3?1.f:-1.f)*(width-radius+(lightChannel&&corner<2?6.f:0.f));
                const float y=corner<2?front-radius:-back+radius;
                for(int i=0;i<=6;++i){
                    const float theta=(corner+i/6.f)*pi*.5f;
                    const Vec3 n{std::cos(theta),std::sin(theta),0};
                    loop.push_back({Vec3{x,y,z}+n*radius,inside?n*-1.f:n});
                }
            }
            return loop;
        };
        const auto rim=[&](Loop outer,const Loop& inner,bool top){
            for(auto& v:outer)v.n={0,0,top?1.f:-1.f};
            if(top)band(outer,inner,plastic(edge));
            else{
                auto ring=inner;
                for(auto& v:ring)v.n={0,0,-1};
                band(ring,outer,plastic(edge));
            }
        };
        const auto a=section(-109,24,36,41,10),b=section(-104,26,38,43,12);
        const auto c=section(-38,26,38,64,12),d=section(7,26,38,64,12);
        const auto e=section(13,28,40,66,14),f=section(18,28,40,66,14);
        const auto g=section(20,26,38,64,12);
        const auto throat=section(20,24,36,62,10,true),liner=section(15,21,33,59,7,true);
        const auto inside=section(-38,21,33,59,7,true),exit=section(-109,21,33,38,7,true);
        constexpr auto olive=plastic(0xff3f493f);
        band(a,b,plastic(edge),-.4f);band(b,c,olive);band(c,d,olive);
        band(d,e,plastic(graphite),-.3f);band(e,f,plastic(rubber));band(f,g,plastic(edge),1.f);
        rim(g,throat,true);
        band(throat,liner,plastic(iron),.6f);band(liner,inside,plastic(rubber));band(inside,exit,plastic(rubber));
        rim(a,exit,false);
    }
    // Rounded rectangle with a genuinely inset edge, flat ends and smooth
    // tangent arcs. Radius and edge roll are independent of panel thickness.
    void shell(Vec3 center,Vec3 half,float radius,float roll,Finish material,int steps=4){
        radius=std::min({radius,half.x*.99f,half.y*.99f});
        roll=std::min({roll,half.z*.9f,radius*.9f});
        const auto ring=[&](float z,float inset){
            Loop loop;
            for(int corner=0;corner<4;++corner){
                const float x=(corner==0||corner==3?1.f:-1.f)*(half.x-radius);
                const float y=(corner<2?1.f:-1.f)*(half.y-radius);
                for(int i=0;i<=steps;++i){
                    const float angle=(static_cast<float>(corner)+float(i)/float(steps))*pi*.5f;
                    const Vec3 n{std::cos(angle),std::sin(angle),0};
                    loop.push_back({center+Vec3{x,y,z}+n*(radius-inset),n});
                }
            }
            return loop;
        };
        const auto a=ring(-half.z,roll),b=ring(-half.z+roll,0);
        const auto c=ring(half.z-roll,0),d=ring(half.z,roll);
        cap(a,center-Vec3{0,0,half.z},material,true);
        band(a,b,material,-1);band(b,c,material);band(c,d,material,1);
        cap(d,center+Vec3{0,0,half.z},material,false);
    }
    void barrel(float x,float y,float z0,float z1,float r0,float r1,Finish material,int segments=32){
        Loop a,b;
        for(int i=0;i<segments;++i){
            const float theta=2*pi*float(i)/float(segments);
            const Vec3 n{std::cos(theta),std::sin(theta),0};
            a.push_back({Vec3{x,y,z0}+n*r0,n});b.push_back({Vec3{x,y,z1}+n*r1,n});
        }
        cap(a,{x,y,z0},material,true);
        band(a,b,material,(r0-r1)/(z1-z0));
        cap(b,{x,y,z1},material,false);
    }
    void bolt(float x,float y,float z,bool front){
        const float sign=front?-1.f:1.f;
        barrel(x,y,z-.45f,z+.45f,1.75f,1.75f,metal(iron),12);
        shell({x,y,z+sign*.46f},{1.1f,.28f,.06f},.19f,.03f,plastic(black),1);
    }
    Mesh finish(){
        for(auto& v:result_.vertices)v.uv[0]/=static_cast<float>(result_.palette.size());
        return std::move(result_);
    }
};
}

Mesh instantCamera(){
    Tooling t;
    // Ivory top, a dark film pack with a projecting nose and a recessed
    // chrome seam. The slot and lens line up with the capture and feed poses.
    t.shell({-2,6,0},{63,42,33},10,3,plastic(ivory),7);
    t.shell({-1,-32,0},{64,3,34},3,1,metal(iron));
    t.shell({0,-52,-11},{66,19,49},7,3.5f,plastic(graphite),6);
    t.shell({0,-54,-12},{64,12,49},5,1.8f,plastic(rubber));
    t.shell({0,-50,-60},{50,6.5f,2},3,1,metal(iron));
    t.shell({0,-50,-62},{46,3.5f,.65f},2,.4f,plastic(black));
    t.shell({0,-45.5f,-62.1f},{41,.45f,.3f},.3f,.14f,metal(nickel),2);
    t.shell({0,-70,-8},{58,2,37},1.7f,.9f,plastic(rubber));
    for(float s:{-1.f,1.f}){
        t.shell({s*52,-73,-8},{5,2,29},1.6f,1,plastic(black));
        t.bolt(s*56,-51,-60.9f,true);
    }
    // The bionic hand needs the same knuckle clearance as the right.
    for(float s:{-1.f,1.f}){
        const auto key=studioShutterCenter(s>0?1:0)*1000.f;
        const float center=s*74.f,wide=18.5f;
        t.shell({center,-2,3},{wide,42,34},12,4,plastic(rubber),6);
        t.shell({center,-4,4},{wide-1,36,34},10,3,plastic(graphite),5);
        t.shell({center,39,14},{13,3,19},2.8f,1.4f,plastic(edge),4);
        for(int i=-4;i<=4;++i){
            const float y=float(i)*6.6f-5;
            t.shell({center,y,38},{wide-3,1,.65f},.84f,.5f,plastic(edge),2);
            t.shell({center,y,-30},{wide-3,1,.65f},.84f,.5f,plastic(edge),2);
        }
        for(int i=0;i<6;++i)
            t.shell({s*92.3f,-26+float(i)*9,3},{1.1f,1.8f,22},1,.5f,plastic(edge),2);
        t.barrel(key.x,key.y,-37,-29,10,11,metal(iron));
        t.barrel(key.x,key.y,-38,-36.7f,9,9,plastic(black));
        t.bolt(center,-36,37.2f,false);
    }
    // The exposed lens has concentric stepped rings, fluting, an iris
    // and a curved coated surface. Its optical centre is the actual camera.
    const auto lens=studioCameraLens.position*1000.f;
    const auto ring=[&](float front,float back,float r,float rear,Finish finish){
        t.barrel(lens.x,lens.y,front,back,r,rear,finish,56);
    };
    t.shell({-1,6,-33},{51,34,3},7,1.5f,plastic(edge),6);
    t.shell({-1,6,-36},{49.5f,32.5f,1.2f},6,1,plastic(graphite),6);
    ring(-40,-35,29,30,plastic(black));ring(-42,-39.8f,28,29,metal(nickel));
    ring(-54,-41.7f,26,27,plastic(rubber));ring(-56,-53.8f,25,26,metal(iron));
    for(int i=0;i<44;++i){
        const float angle=float(i)*2*pi/44;
        t.barrel(lens.x+26.3f*std::cos(angle),lens.y+26.3f*std::sin(angle),
            -53.1f,-43,1.05f,1.2f,plastic(edge),8);
    }
    ring(-57,-55.8f,24.8f,24.8f,metal(amber));ring(-65,-56.9f,24,24.8f,plastic(graphite));
    ring(-67,-64.8f,22.5f,24,metal(iron));ring(-67.5f,-66.8f,21.6f,21.6f,plastic(black));
    ring(-68,-67.4f,17,18,metal(0xff264d59));ring(-69,-67.9f,14,17,metal(0xff142f3e));
    ring(-70,-68.9f,10.5f,14,metal(0xff0e1c29));ring(lens.z,-69.9f,7,10.5f,metal(0xff060e19));
    t.barrel(lens.x-6,lens.y+6,-70.35f,-69.85f,1.9f,2.1f,metal(0xff97bcbe),18);
    t.barrel(lens.x-3,lens.y+8,-70.35f,-69.85f,.75f,.9f,metal(mint),12);
    // Flash reflector, meter, tally lens and a four-colour registration mark.
    t.shell({29,23,-38},{17,11,2},3,1,metal(iron));
    t.shell({29,23,-40},{15.3f,9.4f,.8f},2,.6f,plastic(bone));
    for(int i=-6;i<=6;++i)t.shell({29+float(i)*2.2f,23,-40.8f},{.37f,8.2f,.35f},.3f,.2f,metal(nickel),1);
    t.barrel(21,1,-41,-36,7,8,metal(iron));t.barrel(21,1,-42,-40.8f,5,5,metal(black));
    t.barrel(39,2,-40,-36,3,4,plastic(vermilion));
    int stripe=0;
    for(auto color:{vermilion,amber,0xff78aa94u,0xff427487u}){
        t.shell({15.5f+float(stripe++)*8,-17,-37.35f},{4,2.4f,.26f},.24f,.12f,plastic(color),1);
    }
    // Rear bezel. Nothing projects through the two display planes.
    t.shell({0,13,33},{54,34,2.6f},5,1.4f,plastic(rubber));
    t.shell(studioFinderCenter*1000.f-Vec3{0,0,.9f},{30.4f,30.4f,.7f},2,.4f,metal(iron));
    t.shell(studioStatusCenter*1000.f-Vec3{0,0,.9f},{21.2f,27.6f,.7f},2,.4f,plastic(edge));
    t.shell({0,-44,35},{56,28,3},4,1.5f,plastic(black));
    for(float x:{-53.f,53.f})t.bolt(x,-15,35.4f,false);
    return t.finish();
}

Mesh shutter(){
    Tooling t;
    t.barrel(0,0,-2,4,7,8,plastic(vermilion));
    t.barrel(0,0,-2.45f,-1.8f,5.8f,7,plastic(0xffec6139));
    return t.finish();
}

Mesh marker(){
    Tooling t;
    t.barrel(0,0,-80,-72,1.05f,2.35f,plastic(black));
    t.barrel(0,0,-72.2f,-62,2.6f,6.1f,plastic(graphite));
    t.barrel(0,0,-62.2f,-30,6.1f,6.1f,plastic(rubber));
    for(int i=0;i<7;++i){
        const float z=-60+float(i)*4;
        t.barrel(0,0,z,z+1.1f,6.45f,6.45f,plastic(edge),24);
    }
    t.barrel(0,0,-30.2f,20,6.2f,6.2f,plastic(ivory));
    for(float z:{-29.f,13.f})t.barrel(0,0,z,z+4,6.32f,6.32f,plastic(vermilion));
    t.barrel(0,0,19,40,7.2f,7.2f,plastic(graphite));
    t.barrel(0,0,39.8f,42,7.2f,5.8f,plastic(iron));
    t.shell({0,6.9f,20},{1.7f,.8f,17},.65f,.3f,metal(nickel));
    return t.finish();
}
Mesh markerBands(){
    Tooling t;
    for(float z:{-29.f,13.f})t.barrel(0,0,z,z+4,6.57f,6.57f,plastic(amber));
    return t.finish();
}
Mesh tapeCorners(){
    Tooling t;
    for(float z:{-5.94f,5.94f})for(float x:{-1.f,1.f})for(float y:{-1.f,1.f}){
        t.shell({x*40,y*29,z},{8,1,.29f},.8f,.16f,plastic(amber),2);
        t.shell({x*47,y*24,z},{1,5,.29f},.8f,.16f,plastic(amber),2);
    }
    return t.finish();
}
Mesh notepad(){
    Tooling t;
    t.basis({{-.70710678f,0,0,.70710678f},{}});
    t.shell({0,0,-3.7f},{38,38,.62f},1.4f,.2f,plastic(0xff976d46));
    for(int i=0;i<7;++i)t.shell({0,0,-2.7f+.82f*float(i)},{38,38,.4f},.98f,.09f,
        plastic(i%2?0xffe5c458:0xfff3df7b));
    t.shell({0,0,3.05f},{38,38,.26f},.9f,.1f,plastic(0xffffeb87));
    t.shell({0,32,3.34f},{37.8f,5.9f,.055f},.48f,.04f,plastic(0xffffdf69));
    return t.finish();
}
Mesh keycap(){
    Tooling t;
    t.shell({0,0,-1.8f},{25.9f,8.7f,2.5f},2.3f,.75f,plastic(edge));
    return t.finish();
}
Mesh keyboard(){
    Tooling t;
    t.shell({0,-14,-9},{254,127,5},12,2,plastic(graphite));
    t.shell({0,78,-4},{246,29,2},6,1,metal(iron));
    t.shell({0,-45,-4},{250,92,1},8,.7f,metal(iron));
    t.shell({0,-45,-2.6f},{248,90,.8f},7,.4f,plastic(black));
    for(size_t i=0;i<44;++i){
        const auto key=studioKeyPose({},i).position*1000.f;
        t.shell(key-Vec3{0,0,1.6f},{22,22,.6f},2.8f,.4f,plastic(edge),3);
    }
    return t.finish();
}
Mesh corners(Vec3 half,uint32_t color,float z){
    Tooling t;
    const float x=half.x*1000,y=half.y*1000;
    for(float a:{1.f,-1.f})for(float b:{1.f,-1.f}){
        t.shell({a*(x-5),b*y,z*1000},{6,1.05f,.42f},.84f,.24f,plastic(color),2);
        t.shell({a*x,b*(y-5),z*1000},{1.05f,5,.42f},.84f,.24f,plastic(color),2);
    }
    return t.finish();
}
Mesh carrierGuides(uint32_t color){
    Tooling t;
    // Two narrow rails inside the existing animated carrier. Leave the
    // cassette window, spindle holes and the native cover art unobstructed.
    for(float s:{-1.f,1.f}){
        t.shell({s*52,0,0},{1.6f,29,4},1.4f,.6f,metal(iron));
        t.shell({s*52,0,-4.2f},{1.4f,24,.5f},1.1f,.35f,plastic(color));
        t.shell({s*52,0,4.2f},{1.4f,24,.5f},1.1f,.35f,plastic(color));
    }
    return t.finish();
}
Mesh deckKey(){
    Tooling t;
    t.shell({0,0,-1.6f},{16.6f,6,2.4f},1.7f,.6f,plastic(graphite));
    return t.finish();
}
PouchShape fitDock(const AmmoProfile& profile,float minZ,float maxZ){
    auto shape=profile.pouch;
    // The spare faces the player, reversing Z about the profiled grip.
    // Curved magazines can have very different front and rear clearances.
    // Long projectiles remain on an open saddle instead of a huge box.
    if(!std::isfinite(minZ)||!std::isfinite(maxZ)||maxZ<=minZ)return shape;
    const float low=std::min(-.025f,profile.grip.z-maxZ-.009f);
    const float high=std::max(.025f,profile.grip.z-minZ+.009f);
    if(high-low>.183f)return shape;
    shape.depth=(high-low)*.5f;
    shape.centerZ=(high+low)*.5f;
    shape.enclosed=true;
    return shape;
}
Mesh reloadDock(PouchShape shape,bool dry){
    Tooling t;
    const float left=shape.left*1000.f,right=shape.right*1000.f;
    const float depth=shape.depth*1000.f,base=-shape.bottom*1000.f;
    const float width=(left+right)*.5f,midpoint=(right-left)*.5f;
    const float center=shape.centerZ*1000.f;
    constexpr auto canvas=fabric(0xff565d40),web=fabric(0xff7b7955),seam=fabric(0xffb7a983);
    constexpr auto trim=fabric(0xff363d2b),grip=plastic(0xffffc137);
    const float top=std::min(-6.f,std::max(-13.f,base+20.f));
    const float height=(top-base)*.5f,centerY=base+height;
    t.shell({midpoint,base-4,center},{width+4,5,depth+3},4,2,trim);
    t.shell({midpoint,base+1,center},{width-4,2,depth-5},1.7f,1,plastic(rubber));
    if(shape.enclosed)for(float sign:{-1.f,1.f}){
        const float z=center+sign*depth;
        t.shell({midpoint,centerY,z},{width+2,height+2,3.3f},5,1.65f,canvas);
        t.shell({midpoint,top,z},{width+4,3.5f,4.6f},2.9f,1.4f,trim);
        t.shell({midpoint,base+6,z+sign*3.5f},{width+3,6,1.6f},2,1,web);
        for(float y:{base+2.5f,base+9.5f})t.stitch(-left+4,right-4,y,z+sign*5.22f,sign,seam);
        t.stitch(-left+4,right-4,top,z+sign*4.74f,sign,web);
        // Two short keepers break up the band. Both stay outside the feed.
        for(float x:{-left+12,right-12}){
            t.shell({x,centerY,z+sign*5.4f},{5,height+1,1.45f},1.8f,1,trim,2);
            t.barrel(x,base+6,z+sign*7.f-1,z+sign*7.f+1,2.6f,2.6f,metal(iron),12);
        }
    }
    for(float x:{-left,right}){
        const float sign=x>0?1.f:-1.f;
        t.shell({x,centerY,center},{4,height+3,depth},3,1.5f,canvas);
        // A dry weapon exposes two striped lips. Keep the movable tab
        // yellow and the inner clearance identical in both states.
        t.shell({x,top,center},{5,3.5f,depth+1},3,1.5f,dry?plastic(vermilion):trim);
        if(dry)for(float z:{-depth*.35f,depth*.35f})
            t.shell({x,top+3.6f,center+z},{3.7f,.45f,2.3f},.4f,.2f,plastic(ivory),2);
        t.shell({x+sign*3.f,base+7,center},{2,6,depth+1},1.5f,.8f,web);
        for(float z:{center-depth,center+depth}){
            t.barrel(x,base+6,z-1,z+1,2.4f,2.4f,metal(nickel),12);
        }
    }
    // Yellow grip stays at a known distance from the magazine even for
    // short flush-fitting magazines. A black return slot is visible inside.
    const float tab=-left-34.f;
    t.shell({-left-5,-31,0},{6,20,18},4,1.8f,trim);
    t.shell({tab,-41,5},{25,15,12},8,3,plastic(rubber),6);
    t.shell({tab,-40,5},{22,15,10},7,2,grip,6);
    for(float z:{-8.f,18.f}){
        t.shell({tab,-41,z},{22,13,1.4f},6,.9f,grip);
        t.shell({tab,-41,z+(z>0?1.7f:-1.7f)},{13,4.5f,.8f},3,.45f,plastic(rubber));
    }
    for(int i=-3;i<=3;++i)
        t.shell({tab+i*5.f,-24.8f,5},{1.25f,.65f,8},.6f,.3f,plastic(0xffba771f),2);
    return t.finish();
}
Mesh pistolHolster(float width,float depth,bool lightChannel){
    Tooling t;
    // Native fitted thigh axes are +X outward, +Y up and -Z forward.
    // The shell opens vertically. Its outside hardware never spans the well.
    t.basis({{-.70710678f,0,0,.70710678f},{}});
    t.holsterWell(lightChannel);
    // Skin-side mounting plate, two webbing keepers, and a short rigid
    // drop link to the belt. Use local Z along the outside of the thigh.
    t.basis({{0,.70710678f,0,.70710678f},{}});
    t.shell({-4,-30,-30},{51,79,4},11,2,plastic(graphite));
    t.shell({-13,57,-34},{20,51,3},6,1.5f,plastic(0xff4c5143));
    for(float y:{-66.f,-23.f}){
        t.shell({-15,y,-36},{57,13,3},4,1.5f,plastic(0xff505442));
        for(float x:{-61.f,31.f}){
            t.shell({x,y,-32},{6,16,3},3,1,metal(edge));
            t.shell({x,y,-29},{2.6f,10,1},1,.5f,plastic(rubber));
        }
    }
    for(float x:{-24.f,-2.f}){
        t.barrel(x,93,-32,-29,4,4,metal(iron),16);
        t.bolt(x,93,-28.5f,false);
    }
    if(lightChannel){
        // Two reinforcement ribs over the light-bearing section.
        for(float x:{62.f,80.f}){
            t.shell({x,-45,30.2f},{5,48,2.1f},4,1.4f,plastic(0xff394339));
            t.shell({x,-45,32.1f},{2,37,.8f},1.5f,.7f,plastic(graphite));
        }
    }
    // Tension rails and a recessed fastener strip on the visible face.
    t.shell({-12,-42,26},{9,54,2.3f},5,1,plastic(0xff535e4e));
    t.shell({24,-20,26},{19,26,2.6f},7,1.5f,plastic(0xff333a34));
    for(float y:{-35.f,-7.f}){
        t.barrel(31,y,27,30,5.4f,5,metal(graphite),20);
        t.barrel(31,y,30,30.8f,3.6f,3.2f,metal(iron),16);
        t.bolt(31,y,31,false);
    }
    for(int i=0;i<5;++i)t.shell({11,-9-i*5.f,28.7f},{4,1,.7f},.7f,.3f,plastic(edge),2);
    auto shell=t.finish();
    // Scale the shell about the mounting plate. The inside face stays on
    // the same thigh and neither the weapon nor the leg is scaled.
    for(auto& v:shell.vertices){
        v.position[0]=(v.position[0]+.034f)*width-.034f;
        v.position[2]*=depth;
        const auto n=unit({v.normal[0]/width,v.normal[1],v.normal[2]/depth});
        v.normal[0]=n.x;v.normal[1]=n.y;v.normal[2]=n.z;
    }
    return shell;
}
}
