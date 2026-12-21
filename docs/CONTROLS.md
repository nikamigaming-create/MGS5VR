# Touch controls for the tracked VR experiment

Current repair scope and execution: [FIELD_FIXES.md](FIELD_FIXES.md) and
[RELEASE_PLAN.md](RELEASE_PLAN.md). Controls below are defaults; personal bindings
remain authoritative. Left-hand iDroid and left-forearm status are separate owners.

![MGS5VR field manual — original Snake artwork](images/field-header.svg)

[Editable default config](../config/mgs5vr-controls.ini) · [All control modes](images/control-modes.svg) · [Install and play](../README.md)

![Current illustrated default controller reference](images/controls-quick.svg)

## Edit your controls

Choose **VR Settings / Controls** in the native launcher for editable settings,
controller mappings and runtime options, or open **Edit-Controls.cmd** in the extracted release and choose the
`mgs5vr-controls.ini` beside your **game's** `dinput8.dll`. The external editor
checks conflicts while you type, refuses invalid saves, and backs up the previous
file when saving. No game launch is needed to check a layout. The headset editor is also available with Menu + left-stick click held
650 ms; its gear tab exposes gameplay tuning. These are default bindings.

Gear starts with Immersive VR and common switches including God Mode, Full body,
Eyepatch and Seated mode, followed by the remaining switches and numeric fitting
controls. The checked October 27 build exposes 71 gameplay settings, including
19 on/off settings, plus the Immersive VR presentation switch. Select an option,
toggle it, select the check mark to save, then release the controls to apply it
live. Eyepatch controls both the character's patch and the dark translucent
first-person patch. Full body 0 shows hands and forearms on supported outfits. Mode 1 requires measured upper-body tracking. Mode 2 also uses the headset, controllers and Snake’s animated on-foot posture to fit his spine, arms and legs. Both modes require a successful skin fit before displaying the body. Body tracking toggles Quest 3 high-fidelity inside-out upper-body tracking (chest, shoulders, elbows) on or off live and displays its current runtime status in the VR settings menu (`On (IOBT HIGH)` when active).
The launcher exposes the same gameplay settings; search for a setting by name.

Open **mgs5vr-controls.ini in your MGSV game folder** (beside `dinput8.dll`).
Save, release all buttons/grips/triggers and center both sticks for about two
seconds. Changes apply live; no restart is needed. Invalid edits keep the last
working layout, and deleting an override restores its default. This applies to
bindings, axes, turning mode, HUD mode and the wrist/binocular adjustments.
If a thumb-rest sensor is bound in either layout, lift that thumb too. Unbound
thumb-rest contact does not delay applying an edit.
The installed file is the one the game reads;
the repository copy is a template. Every supported button action is listed,
with separate gameplay, binocular, wrist, menu, horse and vehicle sections.
The in-game prompt candidate and its native acceptance worklist are recorded
in [VR_CONTROL_PROMPTS.md](VR_CONTROL_PROMPTS.md).

The settings editor includes player height, each hand's local position/rotation,
iDroid width/depth, paused panel size/distance/tilt, wrist placement, weapon smoothing, support acquire/detach
radii and relaxed/touched finger curl. Missing settings show their defaults.
Saving checks ranges, preserves other settings and creates an exact backup.
Runtime settings in `mgs5vr.ini` require restarting the game.

Capacitive touches can be mapped independently: `a_touch`, `b_touch`,
`x_touch`, `y_touch`, `left_stick_touch`, `right_stick_touch`,
`left_trigger_touch`, `right_trigger_touch`, `left_thumbrest` and
`right_thumbrest`. Touch does not imply a click or squeeze. Available sensors
depend on the active controller profile; unsupported sensors remain inactive.
For example, `interact = press(x_touch + right_stick_touch)` runs that action
once when both contacts begin. Touches have no default actions. Release any
touch used by the current or proposed layout before applying a live edit.

`settings.weapon_smoothing_ms` controls complete weapon and scope stabilization:
`0` disables it; `100` strongly damps small aim shakes. Deliberate aim changes
catch up quickly, and headset motion stays immediate. The hand, gun, sight and
firing ray use the same adjusted pose.

For a window-free workflow, run `MGS5VR-Launcher.exe --headless -Action Settings
-GameExe "D:\Games\MGS_TPP\mgsvtpp.exe"`. Actions `Set` and `Validate` use the
same validation as the editor; `Detect`, `Apply`, `Launch`, `Install`, `Update`
and explicit `Remove -ConfirmRemove` use the launcher's normal operations.
For example, `-Action Set -Setting settings.support_detach_radius_cm=35` changes
only that setting. Add `-Runtime` to edit runtime options.
The bindings below describe the defaults, not a hard-coded layout.

For handheld iDroid tabs, hold **left grip** and flick the **right stick left**
for LB / Previous or **right** for RB / Next. Center the stick before repeating;
keep the grip held. Each flick changes one tab without moving the menu cursor
or Snake. The **left stick moves Snake with focus released**, and navigates
lists/cursors while left grip focuses iDroid. The existing **right-grip page loop** remains, as does left grip +
left-stick click for Previous. Both iDroid tab chords are editable in the launcher.

`[settings] hud_mode = binoculars_only` is the default: enhanced world cues
appear only in the binocular scene while the device is aligned with an eye.
Holding binoculars down does not enable them, and firearm scopes do not reveal
recon cues. `full` explicitly enables world cues in normal VR too; `off` hides them.
An existing file with `hud_mode = full` retains that preference until you edit it.
In the current development build, recognized gameplay caption/HUD layers are
routed above the left wrist; weapon/status stays flat on the left forearm.
Native equipment categories and descriptions have passed a SIM motion check.
Not every notification or caption has been visually checked.
`binocular_actor_glow = 0` disables the native glowing body effect while keeping
target acquisition and labels. `1` permits it within the selected recon view;
it does not force the game's native glow to activate for every person.
The native game's marker preferences still apply. Acquired people and A-Z
waypoints use native world positions in each eye. Caption restoration is still
incomplete, and other mission/objective labels need their own world-space adapters.

For a shifted player center, **left grip + Menu** recenters without changing
your current facing. Snap-turn pivot offsets now follow native camera yaw;
this fixes one native/snap transition error, not collision-following roomscale.

`right_stick_click` means pressing the stick inward; `right_stick_down` means
pushing it downward. A plain input stays active while held. `press(a)`,
`release(a)`, `tap(b,300)` and `hold(b,300)` provide one-shot gestures.
Use `press(left_grip + x)` for a combination, `press(a) | press(x)` for either
input, or `disabled` to remove a binding. Tap/hold pairs use the same duration.
The longer chord consumes the simpler input; release held buttons after changing modes.

`left_thumbrest` and `right_thumbrest` bind the left and right thumb-rest touch
sensors on Oculus Touch and Meta Touch Plus profiles. Other profiles do not get
a synthesized touch input; when the runtime does not expose that path, the token
stays inactive. These are touch sensors, not finger tracking.

The normal VR layout follows the native Action Type prompts where practical:
**A** is stance, bare **B** is pickup/carry, **Y** is context, and **X** opens
Commands. The deliberate exceptions are explicit: **left grip + B** reloads,
**left grip + Y** equips binoculars, and **right grip + right-stick click**
quick-switches a ready weapon. **Left-stick click** sprints and **right-stick
click** dives. Right-stick up zooms a ready weapon's fitted scope; in binocular
mode it runs, while left-stick click zooms the binocular lens.

You can optionally check syntax/conflicts by running
`mgs5vr_controls.exe --check mgs5vr-controls.ini` from the game folder.
Invalid files use built-in defaults and report the errors in `mgs5vr.log`.
The file also includes movement/navigation axes, snap angle and physical-gesture
switches. It remaps implemented actions; it does not create new native game abilities.

Smooth turning is the default: `[settings] turn_mode = native_smooth`.
In the launcher's **VR SETTINGS / CONTROLS**, set `settings.turn_mode` to `snap` and
`settings.snap_turn_degrees` to the angle you want (5–90 degrees; default 30).
The same settings can be edited in `mgs5vr-controls.ini`. The selected angle
applies in the cabin and on foot; center the stick between turns.
Set `turn_mode = snap` to enable snap turning; `off` disables normal stick turning. Horses/vehicles use native
horizontal camera input even with `snap`, because a camera-only snap cannot steer
their native forward direction. This mounted change still needs headset feedback.
Head pitch remains tracked. Menu sticks are unaffected.

Missing keys do **not** remove old/default actions. A replacement must explicitly
disable or relocate the original owner. Shared-mode exceptions are deliberate:
weapon-ready/support may accompany longer chords; tap/hold durations must match;
Commands continuation preserves an already-held CQC input but cannot start one.
Send the exact rejected layout when reporting a conflict—the checker names the
two actions involved, including inherited defaults.

## Complete native-button mode

A connected Xbox/XInput pad works with the game's normal controls in immersive
3D and on the big screen. Any of the four XInput slots can supply it. Physical
pad input takes control; a fresh VR button or stick action can take over after
the pad returns to neutral. Idle VR input no longer masks the pad. In gamepad
mode the game's authored hand/weapon animation supplies the poses.

Hold **left Menu + right B for 0.55 seconds**, then release, to switch between
immersive VR and a large screen. The screen recenters in front of the headset
and defaults to 12 metres wide at 6 metres away. Screen mode automatically uses
the native-button layout below; returning to VR restores the previous input
mode. There is currently no physical Xbox shortcut for switching presentation.

Hold **Menu + right A for 0.55 seconds**, then release buttons and center sticks.
Repeat to return to normal VR controls. This changes input only, not VR/theatre.
The separate `[native]` section maps every game-facing native Xbox control and
works in either game, including menus and GZ without a tracked-rig adapter.

| Native control | Touch control |
| --- | --- |
| A / B / X / Y | Same named face button, including native holds |
| LB / RB | Left / right grip |
| LT / RT | Left / right trigger, including partial pressure |
| Left / right stick and clicks | Same sticks and clicks |
| Start / Back | Hold Menu first, then left / right grip |
| D-pad | Hold Menu, center right stick, then flick the desired direction |

After choosing D-pad, center the stick again: the selected native D-pad remains
held while the right stick can browse equipment. Release Menu to equip/close.
All bindings, triggers and stick assignments are editable. Plain bindings retain
holds and combinations; normal VR mappings are inactive, so they do not duplicate
these actions. Native B therefore retains the game's single-button pickup/carry
hold. Game unlock and context rules still apply. Each gadget needs its own
gameplay check in Ground Zeroes.

In native-button mode Menu + left grip means native Start, not VR recenter;
switch back to VR controls before using the recenter chord.

Optional `[gameplay].native_dpad_up/down/left/right` bindings send native D-pad
actions directly, bypassing the wrist category chooser. They default to
`disabled`; native weapon/state rules still apply. They are not a universal
alternate-fire action. For a deliberate custom chord, for example,
`native_dpad_up = press(right_grip + x)` keeps the weapon ready without also
opening Commands. Keep these disabled unless your custom layout needs them.

These bindings target the game's **Action Type** controller layout. The left-arm
HUD shows the native weapon name, ammunition and status. Native context-action
icons appear beside that display when the game offers an action; the horse/Y
mount prompt has been checked through mount and dismount. There is no flat aiming
reticle or destination-letter overlay in gameplay. Binocular waypoints and
acquired-person distances appear inside the lens; native 3D glow routing still
needs a separate review.

## Field Kit on the left forearm

In ordinary on-foot play in The Phantom Pain, lower your weapon, open both
hands and turn your left forearm toward your eyes. Look at the **Field Kit**
tab and touch it with your right index finger. Lift your finger clear of
the glass between taps. Tap **×** or lower your arm to close it.

**Body holsters**, **Reload** and **Hand throw** work independently.
With manual reload enabled, **Cycle action** switches between empty only
and every change. The panel saves each choice to the active controls file.
The launcher also works with the HUD hidden. Left trigger still opens the
equipment picker, X still opens Commands and **left grip + B** still reloads.
These are the default bindings.

## Manual reloading in The Phantom Pain

In launcher controls choose **Manual reload**. The same setting is
`manual_reload` under `[settings]` in `mgs5vr-controls.ini`.

| Value | When to work the action |
| --- | --- |
| **0** (default) | Use your normal controls. |
| **1** | Cycle after reloading an empty weapon. A top-off skips this step. |
| **2** | Cycle after every magazine change, including top-offs. |

1. On foot, hold **right grip** to ready a supported customized firearm.
   Keep your trigger finger off the right trigger. Release the support hand.
2. Reach for the seated magazine. Squeeze **left grip** and pull the part
   clear along its axis. Bring it back to the floating holder and release.
3. Squeeze the spare itself, lift it, then guide its feed end into the
   opening. Push until you feel the seating pulse, then release.
4. If the action needs cycling, reach for the slide, charging handle, bolt
   or pump. Squeeze the left grip or use the **left trigger** on the part.
   Pull through its stroke. Let a spring-loaded slide or handle go. Return
   a manual bolt or pump before releasing.
5. Check the native ammo readout on your **left forearm**. The game owns the
   ammunition, timing and restrictions. A gesture alone cannot add rounds.

For a fitted cylinder or hinged action, open the moving part first. Take
the spare, seat it, then reverse the motion to close the action. The SS00
uses the sliding barrel and the SS01 accepts the spare at the front opening.
These launcher fits require a recognized barrel and one readable ammo feed.
If the fitted part is missing or ambiguous, use the normal reload shortcut.

**Loaded** counts the ammunition in the weapon, including a chambered
round. With the tested SR00, a top-up changed 8 loaded and 34 in reserve
to 9 loaded and 33 in reserve. Both add up to 42. Firing three shots
then left 6 loaded and 33 in reserve, or 39 total.

For detachable magazines, **red stripes on the pouch** mean you fired the
last round. MGSV can refill the weapon counter automatically before your
hand reaches the spare. Finish the magazine change and cycle the action
to fire again. You can also use the normal reload shortcut. The physical
gesture won't request a second reload when the game already refilled the
gun. Stowing a dry weapon cancels the current hand movement. The same
weapon still needs reloading when you draw it again.

To move the pouch, squeeze the **yellow tab** on its left side, move your
hand, then release. It follows the fitted torso. Its default position is
18 cm left, 45 cm down and 40 cm forward in the upright draw frame. You can
also set `ammo_pouch_x_cm`, `ammo_pouch_y_cm`, `ammo_pouch_z_cm` in controls.

Missed the opening? Withdraw the spare and approach feed end first. Release
to return an unseated spare. Stowing the weapon cancels the gesture. Keep
**left grip + B** and the normal equipment picker available for any gun,
including unmapped weapons. A partial magazine without a last-round event
counts as a top-up. The game controls the reload animation and the time until
you can fire. After a manual change the magazine stays at the moving
receiver during that animation. The normal reload shortcut keeps its
usual presentation. Stowing, changing guns or losing hand tracking ends
the manual interaction.
Released magazines do not create physical ammo pickups in the world.

## Weapons and hands

| Action | Control |
| --- | --- |
| Draw/ready the selected weapon | Hold **right grip** |
| Aim | Point the weapon with your **right hand**; use its actual sights |
| Fire | **Right trigger**, while holding right grip |
| Lower the gun while keeping it in hand | Keep right grip held and lower your hand |
| Put the weapon away | Release right grip; the game performs its native stow animation |
| Add the support hand | Squeeze left grip near the weapon's support socket and hold briefly |
| Free the left hand | Release left grip or pull away from the support contact |
| Reload | **Tap left grip + B** to request the standard reload in either mode |
| Optional manual reload in TPP | [Use the fitted magazine, floating pouch and action](#manual-reloading-in-the-phantom-pain) with the weapon ready |
| Pick up a dropped weapon / carry a person | **Hold B** at the native prompt; bare B remains a native hold |
| Switch weapon while aiming | **Right grip + right-stick click** while ready; the longer chord consumes Dive |
| Physical weapon-scope zoom | **Right-stick up** while ready; cycles the fitted scope's powers, while fixed-power sights stay fixed |
| Detonate placed C4 / inflate thrown decoys | Keep that gadget selected, **hold right grip, then Y**; right trigger places/throws it first |
| Read the HUD | Raise and turn your **left forearm** toward your eyes |

The right hand owns the weapon grip. With support engaged, the line from the
right controller to the left guides the authored barrel direction. The left
hand retains the native support contact; reload animations temporarily own it.
By default the game handles reloading. Leave **Manual reload** at 0 for this behavior.
Round weapon scopes show an independent magnified scene only through the eye
behind their rear lens; the surrounding world keeps its normal stereo view.
Set `settings.scope_eye_relief_cm` in the controls file for the preferred
eye-to-glass distance (10 cm by default). This does not move the rifle.
The native full-screen zoom is not triggered by this binding.
See [scope implementation and current coverage](WEAPON_SCOPES.md) for sight limits.
Pickup/carry and Dive temporarily lower native aim and suppress the attack trigger.
This prevents Dive from becoming the game's aiming-mode weapon switch. Stance
also lowers aim. These are separate configurable actions, not automatic scope
or equipment selection. Use Y for Fulton/context actions, not for native B holds.

Free fingers articulate on both hands: grip curls the lower fingers and thumb,
and trigger curls the index finger. Supported controller touch sensors also pose
the index and thumb. These are controller-driven poses, not individual finger
tracking. Hands in contact with a weapon retain its native grip animation.
Grip and trigger keep their gameplay actions while also animating the fingers.

Support requires the left palm to stay within 10 cm of the weapon's support grip
for 150 ms, then blends into contact. Pulling more than 30 cm away releases it.
Both distances are editable as `support_grip_radius_cm` and
`support_detach_radius_cm`; detach must exceed acquire by at least 2 cm.
For long-gun foregrips, moving the left hand beside or behind the firing hand
also releases support; guidance stays within 60 degrees of the right controller's
pointing direction. This prevents the weapon from following a withdrawn hand.
Pistol-style close cups use the native palm contact instead: the support hand
can sit beside/below the firing hand without passing a rifle's forward cone.
The firing hand alone owns aim in a close cup, so almost-touching controllers
cannot twist the sights. Weapon changes clear the previous weapon's acquired grip.
Clenching left grip in empty space only animates the free fingers; support also
requires contact at the weapon. Releasing it or lowering the weapon clears contact.
Wrist rotation retains an acquired support contact; release left grip or
withdraw from the socket to free the hand. Selection
does not leave a sticky support latch. The corrective headset run received
positive feedback; complete reach and pose coverage remains open.

## Equipment selection

Hold **left trigger** to open the left-wrist picker. The **left stick still
moves you**, so you can select while walking. Use the **right stick** to browse,
then **release left trigger** to confirm and close. Gameplay does not pause.

`settings.wrist_picker_width_cm` enlarges the unfolded native cards and text
(42 cm by default, 42–100 cm). The layout stays above the rendered forearm;
the small ammunition HUD keeps its own size on the wrist.

`settings.weapon_hud_setback_cm` moves only the compact weapon/ammo readout
toward the elbow. Default: 6 cm; supported range: 0–15 cm. The equipment popup,
Pause panel and iDroid retain their separate positions. Save and release all
controls for two seconds to apply the adjustment.

`settings.idroid_screen_width_cm` controls the hand-carried iDroid display
(45 cm by default, 20–60 cm). Its height is derived from the native 16:9
source, so changing the width cannot stretch the map. Keep the value near the
default first; larger values improve legibility but occupy more of the view.

For handheld iDroid, **VR Settings** also exposes `idroid_screen_depth_cm`
(9 cm by default, 0–20), `idroid_screen_x_cm` / `idroid_screen_y_cm`
(sideways/up, −20–20 cm), and `idroid_screen_pitch_degrees`,
`idroid_screen_yaw_degrees`, `idroid_screen_roll_degrees` (−90–90).
Zero side/height offsets center the screen on its mount. Angle and size pivot
around that center and do not rotate the hand. Depth moves the projection
toward you along the neutral display axis. Save and release the controls to
apply the fit live. The relaxed VR grip is the default display orientation;
physical gamepad mode retains the game's authored handset pose.

| Right stick with left trigger held | Action |
| --- | --- |
| First flick up / down / right / left | Primary / secondary / support / items |
| After the cards appear and the stick is centered | Flick toward a card, including diagonals; center between choices |
| Right B, while keeping left trigger held | Return to category choice |
| Right A, on an item with a Use prompt | Use the selected item once |

Holding left trigger shows the game's four-direction equipment overview without
equipping anything: primary above, secondary below, support right, items left.
The icons, names, counts and unavailable/None states come from the native game.
A stick already held when selection opens is ignored
until centered. A fresh flick opens one category. Once its cards appear, center the stick and flick toward a
card. Up is up, left is left, and diagonal cards accept diagonal flicks. Keep a
flick steady briefly; center between choices. Holding or wobbling one flick
cannot skip into a second selection. B returns to category choice while left
trigger stays held. Native equip/stow transitions can delay opening; navigation
is blocked until the expanded menu has rendered.

The cards and descriptions use real game data and unfold above the **left wrist**,
facing you; the small status display sits just behind the rendered wrist joint,
about 1.5 cm toward the elbow, instead of partway up the forearm. Both tracked
controllers and native gamepad hands use that same wrist mount.
Its canvas preserves the native aspect before the stereo eye replay; changing
the picker does not change that mount. `wrist_surface_lift_cm` is currently
reserved and does not move the status surface. `wrist_selector_height_cm`
sets the picker height (default: 15 cm, clearing the bottom card from the arm). Raise that
wrist into view to read the selection. Right-stick turning is consumed while
the picker is open and until the stick returns to neutral after closing. A held
fire trigger must be released before it can fire after selection.

For an item card with a **Use** prompt, keep the category open, select the card
with the right stick and press **A**. A held Use button
produces one press, and cannot become crouch when the picker closes. Phantom Cigar use was exercised
in SIM; **B** ended its time passage. This does not certify the other item actions.

On the current checkpoint, **NVG is the upward item slot**. Hold left trigger,
flick left for Items, wait for the cards and center, then flick up to NVG and
release left trigger. To turn it off, select **None** in the item picker and
release. This is night vision, separate from optical binocular zoom. Its native
upward slot has a small NVG label rather than a large rectangular card.

**Body-mounted gear (The Phantom Pain)**

Enable Body-mounted gear for ordinary on-foot play. The regular equipment
menu and wrist picker still work. When full body is fitted, the chest,
pelvis and legs carry their own contacts. A measured upper body contributes
through the same body solve as the visible character. Mode 2 also works
with the animated posture when tracking is unavailable.

- Reach to a mounted custom firearm with your right hand. When the grip
  pulses, squeeze Ready and lift. The holstered Geist P3 follows the
  moving right thigh. Lift it 8 cm along the opening or up toward the
  chest to request Ready. Your hand must travel with it. Turning your
  thigh alone cannot complete the draw. Release partway to put it back.
- Use Ready at the binocular's right grip on your chest and pull 8 cm.
  Release to stow. For iDroid, use Support Grip above the left pockets
  and pull with the left hand. Stow with the regular iDroid control.
- On the fitted leather jacket the cargo pockets stay closed. Use Ready
  at the right thigh for Support and Support Grip at the left for Items.
  Each pocket has two rows of four entries, starting at the back of the
  upper row. Other outfits and arms-only mode use two rows running from
  front to back along the belt. Empty entries keep their places.
- Squeeze at the contact pulse. Pull clear by 10 cm and keep squeezing
  to inspect. Return the object to its compartment and release to stow,
  or release away from it to select that exact native entry. The usual
  use control operates the selected gear. Holding Support Grip at the
  left waist still opens the wrist picker.
**Quick draws.** In launcher settings or headset Controls, set **Teach a draw position** to 1 for hip primary, 2 for back primary, 3 for sidearm or 4 for last Support. Apply, close settings, face forward and squeeze Ready with your right controller where you want that slot. A pulse confirms the save and enables body draws. Leave at least 16 cm between positions. To equip, squeeze within 13 cm of the saved spot and move your hand 8 cm away. Release before drawing again. The positions follow the fitted torso. The native receiver takes priority where both can be reached.

### Physical throwing in The Phantom Pain

Enable **Hand-thrown support items** in the launcher or use the Field Kit
switch. The default is off. Keep the trigger released.

- For the selected throwable, squeeze Ready at your Support position
  (right hip by default). Swing and release the grip. Opening your hand
  slowly cancels the throw.
- With body gear enabled, grip a throwable in its actual right-hand
  compartment. Pull it clear by 10 cm, swing and open your hand during
  the motion. A slow release away from the pocket selects the item. Return
  it to its pocket and release to stow it.

The gesture waits for the game to confirm the same Support slot and
item. Placeable gear keeps its normal use control. You can always choose
Support through the left-trigger picker.

**Field gravity glove (The Phantom Pain).** Lower your weapon, point the open left hand at a herb, loose material or diamond within 12 metres and squeeze. A short vibration signals a lock. Pull the hand back about 11 cm to collect it. The game checks the selected locator again before applying its normal harvest.

For a dropped weapon, keep squeezing after the pull while Snake picks it up. The glove requests the ordinary equipment swap for the selected world item. This path still needs an in-game rifle swap check.

For the default grenade controls, choose **Support** with a first flick right and finish selection.
Hold **right grip** to ready it. Move and tilt the **right hand** to position and
direct the trajectory; **right trigger** throws. Hand elevation controls the arc,
while right-stick left/right still turns. Left-stick click runs; **A** changes
stance, never the throw angle. Throw strength remains the native
equipment strength; this is point-and-trigger throwing, not a velocity gesture.
The latest SIM observations and remaining stance limits are in the
[interaction and visibility review](INTERACTION_VISIBILITY_REVIEW.md).

**Handheld binoculars:** hold **left grip + Y** for about 0.3 seconds to equip
the device. Release the chord: it stays equipped in the right hand.
Brief lost hand/aim tracking hides the presentation, not the equipped selection;
the device returns when tracking resumes. Equipping gives a short right-hand pulse.
Tap **B** again to stow it. When binoculars are not selected, a short B tap
remains the native pickup/carry action. Aim by moving the right hand. **Click the
left stick** to switch 2×/4×. **Right trigger** marks the person under
the optic's crosshair, or places a native waypoint on the visible surface when
no person is targeted. A short rumble confirms marking. Tap B to stow.
**Tap A** to remove the waypoint or acquired person under the
crosshair. Empty space clears nothing. Right-stick down remains the binocular
stance gesture, because A owns clear in this mode.
**Tap X** while looking through the lens to request intel about an enabled
native radio target under the sight. The game's availability and radio-busy
rules still apply. Acquiring an intel target gives a light right-hand pulse.
Bring the left hand to the opposite side and squeeze
**left grip** to cup it for support; release the grip or pull away to let go.
Zoom does not require support contact. Zoom starts at **2×** and each
left-click switches **2× → 4× → 2×**; lowering retains that selection.
Walking, running and turning remain available; **right-stick click dives** in this
mode, just as it does with binoculars stowed.
The device renders its own narrow-angle scene through its physical lens while
the surrounding world retains normal stereo. The lens stays on its physical
aperture at all distances; it never expands into a full-screen zoom. Its image
keeps the same left/right orientation as the unzoomed world. Waypoint letters and acquired-person distances are
drawn inside this view. With `binocular_auto_mark = 1`, holding the sight on a
visible person acquires their native marker after the configured dwell. Intel
radio remains an explicit X action.
Press A to clear a target. It stays cleared when you look away and back, lower
or stow the binoculars, or open iDroid. Press the marking trigger deliberately
to mark it again. Clears reset when entering a new native scene.
The default `binocular_pitch_degrees = -90` tilts the device down 90° around the
right palm position. Both palms face the housing sides, with the fingers curling
over its top, not pointing back at the eye. Housing, lens, aiming ray and cupped
hands share that rotation. Set this under `[settings]`
in your existing controls file to apply the new fit; `0` restores the old angle.
`binocular_max_eye_distance_cm` sets how far the eye may sit behind the ocular:
30 cm by default, editable from 15 to 50 cm. G2/WMR users can increase it to
keep controllers in their tracking volume. This changes activation and
stabilization tolerance, not lens size, scope geometry or world culling.
Tracked first-person hands remain fully opaque, including when a wrist, finger,
or binocular approaches the face. The shoulders follow physical head yaw so turning
does not leave the sleeve roots in the old game-camera direction.

**Motion melee (development candidate):** swing either free hand, or bash with a
readied firearm. No button arms a punch. Deliberate movement closes the free
fingers and submits contact at the visible palm or authored weapon tip using the
native kick attack entry. Slow movement, tracking jumps, wrist selection, optics,
reloads and seated movement cannot generate punches. One accepted target ends a
stroke; pull back before another strike. Native eligibility and damage rules
apply; not every object becomes destructible. Automatic swings ignore D-Dog,
puppies, companion horses, companion Quiet and non-hostile wildlife, including
small rodents. Explicit native attacks retain their game rules. Enemy reaction
and damage still need testing.

**Pet D-Dog:** stow the weapon, open your hand and gently stroke his head or
muzzle. Keep contact for at least half a second and move the palm a few
centimetres. D-Dog performs his native pet
response while you keep control of your head and hands. Pull away before another
pet. This interaction has been demonstrated with native game audio in SIM;
other animal pet responses are still being implemented.

**Hold a rat:** crouch with **A**, then offer an open palm close to the ground
beside a live rat. Keep the palm facing up and bring it under the animal briefly;
lift your hand to carry it. Lower the palm to the ground and pause to release,
then withdraw. Grip and trigger should remain released. The interaction follows
active native rat instances, including rats encountered outside the test scene.
A brief tracking interruption preserves the last hand pose; sustained tracking
loss returns the rat to the last safe ground position. Headset testing remains
outstanding.

Basic left-arm melee needs no special arm selected. Powered prosthetic abilities
retain campaign unlocks and equipment selection. After selecting an available
ability, use **right grip to ready + right trigger to activate**, following its
native charge/release behavior. Ordinary punches cannot select or discharge an
ability. Later powered arms are not verified on the 1% checkpoint.

## Movement, actions and menus

| Action | Control |
| --- | --- |
| Move, including during wrist selection | Left stick; on foot, forward follows your view heading |
| Turn | Right stick left/right: native smooth turn by default; enable optional 30° snap in controls. Mounted view/turret uses both axes |
| Sprint / run | Left-stick click; with binoculars, right-stick up also runs |
| Crouch / stand / prone | Tap **A** for crouch/stand; hold **A** for prone. The weapon lowers for the stance action |
| Quick dive | Right-stick click on foot, including with binoculars equipped. No face-button duplicate |
| Right-stick context | Up/down never pitch the gameplay camera. Equipment, Commands and native menus keep navigation |
| Context action / Fulton | Left Y without the equipment modifier; hold when the native prompt requires it |
| Pick up weapon / carry person | Hold **B** at the native prompt |
| Native attack / CQC / carried-body throw | Right trigger with right grip released; the native game state chooses the action |
| Wrist Commands / buddy orders | Hold X; point the right stick toward an available command and press A; release X to close |
| Toggle native VR / large game screen | Hold **left Menu + right B** for 0.55 seconds, then release |
| Open iDroid map | Tap left Menu |
| Pause | Hold left Menu for at least 0.55 seconds |
| Main menu / options | Hold left Menu on foot; choose Return to Title Menu or Options with the left stick and A |
| Cutscene skip | Hold left Menu; choose Skip and press A when the native game offers it |
| Recenter the large screen | Left grip + left Menu |
| Recenter in game, including while holding binoculars | Hold left grip and tap left Menu; keeps your current facing and brings the body under your head |

The hospital's two early look-direction lessons require the native look stick
(right stick by default, configurable as `axes.native_look`). Follow the shown
direction; moving only your headset does not supply that stick input. Those
lessons retain head tracking and their authored camera. Pause keeps its normal
menu navigation while a cutscene is active.

**Pause always opens a large panel in the middle of your view**, anchored where
you opened it. The world pauses and Snake stays still; stereo, head tracking,
hand tracking and menu controls stay active. It defaults to 1.2 metres wide and
1.3 metres away. Width, distance and tilt are editable in VR Settings.

By default, iDroid and its projection stay in the cupped left bionic palm,
using the native arrival cinematic's finger joints and device contact.
In ordinary field play, release left grip to walk, ride or drive while the
projection stays visible. Hold left grip to give the sticks and buttons to
iDroid; releasing it returns movement control. Native tutorials, popups and
Pause retain their own restrictions. Pause stays in front of you. Equipment
and Commands remain on the left wrist.

Focus owns both axes of each stick and all ordinary face-button actions.
Center a held stick after changing modes before using it again. A gun already
readied before focus can keep firing with its existing right grip and trigger;
that grip does not also change tabs, and trigger zoom stays dormant. Release
the gun grip before using a fresh squeeze to change pages. A fresh grip inside
focus cannot draw another gun. Root tabs cycle from the last page to the first.

**Free roam from the helicopter:** open iDroid, choose **Missions → Mission
List**, then change the list's category once to **Free Roam (Move to area of
operations/Mother Base)**. With default handheld controls, hold **left grip**
and flick **right stick right** to change that category. Choose Afghanistan,
Africa or Mother Base, confirm the destination and landing zone, then select
**Commence Mission** and a drop time. Use your configured Interact action
(default **Y**) to leave the helicopter after landing. Free Roam is a category
inside Mission List; there is no separate area-selection row on this Missions
page. Rebound controls use the `idroid.next_tab` and `menus.confirm` actions.

Set **`settings.handheld_menus = 0`** to use a world panel slightly below eye
level. Gameplay pauses while that mode is open. Closing it releases only the
mod's own pause; other native pauses remain. An existing explicit preference
is preserved.

**Left stick** selects menu rows; **A** confirms and **B** goes back.
The **right stick** moves the live map. In handheld mode, hold **left grip**
for menu control; **right-stick left/right** selects previous/next tabs,
**left-stick click** remains an alternative for Previous, and **right grip**
keeps the next-tab loop. Release focus for left-stick movement. Ordinary spatial menus retain
**left/right grip** as **LB/RB**. Triggers retain **LT/RT**. On the map, triggers zoom, right-stick click changes
zoom step and **Y** switches MAP/NAV. **B** backs out of the current native
dialog or page and closes iDroid at its root. A Daily Bonus notice consumes
that Back action before the handset can close. Tap **Menu** to stow the ordinary
handset; hold **Menu** again to
unpause. Holding Menu *inside iDroid* opens its native Help, so close iDroid before
opening Pause. If a native tutorial traps B, hold **B for 0.75 seconds** to
request its exit, then answer the game's confirmation. If the handset remains
out after the panel closes, tap left Menu to stow it before reopening.
Release held controls once after returning before moving or firing.
The handheld projection uses native stick/button selection; it does not show
a decorative touch pointer that cannot select anything.

Recenter uses only a horizontal tracking origin. Native camera pitch/roll is
excluded from the gameplay tracking frame, so physical turning keeps gravity
upright. On-foot movement uses the game's published camera basis directly;
applying another stick rotation would turn movement twice after a snap.

For the main menu, open Pause, select **RETURN TO TITLE MENU**, press **A**, then
answer the native confirmation. **OPTIONS** and **CONTROLS & MANUAL** are also in
Pause. At the initial title prompt, press **Enter** or tap **left Menu** to
enter tracked stereo in the helicopter. The title choices appear on the
cabin panel. Use the **left stick** to move the highlight and **A** to select.
Tracked arms remain in the stereo scene. The native-camera pass that supplies
the panel excludes the owned player's normal geometry, then restores it; this
does not globally hide arms or restore camera-obstruction fading.

With `opening.interactive_cabin=1`, the title cabin uses the physical cassette
rack. **Left stick** walks through the cabin; **right stick** turns according
to `settings.turn_mode` (smooth by default, snap only when selected). Sticks
do not move the hidden title-menu highlight. Movement checks native swept head
and shoulder clearance and floor support; the initial six-ray actor envelope
does not restrict walking to a small box. This is camera clearance, not a full
native player capsule. The cabin keeps the game's original world scale.

### Cabin props, camera and notes

At the interactive title cabin, tap the effective **iDroid/Menu binding** to
switch between the native title panel and physical prop interaction. The default
is a short Menu tap. Close the panel before reaching for props. In the in-game
ACC, that binding opens the left-hand iDroid instead.

| Interaction | Control |
| --- | --- |
| Pick up a cassette | Reach either hand to it and squeeze that hand's grip; hold to carry. |
| Insert a cassette | Slide either face along the amber guides. Release grip when the rails turn green. Continue and Options select the matching native row when the lid closes. |
| Open Import, Online, Delete or Quit | With the tape seated, push PLAY with an empty index finger or squeeze Trigger near PLAY. Release the controls, then confirm or back out on the native panel. |
| Eject and recover | With an empty open hand, touch the player's eject control with the index finger, then grip the presented tape. A nearby trigger press is the fallback when finger contact tracking is unavailable. |
| Take a photo | Grip the camera with either hand, aim its lens, then press that hand's trigger in LIVE mode. A completed image produces a print at the front slot. |
| Browse or reprint | Press BACK, NEXT or PRINT with the free index finger, or point and squeeze Trigger. Lift clear between presses. LIVE returns to shooting. |
| Delete a digital photo | Use Trigger on the trash icon. Release and use Trigger on the check mark to erase it, or select X to cancel. Existing prints remain. |
| Take a note or carry a print | Squeeze grip at the notepad or an existing sheet with either hand. Keep grip held to carry. |
| Type on a held sheet | Point the empty hand at the sheet and press its trigger. Point and trigger-select keyboard keys; DONE closes the editor. |
| Draw or write | Grip the marker, hold that hand's trigger and touch its tip to a sheet. Release trigger to end the stroke. Either hand can hold the marker. |
| Pin a note or photo | Face the picture into the cabin. Bring the back of the sheet to the board and release grip when green corners show its placement. Grab it again to remove it. |
| Delete a paper object | Open its text editor and choose the trash icon. Choose the check mark to remove that sheet or X to cancel. Release the holding grip before grabbing another object. |
| Inspect a mounted rifle in the ACC | Grip its receiver with either hand; release to return the complete assembly to its saved mount. It retains native firing restrictions and loadout identity. |

FREEZE on the camera is available only when the active gameplay scene supports
the world-pause lease; it is unavailable in the title cabin. Releasing the camera
ends its freeze request. The collection supports 32 physical sheets and 512
digital photos; a full collection cannot create another item of that type.

The carrier moves with the lid. Keep the rack in focus until it finishes
closing. Switching to the native panel cancels a pending title selection.
Moving hand contact, lid alignment and comfort still need a headset check.
The **DOWNLOAD MGSV: GZ SAVE DATA** tape opens the import choice in The
Phantom Pain. To play Ground Zeroes, choose it in the Field Kit launcher.

Hands follow the controllers when reaching toward D-Dog. An open-hand stroke
in contact with the native dog triggers his response. There is no dog-specific
hand snapping or pushback, and merely holding a hand still is not a pet stroke.
`system.toggle_vr` switches between immersive VR and the large
quad, including at the title menu. That manual choice persists through the
title-to-game transition. Its default is **Menu + B held for 0.55 seconds**.
Existing configurations with an explicit `disabled` retain that choice.
Loading can temporarily use
the quad while the next player camera is created; immersive play resumes with that character.
Cutscene Skip is available only when the native game offers it. Loading,
cutscenes and player-replacement transitions still need broader VR integration;
the floating gameplay menus do not establish support for every transition.

Wrist Commands has its own input mode, separate from equipment selection.
For interrogation, first hold up or restrain an eligible guard using the native
gameplay action. Keep the existing right-grip aim or lowered-weapon CQC trigger
held while opening Commands. That already-active input now continues through the
menu and closing transition. Releasing it stops it; Commands cannot start a new
attack, and confirmation cannot fire the weapon. This repairs an input-routing
defect, not a completed guard-interaction or CQC-animation implementation.
Keep X held, center the right stick after the commands appear, then
point toward a command and confirm. Left-stick walking remains available.
A confirms once. B cancels; release X and center the stick before returning to
gameplay. On horseback, X alone remains gallop: hold left trigger and tap X,
keep left trigger held, then use the same stick/A selection. The native game
chooses which commands are available; stand or crouch to call D-Horse. Calling
D-Horse, Stay back and the arm's distraction knock were exercised in SIM.
The motion-melee candidate now
reaches native contacts; enemy reaction and damage remain separate acceptance
steps. See [system access and the physical-melee contract](SYSTEMS_ACCESS.md).

D-Horse and D-Dog share the game's active-buddy slot; calling the deployed buddy
does not deploy the other one as well. Switch through iDroid → Missions → Buddy
Support. The call menu uses the native buddy and stance restrictions.

## Vehicle mapping under simulator development

For the admitted stationary mortar and machine gun, reach either hand to its
native handle and squeeze that hand's grip. The first operating hand controls
aim; the other hand supports its own handle and takes over when the operator
releases. Moving the operating hand sideways/up/down adds aim alongside wrist
rotation. The spatial sensitivity uses the character's authored forearm length;
it does not move the emplacement's world pivot. Native yaw/elevation limits stay
in force. Right-stick trim adds to this hand target at up to about 20 degrees per
second and stops at the attained bearing on release. While gripping a handle,
the stick aims the gun without turning the viewer's reference space. Releasing
both handles restores ordinary native stick control. These additions require
physical review; they do not establish helicopter-gun or anti-aircraft support.

Native vehicle state changes the controls to **right trigger: accelerator**,
**left trigger: brake/reverse**, **left stick: steering**, and **Y: enter/exit**.
In the development candidate, bring the **left hand to the wheel and squeeze
left grip**. Turn the controller clockwise/right or counterclockwise/left;
release grip to let go. Full steering uses about 35 degrees of hand rotation.
An empty right hand can join its authored wheel contact with **right grip**,
including while the left hand is holding it. Each squeeze keeps its assigned
interaction until released.
The left stick remains available when the wheel is released. **Left X** invokes
the native vehicle weapon/call action; grabbing the wheel cannot fire it.
Bare **right grip** no longer opens equipment. The optional separate
`vehicle.equipment_open` binding is disabled by default. The **right stick**
continues to send both native camera/turret axes, including vertical aim for
armored vehicles and helicopter views. Release
held controls after entry/exit or regained focus before resuming input. Truck
entry, left-hand wheel acquisition, both steering directions and exit have SIM
evidence. The short recording does not establish sustained driving or braking.
Wheel acquisition gives a short haptic pulse. Native game rumble also reaches the
controllers; actual feel needs a headset check. RIGHT grip away from the wheel
now requests the carried gun through native weapon controls. With that request
held, center LEFT stick, then use forward/back for acceleration/braking; RIGHT
trigger fires and tap B reloads. Release gun grip to return to ordinary pedals,
then release the triggers before accelerating again. A fresh empty-hand grip
at the wheel joins steering. Native vehicle/seat eligibility must acknowledge
the gun before it is shown or fired; the current implementation still requires
its in-game driver check. Mounted-gun hand aiming remains unfinished.

On return to the ACC, look at the left forearm for the effective iDroid binding
and **MISSIONS TO DEPLOY** hint. During ordinary field-helicopter travel, cabin
movement follows the live helicopter and checks native clearance. **Y** retains
the native exit action when offered. Authored cinematics retain game ownership.

In the ACC, touch a parked rifle's receiver with either hand and squeeze that
hand's grip to inspect it. The complete native weapon follows the hand; release
the grip to return it to its mount. Approach the forward rifle through the
center aisle and face its receiver rather than reaching across the seat or
across your body. This inspection does not change the equipped loadout.

**Block firing near cover** (`settings.block_firing_near_cover`) defaults to
**Off**. For a currently held, tracked local firearm, nearby cover no longer
vetoes firing through the native proximity check. Bullets still collide with the
world; ammunition, reload and other weapon restrictions remain active.

When cover blocking is **On**, **Use tracked gun for cover clearance**
(`settings.tracked_weapon_obstruction`, default **On**) redirects the native
weapon sweep to the rendered barrel. Its native radius and collision filters
are preserved. Turn the tracked-clearance option Off to use the original
posture-derived sweep while retaining cover blocking. Missing or stale tracking
and unverified weapon ownership retain native behavior.
The latest build's verification state is recorded in `docs/CURRENT.md`.

### Rocket Arm guidance

During native guided flight, a rectangular live rocket-camera screen attaches
by its lower edge to the LEFT forearm socket. Its position and orientation follow
that socket; the normal world view remains around it. The default width is 20 cm
and the native camera aspect is preserved. The left controller acts as the
missing left hand: yaw and pitch steer, and wrist twist adds horizontal steering.
Hold a comfortable orientation as flight starts to establish the neutral.
Return toward that orientation to stop the gyro's turn request. The native
rocket retains its flight dynamics, speed, impact and return behavior.

The movement joystick adds correction to the gyro; releasing it leaves the hand
reference intact. The screen, gyro and twist each have independent live switches
in Gear or the launcher's Rocket Arm group. Screen width is 10–35 cm and gyro
sensitivity is 0.25–4 (default 2). Gyro off retains joystick guidance; twist off
retains yaw/pitch. Save and release controls to apply. The screen uses the exact
socket publication rendered with both eyes. Tracking loss suppresses gyro and
requires a fresh neutral after reacquisition. These controls still require
physical headset review; see CURRENT for the exact candidate and scope.

**Enemy markers in the world** (`settings.enemy_world_markers`, default **Off**)
shows already acquired native enemy tags at their world positions in each eye.
It does not reveal unmarked enemies. Physical binocular acquisition and marking
and the native iDroid map remain available. **HUD Off** hides these world labels.
Native recon silhouette shaders remain inside the physical binocular view.

**God mode** (`settings.god_mode`, default **Off**) disables damage to Snake in
single-player gameplay. Turning it off releases only the mod's damage protection;
native cinematic and tutorial protection remain under the game's ownership.
Title, hospital opening and FOB missions are excluded. Target deaths and other
mission-failure conditions still apply. This setting does not change saves,
equipment, ammunition or health values directly.

Both toggles are in the launcher's **VR settings**. Save changes, release all
buttons and grips and center both sticks for two seconds to apply them in game.

## Test scope

D-Horse mounting, walking, galloping and dismounting have now been exercised in
the simulator. **Y** mounts/dismounts, **left stick** rides, and **X** increases
speed. Release right grip and let the native stow animation finish before dismounting. The native horse and gallop flags changed with those actions and cleared
after dismount. Bounded ordinary rifle shots were also observed while mounted. Hiding, all mounted
weapons, vehicles and physical riding comfort remain separate acceptance gates.
Driving is not ready for headset testing.

Rifle and WU pistol ready/fire/reload, support attach/release, equipment cards,
left-arm ammo updates and basic iDroid/pause navigation have simulator observations.
Physical controller fit still needs a headset check. Throws, CQC, mounted weapons,
all inventory items, contextual targets, every menu branch and every weapon are
not certified. The lowered-weapon trigger now reaches the native action path;
its input contract passes, but a target interaction has not been accepted.
The native context-action icon layer now follows the left forearm; pickup, carry
and other target-specific prompts still need individual checks. General layout
layers are suppressed in tracked first-person VR rather than projected onto the
player's face. Captions did not appear in the current radio fixture and are not
marked fixed. Sleeve/cuff polish remains open. This guide describes the controls
without claiming those gates pass; see the [current SIM review](SIM_HUD_REVIEW.md).
