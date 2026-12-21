#include "mgs5vr/controls.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cctype>
#include <set>
#include <sstream>
#include <mutex>
#include <stdexcept>
#include <unordered_map>

namespace mgs5vr {
namespace {
constexpr uint32_t mask(ControlContext c){return 1u<<static_cast<unsigned>(c);}
constexpr uint32_t foot=mask(ControlContext::gameplay),wrist=mask(ControlContext::equipment),
    commands=mask(ControlContext::commands),optic=mask(ControlContext::binoculars),menus=mask(ControlContext::menus),
    horse=mask(ControlContext::horse),vehicle=mask(ControlContext::vehicle),normal=127,
    native=mask(ControlContext::nativeButtons),all=normal|native;
std::string trim(std::string text){
    const auto begin=text.find_first_not_of(" \t\r\n"),end=text.find_last_not_of(" \t\r\n");
    return begin==std::string::npos?std::string{}:text.substr(begin,end-begin+1);
}
std::string lower(std::string text){for(auto& c:text)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));return text;}
bool commandContinuation(std::string_view name){return name=="gameplay.ready_weapon"||name=="gameplay.fire_or_cqc";}
template<class Definition>
auto indexDefinitions(const std::vector<Definition>& definitions){
    std::unordered_map<std::string_view,size_t> index;
    index.reserve(definitions.size());
    for(size_t i=0;i<definitions.size();++i)index.emplace(definitions[i].name,i);
    return index;
}
constexpr std::array<std::string_view,29> names{"a","b","x","y","menu","left_stick_click","right_stick_click",
    "left_grip","right_grip","left_trigger","right_trigger","left_stick_up","left_stick_down","left_stick_left","left_stick_right",
    "right_stick_up","right_stick_down","right_stick_left","right_stick_right","left_thumbrest","right_thumbrest",
    "a_touch","b_touch","x_touch","y_touch","left_stick_touch","right_stick_touch","left_trigger_touch","right_trigger_touch"};
std::mutex auditMutex;
ControlInputAudit audit;
PhysicalControls synthesizeDirections(PhysicalControls input,std::array<int,2>& directions){
    for(auto& v:input.buttons)v=std::isfinite(v)?std::clamp(v,0.f,1.f):0;
    for(size_t side=0;side<2;++side){
        const auto stick=side?input.rightStick:input.leftStick;
        auto& direction=directions[side];
        if(!std::isfinite(stick[0])||!std::isfinite(stick[1])||(std::abs(stick[0])<.35f&&std::abs(stick[1])<.35f))direction=0;
        else if(!direction&&std::max(std::abs(stick[0]),std::abs(stick[1]))>.7f)
            direction=std::abs(stick[1])>=std::abs(stick[0])?(stick[1]>0?1:2):(stick[0]<0?3:4);
        for(unsigned d=1;d<=4;++d)input.buttons[11+side*4+d-1]=direction==static_cast<int>(d)?1.f:0.f;
    }
    return input;
}
}
void publishControlInputAudit(ControlInputAudit sample){std::lock_guard lock(auditMutex);audit=sample;}
const std::array<std::string_view,29>& controlInputNames(){return names;}
uint32_t physicalControlMask(const PhysicalControls& input,bool touches) noexcept{
    std::array<int,2> directions{};const auto physical=synthesizeDirections(input,directions);
    uint32_t result{};for(unsigned n=0;n<(touches?29u:19u);++n)
        if(physical.buttons[n]>.5f)result|=1u<<n;
    return result;
}
PhysicalControls ControlAxisOwnership::update(PhysicalControls input,uint32_t owner) noexcept {
    std::array<std::array<float,2>*,2> sticks{&input.leftStick,&input.rightStick};
    const bool changed=!initialized_||owner!=owner_;
    initialized_=true;owner_=owner;
    for(size_t side=0;side<sticks.size();++side){
        auto& stick=*sticks[side];
        const bool neutral=std::isfinite(stick[0])&&std::isfinite(stick[1])
            &&std::abs(stick[0])<.18f&&std::abs(stick[1])<.18f;
        if(changed)blocked_[side]=!neutral;
        if(neutral)blocked_[side]=false;
        if(blocked_[side]||!std::isfinite(stick[0])||!std::isfinite(stick[1]))stick={};
    }
    return input;
}
ControlInputAudit controlInputSnapshot(){std::lock_guard lock(auditMutex);return audit;}
std::optional<ControlInputAudit> controlInputAudit(uint64_t now){
    const auto sample=controlInputSnapshot();
    if(!freshControlInputAudit(sample,now))return {};
    return sample;
}
std::string_view controlContextName(ControlContext context){
    constexpr std::array<std::string_view,8> values{"gameplay","equipment","commands","binoculars","menus","horse","vehicle","nativeButtons"};
    const auto index=static_cast<size_t>(context);
    return index<values.size()?values[index]:"unknown";
}
ControllerFaceLayout controllerFaceLayout(std::string_view profile){
    if(profile=="/interaction_profiles/khr/simple_controller")return ControllerFaceLayout::simple;
    if(profile=="/interaction_profiles/htc/vive_controller"||profile=="/interaction_profiles/microsoft/motion_controller")
        return ControllerFaceLayout::triggerMenu;
    return ControllerFaceLayout::standard;
}
std::array<bool,4> isolatedFaceButtons(const std::array<ControllerFaceLayout,2>& layouts,
    const std::array<bool,4>& face,const std::array<bool,2>& select,const std::array<bool,2>& back){
    const auto left=layouts[0],right=layouts[1];
    return {right==ControllerFaceLayout::standard?face[0]:select[1],
        right==ControllerFaceLayout::triggerMenu?back[1]:right==ControllerFaceLayout::simple?
            left==ControllerFaceLayout::simple&&select[0]:face[1],
        left==ControllerFaceLayout::standard&&face[2],left==ControllerFaceLayout::standard&&face[3]};
}
const std::array<NativeButtonDefinition,14>& nativeButtonDefinitions(){
    static constexpr std::array<NativeButtonDefinition,14> definitions{{
        {"native.a","a",0x1000},{"native.b","b",0x2000},
        {"native.x","x",0x4000},{"native.y","y",0x8000},
        {"native.left_shoulder","left_grip",0x0100},{"native.right_shoulder","right_grip",0x0200},
        {"native.left_click","left_stick_click",0x0040},{"native.right_click","right_stick_click",0x0080},
        {"native.start","left_grip + menu",0x0010},{"native.back","right_grip + menu",0x0020},
        {"native.dpad_up","menu + right_stick_up",0x0001},
        {"native.dpad_down","menu + right_stick_down",0x0002},
        {"native.dpad_left","menu + right_stick_left",0x0004},
        {"native.dpad_right","menu + right_stick_right",0x0008}}};
    return definitions;
}
const std::vector<ControlDefinition>& controlDefinitions(){
    static const std::vector<ControlDefinition> definitions=[] {
        std::vector<ControlDefinition> result{
        {"system.idroid","tap(menu,550)",normal},{"system.pause","hold(menu,550)",normal},
        {"system.controls","hold(menu + left_stick_click,650)",all},
        {"system.idroid_focus","left_grip",normal,true},
        {"system.recenter","press(left_grip + menu)",normal},{"system.toggle_vr","hold(menu + b,550)",all},
        {"system.native_buttons","hold(menu + a,550)",all},
        {"gameplay.run","left_stick_click",foot},{"gameplay.stance","a",foot},
        {"gameplay.dive","press(right_stick_click)",foot},{"gameplay.interact","y",foot},
        {"gameplay.reload","tap(left_grip + b,300)",foot},{"gameplay.ready_weapon","right_grip",foot|horse|commands,true},
        {"gameplay.pickup_carry","b",foot},
        {"gameplay.support_grip","left_grip",foot|horse,true},
        {"gameplay.switch_weapon","press(right_grip + right_stick_click)",foot},
        {"gameplay.zoom","press(right_stick_up)",foot},
        {"gameplay.fire_or_cqc","right_trigger",foot|horse|commands},{"gameplay.equip_binoculars","hold(left_grip + y,300)",foot|horse},
        {"gameplay.native_a","disabled",foot},{"gameplay.native_x","disabled",foot},
        {"gameplay.native_left_shoulder","disabled",foot},{"gameplay.native_right_shoulder","disabled",foot},
        {"gameplay.native_right_click","disabled",foot},
        {"gameplay.native_dpad_up","disabled",foot},{"gameplay.native_dpad_down","disabled",foot},
        {"gameplay.native_dpad_left","disabled",foot},{"gameplay.native_dpad_right","disabled",foot},
        {"equipment.open","left_trigger",foot|wrist|commands|optic|horse,true},
        {"equipment.primary","right_stick_up",wrist},{"equipment.secondary","right_stick_down",wrist},
        {"equipment.support","right_stick_right",wrist},{"equipment.items","right_stick_left",wrist},
        {"equipment.back","press(b)",wrist},{"equipment.use","press(a)",wrist},
        {"commands.open","press(x)",foot|wrist},
        {"commands.keep_open","x",foot|wrist|commands,true},
        {"commands.mounted_open","press(left_trigger + x)",horse},
        {"commands.mounted_keep_open","left_trigger",horse|commands,true},
        {"commands.confirm","press(a)",commands},
        {"commands.back","press(b)",commands},
        {"binoculars.stow","press(b)",optic},{"binoculars.zoom","press(left_stick_click)",optic},
        {"binoculars.mark","press(right_trigger)",optic},{"binoculars.clear_mark","press(a)",optic},
        {"binoculars.intel","press(x)",optic},
        {"binoculars.support_grip","left_grip",optic,true},
        {"binoculars.run","right_stick_up",optic},{"binoculars.dive","press(right_stick_click)",optic},
        {"binoculars.stance","right_stick_down",optic},
        {"menus.confirm","a",menus},{"menus.back","b",menus},{"menus.action_x","x",menus},{"menus.action_y","y",menus},
        {"menus.previous_tab","left_grip",menus},{"menus.next_tab","right_grip",menus},
        {"idroid.previous_tab","press(left_grip + right_stick_left) | press(left_grip + left_stick_click)",menus,true},
        {"idroid.next_tab","press(left_grip + right_stick_right)",menus,true},
        {"menus.left_trigger","left_trigger",menus},{"menus.right_trigger","right_trigger",menus},
        {"menus.left_click","left_stick_click",menus},{"menus.right_click","right_stick_click",menus},
        {"menus.dpad_up","disabled",menus},{"menus.dpad_down","disabled",menus},
        {"menus.dpad_left","disabled",menus},{"menus.dpad_right","disabled",menus},
        {"horse.gallop","x",horse},{"horse.interact","y",horse},{"horse.stance","a",horse},
        {"horse.reload","b",horse},{"horse.left_click","left_stick_click",horse},{"horse.right_click","right_stick_click",horse},
        {"vehicle.accelerate","right_trigger",vehicle},{"vehicle.brake_reverse","left_trigger",vehicle},
        {"vehicle.wheel_grip","left_grip",vehicle|wrist,true},
        {"vehicle.right_wheel_grip","right_grip",vehicle,true},
        {"vehicle.ready_weapon","right_grip",vehicle,true},
        {"vehicle.fire","right_trigger",vehicle,true},{"vehicle.reload","tap(b,300)",vehicle,true},
        {"vehicle.equipment_open","disabled",vehicle|wrist,true},
        {"vehicle.interact","y",vehicle},{"vehicle.weapon_or_call","x",vehicle},
        {"vehicle.native_a","a",vehicle},{"vehicle.native_b","b",vehicle},
        {"vehicle.left_click","left_stick_click",vehicle},{"vehicle.right_click","right_stick_click",vehicle},
        {"turn.left","right_stick_left",foot|optic|horse|vehicle},{"turn.right","right_stick_right",foot|optic|horse|vehicle},
        {"native.left_trigger","left_trigger",native},{"native.right_trigger","right_trigger",native},
        {"native.dpad_hold","menu",native,true}
        };
        for(const auto& button:nativeButtonDefinitions())result.push_back({button.name,button.binding,native});
        return result;
    }();
    return definitions;
}
bool updateBinocularSelection(bool selected,bool equip,bool stow,bool contextAllowed){
    return contextAllowed&&!stow&&(selected||equip);
}
std::vector<ControlBindings::Binding> ControlBindings::parse(std::string text){
    text=lower(trim(text));
    if(text=="disabled")return {};
    if(text.empty())throw std::runtime_error("empty binding; use disabled to turn an action off");
    std::vector<Binding> result;
    for(size_t start=0;start<text.size();){
        const auto end=text.find('|',start);auto part=trim(text.substr(start,end==std::string::npos?end:end-start));
        Binding binding;
        const auto open=part.find('(');
        if(open!=std::string::npos){
            if(part.back()!=')')throw std::runtime_error("binding needs a closing )");
            const auto gesture=trim(part.substr(0,open));
            if(gesture=="press")binding.gesture=Gesture::press;
            else if(gesture=="release")binding.gesture=Gesture::release;
            else if(gesture=="tap")binding.gesture=Gesture::tap;
            else if(gesture=="hold")binding.gesture=Gesture::hold;
            else throw std::runtime_error("unknown gesture: "+gesture);
            part=trim(part.substr(open+1,part.size()-open-2));
            if(const auto comma=part.find(',');comma!=std::string::npos){
                if(binding.gesture!=Gesture::tap&&binding.gesture!=Gesture::hold)throw std::runtime_error("only tap/hold accept milliseconds");
                const auto duration=trim(part.substr(comma+1));size_t consumed{};
                binding.milliseconds=std::stoull(duration,&consumed);
                if(consumed!=duration.size()||binding.milliseconds<100||binding.milliseconds>3000)throw std::runtime_error("hold/tap time must be 100..3000 ms");
                part=trim(part.substr(0,comma));
            }
        }
        for(size_t at=0;at<part.size();){
            const auto plus=part.find('+',at);const auto token=trim(part.substr(at,plus==std::string::npos?plus:plus-at));
            const auto found=std::find(names.begin(),names.end(),token);
            if(found==names.end())throw std::runtime_error("unknown input: "+token);
            const auto bit=1u<<static_cast<unsigned>(found-names.begin());
            if(binding.mask&bit)throw std::runtime_error("input repeated in a chord: "+token);
            binding.mask|=bit;
            if(plus==std::string::npos)break;
            at=plus+1;if(at==part.size())throw std::runtime_error("missing input after +");
        }
        if(!binding.mask)throw std::runtime_error("binding needs an input");
        result.push_back(binding);
        if(end==std::string::npos)break;
        start=end+1;if(start==text.size())throw std::runtime_error("missing alternative after |");
    }
    return result;
}
const std::vector<SettingDefinition>& settingDefinitions(){
    static const std::vector<SettingDefinition> definitions{
        {"settings.snap_turn_degrees",30,5,90},{"settings.motion_melee",1,0,1},{"settings.animal_touch",1,0,1},
        {"settings.hand_throw",0,0,1},
        {"settings.body_draw",1,0,1},{"settings.teach_draw_position",0,0,4},
        {"settings.manual_reload",0,0,2},{"settings.ammo_pouch_x_cm",-18,-52,38},
        {"settings.ammo_pouch_y_cm",-45,-72,-24},{"settings.ammo_pouch_z_cm",-40,-47,-11},
        {"settings.draw_hip_x_cm",-24,-120,120},{"settings.draw_hip_y_cm",-51,-120,120},{"settings.draw_hip_z_cm",-2,-120,120},
        {"settings.draw_back_x_cm",19,-120,120},{"settings.draw_back_y_cm",-12,-120,120},{"settings.draw_back_z_cm",12,-120,120},
        {"settings.draw_sidearm_x_cm",30,-120,120},{"settings.draw_sidearm_y_cm",-39,-120,120},{"settings.draw_sidearm_z_cm",-15,-120,120},
        {"settings.draw_support_x_cm",23,-120,120},{"settings.draw_support_y_cm",-53,-120,120},{"settings.draw_support_z_cm",3,-120,120},
        {"settings.wrist_surface_lift_cm",2,0,10},{"settings.wrist_selector_height_cm",15,5,30},
        {"settings.weapon_hud_setback_cm",6,0,15},
        {"settings.wrist_text_scale",1.5f,.75f,2.f},
        {"settings.wrist_picker_width_cm",42,42,100},{"settings.idroid_screen_width_cm",45,20,60},
        {"settings.idroid_screen_depth_cm",9,0,20},
        {"settings.idroid_screen_x_cm",0,-20,20},{"settings.idroid_screen_y_cm",0,-20,20},
        {"settings.idroid_screen_pitch_degrees",0,-90,90},{"settings.idroid_screen_yaw_degrees",0,-90,90},
        {"settings.idroid_screen_roll_degrees",0,-90,90},
        {"settings.idroid_grip_x_cm",0,-15,15},{"settings.idroid_grip_y_cm",0,-15,15},
        {"settings.idroid_grip_z_cm",0,-15,15},
        {"settings.idroid_grip_pitch_degrees",0,-90,90},{"settings.idroid_grip_yaw_degrees",0,-90,90},
        {"settings.idroid_grip_roll_degrees",0,-90,90},
        {"settings.handheld_menus",1,0,1},{"settings.menu_quad_width_cm",120,60,240},
        {"settings.menu_quad_distance_cm",130,75,300},{"settings.menu_quad_tilt_degrees",-10,-30,30},
        {"settings.scope_eye_relief_cm",10,3,20},{"settings.turn_mode",1,0,2},{"settings.hud_mode",1,0,2},
        {"settings.scope_pose_stabilization",1,0,1},
        {"settings.enemy_world_markers",0,0,1},{"settings.enemy_marker_scale_percent",60,25,150},
        {"settings.god_mode",0,0,1},
        {"settings.block_firing_near_cover",0,0,1},
        {"settings.cover_assistance",1,0,1},
        {"settings.tracked_weapon_obstruction",1,0,1},
        {"settings.binocular_pitch_degrees",-90,-180,180},{"settings.binocular_yaw_degrees",0,-180,180},
        {"settings.binocular_roll_degrees",0,-180,180},{"settings.binocular_auto_mark",1,0,1},
        {"settings.binocular_max_eye_distance_cm",30,15,50},
        {"settings.binocular_actor_glow",1,0,1},{"settings.binocular_mark_dwell_ms",650,100,3000},
        {"settings.player_height_offset_cm",0,-50,50},{"settings.full_body",1,0,2},{"settings.body_tracking",1,0,1},{"settings.eyepatch",1,0,1},{"settings.seated_mode",0,0,1},{"settings.cinematic_free_move",1,0,1},
        {"settings.rocket_arm_screen",1,0,1},{"settings.rocket_arm_screen_width_cm",20,10,35},
        {"settings.rocket_arm_socket",1,0,1},{"settings.rocket_arm_gyro",1,0,1},{"settings.rocket_arm_wrist_twist",1,0,1},
        {"settings.rocket_arm_sensitivity",2,.25f,4},
        {"settings.left_hand_x_cm",0,-15,15},{"settings.left_hand_y_cm",0,-15,15},{"settings.left_hand_z_cm",0,-15,15},
        {"settings.left_hand_pitch_degrees",0,-90,90},{"settings.left_hand_yaw_degrees",0,-90,90},{"settings.left_hand_roll_degrees",0,-90,90},
        {"settings.right_hand_x_cm",0,-15,15},{"settings.right_hand_y_cm",0,-15,15},{"settings.right_hand_z_cm",0,-15,15},
        {"settings.right_hand_pitch_degrees",0,-90,90},{"settings.right_hand_yaw_degrees",0,-90,90},{"settings.right_hand_roll_degrees",0,-90,90},
        {"settings.weapon_smoothing_ms",0,0,150},
        {"settings.weapon_aim_pitch_degrees",-30,-90,90},
        {"settings.support_grip_radius_cm",10,3,30},{"settings.support_detach_radius_cm",30,5,60},
        {"settings.hand_rest_curl_percent",8,0,30},{"settings.hand_touch_curl_percent",20,0,60}};
    return definitions;
}
ControlBindings::ControlBindings(){
    for(const auto& d:controlDefinitions()){
        auto bindings=parse(std::string(d.binding));
        entries_.push_back({std::string(d.name),bindings,std::vector<State>(bindings.size()),d.contexts,d.modifier});
    }
    axes_={{"axes.move",0},{"axes.equipment",1},{"axes.commands",1},{"axes.menu",0},{"axes.map",1},{"axes.vehicle_steering",0},{"axes.vehicle_pedals",0},
        {"axes.native_move",0},{"axes.native_look",1},{"axes.turn",1}};
    for(const auto& d:settingDefinitions())settings_.push_back({std::string(d.name),d.value,d.minimum,d.maximum});
    indexChords();
}
void ControlBindings::indexChords(){
    boundInputs_=0;
    for(auto& entry:entries_)for(auto& binding:entry.bindings){
        boundInputs_|=binding.mask;
        binding.supersets.clear();
        if(entry.modifier)continue;
        // Compile overlapping bindings when the mapping changes. Per-frame
        // gesture resolution only checks chords that can consume this input.
        for(const auto& other:entries_){
            auto contexts=entry.contexts&other.contexts;
            if(commandContinuation(entry.name)||commandContinuation(other.name))contexts&=~commands;
            if(other.modifier||!contexts)continue;
            for(const auto& chord:other.bindings){
                if(chord.mask!=binding.mask&&(chord.mask&binding.mask)==binding.mask)
                    binding.supersets.push_back({chord.mask,contexts});
            }
        }
    }
}
const ControlBindings::Entry* ControlBindings::findAction(std::string_view name) const{
    static const auto indices=indexDefinitions(controlDefinitions());
    const auto found=indices.find(name);
    return found!=indices.end()&&found->second<entries_.size()?&entries_[found->second]:nullptr;
}
std::vector<std::string> ControlBindings::load(std::istream& input){
    ControlBindings candidate=*this;std::vector<std::string> errors;std::set<std::string> seen;
    std::string line,section;unsigned number{};
    while(std::getline(input,line)){
        ++number;
        if(number==1&&line.starts_with("\xef\xbb\xbf"))line.erase(0,3);
        if(const auto comment=line.find_first_of(";#");comment!=std::string::npos)line.resize(comment);
        line=lower(trim(line));if(line.empty())continue;
        try{
            if(line.front()=='['){
                if(line.back()!=']')throw std::runtime_error("section needs a closing ]");
                section=trim(line.substr(1,line.size()-2));
                const bool known=std::any_of(entries_.begin(),entries_.end(),[&](const auto& e){return e.name.starts_with(section+".");})
                    ||section=="axes"||section=="settings";
                if(!known)throw std::runtime_error("unknown section: "+section);
                continue;
            }
            const auto equals=line.find('=');if(equals==std::string::npos)throw std::runtime_error("expected action = binding");
            const auto key=section+"."+trim(line.substr(0,equals)),value=trim(line.substr(equals+1));
            if(!seen.insert(key).second)throw std::runtime_error("duplicate action: "+key);
            if(auto entry=std::find_if(candidate.entries_.begin(),candidate.entries_.end(),[&](const auto& e){return e.name==key;});entry!=candidate.entries_.end()){
                entry->bindings=parse(value);entry->states=std::vector<State>(entry->bindings.size());
                if(key=="system.idroid_focus"&&std::any_of(entry->bindings.begin(),entry->bindings.end(),
                    [](const auto& binding){return binding.gesture!=Gesture::level;}))
                    throw std::runtime_error("system.idroid_focus must use a while-held input or chord (no press, tap, hold or release gesture)");
            }else if(auto axis=std::find_if(candidate.axes_.begin(),candidate.axes_.end(),[&](const auto& e){return e.name==key;});axis!=candidate.axes_.end()){
                if(value!="left_stick"&&value!="right_stick"&&value!="disabled")throw std::runtime_error("axis must be left_stick, right_stick or disabled");
                axis->source=value=="left_stick"?0:value=="right_stick"?1:-1;
            }else if(auto setting=std::find_if(candidate.settings_.begin(),candidate.settings_.end(),[&](const auto& e){return e.name==key;});setting!=candidate.settings_.end()){
                if(key=="settings.turn_mode"){
                    if(value!="snap"&&value!="native_smooth"&&value!="off")throw std::runtime_error("turn_mode must be snap, native_smooth or off");
                    setting->value=value=="snap"?0.f:value=="native_smooth"?1.f:2.f;continue;
                }
                if(key=="settings.hud_mode"){
                    if(value!="full"&&value!="binoculars_only"&&value!="off")throw std::runtime_error("hud_mode must be full, binoculars_only or off");
                    setting->value=value=="full"?0.f:value=="binoculars_only"?1.f:2.f;continue;
                }
                size_t consumed{};const auto parsed=std::stof(value,&consumed);
                if(consumed!=value.size()||!std::isfinite(parsed)||parsed<setting->minimum||parsed>setting->maximum
                   ||(setting->maximum==1&&parsed!=0&&parsed!=1))throw std::runtime_error("setting outside supported range: "+key);
                setting->value=parsed;
            }else throw std::runtime_error("unknown action: "+key);
        }catch(const std::exception& e){errors.push_back("line "+std::to_string(number)+": "+e.what());}
    }
    if(input.bad())errors.push_back("could not read the complete controls file");
    // The old driving default assigned RG to the picker. It now belongs to
    // the empty right hand's physical wheel contact. Migrate only that exact
    // legacy default; the launcher exports these same effective bindings.
    if(!seen.contains("vehicle.right_wheel_grip")){
        const auto legacy=std::find_if(candidate.entries_.begin(),candidate.entries_.end(),
            [](const auto& e){return e.name=="vehicle.equipment_open";});
        if(legacy!=candidate.entries_.end()&&legacy->bindings.size()==1
            &&legacy->bindings[0].mask==(1u<<8)&&legacy->bindings[0].gesture==Gesture::level){
            legacy->bindings.clear();legacy->states.clear();
        }
    }
    // Older players may already use right-hand pitch for this same correction.
    // Preserve their chosen calibration instead of silently adding another trim.
    if(!seen.contains("settings.weapon_aim_pitch_degrees")
       &&seen.contains("settings.right_hand_pitch_degrees")
       &&candidate.setting("settings.right_hand_pitch_degrees")!=0){
        const auto pitch=std::find_if(candidate.settings_.begin(),candidate.settings_.end(),
            [](const auto& e){return e.name=="settings.weapon_aim_pitch_degrees";});
        if(pitch!=candidate.settings_.end())pitch->value=0;
    }
    if(candidate.setting("settings.support_detach_radius_cm")<candidate.setting("settings.support_grip_radius_cm")+2)
        errors.push_back("support_detach_radius_cm must exceed support_grip_radius_cm by at least 2 cm");
    if(candidate.setting("settings.hand_touch_curl_percent")<candidate.setting("settings.hand_rest_curl_percent"))
        errors.push_back("hand_touch_curl_percent must be at least hand_rest_curl_percent");
    // Ambiguous identical bindings in the same context are almost always a typo.
    // Tap and hold on one button are intentional; disjoint contexts are safe.
    for(size_t a=0;a<candidate.entries_.size();++a)for(size_t b=a+1;b<candidate.entries_.size();++b){
        const auto& x=candidate.entries_[a];const auto& y=candidate.entries_[b];
        const auto shared=x.contexts&y.contexts;
        const auto personalGun=[](std::string_view name){return name=="vehicle.ready_weapon"||name=="vehicle.fire"||name=="vehicle.reload";};
        const bool sharedGun=personalGun(x.name)&&personalGun(y.name);
        if(!shared||(!sharedGun&&(x.modifier||y.modifier))||(shared==commands&&(commandContinuation(x.name)||commandContinuation(y.name))))continue;
        for(const auto& xb:x.bindings)for(const auto& yb:y.bindings)if(xb.mask==yb.mask){
            const bool split=(xb.gesture==Gesture::tap&&yb.gesture==Gesture::hold)||(xb.gesture==Gesture::hold&&yb.gesture==Gesture::tap);
            if(!split)errors.push_back("conflict: "+x.name+" and "+y.name+" use the same input in the same mode");
            else if(xb.milliseconds!=yb.milliseconds)errors.push_back("tap/hold times must match: "+x.name+" and "+y.name);
        }
    }
    if(errors.empty()){candidate.indexChords();*this=std::move(candidate);suspend();}
    return errors;
}
void ControlBindings::suspend(){
    for(auto& e:entries_){e.value=0;e.activeInputs=e.retainedInputs=e.handoffInputs=0;for(auto& state:e.states){state={};state.blocked=true;}}
    stickDirections_={};lastTime_=0;
}
void ControlBindings::requireRelease(uint32_t inputs,bool preserveWeapon){
    for(auto& entry:entries_){
        if(preserveWeapon&&commandContinuation(entry.name))continue;
        bool affected=false;
        for(size_t n=0;n<entry.bindings.size();++n)if(entry.bindings[n].mask&inputs){
            entry.handoffInputs|=entry.bindings[n].mask&inputs;
            entry.states[n]={};entry.states[n].blocked=true;affected=true;
        }
        if(affected){entry.value=0;entry.activeInputs=entry.retainedInputs=0;}
    }
}
bool ControlBindings::heldModifier(std::string_view action,const PhysicalControls& input) const {
    const auto* entry=findAction(action);
    if(!entry||!entry->modifier)return false;
    auto directions=stickDirections_;
    const auto physical=synthesizeDirections(input,directions);
    for(const auto& binding:entry->bindings){
        if(binding.gesture!=Gesture::level)continue;
        bool held=true;
        for(unsigned n=0;n<physical.buttons.size();++n)if(binding.mask&(1u<<n))
            held=held&&physical.buttons[n]>.5f;
        if(held&&binding.mask)return true;
    }
    return false;
}
bool ControlBindings::bindingChordHeld(std::string_view action,const PhysicalControls& input) const {
    return heldInputMask(action,input)!=0;
}
uint32_t ControlBindings::heldInputMask(std::string_view action,const PhysicalControls& input) const {
    const auto* entry=findAction(action);
    if(!entry)return 0;
    auto directions=stickDirections_;
    const auto physical=synthesizeDirections(input,directions);
    uint32_t result{};
    for(const auto& binding:entry->bindings){
        bool held=binding.mask!=0;
        for(unsigned n=0;n<physical.buttons.size();++n)if(binding.mask&(1u<<n))
            held=held&&physical.buttons[n]>.5f;
        if(held)result|=binding.mask;
    }
    return result;
}
std::vector<std::string> LiveControls::stage(std::istream& input,std::string_view wristSwitch){
    cancel();
    if(wristSwitch=="settings.hand_throw"||wristSwitch=="settings.manual_reload"||wristSwitch=="settings.body_draw")
        wristSwitch_=wristSwitch;
    ControlBindings candidate;
    auto errors=candidate.load(input);
    if(errors.empty())pending_=std::move(candidate);
    return errors;
}
bool LiveControls::apply(ControlBindings& destination,const PhysicalControls& physical,bool* preservePresentation){
    if(preservePresentation)*preservePresentation=false;
    if(!pending_)return false;
    for(size_t n=0;n<11;++n)
        if(!std::isfinite(physical.buttons[n])||std::abs(physical.buttons[n])>.09f)return false;
    for(size_t n=19;n<physical.buttons.size();++n){
        const auto input=names[n];
        if((destination.hasBindingInput(input)||pending_->hasBindingInput(input))
            &&(!std::isfinite(physical.buttons[n])||std::abs(physical.buttons[n])>.09f))return false;
    }
    for(const auto& stick:{physical.leftStick,physical.rightStick})
        for(const auto axis:stick)if(!std::isfinite(axis)||std::abs(axis)>=.18f)return false;
    if(preservePresentation){
        // Display/recon preferences do not change who owns the controls. In
        // particular, resizing a marked person must not unequip the binoculars.
        bool preserve=true;
        for(const auto& entry:destination.entries_)
            preserve&=destination.bindingText(entry.name)==pending_->bindingText(entry.name);
        for(const auto& axis:destination.axes_)
            preserve&=destination.bindingText(axis.name)==pending_->bindingText(axis.name);
        constexpr std::array<std::string_view,6> display{
            "settings.enemy_marker_scale_percent","settings.enemy_world_markers",
            "settings.binocular_actor_glow","settings.binocular_auto_mark",
            "settings.binocular_mark_dwell_ms","settings.hud_mode"};
        // A single on-wrist toggle starts with both hands free. Leave the
        // panel up after a tap. A file change or rebinding still gets the
        // usual reset, including when another setting changed concurrently.
        for(const auto& setting:destination.settings_)
            if(setting.name!=wristSwitch_&&std::find(display.begin(),display.end(),setting.name)==display.end())
                preserve&=setting.value==pending_->setting(setting.name);
        *preservePresentation=preserve;
    }
    destination=std::move(*pending_);cancel();destination.suspend();
    return true;
}
void ControlBindings::update(PhysicalControls input,ControlContext context,uint64_t time,bool titleRack){
    if(time<lastTime_)suspend();lastTime_=time;
    input=synthesizeDirections(input,stickDirections_);
    uint32_t down{};for(unsigned n=0;n<input.buttons.size();++n)if(input.buttons[n]>.5f)down|=1u<<n;
    uint32_t occupiedInputs=down;
    for(unsigned n=7;n<=10;++n)if(input.buttons[n]>.09f)occupiedInputs|=1u<<n;
    const auto current=mask(context);
    for(auto& e:entries_){
        e.value=0;e.activeInputs=0;const bool enabled=(e.contexts&current)!=0;
        // The rack and the native title panel share the menus context. Drop
        // pending panel gestures and remember held inputs until released,
        // including partial chords. System bindings still toggle the panel.
        if(titleRack&&enabled&&e.contexts==menus){
            e.handoffInputs=occupiedInputs;e.retainedInputs=0;
            for(auto& state:e.states){state={};state.enabled=true;}
            continue;
        }
        e.handoffInputs&=occupiedInputs;
        e.retainedInputs=enabled?(e.retainedInputs&occupiedInputs):0;
        for(size_t n=0;n<e.bindings.size();++n){
            const auto& binding=e.bindings[n];auto& state=e.states[n];
            const bool held=(down&binding.mask)==binding.mask;
            if(enabled&&held)e.retainedInputs|=binding.mask;
            const auto singleBit=std::countr_zero(binding.mask);
            const bool analog=std::popcount(binding.mask)==1&&singleBit>=7&&singleBit<=10;
            const bool occupied=analog?input.buttons[singleBit]>.09f:held;
            if(!enabled){state={};state.blocked=occupied;continue;}
            if(binding.mask&e.handoffInputs){state={};state.blocked=true;continue;}
            if(!state.enabled){state.enabled=true;if(occupied)state.blocked=true;}
            const bool superseded=held&&down!=binding.mask&&std::ranges::any_of(binding.supersets,[&](const auto& chord){
                return (chord.contexts&current)&&(down&chord.mask)==chord.mask;
            });
            if(superseded){state.blocked=true;state.until=0;}
            if(state.blocked){if(!occupied){state.blocked=false;state.held=false;}continue;}
            if(held&&!state.held)state.since=time;
            const bool rising=held&&!state.held,falling=!held&&state.held;
            bool pulse=(binding.gesture==Gesture::press&&rising)||(binding.gesture==Gesture::release&&falling)
                ||(binding.gesture==Gesture::tap&&falling&&time-state.since<binding.milliseconds)
                ||(binding.gesture==Gesture::hold&&held&&time-state.since>=binding.milliseconds&&(!state.until));
            if(pulse)state.until=time+100;
            float value=0;
            if(binding.gesture==Gesture::level){
                if(held){value=1;for(unsigned bit=0;bit<input.buttons.size();++bit)if(binding.mask&(1u<<bit))value=std::min(value,input.buttons[bit]);}
                // Single trigger/grip bindings retain their full analog travel.
                // Chords still use the deliberate half-press activation threshold.
                if(analog)value=input.buttons[singleBit];
            }else if(state.until&&time<state.until)value=1;
            // A completed hold cannot repeat until every use of that chord ends.
            if(falling&&binding.gesture==Gesture::hold)state.until=0;
            state.held=held;e.value=std::max(e.value,value);
            if(value>0)e.activeInputs|=binding.mask;
        }
    }
}
float ControlBindings::value(std::string_view action) const{
    const auto* entry=findAction(action);
    return entry?entry->value:0;
}
uint32_t ControlBindings::activeInputMask(std::string_view action) const{
    const auto* entry=findAction(action);
    return entry?entry->activeInputs:0;
}
uint32_t ControlBindings::retainedInputMask(std::string_view action) const{
    const auto* entry=findAction(action);
    return entry?entry->retainedInputs:0;
}
uint32_t ControlBindings::axisInputMask(std::string_view name) const{
    const auto it=std::find_if(axes_.begin(),axes_.end(),[&](const auto& e){return e.name==name;});
    return it==axes_.end()||it->source<0?0:0xfu<<(11+it->source*4);
}
bool ControlBindings::hasBindingInput(std::string_view input) const{
    const auto token=std::find(names.begin(),names.end(),input);
    if(token==names.end())return false;
    const auto bit=1u<<static_cast<unsigned>(token-names.begin());
    return (boundInputs_&bit)!=0;
}
bool ControlBindings::hasPhysicalIntent(const PhysicalControls& input) const{
    for(size_t n=0;n<11;++n)if(input.buttons[n]>.25f)return true;
    for(size_t n=19;n<names.size();++n)
        if(input.buttons[n]>.25f&&(boundInputs_&(1u<<n)))return true;
    for(const auto stick:{input.leftStick,input.rightStick})
        if(std::abs(stick[0])>.25f||std::abs(stick[1])>.25f)return true;
    return false;
}
std::array<float,2> ControlBindings::axis(std::string_view name,const PhysicalControls& input) const{
    const auto it=std::find_if(axes_.begin(),axes_.end(),[&](const auto& e){return e.name==name;});
    if(it==axes_.end()||it->source<0)return {};
    auto result=it->source?input.rightStick:input.leftStick;
    for(auto& f:result)f=std::isfinite(f)?std::clamp(f,-1.f,1.f):0;
    return result;
}
float ControlBindings::setting(std::string_view name) const{
    static const auto indices=indexDefinitions(settingDefinitions());
    const auto found=indices.find(name);
    return found!=indices.end()&&found->second<settings_.size()?settings_[found->second].value:0;
}
std::string ControlBindings::settingText(std::string_view name) const{
    const float value=setting(name);
    if(name=="settings.turn_mode")return value==0?"snap":value==1?"native_smooth":"off";
    if(name=="settings.hud_mode")return value==0?"full":value==1?"binoculars_only":"off";
    std::ostringstream out;out<<value;return out.str();
}
std::string ControlBindings::label(std::string_view action) const{
    if(const auto axis=std::find_if(axes_.begin(),axes_.end(),[&](const auto& a){return a.name==action;});axis!=axes_.end())
        return axis->source==0?"L STICK":axis->source==1?"R STICK":"UNBOUND";
    const auto* entry=findAction(action);
    if(!entry||entry->bindings.empty())return "UNBOUND";
    constexpr std::array<std::string_view,29> labels{"A","B","X","Y","MENU","L CLICK","R CLICK","L GRIP","R GRIP","L TRIGGER","R TRIGGER",
        "L STICK UP","L STICK DOWN","L STICK LEFT","L STICK RIGHT","R STICK UP","R STICK DOWN","R STICK LEFT","R STICK RIGHT",
        "L THUMBREST","R THUMBREST","TOUCH A","TOUCH B","TOUCH X","TOUCH Y",
        "L STICK TOUCH","R STICK TOUCH","L TRIGGER TOUCH","R TRIGGER TOUCH"};
    std::string text;
    for(const auto& binding:entry->bindings){
        if(!text.empty())text+=" / ";
        if(binding.gesture==Gesture::hold)text+="HOLD ";
        else if(binding.gesture==Gesture::tap)text+="TAP ";
        else if(binding.gesture==Gesture::release)text+="RELEASE ";
        bool first=true;
        for(unsigned bit=0;bit<labels.size();++bit)if(binding.mask&(1u<<bit)){
            if(!first)text+=" + ";text+=labels[bit];first=false;
        }
    }
    return text;
}
std::string ControlBindings::bindingText(std::string_view action) const{
    if(const auto axis=std::find_if(axes_.begin(),axes_.end(),[&](const auto& a){return a.name==action;});axis!=axes_.end())
        return axis->source==0?"left_stick":axis->source==1?"right_stick":"disabled";
    const auto* entry=findAction(action);
    if(!entry||entry->bindings.empty())return "disabled";
    constexpr std::array<std::string_view,5> gestures{"level","press","release","tap","hold"};
    std::string result;
    for(const auto& binding:entry->bindings){
        if(!result.empty())result+=" | ";
        if(binding.gesture!=Gesture::level){result+=gestures[static_cast<size_t>(binding.gesture)];result+='(';}
        bool first=true;for(unsigned bit=0;bit<names.size();++bit)if(binding.mask&(1u<<bit)){
            if(!first)result+=" + ";result+=names[bit];first=false;}
        if(binding.gesture==Gesture::tap||binding.gesture==Gesture::hold)result+=','+std::to_string(binding.milliseconds);
        if(binding.gesture!=Gesture::level)result+=')';
    }
    return result;
}
std::string ControlBindings::bindingsJson() const{
    constexpr std::array<std::string_view,8> contexts{"gameplay","equipment","commands","binoculars","menus","horse","vehicle","nativeButtons"};
    constexpr std::array<std::string_view,5> gestures{"level","press","release","tap","hold"};
    std::ostringstream out;
    out<<"{\"schema\":1,\"actions\":[";
    bool firstEntry=true;
    for(const auto& entry:entries_){
        if(!firstEntry)out<<',';firstEntry=false;
        out<<"{\"name\":\""<<entry.name<<"\",\"label\":\""<<label(entry.name)
           <<"\",\"modifier\":"<<(entry.modifier?"true":"false")<<",\"contexts\":[";
        bool first=true;
        for(unsigned i=0;i<contexts.size();++i)if(entry.contexts&(1u<<i)){
            if(!first)out<<',';first=false;out<<'"'<<contexts[i]<<'"';
        }
        out<<"],\"bindings\":[";first=true;
        for(const auto& binding:entry.bindings){
            if(!first)out<<',';first=false;
            out<<"{\"gesture\":\""<<gestures[static_cast<size_t>(binding.gesture)]
               <<"\",\"milliseconds\":"<<binding.milliseconds<<",\"inputs\":[";
            bool firstInput=true;
            for(unsigned bit=0;bit<names.size();++bit)if(binding.mask&(1u<<bit)){
                if(!firstInput)out<<',';firstInput=false;out<<'"'<<names[bit]<<'"';
            }
            out<<"]}";
        }
        out<<"]}";
    }
    out<<"],\"axes\":[";bool first=true;
    constexpr std::array<std::string_view,3> sources{"disabled","left_stick","right_stick"};
    for(const auto& axis:axes_){
        if(!first)out<<',';first=false;
        out<<"{\"name\":\""<<axis.name<<"\",\"source\":\""<<sources[static_cast<size_t>(axis.source+1)]<<"\"}";
    }
    out<<"],\"settings\":[";first=true;
    for(const auto& setting:settings_){
        if(!first)out<<',';first=false;
        out<<"{\"name\":\""<<setting.name<<"\",\"value\":"<<setting.value<<'}';
    }
    out<<"]}";
    return out.str();
}
}
