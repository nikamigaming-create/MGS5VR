#include "mgs5vr/paused_parts.hpp"
#include <array>
#include <cmath>
#include <stdexcept>

int main(){
    using namespace mgs5vr;
    const auto require=[](bool ok){if(!ok)throw std::runtime_error("paused modular arm contract failed");};
    const std::array<uint32_t,2> names{10,20};
    const std::array<uint32_t,4> part{10,20,30,40};
    const std::array<int32_t,4> parents{-1,0,1,2};
    const std::array<Pose,4> frozen{{{{0,0,0,1},{0,0,0}},{{0,0,0,1},{1,0,0}},
                                    {{0,0,0,1},{1,1,0}},{{0,0,0,1},{1,2,0}}}};
    // A translated forearm and a 90-degree wrist turn carry mechanical
    // descendants rigidly; they must not remain at the old wrist or compound.
    const float s=std::sqrt(.5f);
    const std::array<Pose,2> source{{{{0,0,0,1},{2,0,0}},{{0,0,s,s},{3,0,0}}}};
    std::array<Pose,4> output{};
    require(retargetPausedPart(names,source,part,frozen,parents,output));
    require(std::abs(output[2].position.x-2)<.0001f&&std::abs(output[3].position.x-1)<.0001f);
    require(std::abs(output[3].position.y)<.0001f);
    const auto previous=output;
    for(int i=0;i<1000;++i)require(retargetPausedPart(names,source,part,frozen,parents,output));
    require(output[3].position.x==previous[3].position.x);
    auto invalid=parents;invalid[2]=2;
    require(!retargetPausedPart(names,source,part,frozen,invalid,output));
    invalid=parents;invalid[2]=-1;
    require(!retargetPausedPart(names,source,part,frozen,invalid,output));
    auto duplicate=part;duplicate[2]=20;
    require(!retargetPausedPart(names,source,duplicate,frozen,parents,output));
    const std::array<uint32_t,2> duplicateSource{10,10};
    require(!retargetPausedPart(duplicateSource,source,part,frozen,parents,output));
    const std::array<uint32_t,3> withHiddenMount{10,20,99};
    const Pose collapsed{{0,0,0,0},{}};
    const std::array<Pose,3> withUnusedCollapse{source[0],source[1],collapsed};
    require(retargetPausedPart(withHiddenMount,withUnusedCollapse,part,frozen,parents,output));
    const std::array<Pose,3> withSharedCollapse{source[0],collapsed,source[1]};
    require(!retargetPausedPart(withHiddenMount,withSharedCollapse,part,frozen,parents,output));
    const std::array<uint32_t,2> armNames{0x31e2de16,0x3e2d77e5};
    const std::array<int32_t,2> armParents{-1,0};
    const std::array<uint32_t,1> shellNames{armNames[0]};
    const std::array<int32_t,1> shellParents{-1};
    require(pausedArmPartMatches(0x84a2fb2fc94ab4d1ull,armNames,armParents));
    for(const auto resource:{0x84a051ef13b1e379ull,0x84a05cae227380b1ull}){
        require(pausedArmPartMatches(resource,shellNames,shellParents));
        require(!pausedArmPartMatches(resource^1ull,shellNames,shellParents));
        require(!pausedArmPartMatches(resource,std::array<uint32_t,1>{armNames[1]},shellParents));
        require(!pausedArmPartMatches(resource,shellNames,std::array<int32_t,1>{0}));
        require(!pausedArmPartMatches(resource,std::array<uint32_t,2>{armNames[0],10},armParents));
    }
    const std::array<Pose,1> frozenShell{frozen[0]};std::array<Pose,1> shell{};
    require(retargetPausedPart(armNames,source,shellNames,frozenShell,shellParents,shell));
    require(shell[0].position.x==source[0].position.x&&shell[0].position.y==source[0].position.y
        &&shell[0].orientation.w==source[0].orientation.w);
    for(int i=0;i<1000;++i)require(retargetPausedPart(armNames,source,shellNames,frozenShell,shellParents,shell));
    require(shell[0].position.x==source[0].position.x);
    auto moved=source;
    moved[0]={{0,.17364818f,0,.98480775f},{1.92f,.06f,.05f}};
    require(retargetPausedPart(armNames,moved,shellNames,frozenShell,shellParents,shell));
    require(shell[0].position.x==moved[0].position.x&&shell[0].position.y==moved[0].position.y
        &&shell[0].position.z==moved[0].position.z&&shell[0].orientation.y==moved[0].orientation.y);
}
