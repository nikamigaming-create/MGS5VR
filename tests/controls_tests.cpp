#include "mgs5vr/controls.hpp"
#include "mgs5vr/control_prompts.hpp"
#include "mgs5vr/input_bridge.hpp"
#include "mgs5vr/native_controls.hpp"
#include "mgs5vr/native_input_delivery.hpp"
#include "mgs5vr/wrist_selector.hpp"
#include "mgs5vr/game_target.hpp"
#include <windows.h>
#include <fstream>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>

using namespace mgs5vr;
namespace {
int failures{},checks{};
void expect(bool ok,const char* name){++checks;if(!ok){++failures;std::cerr<<"FAIL "<<name<<'\n';}}
struct Fixture {
    ControlBindings controls;
    PhysicalControls input;
    ControlContext mode{ControlContext::gameplay};
    uint64_t time{100};
    Fixture(){tick();}
    void tick(uint64_t elapsed=11){time+=elapsed;controls.update(input,mode,time);}
    bool active(std::string_view action) const{return controls.active(action);}
    bool load(const char* source){std::istringstream file(source);return controls.load(file).empty();}
};
struct NativeFixture {
    ControlBindings controls;
    NativeControls native;
    PhysicalControls input;
    NativeControlSample output;
    ControlContext normalContext{ControlContext::gameplay};
    uint64_t time{100};
    NativeFixture(){tick();}
    void tick(uint64_t elapsed=11){
        time+=elapsed;
        controls.update(input,native.selected()?ControlContext::nativeButtons:normalContext,time);
        output=native.update(controls,input);
        if(output.changed)controls.suspend();
    }
    void neutral(){input={};tick();tick();}
    void enter(){input.buttons[4]=input.buttons[0]=1;tick();tick(550);neutral();}
};
}
int main(int argc,char** argv){
    {
        expect(nativeIdroidRootNextWrapTarget(0x878a0c,2,true)==1,
            "recorded right-grip Missions boundary wraps tab 2 to Mother Base tab 1");
        for(uint8_t tab=0;tab<5;++tab){
            expect(nativeIdroidRootNextWrapTarget(0x8789fa,tab,true)==0,
                "the first native shoulder query is previous-tab and must never consume a right-grip wrap");
            if(tab!=2)expect(nativeIdroidRootNextWrapTarget(0x878a0c,tab,true)==0,
                "native Map and Mother Base transitions are left to the retail tab update");
        }
        expect(nativeIdroidRootNextWrapTarget(0,2,true)==0,
            "a query outside the verified root next-tab caller cannot wrap");
        expect(nativeIdroidRootNextWrapTarget(0x878a0c,3,true)==0
            &&nativeIdroidRootNextWrapTarget(0x878a0c,2,false)==0,
            "recorded Map edge then Missions query 11 ms later cannot advance twice within one XR pulse");
        expect(nativeIdroidRootNextWrapTarget(0x878a0c,2,false)==0
            &&nativeIdroidRootNextWrapTarget(0x878a0c,2,true)==1,
            "an XR publication arriving before the native edge waits for that edge before wrapping");
        NativeIdroidTabEdge edge;
        expect(!edge.update(false)&&edge.update(true)&&!edge.update(true)&&!edge.update(true),
            "several tab owners or updates reading one native pressed frame receive only one event");
        expect(!edge.update(false)&&edge.update(true),
            "the next native press becomes eligible after the previous native edge clears");
    }
    {
        Fixture f;f.mode=ControlContext::vehicle;
        expect(f.load("[vehicle]\nreload=tap(y,300)\n"),"vehicle reload may replace the native exit control");
        f.tick();f.input.buttons[3]=1;f.tick();
        GamepadSample raw{};raw.buttons=0x8000;
        auto consumed=vehicleWeaponConsumedInputs(f.controls,f.input);
        expect(!(vehicleWeaponGamepad(raw,f.controls,consumed).buttons&0x8000),
            "holding a remapped reload cannot exit before its tap resolves");
        f.input.buttons[3]=0;f.tick();
        expect(f.active("vehicle.reload"),"the completed custom reload tap still reaches the gun");
        f.tick(100);f.input.buttons[3]=1;f.tick();f.tick(500);
        consumed=vehicleWeaponConsumedInputs(f.controls,f.input);
        expect(!(vehicleWeaponGamepad(raw,f.controls,consumed).buttons&0x8000),
            "holding past the reload tap threshold never leaks into vehicle exit");
        Fixture direction;direction.mode=ControlContext::vehicle;
        expect(direction.load("[vehicle]\nreload=press(right_stick_up)\n"),"a vehicle reload may use an explicit stick direction");
        direction.tick();direction.input.rightStick={.2f,.9f};direction.tick();
        raw={};raw.leftX=12000;raw.rightX=6000;raw.rightY=29000;
        consumed=vehicleWeaponConsumedInputs(direction.controls,direction.input);
        auto filtered=vehicleWeaponGamepad(raw,direction.controls,consumed);
        expect(filtered.leftX==12000&&!filtered.rightX&&!filtered.rightY,
            "directional reload consumes its native look stick while independent steering survives");
        direction.tick(150);
        filtered=vehicleWeaponGamepad(raw,direction.controls,vehicleWeaponConsumedInputs(direction.controls,direction.input));
        expect(!filtered.rightY,"a one-shot reload cannot leak upward camera motion while its direction stays held");
        Fixture conflict;
        expect(!conflict.load("[vehicle]\nreload=right_trigger\n"),"one vehicle input cannot fire and reload simultaneously");
    }
    {
        Fixture stow;stow.mode=ControlContext::menus;stow.tick();
        stow.input.buttons[1]=stow.input.buttons[7]=1;stow.tick();
        expect(nativeMenuGamepad(stow.controls,stow.input,NativeMenuInput::menu).buttons==0x2100,
            "recorded iDroid close transition reproduces Back plus focus grip as generic B/LB");
        stow.controls.requireRelease((1u<<1)|(1u<<7));stow.tick();
        expect(nativeMenuGamepad(stow.controls,stow.input,NativeMenuInput::menu)==GamepadSample{},
            "terminal closure drops B/LB before the delayed native menu owner changes");
        stow.tick(150);
        expect(nativeMenuGamepad(stow.controls,stow.input,NativeMenuInput::menu)==GamepadSample{},
            "a held close chord remains dormant through the generic menu fallback");
        stow.mode=ControlContext::gameplay;stow.input.buttons[1]=0;stow.tick();
        expect(!stow.active("gameplay.reload"),"releasing menu Back cannot complete a gameplay reload tap");
        stow.input.buttons[1]=1;stow.tick();stow.input.buttons[1]=0;stow.tick(120);
        expect(!stow.active("gameplay.reload"),"the old focus grip must also release before its reload chord is reused");
        stow.input={};stow.tick();stow.tick(150);
        stow.input.buttons[1]=stow.input.buttons[7]=1;stow.tick();
        stow.input.buttons[1]=0;stow.tick(120);
        expect(stow.active("gameplay.reload"),"a fresh deliberate grip plus B still reloads after complete release");

        Fixture trigger;trigger.mode=ControlContext::menus;trigger.tick();
        trigger.input.buttons[10]=1;trigger.tick();
        trigger.controls.requireRelease(1u<<10);trigger.tick();
        trigger.input.buttons[10]=.2f;trigger.tick();
        expect(!nativeMenuGamepad(trigger.controls,trigger.input,NativeMenuInput::menu).rightTrigger,
            "an analog trigger remains blocked until fully released across iDroid close");
        trigger.input.buttons[10]=0;trigger.tick();trigger.input.buttons[10]=.3f;trigger.tick();
        expect(nativeMenuGamepad(trigger.controls,trigger.input,NativeMenuInput::menu).rightTrigger>0,
            "a new analog trigger press works after neutral release");

        Fixture firearm;firearm.input.buttons[8]=firearm.input.buttons[10]=1;firearm.tick();
        firearm.controls.requireRelease((1u<<8)|(1u<<10),true);firearm.tick();
        expect(firearm.active("gameplay.ready_weapon")&&firearm.active("gameplay.fire_or_cqc"),
            "the independently decoded already-held firearm keeps its focus exception");
        Fixture menuGun;menuGun.mode=ControlContext::menus;menuGun.tick();
        menuGun.input.buttons[8]=menuGun.input.buttons[10]=1;menuGun.tick();
        menuGun.controls.requireRelease((1u<<8)|(1u<<10),true);menuGun.tick();
        expect(nativeMenuGamepad(menuGun.controls,menuGun.input,NativeMenuInput::menu)==GamepadSample{},
            "preserving firearm actions never preserves their menu tab or zoom aliases");
    }
    {
        IdroidPadRelease release;
        ControlInputAudit mapped{};mapped.time=579434990;mapped.nativeButtons=0x2000;
        NativeInputDeliverySnapshot delivery{};delivery.available=true;
        auto& packet=delivery.index0;
        packet.deliveryCounter=75701;packet.timeMs=579435023;packet.index=0;
        packet.packetValid=packet.xrMailboxFresh=packet.caller.inGame=true;
        packet.source=NativeInputDeliverySource::xrMailbox;packet.buttons=0x2000;
        using Policy=HandheldPlayerPadPolicy;
        expect(release.update(Policy::blocked,true,mapped,delivery,579435023)==Policy::blocked,
            "focused field iDroid owns its native player-pad exclusion");
        mapped.time=579435035;mapped.nativeButtons=0;
        expect(release.update(Policy::released,false,mapped,delivery,579435036)==Policy::blocked,
            "recorded normal stow retains exclusion while the game still holds the previous Back packet");
        mapped.time=579435045;
        expect(release.update(Policy::released,false,mapped,delivery,579435046)==Policy::blocked,
            "a new mapped XR zero alone cannot release native gameplay input");
        packet.deliveryCounter+=4;packet.timeMs=579435047;
        expect(release.update(Policy::released,true,mapped,delivery,579435048)==Policy::blocked,
            "a quick free-handset reopen cannot release a still-delivered Back packet");
        packet.buttons=0;delivery.available=false;
        expect(release.update(Policy::released,false,mapped,delivery,579435049)==Policy::blocked,
            "an unavailable delivery witness cannot acknowledge release");
        delivery.available=true;packet.caller.inGame=false;
        expect(release.update(Policy::released,false,mapped,delivery,579435050)==Policy::blocked,
            "a non-game XInput caller cannot acknowledge retail release");
        packet.caller.inGame=true;
        expect(release.update(Policy::released,false,mapped,delivery,579435051)==Policy::released,
            "only the actual post-close native release packet restores player input");
        expect(!release.waiting(),"the completed stow barrier leaves no retained input exclusion");

        release.reset();mapped={};mapped.time=100;
        packet={};packet.index=0;packet.deliveryCounter=1;packet.timeMs=100;
        packet.packetValid=packet.xrMailboxFresh=packet.caller.inGame=true;
        packet.source=NativeInputDeliverySource::xrMailbox;
        release.update(Policy::blocked,true,mapped,delivery,100);
        expect(release.update(Policy::released,true,mapped,delivery,101)==Policy::released,
            "ordinary focus-to-free iDroid locomotion does not start a stow barrier");
        release.update(Policy::weaponOnly,true,mapped,delivery,102);
        mapped.time=103;mapped.nativeTriggers={255,220};packet.triggers={255,220};
        expect(release.update(Policy::released,false,mapped,delivery,104)==Policy::weaponOnly,
            "stowing a focused held gun retains the firearm allowance instead of blocking its trigger");
        mapped.time=105;
        expect(release.update(Policy::released,false,mapped,delivery,106)==Policy::weaponOnly,
            "the firearm allowance also awaits a new native delivery");
        packet.timeMs=107;packet.deliveryCounter=2;
        expect(release.update(Policy::released,false,mapped,delivery,108)==Policy::released,
            "held gun triggers may continue while menu buttons are released at the native consumer");

        release.reset();mapped={};mapped.time=200;packet={};
        packet.index=0;packet.timeMs=200;packet.deliveryCounter=3;
        packet.packetValid=packet.xrMailboxFresh=packet.caller.inGame=true;
        packet.source=NativeInputDeliverySource::xrMailbox;
        release.update(Policy::blocked,true,mapped,delivery,200);
        release.update(Policy::released,false,mapped,delivery,201);
        mapped.time=202;packet.timeMs=203;packet.deliveryCounter=4;
        release.update(Policy::released,false,mapped,delivery,204);
        // Re-arm and remove XR publication, as occurs on session shutdown.
        release.update(Policy::blocked,true,mapped,delivery,205);
        release.update(Policy::released,false,mapped,delivery,206);
        mapped={};packet.timeMs=207;packet.deliveryCounter=5;packet.xrMailboxFresh=false;
        expect(release.update(Policy::released,false,mapped,delivery,208)==Policy::released,
            "a delivered neutral shutdown packet releases the mod mask even after XR stops publishing");

        release.reset();mapped={};mapped.time=300;packet={};packet.index=0;
        packet.deliveryCounter=6;packet.timeMs=300;
        packet.packetValid=packet.xrMailboxFresh=packet.caller.inGame=true;
        packet.source=NativeInputDeliverySource::xrMailbox;
        release.update(Policy::blocked,true,mapped,delivery,300);
        release.update(Policy::released,false,mapped,delivery,301);
        mapped.time=302;mapped.nativeAxes={0,32767,0,0};packet.axes=mapped.nativeAxes;
        mapped.context=ControlContext::menus;
        packet.timeMs=303;packet.deliveryCounter=7;
        expect(release.update(Policy::released,false,mapped,delivery,304)==Policy::blocked,
            "a still-routed menu direction cannot acknowledge the field stow handoff");
        mapped.time=305;mapped.context=ControlContext::gameplay;mapped.rigInput=true;
        packet.buttons=0x2000;packet.timeMs=306;packet.deliveryCounter=8;
        expect(release.update(Policy::released,false,mapped,delivery,307)==Policy::blocked,
            "fresh walking cannot bypass Back still held at the native consumer");
        packet.buttons=0;packet.timeMs=308;packet.deliveryCounter=9;
        expect(release.update(Policy::released,false,mapped,delivery,309)==Policy::released,
            "released menu buttons with fresh gameplay locomotion restore movement without another stick-centering cycle");
        expect(!release.waiting(),"walking after stow leaves no retained native player-pad block");

    }
    {
        ControlAxisOwnership ownership;
        PhysicalControls physical;
        ownership.update(physical,0);
        physical.leftStick={.6f,-.8f};physical.rightStick={-.7f,.9f};
        auto routed=ownership.update(physical,0);
        expect(routed.leftStick==physical.leftStick&&routed.rightStick==physical.rightStick,
            "active owner retains both stick axes");
        routed=ownership.update(physical,1);
        expect(routed.leftStick==std::array<float,2>{}&&routed.rightStick==std::array<float,2>{},
            "changing from movement to menu with held sticks sends no navigation");
        physical.leftStick={};ownership.update(physical,1);
        physical.leftStick={0,.8f};routed=ownership.update(physical,1);
        expect(routed.leftStick[1]==.8f&&routed.rightStick==std::array<float,2>{},
            "each stick centers independently before its new owner can use it");
        routed=ownership.update(physical,0);
        expect(routed.leftStick==std::array<float,2>{}&&routed.rightStick==std::array<float,2>{},
            "closing focus with vertical navigation held cannot run or turn");
        physical={};ownership.update(physical,0);physical.rightStick={0,-.9f};
        expect(ownership.update(physical,0).rightStick[1]==-.9f,
            "centering restores a deliberate new down input");
    }
    {
        IdroidFocusWeapon weapon;
        expect(!weapon.update(true,false,true,true),"ordinary ready is not a focused firearm exception");
        expect(weapon.update(true,true,true,true),"already readied firearm survives LEFT focus");
        expect(weapon.update(true,true,true,false),"focused firearm does not depend on next frame's menu result");
        expect(!weapon.update(true,true,false,false),"releasing gun grip ends focused firearm ownership");
        expect(!weapon.update(true,true,true,true),"regripping inside focus belongs to tabs, not a second weapon action");
        weapon.update(true,false,false,false);
        expect(!weapon.update(true,true,true,false),"focus cannot ready a previously lowered weapon");
        weapon.update(true,false,true,true);weapon.update(true,true,true,true);
        expect(!weapon.update(false,true,true,true),"tracking or native firearm loss immediately removes exception");
    }
    {
        ControlBindings bindings;
        std::istringstream file("[system]\nidroid_focus=left_stick_up\n[gameplay]\nready_weapon=right_stick_down\n");
        expect(bindings.load(file).empty(),"directional ownership modifiers are valid personal bindings");
        PhysicalControls physical;
        bindings.update(physical,ControlContext::gameplay,100);
        physical.leftStick={0,.8f};physical.rightStick={0,-.8f};
        expect(bindings.heldModifier("system.idroid_focus",physical)
            &&bindings.bindingChordHeld("system.idroid_focus",physical)
            &&bindings.heldModifier("gameplay.ready_weapon",physical),
            "pre-context ownership derives both sticks from raw axes");
        bindings.update(physical,ControlContext::gameplay,120);
        physical.leftStick[1]=.5f;
        expect(bindings.heldModifier("system.idroid_focus",physical),
            "ownership uses the same directional hysteresis as action decoding");
        physical.leftStick[1]=.2f;
        expect(!bindings.heldModifier("system.idroid_focus",physical),"centering releases directional focus");
        bindings.update(physical,ControlContext::gameplay,140);
        physical.leftStick[1]=.5f;
        expect(!bindings.bindingChordHeld("system.idroid_focus",physical),"a centered stick requires a new deliberate flick");
        physical.leftStick[1]=std::numeric_limits<float>::quiet_NaN();
        expect(!bindings.heldModifier("system.idroid_focus",physical),"invalid stick samples cannot acquire focus");
        for(const auto gesture:{"press(left_grip)","tap(left_grip,300)","hold(left_grip,300)","release(left_grip)"}){
            std::istringstream invalid(std::string("[system]\nidroid_focus=")+gesture+"\n");
            const auto errors=bindings.load(invalid);
            expect(!errors.empty()&&errors.front().find("while-held")!=std::string::npos,
                "focus rejects pulse gestures with a clear held-ownership validation error");
        }
        expect(bindings.label("system.idroid_focus")=="L STICK UP","invalid focus edits retain the prior binding");
    }
    {
        IdroidTabInput tabs;
        GamepadSample next{};next.buttons=0x200;
        tabs.update({},true,100);
        expect(tabs.update(next,true,110).buttons==0x200,"fresh grip reaches the native next-tab edge");
        expect(tabs.update(next,true,169).buttons==0x200,"tab press remains sampleable for 60 milliseconds");
        expect(tabs.update(next,true,170).buttons==0&&tabs.update(next,true,900).buttons==0,
            "holding the grip cannot repeat and skip the Free Roam filter");
        tabs.update({},true,910);
        expect(tabs.update(next,true,920).buttons==0x200,"released and squeezed grip advances again");
        tabs.update({},false,930);
        expect(tabs.update(next,true,940).buttons==0,"focus changes cannot replay an already held grip");
        GamepadSample back=next;back.buttons=0x2100;back.rightTrigger=128;
        tabs.update({},true,950);
        const auto retained=tabs.update(back,true,960);
        expect(retained.buttons==0x2100&&retained.rightTrigger==128,
            "previous tab retains independent Back and trigger controls");
        expect(tabs.update(back,false,970).buttons==0x2100,"other native menus retain their original inputs");
    }
    {
        ControlBindings bindings;
        const auto map=rewriteControlPrompt("<I=G=DECISION> Place Marker  <I=G=PAD_L1>/<I=G=PAD_R1>",bindings,ControlContext::menus);
        expect(rewriteControlPrompt("<I=G=PAD_L1>",bindings,ControlContext::menus,true).text=="[L GRIP + R STICK LEFT / L CLICK + L GRIP]"
            &&rewriteControlPrompt("<I=G=PAD_L1>",bindings,ControlContext::menus).text=="[L GRIP]",
            "handheld iDroid shows its separate previous-tab chord while ordinary menus retain their shoulder");
        expect(rewriteControlPrompt("<I=G=PAD_R1>",bindings,ControlContext::menus,true).text=="[L GRIP + R STICK RIGHT / R GRIP]",
            "handheld next-tab prompt shows the stick chord and retained personal page-loop binding");
        expect(controlPromptAction("PAD_L1",ControlContext::nativeButtons,true)=="native.left_shoulder",
            "handheld prompt hints cannot override native-button mode");
        ControlBindings customPrevious;
        std::istringstream previousFile("[idroid]\nprevious_tab=press(left_grip + x)\n");
        expect(customPrevious.load(previousFile).empty()
            &&rewriteControlPrompt("<I=G=PAD_L1>",customPrevious,ControlContext::menus,true).text=="[X + L GRIP]"
            &&rewriteControlCaption("Previous","PAD_L1",customPrevious,ControlContext::menus,true).text=="[X + L GRIP] Previous",
            "inline and separate iDroid prompts follow the effective personal previous-tab chord");
        expect(map.text=="[A] Place Marker  [L GRIP]/[R GRIP]"&&map.replaced==3,
            "native Map prompts use effective menu actions and physical grips");
        expect(rewriteControlPrompt("<I=G=DECISION>",bindings,ControlContext::binoculars).text=="[RT]",
            "marking resolves to its VR action instead of globally replacing A");
        expect(rewriteControlPrompt("<I=G=PAD_L2><I=G=PAD_R2> Zoom In/Out",bindings,ControlContext::menus).text=="[LT/RT] Zoom In/Out",
            "adjacent native trigger prompts fit one chip while retaining the caption");
        expect(rewriteControlPrompt("<I=G=PAD_R3>",bindings,ControlContext::menus).text=="[R CLICK]"
            &&rewriteControlPrompt("<I=G=PAD_R3>",bindings,ControlContext::binoculars).text=="[L CLICK]",
            "native stick-click icons retain context-specific VR routing");
        expect(rewriteControlPrompt("<I=G=UI_STOCK> Switch Zoom",bindings,ControlContext::menus).text=="[R CLICK] Switch Zoom"
            &&rewriteControlPrompt("<I=G=UI_STOCK>",bindings,ControlContext::gameplay).text=="<I=G=UI_STOCK>",
            "native Map zoom alias resolves only in its verified menu context");
        const auto help=rewriteControlPrompt("<I=G=MB_HELP>HELP",bindings,ControlContext::menus);
        expect(help.text=="[HOLD MENU]HELP"&&help.replaced==1&&help.unresolved==0,
            "native Mother Base Help entry labels the verified physical Pause hold");
        expect(rewriteControlPrompt("<I=G=MB_HELP>HELP",bindings,ControlContext::gameplay).text=="<I=G=MB_HELP>HELP"
            &&rewriteControlPrompt("<I=G=MB_HELP>HELP",bindings,ControlContext::nativeButtons).text=="<I=G=MB_HELP>HELP",
            "Mother Base Help route is isolated to its verified menu context");
        expect(rewriteControlPrompt("<I=G=RELOAD>",bindings,ControlContext::gameplay).text=="[TAP B + L GRIP]"
            &&rewriteControlPrompt("<I=G=BINOS>",bindings,ControlContext::gameplay).text=="[HOLD Y + L GRIP]",
            "reload and physical binocular equip labels include their actual gestures and chords");
        const std::string styled="<I=C=cmn-col-special|texte> <I=G=SERVER_WALLET> <I=G=UNIDENTIFIED> <I=G=PAD_ALL>";
        expect(rewriteControlPrompt(styled,bindings,ControlContext::menus).text==styled,
            "translated styling, currency and unidentified icons are preserved");
        const std::string malformed="caption <I=G=DECISION";
        expect(rewriteControlPrompt(malformed,bindings,ControlContext::menus).text==malformed,
            "incomplete native markup is retained");
        expect(rewriteControlPrompt("<I=G=DECISION>",bindings,ControlContext::nativeButtons).text=="<I=G=DECISION>"
            &&rewriteControlPrompt("<I=G=PAD_START>",bindings,ControlContext::nativeButtons).text=="[MENU + L GRIP]",
            "native-button mode only resolves verified literal routes, not an assumed pad preset");
        publishControlPromptBindings(bindings);const auto prior=controlPromptBindings();
        std::istringstream overrideFile("[menus]\nconfirm = press(a_touch)\nback = disabled\nprevious_tab = hold(left_grip + x,400)\n[axes]\nmenu = right_stick\n[system]\npause = hold(y_touch + left_grip,700)\n");
        expect(bindings.load(overrideFile).empty(),"prompt test uses a validated personal override");
        publishControlPromptBindings(bindings);
        const auto remapped=rewriteControlPrompt("<I=G=DECISION> <I=G=CANCEL> <I=G=PAD_L1> <I=G=PAD_LS>",*controlPromptBindings(),ControlContext::menus);
        expect(remapped.text=="[TOUCH A] [UNBOUND] [HOLD X + L GRIP] [R STICK]",
            "prompts follow touch, disabled, chord and axis overrides without changing native input");
        expect(prior->label("menus.confirm")=="A","UI workers retain immutable previous binding snapshots");
        expect(rewriteControlPrompt("<I=G=MB_HELP>HELP <I=G=PAUSE> Close",*controlPromptBindings(),ControlContext::menus).text
                =="[HOLD L GRIP + TOUCH Y]HELP [HOLD L GRIP + TOUCH Y] Close"
            &&prior->label("system.pause")=="HOLD MENU",
            "Help entry and native Close captions follow the same personal Pause binding snapshot");
        ControlBindings disabledHelp;std::istringstream disabledHelpFile("[system]\npause = disabled\n");
        expect(disabledHelp.load(disabledHelpFile).empty()
            &&rewriteControlPrompt("<I=G=MB_HELP>HELP",disabledHelp,ControlContext::menus).text=="[UNBOUND]HELP",
            "Help caption accurately reports a disabled personal Pause binding");
        expect(rewriteControlCaption("Placer/retirer un repère","DECISION",*controlPromptBindings(),ControlContext::menus).text=="[TOUCH A] Placer/retirer un repère",
            "separate native icons resolve the owner action while preserving translated captions");
        expect(rewriteControlCaption("caption","UNIDENTIFIED",bindings,ControlContext::menus).text=="caption"
            &&rewriteControlCaption("","DECISION",bindings,ControlContext::menus).text.empty(),
            "unidentified or empty separate help remains native");
    }
    {
        ControlBindings bindings;
        expect(rewriteControlPrompt("<I=G=PAD_A> <I=G=PAD_B> <I=G=PAD_X> <I=G=PAD_Y> <I=G=PAD_L3> <I=G=PAD_R3>",
            bindings,ControlContext::horse).text=="[A] [B] [X] [Y] [L CLICK] [R CLICK]",
            "mounted literal prompts use the native buttons forwarded by horse actions");
        expect(rewriteControlPrompt("<I=G=PAD_L1> <I=G=PAD_X> <I=G=PAD_L3> <I=G=PAD_R3>",
            bindings,ControlContext::vehicle).text=="[X] <I=G=PAD_X> [L CLICK] [R CLICK]",
            "vehicle Call uses the downstream native shoulder rather than its intermediate X packet");
        expect(rewriteControlPrompt("<I=G=PAD_R3> <I=G=PAD_A>",bindings,ControlContext::commands).text
                =="[A] <I=G=PAD_A>"
            &&rewriteControlPrompt("<I=G=PAD_R3> <I=G=PAD_A>",bindings,ControlContext::equipment).text
                =="[A] <I=G=PAD_A>",
            "command confirmation and item Use label the native R3 destination without inventing native A ownership");
        RigInput vehicle;
        vehicle.update({},false,false,TravelMode::vehicle,100,0);
        GamepadSample intermediate{};intermediate.buttons=0x4000;
        const auto forwarded=vehicle.update(intermediate,false,false,TravelMode::vehicle,120,0).gamepad;
        expect((forwarded.buttons&0x0100)&&!(forwarded.buttons&0x4000),
            "the vehicle prompt destination is checked against the actual native Call packet");
        RigCommands commands;
        commands.update({},true,100,0);
        intermediate={};intermediate.leftTrigger=255;intermediate.buttons=0x4000;
        commands.update(intermediate,true,120,0);
        intermediate.buttons=0;commands.update(intermediate,true,160,150);
        intermediate.rightTrigger=255;
        const auto confirmed=commands.update(intermediate,true,180,170).gamepad;
        expect((confirmed.buttons&0x0080)&&!(confirmed.buttons&0x1000),
            "the command prompt destination is checked against the native R3 confirm pulse");
        RigEquipment items;
        items.update({},false,false,100,0);
        items.update({},true,false,200,0);
        items.update({},true,false,300,0);
        intermediate={};intermediate.rightX=-30000;
        items.update(intermediate,true,false,400,0);
        items.update({},true,false,500,450);
        items.update({},true,false,600,590);
        intermediate={};intermediate.buttons=0x1000;
        const auto used=items.update(intermediate,true,false,700,690);
        expect((used.buttons&0x0080)&&!(used.buttons&0x1000)&&(used.buttons&0x0004),
            "Items Use keeps its native category and emits R3 after consuming the intermediate A input");
        std::istringstream overrideFile(
            "[horse]\nstance=press(a_touch)\nreload=hold(left_trigger_touch,400)\ngallop=disabled\n"
            "interact=release(y_touch)\nleft_click=press(left_stick_touch)\nright_click=press(right_stick_touch)\n"
            "[vehicle]\nweapon_or_call=hold(x_touch + left_grip,400)\nleft_click=disabled\n"
            "right_click=release(right_trigger_touch)\n[commands]\nconfirm=press(b_touch)\n"
            "[equipment]\nuse=press(right_thumbrest)\n");
        expect(bindings.load(overrideFile).empty(),"contextual prompt routes use validated touch and gesture overrides");
        expect(rewriteControlPrompt("<I=G=PAD_A> <I=G=PAD_B> <I=G=PAD_X> <I=G=PAD_Y> <I=G=PAD_L3> <I=G=PAD_R3>",
            bindings,ControlContext::horse).text=="[TOUCH A] [HOLD LT TOUCH] [UNBOUND] [RELEASE TOUCH Y] [L STICK TOUCH] [R STICK TOUCH]",
            "mounted prompts retain every remapped gesture, sensor and disabled action");
        expect(rewriteControlPrompt("<I=G=PAD_L1> <I=G=PAD_L3> <I=G=PAD_R3>",bindings,ControlContext::vehicle).text
                =="[HOLD L GRIP + TOUCH X] [UNBOUND] [RELEASE RT TOUCH]"
            &&rewriteControlPrompt("<I=G=PAD_R3>",bindings,ControlContext::commands).text=="[TOUCH B]"
            &&rewriteControlPrompt("<I=G=PAD_R3>",bindings,ControlContext::equipment).text=="[R THUMBREST]",
            "downstream native destinations show effective chords and touches rather than the physical source packet");
    }
    {
        constexpr std::array<std::string_view,10> sensors{
            "left_thumbrest","right_thumbrest","a_touch","b_touch","x_touch","y_touch",
            "left_stick_touch","right_stick_touch","left_trigger_touch","right_trigger_touch"};
        for(size_t n=0;n<sensors.size();++n){
            ControlBindings controls;PhysicalControls physical;
            physical.buttons[19+n]=1;
            expect(!controls.hasPhysicalIntent(physical),"an unbound capacitive touch does not request XR ownership");
            std::istringstream bind("[menus]\nconfirm=press("+std::string(sensors[n])+")\n");
            expect(controls.load(bind).empty(),"every capacitive ownership case uses a validated effective binding");
            GamepadOwnership owner;
            expect(owner.update(true,{},true,false),"an idle newly connected gamepad initially retains native ownership");
            expect(controls.hasPhysicalIntent(physical)&&!owner.update(true,{},true,controls.hasPhysicalIntent(physical)),
                "a bound thumb, face, stick or trigger touch can reclaim XR from the idle native owner");
            GamepadSample native{};native.buttons=0x1000;
            expect(owner.update(true,native,true,controls.hasPhysicalIntent(physical)),
                "live native gamepad input still takes priority over a touch-only XR request");
            physical.buttons[19+n]=0;
            expect(owner.update(true,{},true,controls.hasPhysicalIntent(physical)),
                "releasing the touch preserves the current native owner until a new XR edge");
            physical.buttons[19+n]=1;
            expect(!owner.update(true,{},true,controls.hasPhysicalIntent(physical)),
                "a fresh bound touch reclaims XR after native gamepad activity");
            std::istringstream disable("[menus]\nconfirm=disabled\n");
            expect(controls.load(disable).empty()&&!controls.hasPhysicalIntent(physical),
                "disabling the only touch binding removes that sensor's ownership request");
        }
        ControlBindings controls;PhysicalControls physical;
        for(size_t n=0;n<11;++n){
            physical={};physical.buttons[n]=.25f;
            expect(!controls.hasPhysicalIntent(physical),"physical buttons retain the strict ownership boundary");
            physical.buttons[n]=.251f;
            expect(controls.hasPhysicalIntent(physical),"ordinary buttons retain ownership independently of remapping");
        }
        for(size_t side=0;side<2;++side)for(size_t axis=0;axis<2;++axis)for(const float sign:{-1.f,1.f}){
            physical={};auto& stick=side?physical.rightStick:physical.leftStick;
            stick[axis]=sign*.25f;
            expect(!controls.hasPhysicalIntent(physical),"both stick directions retain the strict ownership boundary");
            stick[axis]=sign*.251f;
            expect(controls.hasPhysicalIntent(physical),"both native stick axes still request XR ownership");
        }
        for(size_t n=11;n<19;++n){
            physical={};physical.buttons[n]=1;
            expect(!controls.hasPhysicalIntent(physical),"derived direction channels cannot independently claim XR ownership");
        }
        std::istringstream touchBinding("[menus]\nconfirm=press(a_touch)\n");
        expect(controls.load(touchBinding).empty(),"touch threshold fixture is valid");
        physical={};physical.buttons[21]=.25f;
        expect(!controls.hasPhysicalIntent(physical),"bound touches retain the strict ownership threshold");
        physical.buttons[21]=.251f;
        expect(controls.hasPhysicalIntent(physical),"bound touches request ownership above the existing threshold");
    }
    {
        Fixture f;f.mode=ControlContext::horse;f.tick();
        f.input.buttons[7]=1;f.tick();f.input.buttons[3]=1;f.tick();
        expect(!f.active("horse.interact"),"mounted binocular chord consumes Y before it can dismount the player");
        f.tick(350);
        expect(f.active("gameplay.equip_binoculars")&&!f.active("horse.interact"),
            "the existing VR binocular equip gesture also works while riding");
        f.input={};f.tick();f.input.buttons[3]=1;f.tick();
        expect(f.active("horse.interact"),"ordinary mounted interaction survives binocular equip support");
    }
    {
        Fixture f;
        IdroidMenuPress press;
        auto sample=[&](bool open){return press.update(f.active("system.idroid"),false,open);};
        f.input.buttons[4]=1;f.tick();
        expect(!sample(true).sendStart,"holding Menu waits for the configured tap");
        f.input={};f.tick(300);
        const auto stow=sample(true);
        expect(stow.began&&stow.sendStart,"ordinary ACC stow reaches the seated player");
        f.tick(22);
        const auto held=sample(true);
        expect(!held.began&&held.sendStart,"START stays available until the seated player consumes it");
        f.tick(23);
        expect(f.active("system.idroid")&&!sample(false).sendStart,
            "stow at 45 ms consumes the remainder of the 100 ms Menu pulse");
        f.tick(23);
        expect(!sample(false).sendStart&&!sample(true).sendStart,
            "a delayed camera/menu update cannot reissue the original START");
        f.tick(33);
        expect(!f.active("system.idroid")&&!sample(false).sendStart,"neutral clears the previous press");
        f.input.buttons[4]=1;f.tick();f.input={};f.tick(120);
        const auto reopen=sample(false);
        expect(reopen.began&&reopen.sendStart&&!sample(true).sendStart,
            "the next deliberate tap can reopen immediately and cannot stow the new terminal");
        press.update(false,false,true);
        expect(!press.update(true,true,true).sendStart&&!press.update(true,false,true).sendStart,
            "closing Help cannot leak its consumed press into native START");
        press.update(false,false,std::nullopt);
        const auto field=press.update(true,true,std::nullopt);
        expect(field.began&&!field.sendStart&&!press.update(true,false,std::nullopt).sendStart,
            "UI-only and borrowed handsets consume the entire tap");
        press.update(false,false,std::nullopt);
        expect(press.update(true,false,std::nullopt).sendStart&&press.update(true,false,std::nullopt).sendStart,
            "native controls outside the cabin retain their full pulse");
        expect(!press.update(true,false,false).sendStart,"a pulse cannot follow a change of cabin ownership");
        press.update(false,false,true);
        press.update(true,false,true);
        press.observeCabinStart(false);
        expect(press.update(true,false,true).sendStart,"readiness can arrive after the start of a cabin press");
        press.observeCabinStart(true);
        press.observeCabinStart(false);
        expect(!press.update(true,false,true).sendStart,
            "a readiness gap after START cannot produce another press while the same terminal is open");
    }
    {
        IdroidBackRecovery recovery;
        expect(!recovery.update(true,true,true,100)&&!recovery.update(true,true,true,1000),
            "held Back at menu entry cannot dismiss a newly opened iDroid");
        recovery.update(true,false,true,1010);
        expect(!recovery.update(true,true,true,1020)&&!recovery.update(true,true,true,1200),
            "ordinary Back taps remain native submenu navigation");
        recovery.update(true,false,true,1210);
        recovery.update(true,true,true,1220);
        expect(!recovery.update(true,true,true,1969)&&recovery.update(true,true,true,1970)
            &&!recovery.update(true,true,true,2200),"held Back requests one native recovery after 750 ms");
        recovery.update(false,true,true,2210);recovery.update(true,true,true,2400);
        expect(!recovery.update(true,true,true,3400),"holding Back across close/reopen cannot close the new terminal");
        recovery.update(true,false,true,3410);recovery.update(true,true,true,3420);
        recovery.update(true,true,false,3800);recovery.update(true,true,true,4000);
        expect(!recovery.update(true,true,true,5000),"focus loss cancels recovery and requires fresh Back");
        recovery.update(true,false,true,5010);recovery.update(true,true,true,5020);
        expect(!recovery.update(true,true,true,50)&&!recovery.update(true,true,true,900),
            "clock reset cannot manufacture a held-Back recovery");
        Fixture original;original.mode=ControlContext::menus;original.tick();original.tick();
        original.input.buttons[1]=1;original.tick();
        expect(original.active("menus.back"),
            "original right B still sends native Back without a new binding");
        original.input={};original.tick();original.input.buttons[4]=1;original.tick();
        original.input={};original.tick(120);
        expect(original.active("system.idroid")&&!original.active("system.pause"),
            "original left Menu tap still opens iDroid");
        expect(freshHandheldIdroidOpenRequest({4,100},4,1099)
            &&!freshHandheldIdroidOpenRequest({4,100},5,1099)
            &&!freshHandheldIdroidOpenRequest({4,100},4,1101)
            &&!freshHandheldIdroidOpenRequest({4,100},4,99)
            &&!freshHandheldIdroidOpenRequest({},4,100),
            "queued handheld opening cannot cross camera ownership, expiry or clock reset");
        HandheldIdroidOpenQueue openings;
        openings.request(4,100);
        const auto waiting=openings.pending();
        expect(openings.pending().time==100&&openings.pending().revision==waiting.revision
            &&freshHandheldIdroidOpenRequest(waiting,4,1099),
            "a rig publication gap retains the original request and deadline without executing it");
        expect(openings.consume(waiting)&&!openings.consume(waiting)&&!openings.pending().time,
            "a ready native owner claims one opening exactly once");
        openings.request(4,200);const auto cancelled=openings.pending();
        openings.request(0,210);
        expect(!openings.consume(cancelled)&&!openings.pending().time,
            "cancellation during a rig gap cannot resurrect the old tap");
        openings.request(4,220);const auto older=openings.pending();
        openings.request(4,230);const auto newer=openings.pending();
        expect(!openings.consume(older)&&openings.pending().revision==newer.revision
            &&openings.consume(newer),
            "a newer tap wins over an older native job even within the same activation");
        openings.request(4,300);const auto expired=openings.pending();
        expect(!freshHandheldIdroidOpenRequest(expired,4,1301)&&openings.consume(expired)
            &&!openings.pending().time,
            "expiry discards a waiting request without extending its deadline");
        publishHandheldIdroidOwner(1234,4);
        expect(handheldIdroidOwned(1234,4)&&!handheldIdroidOwned(1235,4)&&!handheldIdroidOwned(1234,5),
            "UI-only device lease belongs to its exact native player and VR activation");
        publishHandheldIdroidOwner(0,0);
        expect(!handheldIdroidOwned(),"stow releases the UI-only device lease");
    }
    {
        GamepadSample menuInput{};
        menuInput.leftX=10000;menuInput.leftY=26000;
        menuInput.rightX=-13000;menuInput.rightY=19000;
        menuInput.buttons=0xffff;menuInput.leftTrigger=menuInput.rightTrigger=255;
        expect(cabinTitleGamepad(menuInput,true,false)==GamepadSample{},
            "walking and pressing buttons at the spatial rack cannot navigate or confirm the hidden title menu");
        GamepadSample tapeConfirm{};tapeConfirm.buttons=0x1000;
        expect(cabinTitleGamepad(menuInput,true,true)==tapeConfirm,
            "selecting Continue publishes only its native confirm while both sticks are held");
        expect(cabinTitleGamepad(menuInput,false,false)==menuInput,
            "ordinary menus and scripted gameplay keep their existing input outside the spatial rack");
        expect(cabinTitleGamepad(menuInput,true,false,true)==menuInput,
            "visible cabin title menu accepts the existing VR menu bindings without a cassette");
        expect(cabinTitleGamepad(menuInput,true,true,true)==menuInput,
            "a cassette pulse cannot replace input while the visible native menu owns controls");
    }
    {
        ControlBindings bindings;
        ControlAxisOwnership axes;
        PhysicalControls physical;
        uint64_t clock=100;
        const auto tick=[&](bool rack){
            const auto routed=axes.update(physical,static_cast<uint32_t>(rack));
            bindings.update(routed,ControlContext::menus,clock+=11,rack);
            return nativeMenuGamepad(bindings,routed,NativeMenuInput::menu);
        };
        tick(false);
        physical.leftStick={0,.85f};physical.rightStick={.9f,0};
        expect(tick(false).leftY>0,"visible title panel receives ordinary navigation");
        expect(tick(true)==GamepadSample{},"entering the physical rack requires both sticks to center");
        physical={};tick(true);
        physical.leftStick={0,-.8f};physical.rightStick={-.9f,0};
        physical.buttons[4]=1;tick(true);
        physical.buttons[4]=0;tick(true);
        expect(bindings.active("system.idroid"),"a bare Menu tap can still restore the native panel from the rack");
        expect(tick(false)==GamepadSample{},"a held walking stick cannot scroll the restored panel");
        physical={};tick(true);
        physical.buttons[0]=physical.buttons[1]=physical.buttons[7]=1;
        physical.buttons[10]=.3f;
        expect(tick(true)==GamepadSample{},"rack input cannot arm a hidden panel button or analog trigger");
        expect(tick(false)==GamepadSample{}&&tick(false)==GamepadSample{},
            "loss of rack focus with buttons held cannot confirm, cancel, change tabs or zoom");
        physical={};tick(false);
        physical.buttons[0]=1;
        expect(tick(false).buttons==0x1000,"a fresh A confirms after the rack handoff");
        physical={};tick(false);physical.buttons[1]=1;
        expect(tick(false).buttons==0x2000,"a fresh B cancels after the rack handoff");
        physical={};tick(false);
        std::istringstream custom("[menus]\nconfirm=press(a)\n");
        expect(bindings.load(custom).empty(),"remapped title confirmation is valid");
        tick(false);physical.buttons[0]=1;
        expect(tick(false).buttons==0x1000,"mapped confirm starts a native pulse");
        physical={};tick(true);
        expect(tick(false)==GamepadSample{},"a fast rack round trip discards the previous panel's pulse");
    }
    {
        ControlBindings bindings;PhysicalControls input;
        bindings.update(input,ControlContext::menus,100);
        bindings.update(input,ControlContext::menus,120);
        input.leftStick={.3f,.8f};input.rightStick={-.4f,.6f};input.buttons[0]=1;input.buttons[9]=input.buttons[10]=1;
        bindings.update(input,ControlContext::menus,140);
        const auto fallback=nativeMenuGamepad(bindings,input,NativeMenuInput::scriptedScene);
        expect(fallback.leftY>20000
            &&fallback.rightX<0&&fallback.rightY>0&&(fallback.buttons&0x1000),
            "scripted prologue retains native movement, look and held A without a tracked rig");
        const auto cinematic=nativeMenuGamepad(bindings,input,NativeMenuInput::cinematic);
        expect(cinematic.leftX==0&&cinematic.leftY==0&&cinematic.rightX==0&&cinematic.rightY==0
            &&cinematic.leftTrigger==0&&cinematic.rightTrigger==0&&(cinematic.buttons&0x1000),
            "native cutscenes preserve confirm while suppressing movement, look, and action triggers");
        const auto lessonMode=nativeSceneInputMode(false,true,true,false,false);
        const auto lesson=nativeMenuGamepad(bindings,input,lessonMode);
        expect(lessonMode==NativeMenuInput::cinematicLook&&lesson.rightX<0&&lesson.rightY>0
            &&lesson.leftX==0&&lesson.leftY==0&&lesson.leftTrigger==0&&lesson.rightTrigger==0,
            "hospital look lessons retain the native right stick without enabling movement or combat");
        const auto pauseMode=nativeSceneInputMode(true,true,false,false,false);
        const auto paused=nativeMenuGamepad(bindings,input,pauseMode);
        expect(pauseMode==NativeMenuInput::menu&&paused.leftY>20000&&paused.rightX<0
            &&paused.leftTrigger==255&&paused.rightTrigger==255,
            "Pause during a cutscene retains the visible menu's navigation and triggers");
        CinematicMenuNavigation menuDirection;
        GamepadSample rightMenu{};rightMenu.leftX=32767;rightMenu.buttons=0x1000;
        rightMenu.leftTrigger=71;rightMenu.rightTrigger=93;
        expect(!menuDirection.update(rightMenu,false,100),
            "ordinary menus and native gameplay cannot generate cinematic navigation");
        expect(!menuDirection.update(rightMenu,true,110),
            "entering cutscene Pause with a held stick cannot select Skip");
        menuDirection.update({},true,120);
        const auto rightChoice=menuDirection.update(rightMenu,true,130);
        expect(rightChoice==8&&rightMenu.buttons==0x1000&&rightMenu.leftX==32767
            &&rightMenu.leftTrigger==71&&rightMenu.rightTrigger==93,
            "a fresh direction leaves the native Confirm, axes and triggers unchanged");
        expect(!menuDirection.update(rightMenu,true,140)&&!menuDirection.update({},true,150)
            &&!menuDirection.update({},true,230),
            "held and released axes cannot duplicate a direction event");
        GamepadSample upMenu{};upMenu.leftY=32767;
        expect(menuDirection.update(upMenu,true,240)==1,
            "the vertical VR menu axis supplies native Up");
        upMenu.leftX=16000;upMenu.leftY=15000;
        expect(!menuDirection.update(upMenu,true,500),
            "menu-axis hysteresis requires centering before a new direction");
        menuDirection.update({},true,510);
        GamepadSample explicitDirection=rightMenu;explicitDirection.buttons|=4;
        expect(menuDirection.update(explicitDirection,true,520)==0xffff
            &&!menuDirection.update(rightMenu,true,530),
            "explicit personal D-pad bindings win and do not leave an inherited axis press");
        menuDirection.update({},true,540);
        menuDirection.update(rightMenu,true,550);
        expect(!menuDirection.update({},false,560)
            &&!menuDirection.update(rightMenu,true,570),
            "leaving the cutscene menu cancels navigation and requires neutral on the next owner");
        menuDirection.update({},true,580);menuDirection.update(rightMenu,true,590);
        expect(!menuDirection.update(rightMenu,true,10)
            &&!menuDirection.update(rightMenu,true,20),
            "clock reset cannot replay a held cutscene direction");
        ControlBindings remappedMenu;
        std::istringstream rightMenuAxis("[axes]\nmenu=right_stick\n");
        expect(remappedMenu.load(rightMenuAxis).empty(),"remapped cutscene menu fixture is valid");
        PhysicalControls remappedInput;
        remappedMenu.update(remappedInput,ControlContext::menus,100);
        remappedMenu.update(remappedInput,ControlContext::menus,120);
        CinematicMenuNavigation remappedDirection;remappedDirection.update({},true,120);
        remappedInput.rightStick={-1,0};remappedMenu.update(remappedInput,ControlContext::menus,140);
        const auto remappedPacket=nativeMenuGamepad(remappedMenu,remappedInput,NativeMenuInput::menu);
        expect(remappedDirection.update(remappedPacket,true,140)==4
            &&!remappedMenu.active("menus.dpad_left"),
            "cutscene compatibility follows the effective menu axis without changing an unbound D-pad action");
        CinematicMenuDirectionQueue directions;
        directions.publish(12,8,100);
        expect(!directions.take(12,0,1,110)&&!directions.take(12,0,2,110)
            &&!directions.take(12,0,9,110)&&!directions.take(12,1,15,110),
            "a cinematic direction never changes Confirm, Back, Start or another player's UI");
        expect(directions.take(12,0,14,110)==false&&directions.take(12,0,15,110)==true
            &&directions.take(12,0,15,111)==false,
            "only the matching native UI edge consumes a fresh direction exactly once");
        directions.publish(12,0,200);
        expect(directions.take(12,0,15,350)==false&&!directions.take(12,0,15,351),
            "neutral producer heartbeats do not extend the original 250 ms gesture deadline");
        directions.publish(12,4,400);directions.publish(12,8,410);
        expect(directions.take(12,0,14,420)==false&&directions.take(12,0,15,420)==true,
            "the newest fresh gesture replaces an unconsumed opposite direction");
        directions.publish(12,4,500);directions.publish(13,0,510);
        expect(!directions.take(12,0,14,520)&&!directions.take(13,0,14,520),
            "activation changes cancel pending cinematic directions");
        directions.publish(13,4,600);directions.publish(0,0,610);
        expect(!directions.take(13,0,14,620),"losing Pause ownership cancels its pending gesture");
        directions.publish(13,4,700);directions.publish(13,0xffff,710);
        expect(!directions.take(13,0,14,720),"an explicit personal D-pad action cancels the axis relay");
        directions.publish(13,4,800);directions.publish(13,1,810);
        expect(!directions.take(13,0,14,820),"a newer vertical gesture cancels an old horizontal choice");
        directions.publish(13,8,900);
        expect(!directions.take(13,0,15,899)&&!directions.take(13,0,15,1151),
            "future and stale producer samples cannot drive a native UI edge");
        directions.publish(13,4,1000);directions.publish(13,0,10);
        expect(!directions.take(13,0,14,20),"clock rewind cancels a pending UI gesture");
        ControlBindings handheldBindings;
        std::istringstream distinctMenuAxes("[axes]\nmove=right_stick\nmenu=left_stick\n");
        expect(handheldBindings.load(distinctMenuAxes).empty(),"handheld menu axis fixture is valid");
        const auto handheld=nativeMenuGamepad(handheldBindings,input,NativeMenuInput::liveIdroid);
        expect(handheld.leftX>0&&handheld.leftY>0,
            "handheld iDroid uses the configured menu axis even when gameplay movement is remapped");
        setHandheldMenuRoutingAvailable(true);
        PhysicalControls focusInput;
        expect(!bindings.heldModifier("system.idroid_focus",focusInput),"released iDroid focus leaves locomotion ownership");
        focusInput.buttons[7]=1;
        expect(bindings.heldModifier("system.idroid_focus",focusInput),"held left grip selects iDroid focus before context resolution");
        bindings.update({},ControlContext::menus,160);
        bindings.update(focusInput,ControlContext::menus,180);
        expect(!(nativeMenuGamepad(bindings,focusInput,NativeMenuInput::liveIdroid).buttons&0x100),
            "taking handheld focus does not also change the previous tab");
        expect(nativeMenuGamepad(bindings,focusInput,NativeMenuInput::menu).buttons&0x100,
            "ordinary Pause keeps its native left-grip previous tab");
        focusInput.buttons[5]=1;bindings.update(focusInput,ControlContext::menus,200);
        const auto previousTab=nativeMenuGamepad(bindings,focusInput,NativeMenuInput::liveIdroid);
        expect((previousTab.buttons&0x100)&&!(previousTab.buttons&0x40),
            "handheld previous-tab chord sends LB without a second stick-click operation");
        focusInput.buttons[5]=0;bindings.update(focusInput,ControlContext::menus,320);
        focusInput.rightStick={-.85f,0};bindings.update(focusInput,ControlContext::menus,340);
        const auto flickLeft=nativeMenuGamepad(bindings,focusInput,NativeMenuInput::liveIdroid);
        expect(flickLeft.buttons==0x100&&flickLeft.rightX==0&&flickLeft.rightY==0,
            "focused right-stick left flick sends only LB, without map motion");
        bindings.update(focusInput,ControlContext::menus,450);
        const auto heldLeft=nativeMenuGamepad(bindings,focusInput,NativeMenuInput::liveIdroid);
        expect(heldLeft.buttons==0&&heldLeft.rightX==0,
            "holding the tab direction cannot repeat or become map navigation after its pulse");
        focusInput.rightStick={};bindings.update(focusInput,ControlContext::menus,470);
        focusInput.rightStick={.85f,0};focusInput.leftStick={.4f,.6f};bindings.update(focusInput,ControlContext::menus,490);
        const auto flickRight=nativeMenuGamepad(bindings,focusInput,NativeMenuInput::liveIdroid);
        expect(flickRight.buttons==0x200&&flickRight.rightX==0&&flickRight.rightY==0
            &&flickRight.leftX>0&&flickRight.leftY>0,
            "right-stick next tab preserves focused left-stick list navigation under the same grip");
        focusInput.rightStick={};focusInput.leftStick={};bindings.update(focusInput,ControlContext::menus,600);
        focusInput.leftStick={0,.85f};bindings.update(focusInput,ControlContext::menus,620);
        expect(nativeMenuGamepad(bindings,focusInput,NativeMenuInput::liveIdroid).leftY>0,
            "focused left-stick list navigation works independently of right-stick tab flicks");
        focusInput.leftStick={};focusInput.buttons[8]=1;bindings.update(focusInput,ControlContext::menus,640);
        expect(nativeMenuGamepad(bindings,focusInput,NativeMenuInput::liveIdroid).buttons==0x200,
            "the existing right-grip page-loop binding remains available");
        focusInput.buttons[8]=0;
        focusInput.buttons[7]=0;focusInput.leftStick={.5f,.7f};focusInput.rightStick={.85f,0};
        bindings.update(focusInput,ControlContext::gameplay,660);
        expect(!bindings.heldModifier("system.idroid_focus",focusInput)
            &&!bindings.active("idroid.previous_tab")&&!bindings.active("idroid.next_tab")
            &&bindings.axis("axes.move",focusInput)==focusInput.leftStick,
            "released focus leaves the left movement stick and right turning stick outside iDroid tab routing");
        ControlBindings customPrevious;
        std::istringstream previousRemap("[idroid]\nprevious_tab=press(left_grip + a + right_trigger + right_stick_click + right_stick_up)\n");
        expect(customPrevious.load(previousRemap).empty(),"custom previous-tab chord fixture is valid");
        customPrevious.update({},ControlContext::menus,100);
        PhysicalControls previousInput;
        previousInput.buttons[7]=previousInput.buttons[0]=previousInput.buttons[10]=previousInput.buttons[6]=1;
        previousInput.buttons[1]=1;previousInput.rightStick={.4f,.85f};previousInput.leftStick={.3f,-.4f};
        customPrevious.update(previousInput,ControlContext::menus,120);
        const auto customTab=nativeMenuGamepad(customPrevious,previousInput,NativeMenuInput::liveIdroid);
        expect((customTab.buttons&0x100)&&!(customTab.buttons&(0x1000|0x80))&&customTab.rightTrigger==0
            &&customTab.rightX==0&&customTab.rightY==0&&(customTab.buttons&0x2000)&&customTab.leftX>0,
            "custom previous-tab chord consumes its face, click, trigger and both stick axes while preserving unrelated input");
        customPrevious.update(previousInput,ControlContext::menus,250);
        const auto heldTab=nativeMenuGamepad(customPrevious,previousInput,NativeMenuInput::liveIdroid);
        expect(!(heldTab.buttons&(0x100|0x1000|0x80))&&heldTab.rightTrigger==0&&heldTab.rightY==0,
            "expiry of a one-shot tab pulse cannot release its still-held inputs into other menu actions");
        previousInput.buttons[10]=.2f;
        customPrevious.update(previousInput,ControlContext::menus,260);
        expect(nativeMenuGamepad(customPrevious,previousInput,NativeMenuInput::liveIdroid).rightTrigger==0,
            "consumed analog trigger stays dormant until a full release");
        previousInput.buttons[10]=0;
        customPrevious.update(previousInput,ControlContext::menus,270);
        const auto partialTab=nativeMenuGamepad(customPrevious,previousInput,NativeMenuInput::liveIdroid);
        expect(!(partialTab.buttons&(0x1000|0x80))&&partialTab.rightY==0,
            "partial chord release cannot turn its remaining inputs into confirm or map movement");
        const auto ordinary=nativeMenuGamepad(customPrevious,previousInput,NativeMenuInput::menu);
        expect((ordinary.buttons&0x1000)&&(ordinary.buttons&0x80)&&ordinary.rightY>0,
            "iDroid chord consumption does not alter ordinary Pause mappings");
        customPrevious.update({},ControlContext::menus,300);
        previousInput={};previousInput.buttons[0]=1;previousInput.rightStick={0,.85f};
        customPrevious.update(previousInput,ControlContext::menus,320);
        const auto afterRelease=nativeMenuGamepad(customPrevious,previousInput,NativeMenuInput::liveIdroid);
        expect((afterRelease.buttons&0x1000)&&afterRelease.rightY>0,
            "fresh independent inputs work after the consuming chord is released");
        ControlBindings alternatives;
        std::istringstream alternativesFile("[idroid]\nprevious_tab=press(left_grip + a) | press(right_grip + b)\n");
        expect(alternatives.load(alternativesFile).empty(),"previous-tab alternatives fixture is valid");
        alternatives.update({},ControlContext::menus,100);
        PhysicalControls alternativeInput;alternativeInput.buttons[7]=alternativeInput.buttons[0]=alternativeInput.buttons[1]=1;
        alternatives.update(alternativeInput,ControlContext::menus,120);
        const auto alternativeTab=nativeMenuGamepad(alternatives,alternativeInput,NativeMenuInput::liveIdroid);
        expect((alternativeTab.buttons&0x100)&&(alternativeTab.buttons&0x2000)&&!(alternativeTab.buttons&0x1000),
            "only the active previous-tab alternative consumes its physical inputs");
        ControlBindings remappedFocus;std::istringstream focusRemap("[system]\nidroid_focus=right_grip\n");
        expect(remappedFocus.load(focusRemap).empty()&&!remappedFocus.heldModifier("system.idroid_focus",focusInput),
            "focus respects the effective personal modifier binding");
        focusInput.buttons[8]=1;
        expect(remappedFocus.heldModifier("system.idroid_focus",focusInput),"remapped grip can own iDroid focus");
        expect(handheldUiInputBlocked(HandheldMenuControl::locomotion,true)
            &&handheldUiInputBlocked(HandheldMenuControl::blocked,true)
            &&handheldUiInputBlocked(HandheldMenuControl::blocked,false)
            &&handheldUiInputBlocked(HandheldMenuControl::menu,false)
            &&!handheldUiInputBlocked(HandheldMenuControl::menu,true)
            &&!handheldUiInputBlocked(HandheldMenuControl::native,false),
            "UI is excluded during movement and waits for native focus acknowledgement without changing legacy input");
        const auto focusTime=steadyMilliseconds();
        publishHandheldMenuControl(HandheldMenuControl::locomotion,focusTime);
        acknowledgeHandheldMenuControl(HandheldMenuControl::locomotion,true,focusTime);
        expect(handheldMenuInputReady(),"native movement handoff acknowledges the current owner");
        publishHandheldMenuControl(HandheldMenuControl::menu,focusTime);
        expect(!handheldMenuInputReady(),"old movement acknowledgement cannot enable new menu input");
        acknowledgeHandheldMenuControl(HandheldMenuControl::locomotion,true,focusTime);
        expect(!handheldMenuInputReady(),"a concurrent old native transaction cannot acknowledge the new focus owner");
        acknowledgeHandheldMenuControl(HandheldMenuControl::menu,true,focusTime);
        expect(handheldMenuInputReady(),"current native pad exclusion enables deliberate menu input");
        expect(handheldMenuControl(focusTime+251)==HandheldMenuControl::native,
            "stale focus publication expires instead of keeping a dead XR owner");
        publishHandheldMenuControl(HandheldMenuControl::native,0);setHandheldMenuInputReady(false);
        setHandheldMenuRoutingAvailable(false);
        auto nativeLesson=fallback;constrainCinematicInput(nativeLesson,lessonMode);
        expect(nativeLesson.rightX==fallback.rightX&&nativeLesson.rightY==fallback.rightY
            &&nativeLesson.leftX==0&&nativeLesson.leftY==0&&nativeLesson.leftTrigger==0&&nativeLesson.rightTrigger==0,
            "native-button mode obeys the same look-lesson restrictions");
        auto nativePause=fallback;constrainCinematicInput(nativePause,pauseMode);
        expect(nativePause==fallback,"a cinematic cannot erase a native-button menu navigation sample");
        expect(nativeSceneInputMode(false,true,false,false,false)==NativeMenuInput::cinematic
            &&nativeSceneInputMode(false,false,false,true,false)==NativeMenuInput::scriptedScene,
            "movies and ordinary scripted gameplay retain distinct input policies");
        HospitalHeadLook headLesson;
        expect(headLesson.update({},true,1000,1,2)==std::array<float,2>{},"head look seeds a fresh native lesson without input");
        const Quat lookingUp{std::sin(.1f),0,0,std::cos(.1f)};
        const auto headLook=headLesson.update(lookingUp,true,1100,1,2);
        expect(headLook[1]>.5f&&std::abs(headLook[0])<.01f,"physical upward head motion reaches the native hospital input-history threshold");
        expect(headLesson.update(lookingUp,true,1230,1,2)[1]>.5f,"a held head gesture survives the native input averaging window");
        for(uint64_t time=1430;time<3300;time+=200)headLesson.update(lookingUp,true,time,1,2);
        expect(headLesson.update(lookingUp,true,3300,1,2)==std::array<float,2>{},"a held head gesture ends after its bounded native pulse");
        expect(headLesson.update({},false,3340,1,2)==std::array<float,2>{},"menu or tracking loss releases tutorial look");
        expect(headLesson.update(lookingUp,true,3400,2,2)==std::array<float,2>{},"a new tracking space never reuses old head motion");
        input={};bindings.update(input,ControlContext::menus,160);
        input.buttons[4]=1;bindings.update(input,ControlContext::menus,180);
        bindings.update(input,ControlContext::menus,740);
        expect(bindings.active("system.pause"),"scripted scene fallback preserves the ordinary Menu-hold pause binding");
    }
    {
        GamepadMailbox mailbox;
        GamepadSample confirm{};confirm.buttons=0x1000;
        bool fresh{};
        mailbox.publishExternal(confirm,true,1000);
        mailbox.publishExternal({},false,1001);
        const auto first=mailbox.read(1002,&fresh);
        expect(first&&*first==confirm&&fresh,"fast external confirm survives an immediate release");
        const auto second=mailbox.read(1003,&fresh);
        expect(second&&*second==GamepadSample{}&&fresh,"fast external release is observed after its confirm");
        GamepadSample held{};held.buttons=0x2000;
        mailbox.publishExternal(held,true,1010);
        expect(mailbox.read(1011,&fresh)&&*mailbox.read(1012)==held&&fresh,
            "fast external held input remains active until the next event");
        expect(mailbox.read(1411,&fresh)&&*mailbox.read(1411)==GamepadSample{}&&!fresh,
            "expired fast external input returns to the normal mailbox");
    }
    {
        ControlBindings controls;LiveControls live;PhysicalControls physical;
        bool preserve{};
        std::istringstream sizeEdit("[settings]\nenemy_marker_scale_percent=25\n");
        expect(live.stage(sizeEdit).empty(),"marker-size edit validates");
        physical.buttons[7]=1;
        expect(!live.apply(controls,physical,&preserve)&&!preserve,"visual edits still wait for grip release");
        physical={};
        expect(live.apply(controls,physical,&preserve)&&preserve,"marker resize preserves the equipped optic and presentation owner");
        std::istringstream wristEdit("[settings]\nmanual_reload=2\n");
        expect(live.stage(wristEdit,"settings.manual_reload").empty()&&live.apply(controls,physical,&preserve)
            &&preserve&&controls.setting("settings.manual_reload")==2,"one wrist tap keeps the panel open");
        std::istringstream externalEdit("[settings]\nmanual_reload=1\n");
        expect(live.stage(externalEdit).empty()&&live.apply(controls,physical,&preserve)&&!preserve,
            "a subsequent file edit does not inherit the wrist exemption");
        std::istringstream concurrentEdit("[settings]\nmanual_reload=0\nbody_draw=0\n");
        expect(live.stage(concurrentEdit,"settings.manual_reload").empty()&&live.apply(controls,physical,&preserve)
            &&!preserve,"an unrelated setting still resets the presentation");
        std::istringstream mixedEdit("[settings]\nenemy_marker_scale_percent=60\nturn_mode=snap\n");
        expect(live.stage(mixedEdit).empty()&&live.apply(controls,physical,&preserve)&&!preserve,"mixed routing and visual edits retain the normal reset");
        std::istringstream resetEdit("[settings]\nturn_mode=native_smooth\n");
        expect(live.stage(resetEdit).empty()&&live.apply(controls,physical),"restore routing defaults for neutral-input checks");
        std::istringstream file("[settings]\nturn_mode=snap\n");
        expect(live.stage(file).empty()&&live.pending(),"valid complete edit waits away from active bindings");
        physical.buttons[10]=1;
        expect(!live.apply(controls,physical)&&controls.setting("settings.turn_mode")==1,"live edit cannot interrupt a held trigger");
        physical={};physical.leftStick={.2f,0};
        expect(!live.apply(controls,physical),"live edit waits for left stick neutral");
        physical={};physical.rightStick={0,-.2f};
        expect(!live.apply(controls,physical),"live edit waits for right stick neutral");
        physical={};physical.buttons[7]=.1f;
        expect(!live.apply(controls,physical),"live edit waits for analog grip release below action threshold");
        physical={};physical.buttons[0]=std::numeric_limits<float>::quiet_NaN();
        expect(!live.apply(controls,physical),"invalid physical state cannot accept a live edit");
        physical={};
        expect(live.apply(controls,physical)&&!live.pending()&&controls.setting("settings.turn_mode")==0,"neutral input atomically applies an explicit snap-turn selection");
        controls.update(physical,ControlContext::gameplay,100);
        expect(!controls.active("gameplay.fire_or_cqc")&&!controls.active("system.pause"),"live replacement cannot manufacture an action");
        physical.buttons[10]=1;controls.update(physical,ControlContext::gameplay,111);
        expect(controls.active("gameplay.fire_or_cqc"),"fresh press works immediately after live replacement");
        std::istringstream valid("[settings]\nturn_mode=off\n"),invalid("[gameplay]\ndive=press(y)\n");
        expect(live.stage(valid).empty()&&!live.stage(invalid).empty()&&!live.pending(),"new invalid edit cancels an older queued valid edit");
        expect(!live.apply(controls,{})&&controls.setting("settings.turn_mode")==0,"invalid live edit preserves the last working layout instead of defaults");
        std::istringstream defaults("; remove overrides\n");
        expect(live.stage(defaults).empty()&&live.apply(controls,{})&&controls.setting("settings.turn_mode")==1,"deleting an override restores smooth turning without enabling snap");
    }
    {
        Fixture f;
        expect(f.controls.setting("settings.hud_mode")==1,"binocular-only recon is the default");
        expect(f.controls.setting("settings.binocular_pitch_degrees")==-90,"binoculars tilt down ninety degrees into the palm by default");
        expect(f.controls.setting("settings.binocular_auto_mark")==1&&f.controls.setting("settings.binocular_mark_dwell_ms")==650,
            "binocular observation acquires visible people with a configurable dwell");
        expect(f.controls.setting("settings.binocular_actor_glow")==1,"native recon body glow is enabled within the selected HUD view by default");
        expect(f.load("[settings]\nbinocular_actor_glow=0\n")&&f.controls.setting("settings.binocular_actor_glow")==0,
            "native recon body glow can be disabled independently of target acquisition");
        expect(!f.load("[settings]\nbinocular_actor_glow=2\n")&&f.controls.setting("settings.binocular_actor_glow")==0,
            "invalid recon glow setting preserves the last working preference");
        expect(f.load("[settings]\nbinocular_auto_mark=0\nbinocular_mark_dwell_ms=1200\n")
            &&f.controls.setting("settings.binocular_auto_mark")==0&&f.controls.setting("settings.binocular_mark_dwell_ms")==1200,
            "automatic binocular marking can be disabled and retimed");
        expect(!f.load("[settings]\nbinocular_mark_dwell_ms=0\n"),"automatic dwell cannot become an accidental instant mark");
        expect(f.load("[settings]\nhud_mode=binoculars_only\n")&&f.controls.setting("settings.hud_mode")==1,
            "binocular-only world HUD is configurable");
        expect(f.load("[settings]\nhud_mode=off\n")&&f.controls.setting("settings.hud_mode")==2,
            "world HUD can be disabled independently of wrist controls");
        expect(!f.load("[settings]\nhud_mode=guess\n")&&f.controls.setting("settings.hud_mode")==2,
            "invalid HUD preference keeps the previous configuration");
    }
    {
        Fixture f;
        expect(f.load("[gameplay]\nrun=left_stick_click\nstance=a\nreload=tap(left_grip + b,300)\npickup_carry=b\nswitch_weapon=press(right_grip + right_stick_click)\nzoom=press(right_stick_up)\nequip_binoculars=hold(left_grip + y,300)\n"),
            "Quest3 tester direct-B pickup, A stance and grip-R3 switch layout is valid");
        f.tick();f.input.buttons[1]=1;f.tick();f.tick(1000);
        expect(f.active("gameplay.pickup_carry")&&!f.active("gameplay.reload")&&!f.active("gameplay.equip_binoculars"),
            "tester direct B retains native pickup hold without reload or binoculars");
        f.input={};f.tick();f.input.buttons[8]=1;f.tick();f.input.buttons[6]=1;f.tick();
        expect(f.active("gameplay.switch_weapon")&&!f.active("gameplay.dive"),"tester ready-grip R3 switch consumes Dive");
        expect(f.load("[gameplay]\nswitch_weapon=press(right_grip + x)\n"),
            "X is not forbidden in gameplay chords when Commands opens on bare X");
        f.input={};f.tick();f.input.buttons[8]=1;f.tick();f.input.buttons[2]=1;f.tick();
        expect(f.active("gameplay.switch_weapon")&&!f.active("commands.open"),
            "a gameplay X chord suppresses Commands opening in its actual gameplay context");
    }
    {
        Fixture f;f.mode=ControlContext::gameplay;f.tick();
        f.input.rightStick={0,1};f.tick();
        expect(f.active("gameplay.zoom")&&!f.active("gameplay.run"),"right-stick up is the native weapon-scope zoom");
        f.input={};f.tick();f.input.buttons[5]=1;f.tick();f.tick(700);
        expect(f.active("gameplay.run")&&!f.active("gameplay.zoom"),"left-stick click holds native sprint without zoom");
        f.input={};f.tick();f.mode=ControlContext::binoculars;f.tick();
        f.input.rightStick={0,1};f.tick();
        expect(f.active("binoculars.run")&&!f.active("binoculars.zoom"),"right-stick up runs with binoculars without zoom");
        f.input={};f.tick();f.input.buttons[5]=1;f.tick();
        expect(f.active("binoculars.zoom")&&!f.active("binoculars.run"),"binocular left-stick click zooms without sprinting");
        expect(f.controls.setting("settings.turn_mode")==1,"snap turning is opt-in; the default uses native smooth turning");
        expect(f.load("[settings]\nturn_mode=snap\n")&&f.controls.setting("settings.turn_mode")==0,
            "snap turning remains an explicit selectable option");
        expect(f.load("[settings]\nturn_mode=native_smooth\n")&&f.controls.setting("settings.turn_mode")==1,
            "native smooth turn has a readable config name");
        expect(f.load("[settings]\nturn_mode=off\n")&&f.controls.setting("settings.turn_mode")==2,
            "stick turning can be disabled entirely");
        expect(!f.load("[settings]\nturn_mode=guess\n"),"invalid turning mode is explained instead of guessed");
        NativeSmoothTurn smooth;
        expect(!smooth.update(1,0,true),"held stick cannot turn on mode entry");
        smooth.update(0,0,true);
        expect(smooth.update(.5f,0,true)==16383&&smooth.update(.5f,0,true)==16383
            &&smooth.update(-1,0,true)==-32767,"native smooth yaw stays analog and continuous in both directions");
        expect(!smooth.update(.5f,-1,true)&&!smooth.update(.5f,0,true),"stance gesture consumes turning until centered");
        smooth.update(0,0,true);expect(!smooth.update(1,0,false)&&!smooth.update(1,0,true),"menu/focus transition cannot leak smooth turning");
    }
    {
        uint16_t allButtons{};
        for(const auto& button:nativeButtonDefinitions()){
            expect((allButtons&button.mask)==0&&!button.binding.empty()&&button.binding!="disabled",
                "every native button has one distinct non-disabled default mapping");
            allButtons|=button.mask;
        }
        expect(allButtons==0xf3ff,"all fourteen game-facing XInput button bits are covered");
        for(const auto context:{ControlContext::gameplay,ControlContext::equipment,ControlContext::commands,
            ControlContext::binoculars,ControlContext::menus,ControlContext::horse,ControlContext::vehicle}){
            NativeFixture f;f.normalContext=context;f.tick();f.enter();
            expect(f.native.selected()&&f.output.exclusive,"complete native buttons can be entered from every VR/game context");
            expect(!f.controls.active("gameplay.fire_or_cqc")&&!f.controls.active("equipment.open")
                &&!f.controls.active("commands.open")&&!f.controls.active("system.pause"),
                "native button mode has exclusive ownership instead of duplicate VR actions");
        }
    }
    {
        NativeFixture f;f.normalContext=ControlContext::menus;f.neutral();
        const auto sample=[&](uint64_t elapsed=11){
            const bool rack=!f.native.exclusive();
            f.controls.update(f.input,f.native.selected()?ControlContext::nativeButtons:ControlContext::menus,
                f.time+=elapsed,rack);
            f.output=f.native.update(f.controls,f.input);
            if(f.output.changed)f.controls.suspend();
            return cabinTitleGamepad(f.output.gamepad,true,true,f.output.exclusive);
        };
        f.input.buttons[4]=f.input.buttons[0]=1;
        sample();
        expect(sample(550)==GamepadSample{}&&f.native.exclusive(),
            "entering Native Buttons from the rack suppresses an overlapping cassette pulse");
        f.input={};f.input.buttons[7]=1;
        expect(sample()==GamepadSample{},"native title controls wait for a held grip to release");
        f.input={};sample();sample();
        f.input.leftStick={.5f,0};f.input.buttons[7]=1;
        const auto pad=sample();
        expect(pad.leftX==16383&&pad.buttons==0x0100,
            "Native Buttons retains its own grip and stick on the title panel");
        f.input={};sample();
        f.input.buttons[4]=f.input.buttons[0]=1;sample();sample(550);
        expect(!f.native.selected()&&f.native.exclusive()&&sample()==GamepadSample{},
            "returning to the rack requires neutral input before the next physical interaction");
    }
    {
        NativeFixture f;f.enter();
        struct ButtonCase {unsigned physical;uint16_t expected;};
        const std::array<ButtonCase,8> buttons{{
            {0,0x1000},{1,0x2000},{2,0x4000},{3,0x8000},{7,0x0100},{8,0x0200},{5,0x0040},{6,0x0080}}};
        for(const auto [physical,expected]:buttons){
            f.neutral();f.input.buttons[physical]=1;f.tick();
            expect(f.output.gamepad.buttons==expected,"default native face/shoulder/click sends its exact native bit");
            f.tick(1200);
            expect(f.output.gamepad.buttons==expected,"native button holds are not shortened into reload/zoom/menu pulses");
            f.neutral();expect(f.output.gamepad.buttons==0,"native button release reaches the game");
        }
        for(const auto [grip,expected]:std::array<ButtonCase,2>{{{7,0x0010},{8,0x0020}}}){
            f.neutral();f.input.buttons[4]=1;f.tick();f.input.buttons[grip]=1;f.tick();f.tick(1200);
            expect(f.output.gamepad.buttons==expected,"native Start/Back hold has no shoulder or system-menu duplicate");
        }
        f.neutral();f.input.buttons[9]=.35f;f.input.buttons[10]=.8f;
        f.input.leftStick={.4f,-.6f};f.input.rightStick={-.7f,.25f};f.tick();
        expect(f.output.gamepad.leftTrigger==89&&f.output.gamepad.rightTrigger==204,
            "both native triggers retain partial pressure for native CQC/charge/pedals");
        expect(f.output.gamepad.leftX==13106&&f.output.gamepad.leftY==-19660
            &&f.output.gamepad.rightX==-22936&&f.output.gamepad.rightY==8191,
            "both native sticks retain all four signed analog axes without VR turning interception");
        f.input.buttons[7]=f.input.buttons[6]=1;f.tick();f.tick(1400);
        expect(f.output.gamepad.buttons==0x0180&&f.output.gamepad.leftTrigger==89&&f.output.gamepad.rightTrigger==204,
            "native CQC/aim, Call and R3 confirmation can be held together independently");
    }
    {
        NativeFixture f;f.enter();
        struct Direction {float x,y;uint16_t expected;};
        for(const auto direction:std::array<Direction,4>{{{0,1,1},{0,-1,2},{-1,0,4},{1,0,8}}}){
            f.neutral();f.input.buttons[4]=1;f.tick();
            expect(!f.output.gamepad.buttons,"native D-pad modifier alone selects nothing");
            f.input.rightStick={direction.x,direction.y};f.tick();
            expect(f.output.gamepad.buttons==direction.expected&&f.output.gamepad.rightX==0&&f.output.gamepad.rightY==0,
                "native D-pad chooses the requested category without moving the native camera");
            f.input.rightStick={};f.tick();f.input.rightStick={.5f,-.5f};f.tick();
            expect(f.output.gamepad.buttons==direction.expected&&f.output.gamepad.rightX==16383&&f.output.gamepad.rightY==-16383,
                "native D-pad remains held while the independently centered right stick browses cards");
            f.tick(1700);expect(f.output.gamepad.buttons==direction.expected,"D-pad hold lasts as long as its modifier");
            f.neutral();expect(!f.output.gamepad.buttons,"releasing native D-pad modifier releases the category");
        }
        f.input.rightStick={1,0};f.tick();f.input.buttons[4]=1;f.tick();
        expect(!f.output.gamepad.buttons&&!f.output.gamepad.rightX,"held camera direction cannot preselect a native D-pad category");
    }
    {
        NativeFixture f;
        f.input.buttons[4]=f.input.buttons[0]=f.input.buttons[10]=1;f.tick();f.tick(550);
        expect(f.output.changed&&f.native.selected()&&f.output.gamepad==GamepadSample{},"mode entry releases the game before routing native buttons");
        f.input.buttons[4]=f.input.buttons[0]=0;f.tick();f.tick(500);
        expect(f.output.gamepad==GamepadSample{},"held trigger cannot fire when the input layout changes");
        f.neutral();f.input.buttons[10]=1;f.tick();expect(f.output.gamepad.rightTrigger==255,"fresh native trigger works after mode-entry release");
        f.native.suspend();f.controls.suspend();f.tick();
        expect(f.native.selected()&&f.output.gamepad==GamepadSample{},"focus loss keeps chosen layout but releases every native input");
        f.neutral();f.input.buttons[4]=f.input.buttons[0]=1;f.tick();f.tick(550);
        expect(!f.native.selected()&&f.output.exclusive&&f.output.gamepad==GamepadSample{},"mode exit consumes the toggle instead of leaking normal quick-switch");
        f.neutral();expect(!f.output.exclusive,"normal VR layout resumes after neutral mode exit");
    }
    {
        NativeFixture f;
        std::istringstream config("[native]\ndpad_hold=disabled\ndpad_up=y\ny=menu + right_stick_up\n[axes]\nnative_move=right_stick\nnative_look=left_stick\n");
        expect(f.controls.load(config).empty(),"native buttons and both stick roles are configurable without source edits");
        f.tick();f.enter();f.input.buttons[3]=1;f.input.leftStick={.2f,.3f};f.input.rightStick={-.4f,-.5f};f.tick();
        expect(f.output.gamepad.buttons==1&&f.output.gamepad.leftX==-13106&&f.output.gamepad.rightX==6553,
            "direct remapped D-pad works without its default hold modifier and both remapped axes apply");
        f.input.buttons[3]=0;f.tick();expect(!f.output.gamepad.buttons,"direct D-pad release is not latched without its modifier");
    }
    {
        Fixture f;
        expect(f.load("[gameplay]\nnative_dpad_up=press(right_grip + x)\n"),"direct native weapon actions accept a deliberate chord");
        f.tick();f.input.buttons[8]=1;f.tick();f.input.buttons[2]=1;f.tick();
        expect(f.active("gameplay.native_dpad_up")&&f.active("gameplay.ready_weapon")&&!f.active("commands.open"),
            "native D-pad chord keeps weapon ready without opening Commands");
        f.tick(101);expect(!f.active("gameplay.native_dpad_up"),"direct native action has one bounded press");
        f.input.buttons[2]=0;f.tick();expect(!f.active("commands.open"),"chord release does not leak into Commands");
    }
    {
        Fixture f;
        expect(f.controls.setting("settings.weapon_aim_pitch_degrees")==-30
            &&f.controls.setting("settings.right_hand_pitch_degrees")==0
            &&f.controls.setting("settings.idroid_grip_pitch_degrees")==0,
            "reported firearm tilt is independent of controller and iDroid calibration");
        expect(f.load("[settings]\nweapon_aim_pitch_degrees=0\n")
            &&f.controls.setting("settings.weapon_aim_pitch_degrees")==0,
            "firearm pointing trim can be removed");
        expect(!f.load("[settings]\nweapon_aim_pitch_degrees=-91\n"),
            "firearm pitch rejects excessive rotations");
        Fixture legacy;
        expect(legacy.load("[settings]\nright_hand_pitch_degrees=-30\n")
            &&legacy.controls.setting("settings.right_hand_pitch_degrees")==-30
            &&legacy.controls.setting("settings.weapon_aim_pitch_degrees")==0,
            "existing right-hand pitch does not receive a second automatic correction");
        expect(legacy.load("[settings]\nright_hand_pitch_degrees=-10\nweapon_aim_pitch_degrees=-20\n")
            &&legacy.controls.setting("settings.weapon_aim_pitch_degrees")==-20,
            "explicit controller and firearm pitch adjustments retain their chosen values");
        expect(f.controls.setting("settings.wrist_picker_width_cm")==42,"native cards use the compact wrist width");
        expect(f.load("[settings]\nwrist_picker_width_cm=100\n"),"native picker width is configurable");
        expect(f.controls.setting("settings.wrist_picker_width_cm")==100,"maximum picker width is retained");
        expect(!f.load("[settings]\nwrist_picker_width_cm=101\n")&&!f.load("[settings]\nwrist_picker_width_cm=41\n"),
            "picker dimensions cannot escape their fitted envelope limits");
        expect(f.controls.setting("settings.idroid_screen_width_cm")==45,
            "iDroid defaults to a large 45 cm display");
        expect(f.load("[settings]\nidroid_screen_width_cm=45\n")
            &&f.controls.setting("settings.idroid_screen_width_cm")==45,
            "iDroid screen width is configurable without changing its aspect ratio");
        expect(!f.load("[settings]\nidroid_screen_width_cm=61\n")
            &&!f.load("[settings]\nidroid_screen_width_cm=19\n"),
            "iDroid screen width stays inside a bounded readable range");
        expect(f.load("[settings]\nidroid_screen_pitch_degrees=35\nidroid_screen_yaw_degrees=-20\nidroid_screen_roll_degrees=10\nidroid_screen_depth_cm=12\nidroid_screen_x_cm=6\nidroid_screen_y_cm=-3\n"),
            "iDroid size, angle and projection position can be fitted without changing controller calibration");
        expect(!f.load("[settings]\nidroid_screen_pitch_degrees=91\n")
            &&!f.load("[settings]\nidroid_screen_x_cm=21\n")&&!f.load("[settings]\nidroid_screen_depth_cm=21\n"),
            "iDroid fitting rejects unbounded angles and offsets");
        expect(f.load("[settings]\nidroid_grip_x_cm=2.5\nidroid_grip_y_cm=-3\nidroid_grip_z_cm=4\nidroid_grip_pitch_degrees=35\nidroid_grip_yaw_degrees=-20\nidroid_grip_roll_degrees=10\n")
            &&f.controls.setting("settings.idroid_grip_x_cm")==2.5f
            &&f.controls.setting("settings.idroid_grip_roll_degrees")==10,
            "iDroid-specific hand contact supports independent position and rotation calibration");
        expect(!f.load("[settings]\nidroid_grip_x_cm=16\n")
            &&!f.load("[settings]\nidroid_grip_roll_degrees=91\n"),
            "iDroid hand calibration rejects excessive reach and wrist rotation");
    }
    {
        const auto touch=controllerFaceLayout("/interaction_profiles/meta/touch_controller_plus");
        const auto simple=controllerFaceLayout("/interaction_profiles/khr/simple_controller");
        const auto vive=controllerFaceLayout("/interaction_profiles/htc/vive_controller");
        expect(touch==ControllerFaceLayout::standard&&simple==ControllerFaceLayout::simple&&vive==ControllerFaceLayout::triggerMenu,
            "active controller profile selects its own face layout");
        expect(isolatedFaceButtons({touch,touch},{},{true,true},{true,true})==std::array<bool,4>{},
            "Touch trigger/select fallback cannot synthesize A, B, X or Y");
        expect(isolatedFaceButtons({touch,touch},{true,false,true,false},{true,true},{true,true})==std::array<bool,4>{true,false,true,false},
            "real A/X remain usable with simultaneous trigger pulls");
        expect(isolatedFaceButtons({simple,simple},{},{true,true},{})==std::array<bool,4>{true,true,false,false},
            "simple-controller select keeps its declared confirm/back behavior");
        expect(isolatedFaceButtons({vive,vive},{true,true,true,true},{false,true},{false,true})==std::array<bool,4>{true,true,false,false},
            "legacy trigger/menu fallbacks are limited to their active layout");
        Fixture f;f.mode=ControlContext::menus;f.tick();f.input.buttons[10]=1;f.tick();
        expect(f.active("menus.right_trigger")&&!f.active("menus.confirm"),"firing in native fallback does not request stance/confirm");
    }
    {
        Fixture f;f.mode=ControlContext::menus;
        expect(f.load("[menus]\ndpad_up=press(right_stick_up)\ndpad_down=right_stick_down\n"),
            "native D-pad directions are configurable for adapter-independent gameplay");
        f.tick();f.input.rightStick[1]=1;f.tick();
        expect(f.active("menus.dpad_up")&&!f.active("gameplay.run"),
            "native D-pad does not also activate tracked running");
        f.tick(150);expect(!f.active("menus.dpad_up"),"configured D-pad press ends after its native-safe pulse");
        f.input.rightStick[1]=0;f.tick();f.input.rightStick[1]=-1;f.tick();
        expect(f.active("menus.dpad_down"),"native D-pad can be held to open native equipment cards");
    }
    {
        const auto* tpp=gameTarget(gameTargets[0].sha256);
        const auto* gz=gameTarget(gameTargets[1].sha256);
        expect(tpp&&tpp->nativeAdapter&&tpp->executable==L"mgsvtpp.exe","TPP keeps its own native adapter");
        expect(gz&&!gz->nativeAdapter&&gz->executable==L"MgsGroundZeroes.exe","GZ cannot use TPP native patches");
        expect(!gameTarget("unknown")&&!gameTarget(""),"unknown executables cannot enable a game adapter");
    }
    {
        Fixture f;f.input.buttons[1]=1;f.tick();f.tick(650);
        expect(f.active("gameplay.pickup_carry")&&!f.active("gameplay.equip_binoculars")&&!f.active("gameplay.reload"),
            "bare B holds native pickup without binocular/reload leakage");
        f.tick(700);expect(f.active("gameplay.pickup_carry"),"pickup remains down beyond a one-shot pulse");
        f.input.buttons[1]=0;f.tick();
        expect(!f.active("gameplay.reload")&&!f.active("gameplay.equip_binoculars"),"pickup release consumes no other actions");
        f.input.buttons[8]=1;f.tick();f.input.buttons[6]=1;f.tick();
        expect(f.active("gameplay.switch_weapon")&&f.active("gameplay.ready_weapon")&&!f.active("gameplay.dive"),
            "right grip plus R3 requests weapon switch while keeping the weapon ready");
    }
    {
        GamepadSample pad{0,255,255,1234,4321};bool ready=true;
        applyOnFootActions(pad,ready,{false,false,true});
        expect((pad.buttons&0x4000)&&!pad.leftTrigger&&!pad.rightTrigger&&!ready&&pad.leftX==1234&&pad.leftY==4321,
            "dive lowers aim and attack while preserving travel direction");
        pad={0,255,255};ready=true;applyOnFootActions(pad,ready,{false,false,false,true});
        expect((pad.buttons&0x2000)&&!pad.leftTrigger&&!pad.rightTrigger&&!ready,"pickup/carry holds native B with weapon lowered");
        pad={0,255,0};ready=true;applyOnFootActions(pad,ready,{false,false,false,false,true});
        expect((pad.buttons&0x4000)&&pad.leftTrigger==255&&ready,"weapon-switch retains aim");
        pad={};ready=false;applyOnFootActions(pad,ready,{false,false,false,false,true});
        expect(!(pad.buttons&0x4000),"weapon-switch without ready cannot become a dive");
        pad={};ready=false;applyOnFootActions(pad,ready,{false,true,true});
        expect((pad.buttons&0x5000)==0x4000,"simultaneous stance and dive chooses dive only");
        RigInput rig;rig.update({},false,false,TravelMode::onFoot,100);
        rig.requireAttackRelease();const auto held=rig.update({0,0,255},false,true,TravelMode::onFoot,110);
        expect(!held.gamepad.rightTrigger,"action completion cannot fire a still-held trigger");
        rig.update({},false,true,TravelMode::onFoot,120);
        expect(rig.update({0,0,255},false,true,TravelMode::onFoot,130).gamepad.rightTrigger==255,
            "release and a fresh trigger restore shooting");
    }
    {
        ControlBindings controls;EquipmentLabels labels{};
        constexpr std::array<std::string_view,4> actions{"equipment.primary","equipment.secondary","equipment.support","equipment.items"};
        for(size_t i=0;i<actions.size();++i){const auto label=controls.label(actions[i]);strcpy_s(labels[i].data(),labels[i].size(),label.c_str());}
        const auto preview=makeWristSelectorImage(labels);
        expect(preview.width==1440&&preview.height==320&&preview.bgra.size()==1440*320,"four-category bar has a complete readable image");
        expect(controls.label("equipment.primary")=="R STICK UP"&&controls.label("equipment.items")=="R STICK LEFT",
            "selector captions come from the active bindings");
        for(size_t n=0;n<4;++n){
            unsigned lightPixels{};
            for(size_t y=87;y<145;++y)for(size_t x=16+n*356;x<356+n*356;++x)
                if((preview.bgra[y*1440+x]&0x00ffffffu)>0x00b0b0b0u)++lightPixels;
            expect(lightPixels>500,"every category has visible title pixels");
        }
        const auto kit=makeWristKitImage({KitPage::settings,KitKey::reload,{true,1,true,true}});
        expect(kit.width==kitWidth&&kit.height==kitHeight&&kit.bgra.size()==kitWidth*kitHeight,"complete wrist switch surface");
        if(argc==3&&(std::string_view(argv[1])=="--selector-image"||std::string_view(argv[1])=="--kit-image")){
            const auto& output=std::string_view(argv[1])=="--kit-image"?kit:preview;
            BITMAPFILEHEADER file{};file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(BITMAPINFOHEADER);
            file.bfSize=file.bfOffBits+static_cast<DWORD>(output.bgra.size()*4);
            BITMAPINFOHEADER info{};info.biSize=sizeof(info);info.biWidth=static_cast<LONG>(output.width);
            info.biHeight=-static_cast<LONG>(output.height);info.biPlanes=1;info.biBitCount=32;
            std::ofstream out(argv[2],std::ios::binary);out.write(reinterpret_cast<const char*>(&file),sizeof(file));
            out.write(reinterpret_cast<const char*>(&info),sizeof(info));
            out.write(reinterpret_cast<const char*>(output.bgra.data()),static_cast<std::streamsize>(output.bgra.size()*4));
            expect(bool(out),"selector image written");
        }
    }
    {
        WristKit kit;
        KitInput input{true,11,1,1000,{{},{-.04f,-.21f,-.47f}},{},
            {Pose{{},{-.032f,0,0}},Pose{{},{.032f,0,0}}},{},{true,1,true,true}};
        const auto rolled=kitPanel(KitPage::tab,{{.079f,-.51f,-.131f,-.846f},{-.059f,-.145f,-.361f}},{});
        expect(rolled.pose.position.y-.5f*rolled.heightMeters>-.06f&&rolled.pose.orientation.w>.999f,
            "rolled forearm tab above the status strip faces both eyes");
        auto touch=[&](KitKey key,float z){
            const auto panel=kitPanel(key==KitKey::open?KitPage::tab:KitPage::settings,input.wrist,input.head);
            const auto bounds=kitButton(key);
            const float x=((bounds.left+bounds.right)*.5f/panel.pixelWidth-.5f)*panel.widthMeters;
            const float y=(.5f-(bounds.top+bounds.bottom)*.5f/panel.pixelHeight)*panel.heightMeters;
            input.tip=compose(panel.pose,Pose{{},{x,y,z}}).position;
            input.time+=20;
            return kit.update(input);
        };
        const auto tap=[&](KitKey key){
            touch(key,.06f);touch(key,.025f);
            return touch(key,.004f);
        };
        for(int i=0;i<14;++i)expect(!touch(KitKey::open,0).pulse,"must first withdraw from the glass");
        expect(tap(KitKey::open).frame.page==KitPage::settings,"tap the left forearm tab");
        expect(touch(KitKey::reload,.03f).pointing>.99f&&touch(KitKey::reload,.20f).pointing==0,
            "other fingers fold near the screen and relax outside");
        for(int i=0;i<20;++i)expect(!touch(KitKey::reload,0).pulse,"no carry-through across surfaces");
        touch(KitKey::reload,.065f);touch(KitKey::reload,.019f);
        kit.interruptTouch();
        const auto joined=touch(KitKey::reload,.004f);
        expect(joined.frame.page==KitPage::settings&&!joined.pulse&&joined.change==KitKey::none,
            "short pose gap preserves the existing page without completing a partial press");
        touch(KitKey::reload,.065f);touch(KitKey::reload,.024f);
        const auto skipped=kit.betweenSamples(input.time+10,input.settings,false);
        expect(!skipped.pulse&&skipped.change==KitKey::none&&skipped.frame.page==KitPage::settings
            &&skipped.pointing>.99f,"a poll between skins can retain the menu but cannot press it");
        const auto finish=touch(KitKey::reload,.004f);
        expect(finish.change==KitKey::reload&&finish.pulse,"fresh index contact after a single missed skin");
        touch(KitKey::reload,.065f);touch(KitKey::reload,.024f);
        expect(kit.betweenSamples(input.time+56,input.settings,false).frame.page==KitPage::hidden,
            "a stale hand cannot hold the menu open");
        input.time+=56;
        expect(touch(KitKey::reload,.004f).change==KitKey::none,"an expired crossing needs a new approach");
        auto testTap=[&](KitKey key,int next){
            const auto result=tap(key);
            expect(result.pulse&&result.change==key&&result.value==next,"one setting at the requested switch");
            for(int i=0;i<8;++i)expect(touch(key,.004f).change==KitKey::none,"holding a finger never repeats a setting");
        };
        testTap(KitKey::chamber,2);input.settings.reload=2;
        testTap(KitKey::holsters,0);input.settings.holsters=false;
        testTap(KitKey::reload,0);input.settings.reload=0;
        expect(!tap(KitKey::chamber).pulse,"no chamber selection in button mode");
        testTap(KitKey::throwing,0);input.settings.throwing=false;
        testTap(KitKey::reload,2);input.settings.reload=2;
        testTap(KitKey::chamber,1);input.settings.reload=1;
        testTap(KitKey::holsters,1);
        input.pending=true;expect(!tap(KitKey::throwing).pulse,"cannot race a pending edit");
        input.pending=false;kit.saveFailed(input.time);
        expect(touch(KitKey::close,.06f).frame.saveFailed,"surface a declined setting save");
        expect(tap(KitKey::close).frame.page==KitPage::tab,"physical close returns to compact status");
        tap(KitKey::open);touch(KitKey::holsters,.051f);
        ++input.epoch;
        expect(touch(KitKey::holsters,.004f).frame.page==KitPage::hidden,"rebase cancels the pending tap");
        input.wrist.position.y=-.64f;
        for(int i=0;i<10;++i)expect(touch(KitKey::open,.055f).frame.page==KitPage::hidden,"lowering the arm stows the kit");
    }
    {
        bool selected=updateBinocularSelection(false,true,false,true);
        expect(selected,"equip input latches without requiring any hand pose");
        for(unsigned frame=0;frame<180;++frame)selected=updateBinocularSelection(selected,false,false,true);
        expect(selected,"no input or tracking-only interruption cannot cancel the selection");
        expect(!updateBinocularSelection(selected,false,true,true),"explicit stow clears the latch");
        expect(!updateBinocularSelection(selected,false,false,false),"leaving the supported gameplay context clears the latch");
    }
    {
        Fixture f;
        expect(f.load("; defaults\n"),"defaults have no conflicts");f.tick();
        f.input.buttons[1]=1;f.tick();
        expect(f.active("gameplay.pickup_carry")&&!f.active("gameplay.reload")&&!f.active("gameplay.equip_binoculars"),
            "bare B holds native pickup/carry without reload or binoculars");
        f.tick(700);expect(f.active("gameplay.pickup_carry"),"pickup remains down beyond a one-shot pulse");
        f.input={};f.tick();
        expect(!f.active("gameplay.reload")&&!f.active("gameplay.equip_binoculars"),"pickup release does not leak another action");
        f.input.buttons[7]=1;f.tick();f.input.buttons[1]=1;f.tick();
        expect(f.active("gameplay.support_grip")&&!f.active("gameplay.pickup_carry")&&!f.active("gameplay.reload"),
            "left grip plus B reserves the native reload chord");
        f.input={};f.tick();
        expect(f.active("gameplay.reload")&&!f.active("gameplay.pickup_carry"),"left grip plus B tap reloads on release");
        f.tick(101);expect(!f.active("gameplay.reload"),"reload pulse ends");
        f.input.buttons[7]=1;f.tick();f.input.buttons[1]=1;f.tick();f.tick(400);f.input={};f.tick();
        expect(!f.active("gameplay.reload"),"a long pickup chord does not become an accidental reload");
        f.input.buttons[7]=1;f.tick();f.input.buttons[3]=1;f.tick();f.tick(300);
        expect(f.active("gameplay.equip_binoculars")&&!f.active("gameplay.interact"),"left grip plus Y equips binoculars without context duplication");
        f.input={};f.tick();f.mode=ControlContext::binoculars;f.tick();
        f.input.buttons[1]=1;f.tick();
        expect(f.active("binoculars.stow"),"a fresh B press stows binoculars");
        f.input={};f.mode=ControlContext::gameplay;f.tick();
        expect(!f.active("gameplay.equip_binoculars")&&!f.active("gameplay.reload"),"stow input cannot leak into gameplay");
    }
    {
        Fixture f;f.input.buttons[7]=1;f.tick();f.input.buttons[4]=1;f.tick();
        expect(f.active("system.recenter")&&!f.active("system.idroid"),"grip plus Menu recenters without opening iDroid");
        f.tick(600);
        expect(!f.active("system.pause"),"recenter chord cannot also pause");
        f.input.buttons[7]=0;f.tick();f.input.buttons[4]=0;f.tick();
        expect(!f.active("system.idroid")&&!f.active("system.pause"),"releasing a chord consumes the simpler tap");
        f.input.buttons[7]=1;f.input.buttons[6]=1;f.tick();
        expect(f.active("gameplay.dive")&&!f.active("system.toggle_vr"),"right click dives without a hidden grip toggle");
        f.input.buttons[0]=1;f.input.buttons[2]=1;f.tick();
        expect(!f.active("gameplay.native_a")&&!f.active("gameplay.native_x"),"face buttons no longer duplicate stance or dive");
    }
    {
        Fixture f;f.input.buttons[9]=1;f.tick();f.mode=ControlContext::equipment;f.tick();
        expect(f.active("equipment.open"),"picker modifier persists across opening");
        expect(!f.active("equipment.primary"),"opening wrist waits without selecting a category");
        f.input.rightStick={0,1};f.tick();
        expect(f.active("equipment.primary")&&!f.active("gameplay.run"),"picker navigation does not sprint");
        f.input.buttons[2]=1;f.tick();
        expect(f.active("commands.open")&&f.active("commands.keep_open"),"X opens commands while preserving its hold");
        f.mode=ControlContext::commands;f.tick();
        expect(f.active("commands.keep_open")&&!f.active("equipment.primary"),"commands own navigation after opening");
        f.input.buttons[2]=0;f.tick();
        expect(!f.active("commands.keep_open"),"release closes commands");
    }
    {
        Fixture f;expect(f.load("[gameplay]\nrun=right_stick_up\nzoom=disabled\n"),"right-up sprint remains an explicit configurable option");f.tick();
        f.input.rightStick={0,1};f.tick();
        expect(f.active("gameplay.run"),"explicitly configured right stick up runs");
        f.mode=ControlContext::equipment;f.tick();
        expect(!f.active("equipment.primary"),"held run direction cannot select when the wrist opens");
        f.input.rightStick={};f.tick();f.input.rightStick={0,-1};f.tick();
        expect(f.active("equipment.secondary"),"fresh wrist direction selects");
        f.mode=ControlContext::gameplay;f.tick();
        expect(!f.active("gameplay.stance"),"held picker direction cannot go prone on closing");
        f.input.rightStick={};f.tick();f.input.rightStick={.8f,1};f.tick();
        expect(f.active("gameplay.run")&&!f.active("turn.right"),"diagonal stick does not run and snap simultaneously");
        f.input.rightStick={1,0};f.tick();
        expect(!f.active("turn.right"),"direction changes require centering");
        f.input.rightStick={};f.tick();f.input.rightStick={1,0};f.tick();
        expect(f.active("turn.right"),"fresh lateral flick snap turns");
    }
    {
        Fixture f;f.input.buttons[8]=1;f.input.buttons[10]=.8f;f.tick();
        f.input.buttons[2]=1;f.tick();f.mode=ControlContext::commands;f.tick();
        expect(f.active("gameplay.ready_weapon")&&f.controls.value("gameplay.fire_or_cqc")>.79f,
            "configured aim/CQC holds stay observable across interrogation menu ownership");
        f.input.buttons[8]=0;f.input.buttons[10]=0;f.tick();
        expect(!f.active("gameplay.ready_weapon")&&!f.active("gameplay.fire_or_cqc"),
            "combat releases are not swallowed inside Commands");
        f.mode=ControlContext::menus;f.input.buttons[8]=1;f.input.buttons[10]=1;f.tick();
        expect(!f.active("gameplay.ready_weapon")&&!f.active("gameplay.fire_or_cqc"),
            "combat continuity does not apply to iDroid, Pause or title menus");
        expect(f.load("[commands]\nconfirm=press(right_trigger)\n"),
            "a custom command confirmation may share the continuation-only CQC input");
    }
    {
        Fixture f;f.input.buttons[10]=1;f.tick();f.controls.suspend();f.tick();
        expect(!f.active("gameplay.fire_or_cqc"),"focus return cannot fire a held trigger");
        f.input.buttons[10]=0;f.tick();f.input.buttons[10]=.2f;f.tick();
        expect(std::abs(f.controls.value("gameplay.fire_or_cqc")-.2f)<.001f,"single triggers preserve analog travel");
        f.controls.suspend();f.tick();f.tick();
        expect(f.controls.value("gameplay.fire_or_cqc")==0,"partially held triggers also require release after lost focus");
        f.mode=ControlContext::vehicle;f.input={};f.tick();
        f.input.buttons[10]=.25f;f.input.buttons[9]=.35f;f.tick();
        expect(std::abs(f.controls.value("vehicle.accelerate")-.25f)<.001f
            &&std::abs(f.controls.value("vehicle.brake_reverse")-.35f)<.001f,"vehicle pedals retain proportional input");
        f.input.rightStick={-.45f,.65f};f.tick();
        expect(f.controls.axis("axes.equipment",f.input)==f.input.rightStick,
            "vehicle camera and turret look retain both native right-stick axes");
        f.input.buttons[8]=1;f.tick();
        expect(f.active("vehicle.right_wheel_grip")&&!f.active("vehicle.equipment_open"),
            "right vehicle grip joins the physical wheel without opening equipment");
    }
    {
        Fixture f;
        expect(f.load("[gameplay]\ndive=press(left_grip + x)\n[axes]\nmove=right_stick\n[settings]\nmotion_melee=0\n"),"chords, axes and gesture switches are editable");
        f.tick();f.input.buttons[7]=1;f.input.buttons[2]=1;f.tick();
        expect(f.active("gameplay.dive"),"remapped dive executes");
        f.input.rightStick={.3f,-.5f};
        expect(f.controls.axis("axes.move",f.input)==f.input.rightStick&&f.controls.setting("settings.motion_melee")==0,
            "axis and gesture settings apply");
        expect(!f.load("[gameplay]\ndive=press(y)\n"),"same-mode conflict is rejected");
        f.input={};f.tick();f.input.buttons[7]=1;f.input.buttons[2]=1;f.tick();
        expect(f.active("gameplay.dive"),"invalid edits preserve the complete previous config");
        expect(!f.load("[gameplay]\nreload=tap(b,200)\n"),"mismatched tap and hold durations are rejected");
        expect(!f.load("[gameplay]\nunknown=a\n"),"unknown action is reported");
        expect(!f.load("[gameplay]\ndive=press(left_grip+)\n"),"malformed chord is reported");
        expect(!f.load("[settings]\nsnap_turn_degrees=nan\n"),"nonfinite settings are rejected");
    }
    {
        Fixture f;
        expect(f.load("[gameplay]\ndive=release(x)\n[commands]\nopen=disabled\nkeep_open=disabled\n"),"release gestures are supported");f.tick();
        f.input.buttons[2]=1;f.tick();expect(!f.active("gameplay.dive"),"release action waits");
        f.input.buttons[2]=0;f.tick();expect(f.active("gameplay.dive"),"release action fires on release");
        f.tick(101);expect(!f.active("gameplay.dive"),"release pulse ends");
        f.input.buttons[10]=std::numeric_limits<float>::quiet_NaN();f.input.leftStick={INFINITY,0};f.tick();
        expect(!f.active("gameplay.fire_or_cqc")&&f.controls.axis("axes.move",f.input)[0]==0,"invalid analog input is neutralized");
    }
    {
        Fixture f;f.input.buttons[7]=1;f.tick();
        expect(f.active("gameplay.support_grip")&&!f.active("gameplay.reload"),"left grip supports without reloading in empty space");
        f.input.buttons[2]=1;f.tick();
        expect(f.active("commands.open")&&f.active("commands.keep_open"),"Commands opens without a trigger chord on foot");
        f.input={};f.mode=ControlContext::binoculars;f.tick();
        f.input.buttons[5]=1;f.tick();
        expect(f.active("binoculars.zoom")&&!f.active("binoculars.dive")&&!f.active("binoculars.run"),"binocular left click only zooms");
        f.input={};f.tick(101);f.input.buttons[6]=1;f.tick();
        expect(f.active("binoculars.dive")&&!f.active("binoculars.zoom"),"binocular right click only dives");
        f.input={};f.tick(101);f.input.buttons[0]=1;f.tick();
        expect(f.active("binoculars.clear_mark")&&!f.active("binoculars.mark"),"binocular A clears, never marks");
        f.input={};f.tick(101);f.input.buttons[2]=1;f.tick();
        expect(f.active("binoculars.intel")&&!f.active("binoculars.mark")&&!f.active("commands.open")
            &&!f.active("horse.gallop"),"binocular X requests intel without marking, Commands or gallop");
        f.input={};f.mode=ControlContext::horse;f.tick();
        f.input.buttons[9]=1;f.tick();f.input.buttons[2]=1;f.tick();
        expect(f.active("commands.mounted_open")&&!f.active("horse.gallop"),"mounted command chord consumes gallop");
    }
    {
        Fixture defaults;
        expect(!defaults.controls.hasBindingInput("left_thumbrest")&&!defaults.controls.hasBindingInput("right_thumbrest"),
            "thumb-rest inputs have no default action bindings");
        defaults.input.buttons[19]=defaults.input.buttons[20]=1;defaults.tick();
        expect(!defaults.active("gameplay.interact"),"thumb-rest sensors leave existing default actions unchanged until mapped");
        defaults.input={};defaults.tick();defaults.input.buttons[3]=1;defaults.tick();
        expect(defaults.active("gameplay.interact"),"the existing Y interaction default remains active");
    }
    {
        ControlBindings controls;LiveControls live;PhysicalControls physical;
        std::istringstream settings("[settings]\nturn_mode=snap\n");
        expect(live.stage(settings).empty(),"settings-only edit stages with thumb-rests unused");
        physical.buttons[19]=1;
        expect(live.apply(controls,physical)&&controls.setting("settings.turn_mode")==0,
            "unbound thumb-rest touch does not block a settings edit");
    }
    {
        ControlBindings controls;LiveControls live;PhysicalControls physical;
        std::istringstream candidate("[gameplay]\ninteract=left_thumbrest\n[settings]\nturn_mode=snap\n");
        expect(live.stage(candidate).empty(),"new thumb-rest binding stages");
        physical.buttons[19]=1;
        expect(!live.apply(controls,physical)&&controls.setting("settings.turn_mode")==1,
            "newly bound held thumb-rest waits for release before applying");
        physical={};
        expect(live.apply(controls,physical)&&controls.hasBindingInput("left_thumbrest"),
            "new thumb-rest binding applies after the touch is released");
    }
    {
        ControlBindings controls;LiveControls live;PhysicalControls physical;
        std::istringstream current("[gameplay]\ninteract=left_thumbrest\n");
        expect(controls.load(current).empty()&&controls.hasBindingInput("left_thumbrest"),
            "existing thumb-rest binding loads before removal edit");
        std::istringstream candidate("[settings]\nturn_mode=snap\n");
        expect(live.stage(candidate).empty(),"thumb-rest removal edit stages");
        physical.buttons[19]=1;
        expect(!live.apply(controls,physical)&&controls.hasBindingInput("left_thumbrest"),
            "removing a held thumb-rest binding waits for release");
        physical={};
        expect(live.apply(controls,physical)&&!controls.hasBindingInput("left_thumbrest"),
            "thumb-rest removal applies once the touch is released");
    }
    {
        Fixture f;
        expect(f.load("[gameplay]\ninteract=left_thumbrest | right_thumbrest\n"),
            "both thumb-rest touch tokens parse as alternatives");
        expect(f.controls.hasBindingInput("left_thumbrest")&&f.controls.hasBindingInput("right_thumbrest"),
            "active bindings report the added physical input tokens");
        f.tick(); // load() suspends bindings until one neutral sample has passed
        const auto exported=f.controls.bindingsJson();
        expect(exported.find("\"left_thumbrest\"")!=std::string::npos
            &&exported.find("\"right_thumbrest\"")!=std::string::npos
            &&exported.find("L THUMBREST / R THUMBREST")!=std::string::npos,
            "effective binding export includes both tokens and readable editor labels");
        f.input.buttons[19]=1;f.tick();
        expect(f.active("gameplay.interact"),"left thumb-rest mapping reaches the configured action");
        f.input={};f.tick();f.input.buttons[20]=1;f.tick();
        expect(f.active("gameplay.interact"),"right thumb-rest mapping reaches the configured action");
    }
    {
        Fixture f;
        expect(f.load("[gameplay]\ndive=press(left_thumbrest + b)\n"),
            "thumb-rest input composes with a face-button chord");
        const auto exported=f.controls.bindingsJson();
        expect(exported.find("\"inputs\":[\"b\",\"left_thumbrest\"]")!=std::string::npos
            &&exported.find("\"gesture\":\"press\"")!=std::string::npos
            &&exported.find("\"label\":\"B + L THUMBREST\"")!=std::string::npos,
            "effective export keeps thumb-rest chord tokens and their label");
        f.tick(); // load() suspends bindings until one neutral sample has passed
        f.input.buttons[1]=1;f.tick();
        expect(f.active("gameplay.pickup_carry")&&!f.active("gameplay.dive"),
            "a simpler face binding stays available before the touch chord is complete");
        f.input.buttons[19]=1;f.tick();
        expect(f.active("gameplay.dive")&&!f.active("gameplay.pickup_carry"),
            "completed thumb-rest chord fires and consumes its simpler face binding");
    }
    {
        const ControlInputAudit legacy{ControlContext::menus,{},1000,0x1000,true,1};
        expect(legacy.nativeAxes==std::array<int16_t,4>{}&&legacy.nativeTriggers==std::array<uint8_t,2>{},
            "legacy input audit aggregates keep neutral native analog defaults");
        ControlInputAudit sample;sample.context=ControlContext::menus;sample.time=1000;
        sample.physical.buttons[0]=1;sample.nativeButtons=0x1000;
        sample.nativeAxes={-32768,32767,-12345,23456};sample.nativeTriggers={255,37};
        publishControlInputAudit(sample);
        const auto current=controlInputAudit(1100);
        expect(current&&current->nativeButtons==0x1000&&current->physical.buttons[0]==1,
            "diagnostics join sampled physical input and final mapping without consuming the gamepad queue");
        expect(current&&current->nativeAxes==sample.nativeAxes&&current->nativeTriggers==sample.nativeTriggers,
            "the diagnostic snapshot retains signed final axes and unsigned trigger bytes together");
        expect(!controlInputAudit(999)&&!controlInputAudit(1251),"input diagnostics reject future and stale samples");
        const auto observed=controlInputSnapshot();
        sample.time=1110;sample.physical.buttons[0]=0;sample.nativeAxes={};sample.nativeTriggers={};
        publishControlInputAudit(sample);
        expect(freshControlInputAudit(observed,1100)&&observed.physical.buttons[0]==1,
            "an XR publication arriving after the diagnostic copy cannot replace or invalidate that sample");
        expect(observed.nativeAxes==std::array<int16_t,4>{-32768,32767,-12345,23456}
            &&observed.nativeTriggers==std::array<uint8_t,2>{255,37}
            &&controlInputSnapshot().nativeAxes==std::array<int16_t,4>{},
            "later neutral input cannot tear analog values out of the copied diagnostic packet");
        expect(!freshControlInputAudit(observed,1251)&&!freshControlInputAudit(observed,999),
            "copied diagnostic samples retain the same age and clock-order limits");
        publishControlInputAudit({});expect(!controlInputAudit(1100),"focus suspension invalidates input diagnostics");
    }
    {
        constexpr std::array<std::string_view,8> touches{"a_touch","b_touch","x_touch","y_touch",
            "left_stick_touch","right_stick_touch","left_trigger_touch","right_trigger_touch"};
        for(size_t n=0;n<touches.size();++n){
            Fixture f;
            expect(!f.controls.hasBindingInput(touches[n]),"new touches leave established default bindings unchanged");
            const auto source="[gameplay]\ninteract=press("+std::string(touches[n])+")\n";
            expect(f.load(source.c_str()),"individual capacitive contact can be mapped");f.tick();
            f.input.buttons[21+n]=1;f.tick();
            expect(f.active("gameplay.interact"),"light contact reaches a mapped action without any button press");
            expect(f.input.buttons[0]==0&&f.input.buttons[5]==0&&f.input.buttons[9]==0,
                "contact does not synthesize a face press, stick click or trigger squeeze");
            f.tick(120);expect(!f.active("gameplay.interact"),"touch press expires after the native sampling pulse");
            f.tick(120);expect(!f.active("gameplay.interact"),"held contact cannot repeat a press gesture");
            f.input={};f.tick();f.input.buttons[21+n]=1;f.tick();
            expect(f.active("gameplay.interact"),"lifting and retouching rearms the mapped touch");
            expect(f.controls.bindingsJson().find(touches[n])!=std::string::npos,
                "effective bindings export preserves each touch input");
        }
        Fixture f;expect(f.load("[gameplay]\ninteract=press(a_touch + left_stick_touch)\n"),
            "capacitive contacts compose into controller chords");f.tick();
        f.input.buttons[21]=1;f.tick();expect(!f.active("gameplay.interact"),"partial touch chord remains idle");
        f.input.buttons[25]=1;f.tick();expect(f.active("gameplay.interact"),"complete touch chord activates exactly once");
        LiveControls live;ControlBindings current;PhysicalControls resting;resting.buttons[25]=1;
        std::istringstream settingsOnly("[settings]\nweapon_smoothing_ms=100\n");
        expect(live.stage(settingsOnly).empty()&&live.apply(current,resting),
            "an unbound resting thumb does not prevent applying settings");
        std::istringstream mapped("[gameplay]\ninteract=left_stick_touch\n");
        expect(live.stage(mapped).empty()&&!live.apply(current,resting),
            "newly bound held stick touch waits for release before applying");
        resting={};expect(live.apply(current,resting),"new touch mapping applies after the physical contact is released");
    }
    {
        Fixture f;expect(f.load("[gameplay]\nreload=tap(right_grip + x,250)\n"),"reload arbitration follows effective remapping");f.tick();
        f.input.buttons[7]=f.input.buttons[1]=1;
        expect(!f.controls.bindingChordHeld("gameplay.reload",f.input),"old left-grip B cannot steal a remapped reload");
        f.input={};f.input.buttons[8]=f.input.buttons[2]=1;
        expect(f.controls.bindingChordHeld("gameplay.reload",f.input),"held remapped reload chord selects its owner before tap release");
        f.tick();expect(!f.active("gameplay.reload"),"arbitration does not synthesize a reload activation");
        f.input={};f.tick(100);expect(f.active("gameplay.reload"),"actual effective tap release still owns activation");
    }
    {
        RigInput rig;rig.update({},false,false,TravelMode::onFoot,100);
        auto ready=rig.update({},false,true,TravelMode::onFoot,110);expect(ready.weaponReady,"ready modifier raises the native weapon");
        rig.suspend();expect(!rig.update({},false,true,TravelMode::onFoot,120).weaponReady,"ordinary menu focus retains the input release gate");
        rig.resumeHandheldHandUse();ready=rig.update({},false,true,TravelMode::onFoot,130);
        expect(ready.weaponReady&&ready.gamepad.leftTrigger==255,"verified handheld hand-use resumes the held ready modifier");
        rig.resumeHandheldHandUse();GamepadSample fire{};fire.rightTrigger=255;
        expect(rig.update(fire,false,true,TravelMode::onFoot,140).gamepad.rightTrigger==0,
            "a trigger held across handheld focus cannot become a shot");
        rig.update({},false,true,TravelMode::onFoot,150);
        expect(rig.update(fire,false,true,TravelMode::onFoot,160).gamepad.rightTrigger==255,
            "an explicit trigger release rearms ordinary firing after hand-use");
    }
    std::cout<<checks<<" controls checks, "<<failures<<" failures\n";return failures?1:0;
}
