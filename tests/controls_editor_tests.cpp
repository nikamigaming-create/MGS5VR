#include "mgs5vr/controls_editor.hpp"
#include "mgs5vr/body_draw.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
using namespace mgs5vr;
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
int main(){try{
    ControlBindings bindings;const std::string original="; personal settings\n[gameplay]\nequip_binoculars=hold(left_grip + y,300) ; keep this comment\n[settings]\nhand_rest_curl_percent=10\n";
    auto changed=replaceControlBinding(original,"gameplay.equip_binoculars","hold(left_grip + y,400)");
    check(changed.find("; keep this comment")!=std::string::npos&&changed.find("hand_rest_curl_percent=10")!=std::string::npos,"Patch damaged other settings/comments");
    ControlBindings parsed;std::istringstream stream(changed);check(parsed.load(stream).empty(),"Valid patch rejected");
    check(parsed.bindingText("gameplay.equip_binoculars")=="hold(y + left_grip,400)","Gesture timing lost");
    const auto temp=std::filesystem::temp_directory_path()/"mgs5vr-controls-editor-test.ini";
    std::filesystem::remove(temp);std::filesystem::remove(temp.wstring()+L".vr-backup");
    {std::ofstream file(temp,std::ios::binary);file<<original;}
    {
        ControlBindings swapped;
        std::istringstream axes("[axes]\nmove=right_stick\nturn=left_stick\n");
        check(swapped.load(axes).empty(),"Cabin axis remap fixture was rejected");
        ControlsEditor cabin;
        const std::array<Pose,2> aim{};
        const std::array<bool,2> trackedHands{true,true};
        for(const auto mode:{ControlsMode::acc,ControlsMode::title,ControlsMode::menus,ControlsMode::field}){
            cabin.open({},mode,swapped,temp,1);
            const auto& rows=cabin.frame().rows;
            const auto countAxis=[&](std::string_view name){
                return std::count_if(rows.begin(),rows.end(),[&](const auto& r){
                    return r.axis&&r.action==name&&r.label==swapped.label(name);
                });
            };
            const auto hasAction=[&](std::string_view name){
                return std::any_of(rows.begin(),rows.end(),[&](const auto& r){return !r.axis&&r.action==name;});
            };
            const int movement=mode==ControlsMode::menus?0:1;
            const bool navigation=mode==ControlsMode::title||mode==ControlsMode::menus;
            const bool field=mode==ControlsMode::field;
            check(countAxis("axes.move")==movement&&countAxis("axes.turn")==movement,
                "The cabin editor lost or duplicated the player's movement controls");
            check(countAxis("axes.menu")==int(navigation)&&countAxis("axes.map")==int(navigation),
                "The cabin editor changed native panel navigation");
            check(hasAction("system.idroid")&&hasAction("menus.confirm")==navigation,
                "The editor lost the cabin panel toggle or native confirm button");
            check(hasAction("turn.left")==field&&hasAction("turn.right")==field,
                "On-foot snap buttons appeared in the cabin or disappeared from the field");
            if(mode!=ControlsMode::acc&&mode!=ControlsMode::title)continue;
            const auto row=std::find_if(rows.begin(),rows.end(),[](const auto& r){return r.action=="axes.move";});
            const size_t index=static_cast<size_t>(row-rows.begin());
            for(size_t page=0;page<index/11;++page)cabin.command(105,swapped);
            cabin.command(static_cast<int>(index%11),swapped);
            check(cabin.frame().binding=="right_stick","Cabin movement did not show its effective axis");
            PhysicalControls stick{};stick.rightStick[1]=1;
            cabin.update(stick,aim,trackedHands,mode,swapped,1,1);
            check(cabin.frame().matched,"The remapped cabin stick did not light up its binding");
            cabin.command(106,swapped);
            cabin.update({},aim,trackedHands,mode,swapped,2,1);
            check(cabin.frame().status.find("stick")!=std::string::npos,"Axis recording asked for a button");
            stick={};stick.leftStick[0]=1;
            cabin.update(stick,aim,trackedHands,mode,swapped,3,1);
            check(!cabin.frame().matched,"Unassigned stick matched cabin movement");
            cabin.update({},aim,trackedHands,mode,swapped,4,1);
            check(cabin.frame().validProposal&&cabin.frame().proposed=="left_stick",
                "Cabin movement could not record an axis replacement");
            cabin.command(112,swapped);
            check(cabin.frame().binding=="right_stick","Cancel changed the player's cabin axis");
        }
    }
    ControlsEditor editor;editor.open({},ControlsMode::acc,bindings,temp,1);
    const auto selected=std::find_if(editor.frame().rows.begin(),editor.frame().rows.end(),[](const auto& r){return r.action=="gameplay.equip_binoculars";});
    check(selected!=editor.frame().rows.end(),"ACC omitted its physical binocular equip action");
    while(editor.frame().page*11+11<=static_cast<size_t>(selected-editor.frame().rows.begin()))editor.command(105,bindings);
    editor.command(static_cast<int>((selected-editor.frame().rows.begin())%11),bindings);
    editor.command(115,bindings);editor.command(106,bindings);
    PhysicalControls p{};std::array<Pose,2> aims{};std::array<bool,2> tracked{true,true};
    p.buttons[10]=1;editor.update(p,aims,tracked,ControlsMode::acc,bindings,1,1);
    check(editor.frame().phase==ControlsEditPhase::release,"Initiating trigger was captured");
    p={};editor.update(p,aims,tracked,ControlsMode::acc,bindings,2,1);
    p.buttons[3]=p.buttons[7]=1;editor.update(p,aims,tracked,ControlsMode::acc,bindings,3,1);
    p={};editor.update(p,aims,tracked,ControlsMode::acc,bindings,4,1);
    check(editor.frame().phase==ControlsEditPhase::confirm&&editor.frame().proposed=="hold(y + left_grip,400)","Two-hand chord or hold time not retained");
    editor.command(113,bindings);check(editor.frame().phase==ControlsEditPhase::applying,"Confirmed binding did not save");
    std::string error;check(!saveControlBinding(temp,original,changed,error),"External/stale edit overwrote the current file");
    editor.close();p.buttons[10]=1;editor.update(p,aims,tracked,ControlsMode::acc,bindings,5,1);
    check(editor.ownsInput(),"Closing trigger leaked into gameplay");p={};editor.update(p,aims,tracked,ControlsMode::acc,bindings,6,1);check(!editor.ownsInput(),"Neutral release did not restore gameplay");
    editor.open({},ControlsMode::driving,bindings,temp,2);
    check(std::any_of(editor.frame().rows.begin(),editor.frame().rows.end(),[](const auto& r){return r.action=="vehicle.accelerate";}),"Driving omitted vehicle actions");
    check(std::none_of(editor.frame().rows.begin(),editor.frame().rows.end(),[](const auto& r){return r.action=="gameplay.dive";}),"Driving showed an on-foot action");
    check(controlsModeContext(ControlsMode::idroid)==ControlContext::menus&&controlsModeContext(ControlsMode::binoculars)==ControlContext::binoculars,"Mode/context routing disagreed");
    editor.command(117,bindings);
    check(editor.frame().settings&&editor.frame().rows.size()==settingDefinitions().size()+1,"Headset omitted a live VR setting");
    check(editor.frame().rows[1].action=="settings.god_mode","God Mode is not immediately accessible");
    std::vector<std::string> grouped;
    for(size_t group=1;group<8;++group){
        editor.command(123,bindings);
        check(editor.frame().settingsGroup==group&&!editor.frame().rows.empty(),"Settings group navigation failed");
        for(const auto& row:editor.frame().rows)grouped.push_back(row.action);
    }
    editor.command(123,bindings);
    check(editor.frame().settingsGroup==0,"Settings groups did not return to all");
    for(const auto& row:editor.frame().rows)
        check(std::count(grouped.begin(),grouped.end(),row.action)==1,"Grouped controls omit or duplicate a setting");
    const auto chooseSetting=[&](std::string_view name){
        const auto& rows=editor.frame().rows;const auto row=std::find_if(rows.begin(),rows.end(),[&](const auto& r){return r.action==name;});
        check(row!=rows.end(),"Setting missing");const auto index=static_cast<size_t>(row-rows.begin());
        while(editor.frame().page<index/11)editor.command(105,bindings);
        while(editor.frame().page>index/11)editor.command(104,bindings);
        editor.command(static_cast<int>(index%11),bindings);
    };
    chooseSetting("settings.binocular_auto_mark");editor.command(120,bindings);
    check(editor.frame().proposed=="0"&&editor.frame().validProposal,"Boolean VR setting failed to toggle");
    editor.command(112,bindings);check(editor.frame().binding=="1"&&editor.frame().proposed.empty(),"Cancel changed live setting");
    chooseSetting("settings.turn_mode");editor.command(118,bindings);
    check(editor.frame().proposed=="snap"&&editor.frame().validProposal,"Enumerated turn setting lost parser syntax");
    editor.command(112,bindings);chooseSetting("settings.rocket_arm_sensitivity");editor.command(118,bindings);
    check(editor.frame().proposed=="1.75"&&editor.frame().validProposal,"Rocket gyro cannot be fine-tuned in the headset");
    editor.command(112,bindings);chooseSetting("settings.enemy_marker_scale_percent");editor.command(118,bindings);
    check(editor.frame().proposed=="55"&&editor.frame().validProposal,"Marker size cannot be fine-tuned live");
    for(int n=0;n<30;++n)editor.command(118,bindings);
    check(editor.frame().proposed=="25"&&editor.frame().validProposal,"Marker size lower bound failed");
    for(int n=0;n<40;++n)editor.command(119,bindings);
    check(editor.frame().proposed=="150"&&editor.frame().validProposal,"Marker size upper bound failed");
    editor.command(112,bindings);chooseSetting("settings.hand_touch_curl_percent");
    for(int n=0;n<13;++n)editor.command(118,bindings);
    check(!editor.frame().validProposal,"Coupled hand curl constraint accepted an invalid value");
    editor.command(113,bindings);check(editor.frame().phase==ControlsEditPhase::confirm,"Invalid setting was committed");
    editor.command(112,bindings);chooseSetting("settings.player_height_offset_cm");editor.command(119,bindings);editor.command(113,bindings);
    ControlBindings live;std::ifstream settingsFile(temp);check(live.load(settingsFile).empty()&&live.setting("settings.player_height_offset_cm")==1,"Numeric setting did not save");
    settingsFile.close();
    editor.update({},aims,tracked,ControlsMode::driving,live,10,2);
    check(editor.frame().phase==ControlsEditPhase::browse&&editor.frame().binding=="1","Setting was not acknowledged live");
    chooseSetting("system.toggle_vr");editor.command(120,live);editor.command(113,live);
    check(editor.takeVrRequest()==std::optional<bool>{false},"VR off request missing");
    editor.update({},aims,tracked,ControlsMode::driving,live,11,2,false);
    check(editor.visible()&&editor.frame().binding=="0","VR exit removed the settings panel");
    editor.command(120,live);editor.command(113,live);check(editor.takeVrRequest()==std::optional<bool>{true},"VR return request missing");
    editor.update({},aims,tracked,ControlsMode::driving,live,12,2,true);editor.command(116,live);
    check(!editor.frame().settings&&std::any_of(editor.frame().rows.begin(),editor.frame().rows.end(),[](const auto& row){return row.action=="vehicle.accelerate";}),"Settings damaged contextual mapping");
    // Menu and its stick modifier arrive in separate XR samples. Reserving
    // the completed chord must cancel the pending native iDroid tap.
    ControlBindings routed; routed.update({},ControlContext::gameplay,100);
    p={};p.buttons[4]=1;routed.update(p,ControlContext::gameplay,120);
    p.buttons[5]=1;check(routed.bindingChordHeld("system.controls",p),"Editor opening chord was not recognized");
    routed.requireRelease(routed.heldInputMask("system.controls",p));
    routed.update({},ControlContext::gameplay,150);check(!routed.active("system.idroid"),"Opening editor manufactured a Menu tap");
    // Exercise the same edit -> durable save -> neutral-gated live apply used
    // in the headset for every gameplay switch, including both eyepatch states.
    editor.close();
    {std::ifstream saved(temp);check(bindings.load(saved).empty(),"Saved personal layout failed to load");}
    const auto personalBinding=bindings.bindingText("gameplay.equip_binoculars");
    const auto personalCurl=bindings.setting("settings.hand_rest_curl_percent");
    editor.open({},ControlsMode::driving,bindings,temp,3);editor.command(117,bindings);
    const auto& gear=editor.frame().rows;
    for(const auto name:{"settings.full_body","settings.body_tracking","settings.eyepatch"})
        check(std::any_of(gear.begin(),gear.begin()+11,[&](const auto& row){return row.action==name;}),"Visibility toggle is not on the first Gear page");
    uint64_t tick=1000;
    for(const auto& definition:settingDefinitions()){
        check(std::count_if(gear.begin(),gear.end(),[&](const auto& row){return row.action==definition.name;})==1,"Gear duplicated or omitted a setting");
        if(definition.minimum!=0||definition.maximum!=1)continue;
        const auto before=bindings.setting(definition.name);
        for(int cycle=0;cycle<2;++cycle){
            chooseSetting(definition.name);editor.command(120,bindings);editor.command(113,bindings);
            check(editor.frame().phase==ControlsEditPhase::applying,"Gameplay toggle did not save");
            LiveControls reload;std::ifstream saved(temp);check(reload.stage(saved).empty(),"Saved toggle failed live validation");
            PhysicalControls held;held.buttons[10]=1;
            check(!reload.apply(bindings,held),"Toggle applied while trigger was held");
            check(reload.apply(bindings,{}),"Toggle failed to apply after release");
            check(bindings.setting(definition.name)==(cycle==0?1-before:before),"Live toggle value differs from saved choice");
            check(bindings.bindingText("gameplay.equip_binoculars")==personalBinding
                &&bindings.setting("settings.hand_rest_curl_percent")==personalCurl,"Toggle changed unrelated personal controls");
            editor.update({},aims,tracked,ControlsMode::driving,bindings,++tick,3);
            check(editor.frame().phase==ControlsEditPhase::browse,"Editor did not acknowledge live toggle");
        }
    }
    std::filesystem::remove(temp);std::filesystem::remove(temp.wstring()+L".vr-backup");
    {
        const auto teaching=replaceControlBinding(original,"settings.teach_draw_position","3");
        {std::ofstream file(temp,std::ios::binary);file<<teaching;}
        ControlBindings profile;std::istringstream input(teaching);
        check(profile.load(input).empty(),"Teaching configuration failed to load");
        BodyDraw draws;draws.configure(profile);
        const Vec3 point{.37f,-.32f,-.23f};
        draws.update(true,false,point,1,1);
        const auto capture=draws.update(true,true,point,1,1);
        check(capture.teach==DrawSlot::sidearm&&!capture.draw,"Calibration equipped a weapon");
        check(!draws.savePosition(*capture.teach,{.23f,-.53f,.03f},temp,error),"Overlapping positions were accepted");
        check(draws.savePosition(*capture.teach,point,temp,error),"Taught position was not saved");
        std::ifstream saved(temp);check(profile.load(saved).empty(),"Saved draw position could not be reloaded");
        check(profile.setting("settings.draw_sidearm_x_cm")==37&&profile.setting("settings.draw_sidearm_y_cm")==-32
              &&profile.setting("settings.draw_sidearm_z_cm")==-23&&profile.setting("settings.teach_draw_position")==0
              &&profile.setting("settings.body_draw")==1,"Draw calibration did not persist across reload");
        check(profile.bindingText("gameplay.equip_binoculars")=="hold(y + left_grip,300)","Teaching changed personal bindings");
        draws.configure(profile);draws.update(true,false,point,1,1);draws.update(true,true,point,1,1);
        check(draws.update(true,true,point+Vec3{0,0,-.1f},1,1).draw==DrawSlot::sidearm,"Reloaded slot could not be drawn");
    }
    std::filesystem::remove(temp);std::filesystem::remove(temp.wstring()+L".vr-backup");
    std::cout<<"Controls editing and draw-position persistence passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
