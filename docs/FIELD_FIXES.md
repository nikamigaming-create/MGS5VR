# Field fixes — implementation and acceptance

### TPP Field Kit and Support throws — 21 December 2026

| Area | Change and observation | Still to check |
| --- | --- | --- |
| Wrist | The raised left forearm now has independent holster, reload, action and throw switches. The right fingertip must lift before another press. A missed skin sample during taps on `3d0615cd0ae9` could disarm the press. The follow-up holds the page for up to 55 ms between samples and uses each eye's depth for hand occlusion. No tap is sent without a new fingertip. | Repeated taps, wrist roll and depth on Link. |
| Thigh | The low crouch now counts sideways lean towards the required horizontal spine length. The game showed less waist movement, but a leather sleeve could still cover the grip. Collar clearance now starts at a peripheral glance. An untracked shoulder can roll at the clavicle only where both eyes gain clearance and the wrist stays reachable. | Real body tracking, sightlines and clothing across outfits. |
| Throw | A quick empty-magazine swing lost its pending release when a new Support slot published the camera before its skin. Keep the captured release for up to 100 ms without Ready or Fire and recheck hand, player, pocket and item. The same mismatch on `3d0615cd0ae9` led to one confirmed native release. Slow selection still works. | Other allowed Support types, underhand and overhand feel, tracking loss on hardware. |
| Reload | The guide uses relative travel through the mouth, the actual opening on each fitted feed and the same moving handle the hand touches. The last shot left the AM MRS-71 dry through automatic refill until a complete stroke. No second reload input or extra round was observed. | See [weapon coverage](WEAPON_FIT_AUDIT.md). Verify each live assembly, custom attachments and native restrictions. |
| Cabin | Both new photo files matched the finder in the workbench check. Three older pinned sheets referenced absent files. The follow-up shows a crossed camera and **PHOTO OFFLINE** until the file recovers. Captions and positions stay intact. | Check the indicator in the game and recovered images on Link. |

### TPP field gear, magazine handling and cabin props — 21 December 2026

Development `14b492060c1e` passed 63 local CTest groups and installer checks.
Both TPP and GZ installations matched the checked DLL. Play remains unchanged.
The [ledger](FREE_PLAY_ACCEPTANCE.json) records the builds separately.
The real TPP checks used scripted motion through Meta XR Simulator.
Physical Link, live body tracking, haptics and GZ gameplay remain open.

| Area | Repair and observed scope | Next check |
| --- | --- | --- |
| Outfitter and body | The same three weapon IDs and sixteen Support and Item entries followed the selected loadout from preparation to free play. The field rig uses the current character and fitted body poses. The selected receiver and its accessories must match before a hidden part can be shown. Concealed positions use fitted VR mounts. Wrist menus and saved draws remain available. | Change outfit and attachment variants in the outfitter. Verify ordinary and crouched reach with physical tracking. A deep backward look with fixed simulated elbows can obscure the handgun behind the jacket. |
| Sidearm and pockets | The HG10 with FL01 uses a channel for the rail light and extended magazine. All 15 occupied items were drawn, turned and returned. On `7635c91dd08b` both eyes showed fingers through item 422. On `0f753a04f79c` they closed around its handle instead. PT04 and PT06 have separate measured bar contacts. They have geometry checks only. | Check the other support variants in game. Verify fast catches and missed grabs at normal speed. |
| [Manual reload](CONTROLS.md#manual-reloading-in-the-phantom-pain) | Left Grip moves the tab or picks up the spare. The left trigger or Grip can cycle the action. The magazine follows the wrist and socket through the native animation, fixing a second removal on AR01. On the installed build AR01, SR00 and HG10 gained one loaded round each. Their totals stayed at 280, 42 and 297. | Test empty and partially loaded weapons on Link. MGSV owns ammunition and timing. There is no independent round inventory or persistent dropped magazine. |
| Last shot | On `1f0c29bae636` the SR00 automatically refilled to eight, bypassing the gesture. A last shot now marks the matching detachable assembly and stripes its pouch. The grip stays on the rifle. Firing stays blocked after a redraw until the player completes a reload or uses the shortcut. A native refill requires no extra reload request. In mode 1 the early press left eight loaded. Chambering cleared the block and three shots took it to five. Left Grip + B then topped it up to nine. | Try other receivers, an exhausted reserve and a weapon swap on Link. The automatic count change can precede the gesture. |
| Sortie fade | The deck and camera remained bright over black during the transition out of the outfitter on `1f0c29bae636`. Cabin ownership now continues through MissionPreparationEnd with prop input and drawing off. The left frame was black with no labels. The capture guard stopped at that frame. The separate loading and disembark checks passed. | Check the exact fade in the right eye and repeat the complete transition on Link. |
| Lighting and sleeves | Scene color from the game drives shared exposure for both eyes. Loose parts previously looked too bright in dark scenes. The jacket also showed a pale disk at the elbow in the arms-only cabin. Its two verified near sleeve meshes now use individual 12 mm recessed linings and continuous UVs over darker areas of the native material. Other materials retain their prior mapping. | Compare both eyes between cabin shade and field daylight. Verify the outer sleeve and the left cuff while the arm is raised. Lower detail can retain flat caps. |
| [Cabin workbench](CABIN_STUDIO.md) | Keep both the optional physical deck and the standard panel. The camera settles clear of the door. A presented tape keeps its pickup priority. The shot comes from the lens. Both hand grips, a physical shutter, ejection, marker strokes, prints and notes were exercised. A physical Continue reached the ACC. | Check the reach, touch feedback and comfort of consecutive grabs on Link. Confirm ordinary iDroid reopening after leaving the cabin. |

The C++ simulation used 2,349 poses, 25 owned sidearm receivers and 1,695
reload paths across 113 receiver/feed pairings. Only three receiver assemblies
had live socket measurements in this run. The remaining synthetic placements
exercise coordinate transforms. See the [fit contract](BODY_GEAR_PLAN.md).
A simulator pass does not clear any of the five release gates.

### Cabin 3D space, cassette tapes and body/cabin equipment — 19 December 2026

Checked development `30b7bd0d6ae5` passed all 63 CTest groups (12,235
contract checks) and PowerShell installer checks, and is deployed to
both TPP and GZ. Physical Quest Link and both-eye live verification
remain open.

| Area | Verified defect and change | Remaining check |
| --- | --- | --- |
| Cabin 3D space | ACC/fallback Title initialized `OpeningSelector::origin_` from raw 6-DOF HMD pose (tilting gravity, floor and seat heights); `CabinStudio` rendered via previous-frame `roomTracking` (jumping on snap turns and swimming while walking); Recenter/OpenXR rebase wiped cabin walk and reset all 6 cassettes; `frontEndOrigin_` stayed stale after cutscenes/menus; `snapYaw` persisted across loading and `cabinTransit`; physical leaning bypassed cabin hull bounds while Pause/iDroid was open; `containCabinProp` lacked ceiling bounds and `CabinProps::step` tested cassette top against side surfaces. Fixed via upright origins, world-anchored studio room/camera rendering, separate `cabinSceneGeneration`, rising-edge `frontEndOrigin_` refresh, transition `snapYaw` clears, menu-open lean sweeps, ceiling clamp, and bottom-edge support checks. | Verify Title Cabin and ACC walking, snap/smooth turns, recenter, pinned wall prints, and seated-to-standing reach in both eyes on wired Quest Link. |
| Cassette tapes | Carrier guidance funnel was inverted onto the wall side (`+Z`) and rejected Side-B (`normal.z < 0`); `clearWrist` 5.5 cm ground push held left-hand aisle insertion short of the carrier; `indexTip` used the DIP joint instead of fingertip pad and trigger Eject was disabled whenever `indexTipTracked` was true; mid-insertion Eject snapped `lidOpen` to 0; grabbing a `presented` tape immediately re-trapped it in `guiding`; 1-frame `contact.atLatch` lag dropped quick releases; `OpeningSelector` stalled 5 s on a missed D-pad pulse and `openingFocus.ready` flickers wiped title cabin bounds/rig. Fixed across `cabin_props.cpp`, `opening_selector.cpp`, `controller_rig.cpp`, and `xr_runtime.cpp`. | Test both hands (including left-hand aisle reach), Side-A/Side-B insertion, fingertip and trigger Eject, and title action routing in live TPP. |
| Body & cabin equipment | Left-hand Item pouch grip OR'd into right-hand `ownsGrip`, disarming weapons and blocking holsters/throws; `PouchDraw` and `updateCabinGear` defeated `GearContact`'s 1-second grace window; all 16 pouches were gated on unused `SKL_620_ITEM_SIM`; arms-only mode lacked a hip-anchored field camera holster; grabbing an already-selected stowed weapon immediately cancelled `receiverPull`; right-hand `cancelBodyDraw()` dropped left-hand Item equips; non-`hg10` stowed sidearms lost thigh-holster contact; chest-drawn binoculars stowed on iDroid open or >500 ms loadout gaps; studio-squeeze suppression used 6.5 cm instead of 13 cm/8.5 cm radii; Cabin Studio keyboard lingered after dropping/pinning paper and hovered invisible keys during `confirmPaper`; GZ wrist equipment picker never updated `pickerDrawTime` and GZ camera FREEZE soft-locked input. All repaired; unmapped rare TPP pouch IDs in `pouch_models.hpp` and full GZ body-holster/pouch parity remain open. | Verify TPP right/left pouches, holsters, sidearms, arms-only hip camera, chest binoculars with iDroid, and GZ wrist equipment picker in live play. |

### GZ return from the map and TPP cuff check — 19 December 2026

On `090e169210cb`, the first TPP FOB notice refreshed both the articulated
hand and the matching rigid cuff. The completed notice released its pause
and restored the prior restrictions. The hand and screen moved together
after reopening. A transition separated the two eye captures during the
first notice. The unfinished tutorial path and physical fit remain open.

GZ lost a submission on each close with untagged camera-only images.
Its arm adapter is separate from the TPP rig. Requiring the joined GZ
skin before drawing kept the preceding map intact on `2a39be36900d`.
That exposed a second failure. The compositor dropped two submissions
per close even with the correct map images, 145 and 113 ms old.

The compositor now reads the handset flag from the admitted pair and
compares it with the immediately following field generation. Only a
pose mismatch with a fresh rig can retain that exact stereo image.
The player, camera, activation, focus and spaces must still match.
Pause, a reopened map or an image older than 250 ms ends this allowance.
The original poses and eye rectangles remain attached to the pixels.

On `4309830f1621`, GZ returned from both map closes, rifle use and
Pause without an empty submission. In two five-second windows per state
the average fresh pairs/s were 34.03 before the map, 37.23 while open,
35.61 after closing, 35.42 after reopening and 38.93 back in play.
The short samples show a pacing shortfall throughout. They do not isolate
its cause. See the [observations and frame timings](FREE_PLAY_ACCEPTANCE.json).

### Second rigid shell and GZ map stow — 19 December 2026

Both games returned their first three Present calls on `3aaebe5f1b5b`
with the game-specific swapchain. TPP resumed from Continue with no
empty frames and completed two handset cycles. The FOB notice exposed a
second rigid shell with one LFOREARM joint, root parent and matching
body placement. It now follows the same palette as the articulated hand.
Other resources still need the full hand layout.

At the GZ overlook, two stows lost two and three submissions respectively.
Both were pose-only rejections. A command-time check alone missed these
returns. The follow-up remembers the last live map and accepts only the
same terminal during VR stow or the first following field generation.
An intermediate wait for the same player's skin can preserve the event
without admitting new pixels. The 250 ms limit, original eye poses, camera,
activation, tracking space and focus still apply. See [the measured
windows](FREE_PLAY_ACCEPTANCE.json) for startup, movement and optics.

### Resize and completed FOB guide — 19 December 2026

The shared method change on `f9a099f7f794` let TPP enter the ACC without
an empty submission. A separate GZ startup re-entered ResizeBuffers with
the capture mutex held. This supersedes the shared method approach below.
The game now receives a forwarding interface from its factory. The two
window tests check a second untouched swapchain, nested Present, a live
backbuffer resize refusal, release, successful resize and resumed Present.

TPP mode 10 paused the terminal before Help opened. A fresh controller
sample differed from the previous palm by 20 degrees while no new skin
or handset was attached. Waiting for the paused skin now preserves the
last joined pair. The regression failed before the change and passed
after it. During Help both eyes showed a stationary cuff while the hand
moved. Only one modular part refreshed. Verify the current model and
assembly before carrying over any older costume result. After the notice,
two ordinary cycles and 0.247 m of walking completed in the same session.

### First Present and GZ map return — 19 December 2026

On `9d7e8dea0191` TPP stopped during the first forwarded Present. The
crashing thread exhausted its stack inside a repeated Steam overlay call.
The precise initialization order remains unknown. Capture now forwards
through the two DXGI swapchain method entries. It leaves the graphics
function bodies alone and restores only entries it still owns. Both render
window tests run a real test Present, normal Present and resize through a
second consumer. Check native startup and both eye images in each game.

The same build reached the GZ overlook. Guard marking, clearing, marking
again and a separate anti-air gun radio answer were observed. The guard
radio answer, hit, reload and mission progression remain open. Both map
closes lost projection 116 ms after a VR Menu press. A pose-only rejection
can now retain the admitted pair for up to 250 ms from both the stow and
the sample. The original player, camera, focus, space and terminal or its
first closed generation must match. Pause, reopening and tracking loss
disarm retention. No rejected draw becomes a new image. Check both closes
and ordinary movement under load. See [measurements](FREE_PLAY_ACCEPTANCE.json).

### Stereo stalls and Continue — 19 December 2026

The [follow-up simulator run](FREE_PLAY_ACCEPTANCE.json) used `902653ffafb8`.
TPP reached all four grids on the completed ACC save. One-tap stow and
reopening worked on the reviewed route. A notice interrupted a hand sample.
Three tab checks missed a held input even though the page changed in both
eyes. One native button trace lasted 67 ms. A Back during loading did not
escape the grid. Waiting for the page to settle allowed Back to return to
the cabin. Keep the guide, input timing and physical hand checks open.

| Report | Reproduction and change | Remaining check |
| --- | --- | --- |
| GZ starts black, binocular view sticks | Both eyes held a loading panel for over two minutes. Stereo draws completed while the same 150 ms check discarded work at multiple delivery stages. TPP also retained a cabin image through hundreds of completed pairs. A fresh joined draw can now carry its original player, camera, reference, focus and menu identity through a bounded transfer. XR verifies it again before releasing the two images together. | Check first projection, sustained new pairs, image age, delayed deliveries, weapon turns and stow under load. Check ordinary rendering separately. |
| Brief black frames entering the ACC | Five empty submissions occurred after the physical Continue pulse and before native title closure. A camera-only pose mismatch with the same skin owner can retain the exact preceding pair for up to 250 ms from confirmation and from the sample. Repeated button samples cannot extend this interval. | Check the title-to-cabin handoff while moving. Retain the ordinary rejection of mismatched skin and camera updates. |

The render deadline stays at 150 ms. A 500 ms transfer ceiling is a safety
bound. Headset performance is still judged against the runtime period.

### Cabin and Ground Zeroes gameplay — 19 December 2026

[Simulator observations](FREE_PLAY_ACCEPTANCE.json) belong to `f767bdf69464`.
The changes below require review on the next checked build.

| Area | Finding and change | Remaining check |
| --- | --- | --- |
| ACC iDroid | One Menu pulse delivered START across a neutral gap. The terminal closed and reopened. The control now consumes a pulse after delivery is interrupted or the terminal changes. | Stow and immediately reopen on a separate tap after movement, Help and a tracking interruption. |
| Notices and guides | Bonus notices took over while the ordinary popup flag was clear. The stow and open paths check the foreground notice and revalidate terminal state. A no-op Lua result or unreadable closing flag cannot release guide restrictions. | Check all four grids through Back and re-entry. Use a real unfinished lesson for forced stow and progression. |
| Movement and hands | Tests reproduced double application of the walking offset during map focus and lean becoming permanent movement at contact. Walking, physical lean and the menu anchor now use the same cabin frame. Tape alignment uses the displayed solved palm. | Check the aisle, walls, both grips, open lid and withdrawal through motion. The earlier short reach remains an observation from its own setup. |
| Title and workbench | A lost grip during a menu switch could seat a tape. Losing focus now cancels the pending selection and requires release. Ink follows the touched sheet. Missing photo uploads retry and another optic cannot supply the finder image. | Check both hands, overlapping notes, camera stow, reload, Eject and Continue. Verify physical reach with the personal profile. |
| GZ weapon view | Two empty submissions during ready and lower had the same short rig mismatch. Only this transition can retain an already accepted, matching pair for up to 500 ms. | Check draw, aim, fire, reload and lower through real combat. Other empty frames remain unclassified. |
| GZ recon | A new owner, marker pool or activation now starts a clean query. Partial homing reads cannot overwrite the native state. A failed point read cannot target the origin. The mission restriction must be readable before radio dispatch. | Repeat clear with the physical controls. Verify occlusion, terrain placement, enemy labels, glow and optic materials. The map pin dispatcher alone does not supply a verified binocular terrain hit. |
| Stereo and pacing | GZ retained an image for up to 23.756 s in the sampled windows. The lens path reuses the two head transforms, skips invisible glass and discards expired pairs before copying. The two diagnostics writers now serialize complete reports. | Compare equivalent windows in each game. Verify final eye content, depth, freshness and the diagnostics stream. Sustained pacing and idle blackout remain open. |

The simulator now uses a viewing grip for the left-hand screen. The original
edge-on test pose did not justify moving the native handset. The GZ session
also exposed a stale Steam running flag. Only a verified GZ executable with
no active game uses the direct fallback in that case. Steam remains running.

### Ground Zeroes launch — 19 December 2026

The physical launcher rejected the installed GZ directory because it required
mgsvtpp.exe. GZ also inherited a custom resolution from the saved display
file that the TPP-only graphics editor rejected. Both launchers now use the
selected executable and headset runtime. The GZ folder passes Meta Link
preflight. The launch fixture verifies Steam ID 311340 and environment cleanup.
GZ owns its fixed canvas, the game-specific binocular assets and its own
settings. On `f767bdf69464` the initially exclusive swap chain became windowed
and the preview reached 1280 × 720 with native 3840 × 2160 retained. The
simulator showed the startup logo and autosave notice in both eyes. Physical
gameplay and operation completion remain open.

### 1.0 triage — 19 December 2026

FP01–03 and FP05–10 have implementation with acceptance pending. FP04,
FP11 and FP15 are partial. FP12 tracks breadth. FP13 and FP14 have scoped
resolutions. FP16 needs reproduction, FP17 retains visual limits and FP18
needs diagnosis. See the [release order](RELEASE_PLAN.md) for the additional
idle, menu, performance and garment checks. This audit changes no field
verdict. The new optic exposure test exercises a synthetic viewport only.

### Loadout on Snake's body — November 29

Field receivers now have direct right-palm contact for the six custom firearm definitions. The fitted torso carries the binocular, handset and quick-draw positions. Outfits with the native item joint can open the wrist equipment picker from that pocket. A physical draw starts with hand-driven motion and passes control to the existing functional equipment path. The game owns firing, consuming stock and restrictions.

The same field snapshot now carries eight Support and eight Item subindices. The Afghanistan loadout has one empty Item slot. Its eight Support models, phantom cigar and NVGs come from locally imported retail geometry. Water-resistant and smoke cartons share a VR folded carry form. The three medicines share the scored tablet silhouette from their native loadout icons. Pouch pickup keeps the source ID through hand movement, checks the current slot on release and leaves use to MGSV. The accessory and belt positions are VR fits. [Body gear plan](BODY_GEAR_PLAN.md)

On installed development `11ffc837dcbb`, the on-foot simulator check matched all 15 occupied pocket entries to the retail loadout. Both final eyes showed all 15 held forms across the draws and wrist turns. The glove obscured the tablets from above. Turning the bionic palm toward the viewer exposed each at the fingers. The empty magazine selected native Support index 1, and drawing the original stun grenade restored index 0. The main and back receivers and the sidearm also reached the right hand. Physical fit, precise finger closure and clearance between bulky adjacent objects remain open.

On `4b1f8960a62e`, all 15 occupied compartments matched the native selection and supported the full reach, lift, inspect and return sequence in Afghanistan. Close inspection showed the medicine between the fingers when the palm turned inward. The binocular completed its chest-to-hand transition. The left iDroid opened its native map. The sidearm missed once after the back primary, then drew on a fresh reach. Night vision activated in both eyes on Item selection and the original selection was restored.

Development `a427f72633d4` preserves the calibrated holster contact across the previous weapon's Ready animation and waits for an actual controller pull. The hip primary, back primary, sidearm, chest binocular and left iDroid all drew in that order in one field run. Both eye images were reviewed.

On development `2214413ff2cd`, Snake drew all five fixed pieces of gear in a single crouched Afghanistan sequence with full-body IK. The pistol stayed at the grip on squeeze, moved about 3 cm with the hand during the partial lift, handed off to the native sidearm and returned. Both eye images showed all five held devices. The jacket obscured the holstered grip when looking down, including in the standing check. All eight Support and seven Item draws and returns completed while standing. The palm and edge views exposed the carried pieces in both eyes.

On `a82e85ad68de` the leather-jacket cargo pockets matched the native trousers. The eight Support and seven Item draws showed the expected carried models in both eyes. Four Support returns missed the lower row after the wrist inspection. The down-look still put the collar in front of the pistol. On `309bb57f5613` the tracked head published independently of the solved neck. The pistol grip was visible in a straight-down view and all eight Support returns succeeded. A direct look over the thigh showed the field photo camera immediately above the grip. On `af2d80aa8bb3` this outfit conceals the stowed photo camera and shows it when picked up. All 20 equipped draws completed with full-body IK. Sidearm travel before native handoff measured 4.8 cm crouched and 4.6 cm standing in the partial-draw check. The normal crouched downward view exposed the grip in both eyes. The jacket can obstruct it when standing or leaning at a steep angle. The sample magazine and NVG draws selected the native entries, and the original indices were restored.

### Cabin cassette print

The November 21 trailer exposed reflected SONY lettering on the loose cassette and in the open player. Development `89e11a7521cd` corrects the horizontal basis of the owned cassette shell. The action labels use their existing front and rear UVs.

### Coco’s Phantom Pain feedback — 15 November 2026

The November 15 Discord message and its full `Nightly 2026-11-12 feedback.txt` attachment describe the reports on that nightly. [Coco’s Discord thread](https://discord.com/channels/@me/1550036428556079174)

| Report | Current disposition |
| --- | --- |
| Legs sometimes appear ahead of the camera while crawling | `6faeb8d8db6c` keeps the body concealed during a transient unknown field stance. The native posture roundtrip passed. Both prone eyes showed hands, forearms and ground shadows. Full Body was off in the simulator. Full Body on with live IOBT and the complete shadow silhouette still need physical review. |
| Two-handed forward reach is restricted in crawl. The front grip also looks wrong while crouched. | `879ece154ca9` lets the prone clavicle pivot through a floor-checked reach, preserving native arm lengths. With the firing hand 12 cm farther forward, the equipped sniper acquired left support in three crouched and three prone trials. Both eyes reviewed at a held contact. Sustained forward motion under grip and Coco's other weapon geometry remain open. |
| Releasing the move stick can take Snake 0.5–1 m sideways, usually right and most noticeable crouched | `7e9729b4376a` limits the native locomotion step after verified stick neutral. In matched flat pulses, maximum horizontal carry from first neutral fell from 0.470 to 0.006 m forward in crouch, 0.356 to 0.017 m right in crouch, and 0.308 to 0.039 m forward standing. The exact large uncommanded sideways step and physical controller behavior remain open. |
| Small crouched inputs can move too far or begin with alternating left/right steps | Small crouch input retains the native creep range. The checked native stop reduced the forward and right 100 ms crouched pulse carry to 0.006 m and 0.017 m respectively. The alternating-step report and high-stick crouch gait need targeted review. |
| Larger rocks and steep edges can turn Snake unexpectedly or interrupt travel | The prior build changed native body yaw by 94° after a commanded reversal at the second ridge. `7e9729b4376a` reached the same ridge, gained 0.30 m over 0.43 m horizontally, settled within 0.045 m after a sampled uphill release, and held the fixed-head view within 0.02°. An unsolicited turn remains open. |
| Suggestion to recenter on mortar and mounted-gun entry, possibly on stance changes | On `8e4fdc46e343` the Sloped West gun accepted crouched entry, aim on either handle, firing and dismount. The front approach centered the gun. On side entry Snake was still turning when the VR view latched. On the follow-up, gun and view settled within 0.01° on side entry with a stationary headset. The type-81 mortar remains open. |
| Picked-up enemy rifles such as the AK-47 shake in the hands | On `aa670674f687` the left glove swapped the hip rifle for native West AR equipment 27 from 4.016 m. The previous hip rifle appeared on the ground. Snake still had Support selected, so held-rifle and sight jitter remain open. |
| Helicopter sequences still stutter | On `6faeb8d8db6c` at 2368×2576 per eye, the settled native flight ran at 89.08–90.00 fresh pairs/s with 36 repeats in 18 windows. A flight-start window fell to 59.46 fresh pairs/s. At 125% source size the same flight reproduced sustained cadence loss. The report remains open. |
| Supersampling adds stutter despite low, stable reported CPU/GPU times | Reproduced on the same simulator sortie. Raising source size from 2368×2576 to 2960×3220 per eye reduced median delivery from 89.68 to 72.20 fresh pairs/s. GPU scene time rose from 6.62 to 11.79 ms, above the 11.11 ms refresh budget in this configuration. The original profile was restored. Physical low-timing stutter remains open. |
| A yellow rectangular filter has visible edges in early sandy areas | Both eyes of the corrected build's sunny landing-zone view showed the terrain with no visible rectangular boundary. The engine already suppresses the identified monoscopic storm camera spray in first person. The exact report scene and effect remain open. |
| Ladder grabs can place Snake about a metre to the left | Open. Capture a specific ladder and compare native grab alignment and rendered hands. |
| Mortar positioning can be off and its aim is hard to read with HUD elements disabled | The existing mounted eye and physical handle paths are in place. The approach to mortar 002 stopped at detection at `(42.68, 331.30, 125.88)`. The alternate mortar 001 approach stopped at its first detection check at `(44.37, 330.88, 150.31)`. Both earlier attempts left full health and sent no mount input. On the later sortie Snake reached mortar 002 at full health and pressed Interact. He stayed on foot. Entry alignment and HUD-off aim remain open. |
| Rocket Arm camera can stop following, crowd the exhaust, zoom far away, lose its aim point or hide the arm | `6faeb8d8db6c` uses the projectile camera's native visibility and near plane for the wrist feed. The Stun Rocket Arm steered and returned successfully in a 6.2 s sample. Both eyes showed the wrist display. Exhaust remained visible in the lower corner. Wider camera behavior and launch alignment remain open. |
| Rocket Arm launch can diverge from the aim direction even after recentering | On `8e4fdc46e343`, the solved left socket differed from early native flight travel by 49–56° before deliberate steering. The projectile camera and travel direction converged within 0.2°. The projectile returned. Pre-trigger socket data was unavailable on this build. The follow-up exposed the socket before the trigger. On its checked sortie the last ready pose differed by 6.54° from the earliest measured flight segment. Alignment at the launch instant and impact remain open. |
| Binoculars can mark enemies through walls or other obstacles | Automatic acquisition and explicit marking require a clear ray to the selected actor. At Sloped West on `7e9729b4376a`, the physical binoculars acquired and explicitly marked the exposed watchtower guard. Two other soldiers did not acquire from the same vantage, including a line obstructed by the camp fence. Both eyes reviewed. The explicit solid-wall case remains open. |

### Field draw and throw — 21 November 2026

The field interaction batch on `575b896f54be` selected all four native draw slots with the right controller and preserved the firearm loadout. Grip release launched grade-two stun grenade 374 and empty magazine 349 through the game's projectile routine. The stun grenade consumed one unit. Landing locations, guards hearing either impact, throwing loose trash and remote shoulder carry still need separate verification or implementation.

### Title-to-cabin blinking at increased eye size — 21 November 2026

The side-entry check on `2a3a528ace7b` measured a 73.43° initial separation between gun and view. With the headset fixed, the separation dropped below 0.01° as Snake stepped into position. Both eyes showed the mounted gun in front. At mortar 002, Snake reached (89.249, 334.033, 99.102) at full health, faced the fixture and used Interact. The native state stayed on foot. The real Stun Rocket Arm's last ready socket differed from the first observed flight segment by 6.54° on this sortie. The projectile returned and both eyes showed the wrist feed. The exact trigger frame and impact remain open.

The separate headset report of losing center during movement and hand interaction could not be matched to a physical run in the two available game logs. A reproducible camera contract failure did absorb a simultaneous 20 cm reach when the OpenXR LOCAL origin changed. The correction uses the runtime's space-to-space transform. A physical replay and turns while leaning remain open.

Repeated simulated seated reach/turn/return cycles in the production camera code also left a persistent horizontal offset. A regression using four 45 cm reaches and 30° turns failed on the preceding code and passed after pivot compensation was reduced during the physical return. Physical headset reproduction remains open.

On the same development DLL, the left iDroid reached mission preparation and the native free-roam sortie loaded Afghanistan and disembarked. Both eyes showed the sunny landing terrain. With automatic cover enabled the 90-second Sloped West approach stopped 15.8 m short of the barrier. The subsequent 45-second approach identified the authored type-82 gun under its new runtime ID and ended 8.6 m short, undetected and at full health. Neither approach exercised the reported contact or mounted behavior.

With travel time extended, crouched Snake entered native wall cover at (152.038, 329.193, 52.054) on stick input into the barrier. Stick input away cleared the native cover state on the first observation. Both eyes were reviewed. Sliding along cover remains open because the ordinary traversal probe stopped before sending the lateral input.

The longer approach also reached the type-82 mounted gun. One interaction cleared ordinary action and moved Snake about 1.7 m to the operating position. He remained crouched with his hands free in the eye images. All 54 subsequent observations reported on-foot controls. The standing-only posture check excluded crouched operators. The follow-up allows crouched entry for the two recognized stationary-weapon actions. The raw action ID on this specific gun, physical handle control, firing, recenter and dismount still require verification.

At 2960×3220 per eye, the intermediate DLL `caa53c2405c4` submitted 57 empty frames during a late first rig. The next DLL `6a0554a72e05` retained the pending menu during that wait. Its 5-second windows accounted for 5,799 frames. The sole empty submission coincided with native title closure at rig age 95 ms with the same camera owner and activation. Continue reached the ACC and both compositor eyes showed the cabin. The display profile was restored byte-for-byte. On the final DLL `871ad607d6e2`, the same route reached the ACC with zero empty submissions in 13 complete windows (5,840 frames). The left and right final eyes were reviewed at Press Start, Continue hover and ACC arrival. The helicopter performance report above tracks the full sortie.

### Cabin handling report — 18 November 2026

In the field replay on `95ca0f1e21b1`, all samples after grip release showed neutral controls, starting 42 ms after opening the glove. The native throwable stayed equipped and no hand-directed launch was observed. The revised gesture handles uneven pose arrival and brief skin publication gaps. The field glove also offers the selected dropped instance through the native pickup prompt. A real rifle swap remains unverified. The debris physics owner and the handoff from a remote downed actor to native carry are unresolved.

In the Afghanistan field on `5f976a1605a1`, an empty left hand acquired Golden Crescent at 7.90 m and 9.39 m with optics stowed. The game harvested two distinct locators and their repopulation flags read 255. Both eyes were reviewed around the second pickup. This covers the field harvest gesture. Other collectibles, dropped weapons, loose props, impact distraction and remote body carry have separate acceptance gaps.

The new gravity glove gesture targets registered loose tapes, the camera,
marker and loose paper. The prop travels to the receiving hand and drops if
the gesture loses grip, tracking or scene ownership. Direct cassette insertion,
camera operation and paper attachment retain their existing controls. Added a
close squeeze to the native rat's palm pickup. Shelf and wall response changed
for loose studio drops. Full collision coverage for the cabin, moving native
fixtures and headset review are open. Older rat pickup observations apply to
their original candidate.

One right-hand title-cabin cassette pull, catch, lift and release was observed
on checked development `6fe805ac6e20`. The portrait clip shows the cassette
leaving the seat and dropping to the floor. The sleeve partly obscures contact.
The native rats in the shot remain on the floor.

### Prologue return point — 11 November 2026

**Verified local section bookmark; exact-position save system remains open.**
`prologue-escape-bookmark` survives MGSV process42892 exiting and restores in
process9856 through native Continue/Resume. Retained `20261111T194752680054Z`
returns to the first playable hospital escape, with Ishmael and the native rail
restored. VR movement advances4.051m and triggers the next helicopter scene.
Both settled gameplay eyes and subsequent cinematic eyes are reviewed. The
immediate transition capture hit a blank fade and remains a failed capture;
the fresh pair and native transition support the narrower progression result.

The archive captures the native checkpoint at section41, not the later live
AfterHeliDemo position. Both tested crawl sections report CanSaveAsCheckPoint=false.
Exact mid-rail restoration, later hospital bookmarks, VR bookmark selection,
PC reboot and physical Quest remain open. No save-anywhere feature was shipped.
The earlier title timeout did not diagnose lost hospital progress; native Continue
was still pending. [PROLOGUE_BOOKMARKS.md](PROLOGUE_BOOKMARKS.md) records how to
reuse this return point without replaying the opening. Original campaign and
settings were restored byte-for-byte; owned sessions closed and Steam retained.

### Save after closing / direct return to a test situation — 11 November 2026

**Private scoped proof; user-facing feature and full-game acceptance open.**
On unchanged development `3f82200547cb`, a separate native checkpoint file survives
MGSV exit and restores mission30010/Seq_Game_FreePlay at the chosen XYZ through an
explicit native mission reload. Story33, life7801 and HIP871 match; yaw rounds
from-136 to-135 degrees. Both restored final eyes are reviewed in retained
`20261111T184636809945Z`; subsequent ordinary VR movement advances0.626m in
`20261111T184721543360Z`. Stock Continue returns to ACC instead. The setup-only
field-position wrapper was removed before saving and cannot survive the restart.

`20261111T184951669656Z` retains the bounded startup deadline failure at the
hospital title before native Continue. The earlier inference that this meant the
checkpoint replayed the whole opening is superseded by the later proof above.
It is not a diagnosed save corruption or a complete prologue test. Native
CanSaveAsCheckPoint=true coexists with a non-playable
cinematic and mission-playable=false. Do not force save eligibility or promise
arbitrary cinematic/time/AI restoration. No new hospital checkpoint was written.

The public nightly has no new save feature. Required implementation remains a
transactional, account-bound named-bookmark flow with backup/rollback, native
version/mission/position validation and VR selection; broader mission progress,
enemy/quest/animation state, power-loss/PC reboot and physical Quest remain open.
Original six save files, controls/config and Meta64 runtime hashes were restored
and verified; owned sessions closed and Steam retained. Exact comparison and
cleanup receipts: `artifacts/save-resume-20261111/`.

### Reproduced competing sight references — 9 November 2026

Retained `20261110T025330205866Z` on d4a9 shows two red points in the current
st02 1x optic during fixed-weapon +/-10mm head motion. Pixel/projection analysis
matches one to the infinite collimator and one to the native finite reticle quad.
Checked/deployed `3f82200547cb` (`ad4f1f4`) suppresses only native group5136384d
on the exact current st02 model while the physical 1x replacement is active.
Native Show/Hide intent is retained for stow and teardown; housing/glass/laser and
ballistics are unchanged. Three source reviews, all62CTest and installer checks
passed. Retained `20261110T032300298199Z` passes six scoped live cases: both eyes
retain glass/housing and laser; fixed-weapon +/-10mm head shifts show one stable
collimated point and no competing finite point. Release/re-grip was exercised.
Retained `20261110T032741381764Z` adds a same-controller-pose trigger case with
ammo40->38; this proves discharge, not an independently observed target hit.
Its native RIGHT-eye movie excludes compositor-only reticles. No all-sights,
impact or physical-headset acceptance is claimed.

Baked models contain an equivalent isolated quad but their current receiver
ownership is unproven, so this patch does not claim them. The separate saved
[2,4,8,1] scope was inspected at2x in retained `20261110T030409761070Z`; scene and
reticle attribution/hit agreement remain separate. The measured109mm mechanical
offset alone is not a defect diagnosis. See `artifacts/sight-alignment-20261109/`.

### Cockpit adversarial repair batch - 9 November 2026 (checked development)

Latest checked development is installed in TPP:
`d4a9fbaeb657fd61f76c591959ef831d54485cae1a87722bf9983e5e6e649a15`.
All 62 CTest groups and packaged installer checks passed
(`artifacts/cockpit-audit-native-boundary-build.log`). The batch repairs cassette
idle/throw/tracking behavior, studio release/timing and storage recovery, narrowly
owned adult D-Dog visibility, native rat package ordering/realization/contact, and
supported recessed cuff geometry. Steam and the published play pin remain unchanged.
This is scoped checked development, not whole-game or physical-headset acceptance.

The user requested a complete cockpit audit and repeated adversarial review with
three collaborating reviewers/coders. `artifacts/cockpit-audit-20261109/review-iterations.json`
records actual challenges and revisions; `adversarial-audit.md` inventories fifteen
separate gameplay criteria. These are not fifteen successful live playthroughs.

Final native rat interaction is observed in retained `20261109T174022319502Z` on d4a9.
After a bounded low approach and refined open-palm offer, native logical rat1 is held
on the right palm at1197.39m, then lifted28cm to1197.67m with held/lifted true and
continuing skin updates. Whole rat/palm contact is visible in both held final eyes;
lifted images retain feet/palm contact but crop the upper body. Lowering returns rat1
to native floor1197.3m and it walks away. Rat0 then enters contact proximity; deliberate
withdrawal clears held and selected to0, with both native rats continuing to move.
The final withdrawal pair is partly forearm-occluded, not proof of two simultaneously
visible rats in both eyes. One HMD and four controller restoration events are retained.
Exact review: `independent-final-rat-contact-review.json` and native contact-held,
contact-lifted, contact-lowered and contact-withdrawn observations.

All six contact action cases report observed_pass, but the aggregate run is FAILED
because recording segment0003.mp4 failed; release_ready is false. This recording
failure is preserved. Native observations and reviewed final-eye stills establish the
scoped interaction, not a clean whole-run or continuous-video pass. Earlier retained
`173437019666Z` includes an already-satisfied crouch proof precondition, a corrected
crouch pass, and a20cm head packet rejected before input because required orientation
was omitted. Those procedure failures are not rat/gameplay failures. Final Continue
`173324638047Z` reaches ACC; both arrival eyes are independently reviewed. Final d4a9
interaction scope is ACC/right hand/logical1. Title rat appearance was observed earlier
on aa389 workbench; title pickup, other hands/scenes and physical Quest remain open.

Rat investigation retains its actual failures: new dataset cold-load crash
`151003949222Z`, metadata-only crash `154440704636Z`, e994 order-only title/ACC boots
with unrealized models, then55c4 ACC appearance. aa389 introduced floor-contact and
logical-center preservation but exposed native rat1 walking2.531mm beyond a single
center-ray Xedge and being artificially unrealized. d4a9 removes that sampled X/Z
actor rejection while preserving exact native ownership, stop/enable/NPC rules,
original-first field forwarding, sampled vertical context and6m distance. Native AI
owns horizontal movement; actual native floor queries remain for contact/lowering.
Fresh root and model-foot agree; logical center is0.199951m above them. Carrying now
translates logical metadata by the same fresh root delta, never a guessed offset.

The user's ordinary-field rat absence/suspected regression remains separate and open.
A fresh mission30010 sample had registered definitions but no enabled rats; owned
free-roam source enables birds only. Cabin success does not resolve an enabled native
field habitat. No global rat fix or every-scene acceptance is claimed.

D-Dog e994 run `160112581139Z` has native response0-to-1 during the hand-only stroke
and visible close hand/neck contact in both eyes. Adjacent55c4 `165936797862Z` retains
close visibility and response1 after contact dwell, without a separately sampled
pre-counter. Both cover one right-hand adult-main3 ACC interaction. Earlier fbf75
invisible close-pet `153000462393Z` and3efd visible approach with counter0-to-0
`155256009317Z` remain their original failures/gaps. Other hands/outfits/title and
physical-headset acceptance are open.

The apparent missing helicopter is explained for the tested departure route by
retained55c4 `170123325433Z`: outward terrain becomes cabin/door/Quiet after right,
behind and left HMD turns; downward views show the threshold. Both final eyes show
vehicle geometry. Native passenger7168/type14 persists and camera/head separation
stays about0.137m. The actual RIGHT compositor proof is175frames/45.079s/3.882fps.
The earlier missing-vehicle/excessive-camera-excursion inference is retracted for this
route; the broader physical user report remains open. Exact directional evidence is
in `independent-passenger-direction-review.json`; no stereo-motion/headset pass.

Mounted55c4 `171219209609Z` reaches one stationary MG and observes correct viewed
right/left signs for both hands, zero re-grab bearing change and zero axes/hand mask
after release, with independent view retained. The hand inputs are immediate pose
steps: native yaw starts promptly but reaches90percent about682-732ms after final RPC,
then settles. This is not proof the user's desired feel is satisfied. The gun/contact
is cropped or outside held source-eye images, so convincing grip attachment and
both-eye motion remain open. No reversal was reproduced on this MG; every mount and
physical feel remain unaccepted. Earlier approach failure `163811774084Z` is retained.
Cover `164632272313Z` never proves eligible wall contact. Rifle `164715773307Z` shows
fixed native1x and HIPammo40-to-38 only, not magnified zoom or muzzle/sight/laser-hit
alignment. See `mounted-current-independent-review.json` for exact timing/source limits.

Full aa389 workbench `171732023594Z` remains FAILED at its intended left-marker board
stroke. Partial tape drop/recover/seat/eject, both-hand camera prints, typed TAPE note,
right-hand freehand stroke and new board attachment were observed in both final-eye
checkpoints. The intended left marker tip stays at least170.793mm from the target
plane; a transient stroke marks overlapping old note16 while target23 stays unchanged.
This is a contact/procedure attribution failure, not established dead left-marker
input. Old gray board items remain. Prior fbf75 idle/workbench observations remain
scoped to their original builds. Exact failure: `independent-final-workbench-review.json`.
Cuff repair admits native recessed lining selectively; the left closure remains flat
and large sleeve ends remain conspicuous. Source/fixture passes do not close visual
rig acceptance, persistence/gallery or remaining studio combinations.

The [115.1-second partial audit edition](../private/showcase/cockpit-audit-edition-20261109/index.html)
contains ten labeled chapters from six same-day fbf75/e994/55c4 takes. Exact candidate
and native RIGHT source-eye labels remain visible. Its rat chapter is appearance only;
the later d4a9 pickup evidence is separate. Original audio remains; full AV decode and
sampled visual review passed, listening pending. SHA256
`8faf52d55e25f55c79c92ef70214576e9cf2d85667abaf9da69a9624f701443d`.
The old82.3s cut is unchanged. Neither is the complete TPP/GZ/full-capability showcase.

Both protected studio test transactions restored the exact original nine files/hashes;
latest receipt: `artifacts/cockpit-audit-20261109/studio-restoration-final.json`.
Final original settings/studio hashes and HMD/controller poses were reverified; native
buttons/axes and rat held/selected state are zero. The runtime owner closed only the
owned game/operator; Steam and unrelated operator sessions remain. The completed
studio backup transaction was removed (`studio-transaction-cleanup.json`); both build
slots verify and cleanup found zero obsolete builds. No background harness remains.
Next: an ordinary field habitat with native rats actually enabled; real optic/laser/
muzzle-hit alignment across applicable weapons; eligible cover contact; visually
framed mounted hand attachment and physical feel; remaining studio/persistence and
shared TPP/GZ feature coverage. Preserve reviewed scoped passes, retained failures,
personal settings/saves and the published pin. Do not rerun unchanged acceptance loops
or call the game100percent complete.

### Sight alignment, mounted contact and ACC departure — 9 November 2026

Incoming physical feedback: laser useful; scope/dot alignment difficult across sights;
mounted hand steering reportedly reversed and stiff; ACC deployment view excessively
far from the helicopter, beyond the expected exterior shot. Cover requested for review.

This batch removes the independent scope-disc filter: glass, objective, housing and
muzzle retain the completed weapon pose, with existing whole-weapon smoothing intact.
The 1x collimator now projects its dot separately for each eye along the optic axis,
instead of painting it at the glass centre. Native laser and magnified reticles remain.
The old scope-filter setting is accepted for compatibility and labelled inactive.

Mounted handles accept a fresh squeeze started just before contact; tracking loss,
forced detachment and owner changes still require release. Mounted right hands bypass
whole-weapon smoothing (the user's effective value was 100 ms), matching the unsmoothed
left hand. Native yaw signs are unchanged: the full coordinate join and retained
22 October native recordings do not establish an axis inversion. The reported reversal,
all mounted types and physical grip/response remain unresolved acceptance items.

Scripted cameras, including ACC departure, retain exact native translation rather
than trailing through the 250 ms position filter; exterior shots and yaw comfort remain.
Final review rejected an initial cabin-play condition: native demo ownership clears
that flag. The corrected path and regression use the actual scripted-demo state.
This repairs a source-demonstrable moving-shot lag, not a claim that the reported
headset excursion has been reproduced or fully resolved. The new regression covers
30 m/s motion below the camera-cut threshold.

Cover audit: assistance defaults on; native wall attachment/exit and physical peek
are implemented, with prior 26 October attachment/release evidence on its original
build. Approach an eligible wall/sandbag with locomotion, lean physically to peek,
and move away to leave; raising the weapon alone should not force the stock peek.
No newly diagnosed cover defect or fresh cover acceptance is claimed.

Checked development `8960a4e53751` is installed in Phantom Pain. All 59 CTest groups
and installer checks passed, including actual D3D collimator pixels under eye motion,
mounted approach/release and native scripted-shot translation. Build log:
`artifacts/sights-mounted-acc-final-build.log`. The initial candidate passed tests but
was superseded after the unreachable ACC flag condition was found in final review.

No simulator loops or game sessions launched; no final-eye/headset acceptance added.
Next: user's physical sight, turret, cover and ACC review; diagnose turret reversal
on the actual affected emplacement before changing native yaw signs. Published play
pin and personal settings remain unchanged. Outcome documentation is newer than the
built source snapshot; no runtime source changed after the successful build.


### Ground Zeroes nightly publication - 27 October

The user requested the current nightly with Ground Zeroes and the accumulated VR work. The batch includes GZ first-person stereo, tracked hands/aim, left-hand iDroid, forearm HUD, physical recon and production owned-asset setup, alongside the TPP/cabin and contact repairs. The existing GitHub nightly workflow builds and verifies committed main. Three hardware-only tests remain local; the complete local 59-group run passed before publication work.

Published and anonymously download-verified: [nightly-2026-10-28-55b20f1ccc97](https://github.com/nikamigaming-create/MGS5VR/releases/tag/nightly-2026-10-28-55b20f1ccc97) from `55b20f1ccc979a19c741f479c191a6bf63b6e9e2`. All 56 hosted CPU-compatible CTest groups, Python checks and packaged installer checks passed. All 6 public assets and 231 manifest files verified; installer ZIP SHA-256 `3e3a9a75ca858ec8aec7d62793067307c2fa9123db8ee70c3a7f809ed776f462`. [Successful workflow](https://github.com/nikamigaming-create/MGS5VR/actions/runs/40631300775). The three GPU tests and native/simulator/headset sessions were not run by CI. Recommended release and local Play pin remain unchanged.

Next: finish successful physical pet filming, remaining applicable gameplay/settings work and the complete combined Field Kit showcase. Nightly publication does not close those existing acceptance gaps.


### Checked contact repairs and 4:23 combined working cut — 27 October

Development `6ef5532fb054d2ca0855c2d34264507e7495c1768d585e3790f85230ddf89011` is installed in both games. Physical animal interaction now runs in the native Lua transaction rather than XInput polling; the earlier simultaneous diagnostic had bones in 691/691 native queries but 56 missing-bone observations in the old consumer. The intermediate repair exposed an idle false pet from native skin/animal movement. The final repair requires raw controller movement and movement relative to head translation as well as rendered contact. Regression coverage preserves slow real strokes while rejecting animation-only contact, walking, head-only motion, jitter and rapid hits. All 59 CTest groups and installer checks passed.

Fresh TPP reached the ACC and Afghanistan field. A 702-sample idle observation remained at zero responses while outside contact. The attempted approach did not reach its predicted position predicate and D-Dog remained out of reach; a successful physical pet is still unfilmed. The first startup exited during initialization; a clean retry worked, with the original failure retained. These results do not certify the pet interaction or whole-game readiness.

The [combined private Field Kit working cut](../private/showcase/current-field-kit/MGS5VR-Field-Kit-working-cut.mp4) is now **4:23**, eleven chapters. It includes cabin interactions, clear field controls, paired iDroid/wipes, GZ recon/intel, live settings, and retained 26 October Rocket Arm steering/Blast Arm watchtower collapse. Original build scopes and audio are preserved. Full decode and representative layout review passed. It remains an incomplete all-feature showcase.

All temporary personal settings and tracking poses are restored, menus/inputs released and owned simulator/game/readers closed. Steam is retained; published play pin unchanged. Next: finish physical pet filming and remaining shared/game-specific gameplay/settings work, then complete the final feature video. GZ already has independent first-person VR; TPP-native powered arms/buddies are not claimed as GZ content.


### Clear field actions added; physical buddy stroke unresolved — 27 October

Retained `20261028T024923719888Z` on checked `19e51307a1a3` records equipment/commands open and release, equipped secondary ready/fire/reload, prone/crouch/stand and left-hand iDroid open/stow. Both ready, fire, reload and iDroid final eyes were reviewed. Ammunition changes 42→39→43 are observed; target hits/damage are not claimed. The combined private Field Kit working cut is now **3:28**, nine chapters, with a continuous 38.6-second field chapter, animated official controller lessons and original game audio. Full decode and representative layout review passed; the all-feature movie remains unfinished.

Physical D-Dog stroking failed in retained `025523260491Z`, `025844651644Z` and `031126539491Z` (28 October UTC): tracked hand contact/motion did not increment the native physical-response counter. The last take also records the dog walking out of reach. Generic motion-case pass is not pet success. Checked diagnostic development `41db3ae40e593fa2d023b6dabc93edd0850564e4be61c5391498918ad7b0e7cc` adds per-hand contact/reset state without changing thresholds; it is installed in TPP only. GZ retains checked `19e51307a1a3`. All 59 CTest groups and installer checks completed.

Next: use the ongoing TPP session to isolate and repair the physical-stroke interruption, then remaining shared settings/adapters and final feature filming/edit. Exact earlier field settings were restored; the active diagnostic eyepatch transaction is `private/showcase/clear-view-buddy-setting.json` and must be restored before session closure. Steam and published play pin remain unchanged.


### Ground Zeroes normal setup and animated controller lessons — 27 October

Checked development `19e51307a1a3af763b8b0b870421dda729069874ff1d5b190253175f795bc455` is installed in both games. Normal setup and Field Terminal now enable GZ's connected first-person rig and forearm HUD, with independent native adapters and correct GZ optic paths. The production importer selectively reads the player's GZS archives and imports the exact binocular model and four material maps. GZ updates preserve personal settings. Stale installer and launcher refusals have been removed.

All 59 CTest groups and installer checks passed. Actual owned GZ outputs match the assets used in prior simulator footage; TPP import still matches its model/material/shader identities. Both owned sessions remain closed, Steam and published pin unchanged. The 2:49 Field Kit working cut now contains animated official Quest Touch Plus instructions in the cabin, recon and intel chapters. Full video/audio decode and representative layout review passed; it is still the unfinished combined film.

Next: clear TPP field actions from the observed iDroid page, remaining shared gameplay adapters/settings and the complete feature showcase. Native GZ optic shader, visible glow-on and broad weapon/equipment/vehicle coverage remain incomplete. Installer checks do not extend gameplay or physical-headset acceptance.


### Ground Zeroes live recon visibility — 27 October

Checked development `50fca91f11de43814a3ef9a1839394b92ca57d25962227a73489bda79c1744ff` is installed in both games. GZ HUD Off previously left its native 79M marker visible (`20261028T020601947606Z`). The repaired native marker routing hides it in retained `021711220890Z` and restores it with Full in `021834570739Z`; both final eyes were reviewed. The separate GZ native glow material scope is connected, but visible glow-on is still unverified. Source actors, native fade state and personal controls are preserved.

All 59 CTest groups and installer checks passed. Exact original GZ controls bytes are restored, optic stowed, inputs/poses cleaned up and the owned game/simulator closed. Steam and the published play pin are unchanged. The single private Field Kit working cut now runs **2:49**, with eight chapters including a 12-second real HUD Off/Full comparison. It remains an incomplete film with source/build scopes retained in its edit indices.

Next: production GZ owned-asset import and remaining gameplay/control differences, clear TPP field footage, animated controller lessons and the complete combined showcase. Terrain marker interactions, independent world-enemy preference and visible glow-on remain unresolved coverage rather than claimed completion.


### Paired Field Kit working cut — 27 October

A single private [2:37 working cut](../private/showcase/current-field-kit/MGS5VR-Field-Kit-working-cut.mp4) now combines the cabin, a real TPP/GZ left-hand iDroid comparison with wipes, GZ recon/intel, live VR switching and body/eyepatch effects. Its [chapter index](../private/showcase/current-field-kit/index.html) identifies seven chapters. All 4,723 encoded frames and stereo audio decode; sampled motion/layout review is retained. This is explicitly not the finished all-feature film. Native source-eye footage and the 4.039-fps final-compositor VR switch remain separately identified. The recon chapter retains its preceding `fd053e` build scope; the new paired footage uses checked `050ae82a4832`.

Fresh GZ runs `20261028T012220370500Z` and `012347615433Z` show the left-hand handset/map and held rifle in both eyes. Clear-view TPP ACC iDroid `013412671686Z` shows open/hold/stow in both eyes. Personal eyepatch was temporarily off for that take and exact original controls bytes were restored. The later deployment sequence encountered a different remembered iDroid page and stopped at a mission acceptance dialog; cleanup cancelled/closed it. No mission was accepted. Both owned simulator sessions are closed and Steam retained.

Next: finish missing GZ native settings/adapters and remaining gameplay families, capture unobscured paired field actions, animate controller instruction insets and complete the final full-feature edit. Reopen TPP deployment from its observed current page rather than assuming MISSIONS root. Published build pin is unchanged.


### TPP cabin and shared-feature filming — 27 October

The same checked `050ae82a4832` development candidate is installed in TPP and GZ. Retained TPP `20261028T003108427231Z` records a continuous 77.33-second cabin sequence: cassette pickup/insertion/touch eject, either-hand camera prints and board attachment. Both final eyes were reviewed for cassette, camera print and board states. The private 75.7-second `tpp-cabin.mp4` chapter uses Field Kit graphics, official controller plates and original audio. It is not the finished combined film.

Field footage now includes equipped secondary fire (42 to 39), reload (39 to 43), prone/crouch/stand, left-hand iDroid open/stow, full-body on/off and eyepatch off/on. Both iDroid and body/eyepatch effect eyes were reviewed. The ordinary source-eye recorder excludes the controls panel; a separate 45-frame compositor take records VR off/on at measured 4.039 capture fps. Original personal values and the 300 ms binocular chord are restored. The editor recorder now supports the short compositor chapter and restores owned temporary file changes.

TPP recon remains incomplete: no target acquisition before an operator pose request timed out. The game kept rendering, a new connection recovered, and exact saved head/grip/aim poses were restored and read back. Retained failures distinguish script assumptions (wrong ammo slot/count and an early iDroid interval) from game behavior. Next: fresh matched GZ capture, paired side-by-side/wipe editing, then remaining feature adapters. Published pin and Steam remain unchanged.


### Ground Zeroes native binocular intel — 27 October

Checked development `050ae82a4832018d2832ce01c73a3697405addfcc622ae2eb1435488a75352a4` connects physical binocular X to the native mission event pump. Retained `20261028T002337220348Z` records the tower guard candidate and native request with matching identity. Both action eyes were reviewed. Local transcription of the captured process audio identifies the guard warning and instruction to avoid combat. This audio result is machine transcription, not direct listening. The earlier radio-UI hooks did not run outside authored binocular mode; their failed scope is retained.

All 59 CTest groups and installer checks passed. Inputs and temporary poses were restored, optic stowed, menus closed and owned GZ session closed with Steam retained. Published play pin is unchanged. A 16.6-second Field Kit recon chapter now exists privately with official controller plates, aspect-correct gameplay and original audio; the combined film remains unfinished. Next: deploy this checked candidate to TPP, capture the cabin and matching shared features, then assemble the paired Field Kit edit. Remaining GZ adapters and unreviewed gameplay contexts stay explicit in the ledger.


### Ground Zeroes native binocular acquisition, mark and clear — 27 October

Checked development `fd053ed8167ca89a9e3f2ec01b85b8035084024670de9ad7b781927f367064ca` is installed in GZ. The physical optic now drives the native character visibility job and native player marking. Retained `20261027T234007158128Z` shows the real tower guard at 79 m: 4× acquisition, A clear and right-trigger explicit re-mark. Both final eyes were reviewed at each state; the recorded source-eye take includes process audio. The earlier `5940c447d193` takes `232907` and `233026` failed to acquire because the adapter omitted the native optical range multiplier. Both failures are retained. The corrected adapter uses the same multiplier field as GZ's own binocular zoom setters, native collision results and native marking/clearing functions.

The current-player input ownership repair is deployed; these takes show no unsolicited optic stow. Both candidates passed all 59 CTest groups and installer checks. Inputs, head/controller poses and menus are restored, binoculars stowed and recorders/readers closed. Steam, TPP installation and published play pin are retained. The 18.77-second source video has a 0.80-second startup gap before the optical actions; its cadence ledger is retained. No complete movie, mission or physical-headset claim is made.

Next: GZ intel/radio and remaining shared controls/settings, then TPP/cabin review and the combined Field Kit film. Terrain waypoints, configurable native marker/glow behavior, production GZ owned-asset import and native optic materials remain unfinished.

### Ground Zeroes physical optic and native foot controls — 27 October

Checked development `274a81f4013bece41c10ae82329abad72be85df73e629d6b37328e219b7b27c6` is installed in GZ. Its native basic-action query enables shared foot controls and the physical binocular. The owned GZ model and decoded textures use the existing configurable optic paths. Both final eyes show right-hand equip (`225433`), the real ocular and lens (`225455`), 2×/4× zoom (`225818`), supporting-hand grip (`230129`) and the enlarged left-forearm ammo card (`225851`); full retained IDs are in the ledger. These runs also contain native source-eye recordings with process audio, distinct from final compositor stills. The complete Field Kit edit is unfinished.

The optic spontaneously stowed during a slow rendered frame before take `225557`, which is retained as a failed zoom attempt. The adapter's 150 ms player freshness threshold was tied to camera publication. A source-only follow-up now resolves input ownership from the current native player registry; pose freshness remains separate. That follow-up is not built/deployed yet. All 59 CTest groups and installer checks passed for the installed candidate.

Inputs and temporary poses are restored, menus closed and binoculars stowed; recording requests/readers are closed. Personal full-body setting remains 1. Steam, TPP installation and published play pin are retained. Next: deploy the ownership repair and finish remaining shared control behavior, GZ native enemy acquisition/marking/intel, then TPP/cabin review and the paired Field Kit video. GZ owned asset import currently uses a private local helper, and the native optic material shader is not yet ported. Whole-game and physical-headset completion remain unclaimed.

### Shared forearm cuff repair deployed in Ground Zeroes — 27 October

Checked development `a3c9a9eed06e0408da8fcd6a6a7c8579066595eae7ab7e87db8a4726357acc04` is installed in GZ. Native axial rim steps were collapsing to duplicate projected corners, preventing the closest Snake2 LOD from closing. The shared cap triangulator now collapses those corners while fitting the complete native rim and preserving native skin data. Both final eyes in retained `20261027T222812915905Z` show closed body-off sleeve ends without the previous jagged flaps.

Both posed eyes in `20261027T222919313085Z` retain the left-hand native handset/map. After native B closure, both held eyes in `20261027T223039155404Z` show the rifle without a floating reticle. This is a staged pose/draw check, not a new shot or continuous-motion claim. All 59 CTest groups and installer checks passed. Full-body controls were restored byte-for-byte, poses restored, inputs released and menus closed. TPP installation and the published pin remain unchanged.

Next: GZ native action/travel and physical binocular integration, small forearm ammo-card readability and remaining shared controls, followed by TPP/cabin review and the combined Field Kit movie. The shared cuff repair still needs fresh TPP visual review; whole-game and physical-headset completion remain unclaimed.

### Ground Zeroes body and handset fit — 27 October

Checked development `6b1a1a9405aabb2407a619e0b27548c3f9098d668830501f7ca6a44d524c6e8e` is installed in GZ. The native anatomical eye join, fixed-length torso fit when reachable, body-off shoulder placement and clavicle reach improve the left-hand iDroid fit. Native legs remain untouched. Both final eyes in retained `20261027T220710049689Z` show the main map at readable scale; outer labels are still clipped at the staged left-FOV edge. Native B closure was also observed.

Retained `20261027T221020345667Z` shows the rifle in both held eyes with no flat reticle. The preceding shorter hold `20261027T220854419847Z` showed no rifle; cause remains unconfirmed, and this batch does not establish a confirmed shot. Body-off wrist pose `20261027T221121566780Z` exposes jagged sleeve cut ends in both eyes. The native mesh reproduces a shared triangulation failure at its closest LOD: separate axial vertices coincide when flattened. That cuff repair is source-only and building.

All 59 CTest groups and installer checks passed for the installed candidate. Full-body controls were restored byte-for-byte, temporary poses restored, inputs released and iDroid closed. TPP installation and published pin remain unchanged. Next: finish cuff geometry, remaining common GZ controls and physical binoculars, then the combined Field Kit movie. Whole-game and physical-headset completion remain unclaimed.

### Ground Zeroes native left-hand iDroid connected — 27 October

Checked development `a1228d1f3e8b7655aece116ab2ae4741a1b49b5b316539214bf58d7b5dcb014c` is installed in GZ. The exact native variant-3 attachment now publishes from the left wrist during the player's skin call. The existing measured left-hand cup uses GZ's matching original finger lengths; handset and native map share that solved placement. GZ menu navigation keeps its own native controls. The preceding `4fc749434228` candidate exposed a TPP-only input acknowledgment blocking B; this is repaired.

Both final eyes in retained `20261027T215120784175Z` show handset/map in the staged straight-on pose, but much of the map is clipped. The native shoulder reach clamps the device close to the eyes; final fit remains unresolved. Both final eyes in `20261027T215140842885Z` and `20261027T215728452935Z` show clean native closure, including after reopening. Inputs and temporary poses are restored, and iDroid is closed. Both candidates passed 59 CTest groups and installer checks. TPP installation and published play pin remain unchanged.

Next: the source-only anatomical eye join, fixed-length spine/shoulder fit and clavicle reach batch is building. Finish the display fit and remaining shared gameplay controls/physical binoculars, then the combined Field Kit film. No complete iDroid usability, whole-game, movie or physical-headset completion is claimed.

### Ground Zeroes body-off, forearm HUD and stowed rifle — 27 October

Checked development `d127d2129ea4787f3eef2eef81a3b450bf18f80778c39cb89a823503cbe7c3b2` is installed in GZ. Its native body visibility preserves the arm groups and uses verified Snake2/Snake6 forearm buffers when full body is off. Native ammo/status now uses the left forearm; flat firearm reticles are suppressed while actual optics remain. Stowed primary rifle geometry is concealed through its native named group and restored when raised.

Both final eyes in retained `20261027T213048323509Z` show the body-off forearms, compact left ammo card and absence of the intrusive rifle stock. Both held eyes in `20261027T213236942029Z` show the rifle restored without a floating crosshair. Forearm cut ends remain angular and moving HUD readability is unreviewed. Earlier `5674b2f7b476` wrist-up footage exposed an oversized card; the earlier initial ready run lacked a rifle, with cause undiagnosed. These earlier observations remain in the ledger.

Both candidates passed 59 CTest groups and installer checks. Temporary full-body setting and controller poses were restored, inputs released, and menus closed. TPP installation and published pin are unchanged. Next: complete the left-hand iDroid handset/display and remaining shared controls/body fitting, then the requested combined Field Kit movie. Full-game, continuous-motion and physical-headset completion are not claimed.

### Ground Zeroes menus and native firing connected — 27 October

Checked development `8c4f2eb06c1e639a395b83b73f7d58df0de4fa201166bc09ddd239bb021638ea` is installed in GZ. Its native aim job uses a private camera basis from the last successfully published weapon muzzle, preserving native collision and recoil. Retained `20261027T203054611119Z` used saved grip/trigger controls: both held final eyes show the rifle and ammunition decreased from 30/210 to 28/210. The runtime observed the aim adapter. Impact alignment and moving firing remain unreviewed. The batch also implements proximity-based support contact and a joined left forearm panel pose; these are not yet visually exercised or connected to native HUD routing.

The preceding checked `55dbb4ccf1beaad972ab93104d7c1299695bf669761fd506adaf4b073ab0d9ef` repairs invisible Pause through the native spatial canvas. Retained `20261027T202211258666Z` (Pause) and `20261027T202256786902Z` (iDroid) show their native menus in both eyes. B returns to gameplay; both eyes after iDroid closure were reviewed in `20261027T202331784896Z`. Retained `20261027T202134636398Z` shows native muzzle-based wrist alignment and sharp arms/rifle. iDroid is an interim spatial canvas with its native right-hand handset, not the required physical left-hand implementation. Free fingers now use controller curl, with native firearm contact retained; continuous articulation remains unreviewed.

Both batches passed 59 CTest groups and installer checks. Inputs were released and test menus closed. TPP installation and published play pin remain unchanged. Next: native HUD/reticle routing, support and moving shot alignment, left-hand handset/projection, body-off/full-body fit and physical binoculars, then the complete combined Field Kit film. No whole-game, finished-movie or physical-headset completion is claimed.

### Ground Zeroes tracked arms, weapon-ready control and focus — 27 October

Checked development `e30550f3367f1b43fcde05deea201beec23cc118f6e817527537723f9ff1128e` is installed in GZ. Native arms/attachments now use the independently mapped skin publisher and shared fixed-length IK. GZ's verified Pause/iDroid owners route saved controls without enabling TPP hooks. Retained `20261027T200728345658Z` shows the saved right grip raising the rifle; both held final eyes were reviewed and the former close-up DOF blur is absent. No shot was fired. Native camera axes remain available pending GZ travel-action mapping.

Retained `20261027T200801636407Z` exposed invisible Pause: its native kind became 1 but the reviewed left final eye kept the world without the menu. B closed it and the native kind returned to 0. The next source batch routes GZ native menus onto the existing spatial canvas, preserves native menu navigation, aligns the tracked wrist through GZ's own muzzle socket and adds shared free-finger articulation. That batch is not yet deployed or visually checked.

All 59 CTest groups and installer checks passed for the installed candidate. TPP installation and the published play pin are unchanged. Next: finish the menu/weapon batch, then connect actual firing/support contact, left-hand iDroid and wrist UI. Full-body/body-off behavior, physical binoculars, remaining common interactions and the combined Field Kit movie remain unfinished. These simulator endpoints do not establish full-game or physical-headset completion.

### Ground Zeroes first-person head obstruction repaired — 27 October

Checked development `8b563b1358d5c6783acd89c3ccc248e7d064282a20272b43ac8d09f2a597cd5c` is deployed to GZ. Its native named head group is hidden only for the matching VR player; the native visibility publisher remains authoritative on VR exit. Retained on/off runs `20261027T193530760583Z` and `20261027T193559967649Z` were reviewed in both final eyes: the prior hair obstruction is absent in first person, and Snake's head returns in the native third-person view. These endpoints do not establish continuous motion or physical headset behavior. All 59 CTest groups and installer checks passed.

Next: connect the independently mapped GZ skin publisher and named arm/finger hierarchy to tracked hands, retaining native skeleton lengths and attachments. The arm adapter is being implemented; tracked weapons, spatial UI, shared interactions and the combined Field Kit movie remain unfinished. TPP installation and published play pin are unchanged.

### Ground Zeroes now reaches native first person — 27 October

Checked development `8a3b9a58ea984fece51ebd1e366a062157b2aeb517045b975c7f3542b168b3df` is deployed to GZ. Its adapter resolves the selected player camera and the body's named HEAD matrix, converts that published world transform through the actual body root, and supplies the shared head camera. Retained `20261027T192058758856Z` was reviewed in both final compositor eyes: the viewpoint is at Snake's head, with no player ahead of the camera. Hair still intersects the upper edge. Native flat HUD, spotlight bloom, tracked arms/weapon and complete interactions remain open. This stationary simulator observation does not establish motion, transitions or headset completion.

The same checked batch passed 59 CTest groups and installer checks. Runtime confirms the independent desktop preview is 1280 x 720 while GZ retains its complete native 3840 x 2160 canvas. TPP's installed build and the published pin are unchanged. Next: the reproduced head/hair intrusion is being repaired through GZ's own named head visibility group and native publisher, preserving ordinary visibility on VR exit. That repair is source-only. GZ's animation driver, 138-bone pose and native skin publication have also been identified for the shared rig connection. The requested combined Field Kit movie remains unfinished.

### Ground Zeroes live display repaired — 27 October

GZ's native focus-loss branch was suspending scene presentation when the simulator opened. The exact-build adapter now preserves native focus/input state while suppressing that display-suspension request. Checked development DLL `ffc7bbf0696f313e1b95ef0a0d013cb8acb8ab308ca8b93be33318c69b23725d` passed 59 CTest groups and installer checks and is deployed to GZ. Saved Continue and Start Mission reached live night gameplay. Retained `20261027T185839163442Z` shows the personal VR toggle switching to native stereo; both final compositor eyes were reviewed. This is still a third-person camera with heavy spotlight bloom and native flat HUD. First-person head, tracked rig and shared interactions remain unfinished.

The GZ launcher now owns its exact launcher/game child pair and restores the per-game simulator lease during cleanup. Bounded GZ controls use saved bindings without TPP memory addresses. The 1280 x 720 preview correction is source-only and awaits the next meaningful build batch. TPP remains installed at `9d646890a2b4`; the published `play/` pin remains `b627c7cacc9a`. Current work is the GZ native head/skin connection, followed by shared rig/UI and the requested combined Field Kit video. No movie, whole-game or physical-headset completion is claimed.
### First public nightly verified - 27 October

Nightly `nightly-2026-10-27-53f6bf541ef3` is public from committed source
`53f6bf541ef37b3e862d470a5bec0318eddcd343`:
[nightly-2026-10-27-53f6bf541ef3](https://github.com/nikamigaming-create/MGS5VR/releases/tag/nightly-2026-10-27-53f6bf541ef3).
The Windows build, 56 hardware-independent CTest groups, nightly contracts and
packaged installer checks passed in [the publication run](https://github.com/nikamigaming-create/MGS5VR/actions/runs/40564021306).
All six public assets were downloaded without authentication and hash-verified;
the installation archive's 231 manifest files verified. Archive SHA-256:
`1c3fa35d600047db970dd9a253b14a5d7c07e18e0a7e81cfa76ca1a4cf762251`.
Hosted DLL SHA-256: `61a323d8b1b527e5087b51a4d5d198fef58b98a03071ff32b0adebd1de6ef913`.

The first attempt stopped before publication because CTest wrote its XML relative
to the build directory. The workflow now supplies an absolute report path and
requires the report to exist. The corrected complete publication passed. A plan
check on the published commit returned `publish=false`; the repeat dispatch is
[recorded here](https://github.com/nikamigaming-create/MGS5VR/actions/runs/40565064013).

Daily publication is active at 10:37 UTC, with manual dispatch available. New or
changed blocker snapshots stop the channel; the accepted existing limitations
are disclosed, not resolved. The reviewed October 19.1 release and its asset
identities are unchanged. This task used an isolated release-automation branch
and did not alter the primary checkout, installed development or local Play pin.
The two GPU-only tests, simulator, physical headset and full-game acceptance
remain outside this CI result. Existing gameplay evidence keeps its original
candidate scope; see [Nightly builds](NIGHTLIES.md).

Next release action: commit and push reviewed development batches normally;
the daily job considers new main commits. Keep new failures in the catalog and
hold publication when needed. Reviewed-release promotion remains separate.

### Diagonal cabin take failed at framing guard — 27 October

Retained `20261027T174300006026Z` on installed development DLL `9d646890a2b40468a556054f3643da71b79c595650fa7ed35904c28a2a811e2a` observed cassette pickup, release and recovery, then stopped before insertion: the temporary diagonal viewpoint reached distances of 0.509 and 0.454 m but the measured slot-face dot products were -0.310 and -0.256, below the 0.5 guard. This is a staging failure, not a diagnosed cassette gameplay defect. The observed carrier normal was approximately [0.848, 0.259, 0.463], mostly horizontal; the temporary offset followed the prior head direction instead of the carrier normal, putting the observer behind its face. A normal-relative offset is an unverified staging lead. Camera and photo actions were not reached. The partial source-eye take recorded 557 accepted frames, 34 dropped/repeated samples (10 missed cadence, 24 queue drops); the audio capture reports no gaps, but sound was not auditioned. It is not the requested movie. Temporary staging was saved privately and removed; inputs were released and owned simulator/game closed with Steam retained. No build, pin, or physical-headset acceptance changed. Do not rerun this unchanged viewpoint.


### Latest cabin recording sequence review — 27 October

In `20261027T172437888879Z`, the 61 missing encoded slots occur in 30 accepted-sample gaps. Thirty-six of those missing slots are in gaps whose endpoint source and image sequence numbers do not advance. The largest gap, 0.215 seconds, begins at 62.327 seconds; the next largest begins at 62.541 seconds. Several long gaps cluster around 60–63 seconds, after the left-camera print; two composited-eye capture requests run at 60.382–60.739 and 60.935–61.259 seconds. Endpoint observations do not show intermediate transactions, prove a stall, establish causation, or show that capturing the final eyes explains later gaps. Separate per-frame scheduling/copy timing from source production before changing behavior. No new game run or headset acceptance is claimed.


### Latest cabin recording drop breakdown — 27 October

Retained `20261027T172437888879Z` reports 61 missed samples: 48 missed cadence slots, three encoder-queue drops and ten staging-busy samples, with no staging discards. Cadence is evaluated on recorder frame calls after ready GPU frames are copied; these counters do not distinguish delayed render calls from time spent within the recorder, nor prove a root cause. Enlarging the encoder queue alone cannot address the 48 unscheduled cadence slots in this take. Investigate the frame-call/copy timeline before changing scheduling; retain the earlier acceptance limits and do not infer a gameplay or headset pass.


### Integrated cabin recording on checked candidate — 27 October

Retained run `artifacts/bot/runs/20261027T172437888879Z` on installed development DLL `9d646890a2b40468a556054f3643da71b79c595650fa7ed35904c28a2a811e2a` observed cassette pickup, seating, ejection and recovery, right- and left-hand camera shutter actions, and photo placement. Both final-eye board stills show the new cabin-wall photo. Both final-eye cassette-ejection stills were subsequently reviewed: the player and tape are visible, but a large dark forearm end obscures the hand. This does not establish the crop cause, natural grip or clear insertion. Sampled source-eye frames leave hand contact and cassette action poorly framed; this is not continuous stereo acceptance. The 76-second source-eye recording has an AAC game-audio track with nonzero signal (mean -23.1 dB, peak -11.5 dB), not auditioned; it has 61 dropped and 61 repeated frames, with a 0.215-second maximum accepted-sample gap. Body and eyepatch toggles are absent. Reject this take as the requested finished movie. The change in gap and drops versus prior takes does not establish recorder performance because conditions were not controlled.

The first run `20261027T172304096887Z` stopped before interaction when the native anchor was absent. A bounded wait for anchor publication was exercised in the successful temporary route and is retained in the workbench; the existing bot suite passes. Test photos were backed up with matching hashes, and retained same-session cleanup runs `20261027T172848508279Z` and `20261027T172926154386Z` removed exactly their prints and library entries, preserving the two original identities. Temporary film and cleanup edits were removed, inputs released, and the owned game and simulator closed; Steam remains running. The release pin is unchanged. No physical Quest pass, authentic lid-motion verification, clear moving contact, complete toggle showcase, or universal interaction acceptance is claimed. Next: address the identified framing and cadence problems, audition sound, and verify remaining interactions without replacing the established controls; user headset testing remains separate.


### Recorder buffer reuse candidate — 27 October

The latest cabin take had 15 encoder-queue drops and copied 2368 x 2576 RGBA frames. A standalone same-size UCRT/RAM microbenchmark found median allocation-plus-copy 4.024 ms versus 0.821 ms with a reused buffer; it does not measure GPU readback, encoder contention or in-game performance. The native recorder now retains at most four idle CPU frame buffers, reusing only a matching size after the encoder has copied the pixels into its own Media Foundation buffer. Dropped CPU copies return to the pool, and an allocation failure unmaps and accounts for the staging sample. Eye dimensions, source ordering, timestamps and encoded repeat accounting are unchanged. New tests check buffer size, exclusive ownership and concurrent reuse.

The first build failed on a test argument conversion warning; after correcting it, a full check found the new header absent from the source catalog, which was then mapped. The final development build passed all 58 test groups and installer checks. Development DLL `9d646890a2b40468a556054f3643da71b79c595650fa7ed35904c28a2a811e2a` is installed; published play remains pinned to `b627c7cacc9a`. No simulator or physical-headset run has exercised this candidate, so no improvement in actual cadence or video quality is claimed. The earlier cabin interaction evidence applies only to its recorded candidate. Clear hand contact, true lid motion, full showcase and headset acceptance remain open.


### Latest take gap timing — 27 October

In the retained combined take, the 0.523-second accepted-sample gap occurred before the first filmed chapter; a separate 0.274-second gap occurred between the tape-on-seat and tape-seated markers. Trimming the startup alone therefore would not remove all visible cadence problems. `artifacts/bot/runs/20261027T164745284337Z/capture-gap-phase-analysis.json` records the timing; markers do not establish exact hand-motion boundaries or the cause. No final-eye cadence, gameplay repair or finished movie is inferred.


### Showcase camera framing correction — 27 October

The completed combined take captured dark cabin-seat subjects because its scripted camera target used the controller/head orientation rather than the actual held-camera lens orientation. For film runs, the workbench now waits through the existing pickup easing, derives the current camera-to-controller attachment and aims the camera at the native cabin board for both hands. A previous retained staged take using the same attachment/lens-aware approach produced cabin-wall images, but this integration has not been rerun. Python compilation and the existing bot contract suite passed; these do not prove camera pixels, natural grasp, continuous stereo, audio, cadence or physical Quest behavior. This is showcase staging, not a gameplay repair or completed movie.


### Combined cabin take and test cleanup — 27 October

On development DLL `aedd2a4c42ed322cfbf04690288c950b20e7572cd2369e53f487dbd3d470b78f`, retained run `artifacts/bot/runs/20261027T164745284337Z` observed cassette pickup, insertion, eject and recovery, both-hand camera shutters and newly printed photo placement. The corrected open-hand left-camera approach succeeded; the two existing print IDs and room-local positions were unchanged in the observed start and end states. The open player and placed photo were reviewed in both final-eye snapshots. The sample contact-sheet review still shows obstructed hand contact and dark, poorly composed camera subjects; these results are not continuous two-eye contact proof. The pre-compositor recording carries AAC audio with mean -23.1 dB, but it was not auditioned. It reports 23 dropped source samples, 22 encoded repeats and a 0.523-second maximum accepted-sample gap. Body/eyepatch toggles are not demonstrated, and this is rejected as the finished movie.

Both test PNGs were privately backed up with matching hashes. In `artifacts/bot/runs/20261027T165156081291Z`, exact test prints 14 and 15 were removed but digital cleanup stopped at the camera delete hover. After the owned session restarted, `20261027T165455483354Z` stopped before modifying the collection because title prop mode was not ready; same-session `20261027T165632449221Z` confirmed and removed exactly the two test gallery IDs. The last observed collection contains the two original gallery IDs and prints at their observed prior positions. Temporary filming and cleanup changes were removed, test inputs released, game and simulator closed, Steam retained. No physical Quest, new gameplay repair or completed showcase is claimed.


### Displaced loose print restored — 27 October

Retained `artifacts/bot/runs/20261027T164143753479Z` returned the specific loose print 12 / photo 13437590506521, moved by the oriented take, through tracked pickup and release. The observed final room-local position differs from the prior position by about 0.29 mm and the normalized orientation matches to displayed precision. Both existing paper IDs and both gallery IDs remain. Both final-eye stills were reviewed but the print is obscured by the forearm, so the position result is telemetry, not visual contact proof. The first attempt `20261027T164004914011Z` stopped before touching the collection while the title native menu was open; the same-session retry entered prop mode. Temporary restoration code was removed; inputs released, game and simulator closed, Steam retained. This is cleanup, not a gameplay or physical-headset acceptance pass.


### Cabin capture-gap review — 27 October

In the retained oriented take, the source-eye ledger has ten accepted-sample gaps over 120 ms. The largest (0.590 seconds) spans five source-sequence advances and overlaps one operator capture event; the next (0.433 seconds) spans 20 source and image advances with no overlapping capture event. Several shorter gaps have no endpoint sequence advance. These are endpoint observations, not proof of intermediate GPU execution or of capture causing the gap. The measurements in `artifacts/bot/runs/20261027T162149228010Z/capture-gap-analysis.json` show that moving all eye checkpoints alone cannot be assumed to solve cadence. A controlled source/recording comparison is needed before changing the recorder. No gameplay repair or new movie is claimed.


### Left-hand camera approach correction — 27 October

The failed oriented take observed the scripted left hand acquiring loose photo 12 while grip was held during travel to the camera. The existing workbench route now releases input before that approach, moves the left hand to the camera with grip open, and grips at contact. It stops if a paper or marker is acquired there rather than moving it as though it were the camera. Python compilation and the existing gameplay bot contract suite passed; those checks do not exercise this route in the game. This is a demonstration-route correction, not a gameplay repair or a finished movie. The next integrated take must verify actual pickup, user-print preservation, clear contact, audio and cadence in the game; physical Quest remains unverified.


### Test-image cleanup — 27 October

Retained same-session retry `artifacts/bot/runs/20261027T163331720348Z` removed the exact backed-up digital test image 13437591790496 through the camera confirmation flow. The observed library retains the two previous image IDs, and the observed paper IDs 12 and 13 remain; loose print 12 remains at its previously documented displaced position. The earlier retry `20261027T163143242615Z` stopped before touching the gallery because the title native menu was still open; the corrected route opened prop mode in the same session. The prior cleanup's camera moved during pickup easing after the aim was sampled, a plausible reason its button hover missed but not proof of the consumed ray. Waiting for the camera to settle let this cleanup reach and confirm the exact control. Temporary cleanup code was removed, inputs released, game and simulator closed, and Steam retained. No gameplay fix, movie acceptance or physical Quest pass is claimed.


### Oriented cabin take and partial cleanup — 27 October

On development DLL `aedd2a4c42ed322cfbf04690288c950b20e7572cd2369e53f487dbd3d470b78f`, retained run `artifacts/bot/runs/20261027T162149228010Z` observed cassette pickup, insertion and ejection plus one right-hand camera photo. Two temporary observer corrections aligned the open carrier to a measured face-normal dot of 0.796 at 0.321 m; both final-eye ejection stills show its face more clearly. Sampled source-eye motion still obscures hand contact. The take failed when the scripted left hand acquired existing loose photo 12 instead of the camera; its last observed room-local position changed from [0.473453, -2.2112, -1.08705] to [0.513061, -2.2112, -1.23604]. This is a route collision, not a proven camera pickup defect. The pre-compositor recording has audio, 119 dropped/repeated samples and a 0.590-second largest source gap; audio was not auditioned. The take is rejected as the requested movie and does not verify physical Quest or continuous final-eye motion.

One newly created image was backed up with matching SHA-256. Retained cleanup `artifacts/bot/runs/20261027T162624724008Z` removed only test print 14; its digital photo 13437591790496 remains because the delete-control hover was not reached. The last observed library contains that test image and the two existing images; both existing print IDs remain, with photo 12 displaced as above. The separate `studio-board` inspection `20261027T162423799609Z` failed because its fixed expected note and Polaroid were absent; it is not a reload verdict. The temporary film and cleanup changes are saved privately and removed from source. Inputs released, game and simulator closed, Steam retained. Next preserve and tidy that exact test image via verified camera controls, avoid holding grip while approaching unrelated prints, and produce a readable complete take; no additional gameplay fix is inferred.


### WM-R55 lid reference — 27 October

A [photo of an open WM-R55](https://www.ebay.com/p/21011535430) shows the actual empty compartment and open door; a local reference copy is retained privately. It is one perspective and does not measure hinge travel or establish the loading path. A [WM-R55 video](https://www.youtube.com/watch?v=hh8WE7Wl9bM) was identified but could not be retrieved for review (HTTP 403), so it is not evidence of the motion. Compare a clear in-game insertion against an accessible moving reference before changing the existing guide or lid. The sleeve cap visible in the body-off cabin still also remains a visual issue; its cause has not been isolated.


### Source-eye cadence check - 27 October

In `artifacts/bot/runs/20261027T160026917677Z`, the two largest accepted-sample gaps were 0.654 and 0.563 seconds. The closest recorded final-eye capture events were about 2.84 and 2.83 seconds from their midpoints, respectively. One gap preceded the first chapter; the other fell in the tape sequence. The recording ledger reports 34 missed cadence slots, 16 queue drops, eight staging-busy samples and one staging discard. This does not identify the underlying cause or prove capture calls had no indirect effect; simply moving stereo snapshots is not a justified complete fix. The take remains rejected and physical-headset acceptance remains open.


### Source-eye cabin take and cleanup - 27 October

Retained `artifacts/bot/runs/20261027T160026917677Z` on development DLL `aedd2a4c42ed322cfbf04690288c950b20e7572cd2369e53f487dbd3d470b78f` completed scripted tape, camera and photo-placement states. Separate final-eye endpoint captures were reviewed: the placed photo is visible in both eyes, but cassette/camera hand contact is obscured. The source-eye recording has AAC audio with nonzero signal, 59 dropped and 58 repeated samples, and a longest accepted-sample gap of 0.654 seconds; audio was not auditioned. The take is rejected as the requested finished movie, is not continuous final-eye proof, and does not show body or eyepatch toggles. Temporary source-film staging was removed after recording and its local patch preserved privately. In the same live session, retained cleanup `artifacts/bot/runs/20261027T160532234306Z` removed only the two earlier test prints and their digital entries; the final observed collection had the two newly printed photos and no notes. Test images were privately backed up and hash-verified. One-time cleanup code was removed; the game and simulator closed and Steam retained. Held-grip deletion, board layering under overlap and physical Quest remain unverified on this candidate.


### Cabin board paper layering - 27 October

Retained run `artifacts/bot/runs/20261027T145943690455Z` placed two prints at nearly the same board pose, within about 0.215 mm, although each print has nonzero thickness. Pinning a sheet now preserves its chosen board coordinates and positions it just in front of overlapping pinned sheets; non-overlapping sheets keep the original depth. Both-hand mixed photo/note and separated-placement checks passed, as did all 58 test groups and installer checks. Development DLL `aedd2a4c42ed322cfbf04690288c950b20e7572cd2369e53f487dbd3d470b78f` is installed; published play remains pinned. This does not retroactively move existing pinned sheets and has not been tested in the simulator or Quest. It does not establish the cause of the older gray print. Large stacks, grip presentation, the completed movie and physical-headset acceptance remain open.


### Test-photo cleanup completed - 27 October

Retained `artifacts/bot/runs/20261027T154906297397Z` used the in-game confirmation flow to remove the remaining five identified older test prints and eight older test-photo library entries. Together with the earlier three-print cleanup, the final observed game state contains only the two newest test prints and their two digital entries, with no notes. All ten test PNGs were backed up and hash-verified privately before cleanup. Each removal checked exact identities; the holding grip was released before final confirmation. This is cleanup evidence, not a live test of the new held-grip re-grab fix. One-time cleanup code was removed, the game and simulator were closed, and Steam retained. Persistence after restart, actual storage mapping, headset acceptance and the requested movie remain open.


### Cabin paper deletion re-grab fix - 27 October

In retained cleanup run `artifacts/bot/runs/20261027T153735536542Z`, deleting a held test print while grip remained down immediately acquired neighboring prints. Cabin paper deletion now requires the hand that held the deleted paper to release before it can pick up another object. The requirement survives tracking loss and clears only on a tracked release; normal fresh-grip pickup remains available. Checks cover both hands, held grip, tracking loss and recovery, and release/re-grip. All 58 groups and installer checks passed. Development DLL `91869f7f27103cf8133b12415160d15d625e60f4fed57d0f1208107d7c223dc8` is installed; published play remains pinned. The held-grip fix has not been tested in the simulator or physical Quest. The editor-open failure, partial photo cleanup, old gray print, hand presentation and requested movie remain open.


### Partial test-photo cleanup - 27 October

All ten identified test-created PNGs were copied to a private local backup and verified before cleanup. The first attempt `artifacts/bot/runs/20261027T153614496312Z` stopped before touching a print because title prop mode was not ready. In the same live session, retained `artifacts/bot/runs/20261027T153735536542Z` removed three older physical test prints through in-game confirmation. It stopped when the fourth print was held but its editor did not open. At the last observation, seven physical prints remained, including the two newest; all ten digital library entries remained. The fourth print was subsequently released and may have moved. No digital deletion was attempted. One-time cleanup code was removed; the game and simulator closed and Steam retained. Cleanup remains partial, and photo storage mapping, the gray old print, the requested movie and headset acceptance remain open.


### Test-created note cleanup - 27 October

The specific note created by retained run `20261027T151753032724Z` was removed through the in-game confirmation path in retained `artifacts/bot/runs/20261027T153047221916Z`. The note ID and text were checked before interaction; the observed other paper identities and digital library were unchanged across the cleanup. A first attempt `artifacts/bot/runs/20261027T152836609861Z` stopped before touching the note because title prop mode was not ready; the same live session was used for the successful attempt. One-time cleanup code was removed. The game and simulator were closed, Steam retained. This is cleanup evidence only, not photo, grip, movie or headset acceptance.


### Test-note cleanup ray review - 27 October

In retained run `20261027T151753032724Z`, the right-hand aim command at 99.563 seconds geometrically intersects the front of the test note at the nearby 99.750-second observation, about 10 mm from its center. Camera and marker were not held and no camera control was hovered at that observation. These are time-neighbor samples, not an atomic input/pose join: the consumed aim, trigger edge and moving note pose are not established. The failed cleanup remains unresolved and its test note may remain. No gameplay change is justified by this calculation alone.


### Cabin integrated check and cleanup failure - 27 October

Retained run `artifacts/bot/runs/20261027T151753032724Z` on development DLL `a1174b19694f` observed tape pickup, seating and ejection, camera photos with both hands, note typing, marker strokes with both hands, and new-photo board placement. Both-eye board stills show the new print's image in a clear position; an older gray print remains, and the marker grip is obscured. The run failed afterward: the test-created note was acquired for disposal, but its editor did not open, so the note may remain. The experimental cleanup was removed after the run. The workbench now refuses to rewrite pre-existing notes and checks that a newly created note is reacquired before typing; that guard was exercised on the run, but its refusal case was not exercised in-game. A source-eye/audio segment was captured with 19 dropped and 19 repeated samples; this is diagnostic footage, includes note work, and is not the requested showcase. The game and simulator were closed and Steam retained; game storage mapping, existing gray print, final movie and physical Quest remain open.


### Cabin take and test-note cleanup - 27 October

Retained run `artifacts/bot/runs/20261027T150737725386Z` removed the exact pinned test note ID 5 with text TAPE through its in-game confirmation before recording. It observed tape pickup, seating, ejection and recovery and camera photos from both hands, but failed before photo placement when the compositor capture timed out. The source-eye/audio segment completed with 19 dropped samples and 18 repeats. Sampled frames remain steep and obscure the hand/object contact; the take is rejected as the finished movie. The experimental view and one-time cleanup code were removed after the run; no gameplay source changed. The game and owned simulator were closed, Steam retained, and game-visible studio storage mapping remains unverified. Physical headset and the requested movie remain open.


### Cabin showcase recording and photo overlap - 27 October

Retained run `artifacts/bot/runs/20261027T145943690455Z` completed scripted tape, camera and new-photo placement states on development DLL `a1174b19694f`. Its source-eye recording has non-silent AAC audio, 18 dropped samples and 18 repeated frames; audio content was not auditioned. Separate compositor chapters measured only 3.28-3.99 captures per second. Source-eye visual review found steep framing, obscured grips and a previous test note visible, so this is rejected as the requested movie. The newly placed photo and an older pinned photo occupied nearly the same board pose, making the gray board result ambiguous. The workbench now selects an unoccupied board position or stops; replay of recorded state finds clear candidates, but the change has not been run. The owned session closed and Steam remained. Game studio storage mapping remains uncertain; test-created photos and note may remain in the game-visible store. No physical-headset acceptance.


### Cabin recording route correction - 27 October

The existing workbench commands ignored `--record`. They now start the existing source-eye/process-audio recorder after native workbench readiness and before interactions, with the recorder's first-frame gate and normal cleanup. This is a capture-route correction, not a gameplay fix or completed movie. Python compilation and gameplay_bot_contracts passed; title-cabin recording, actual cadence, sound content, image framing and headset acceptance remain unverified. The separate compositor chapters remain silent.


### Cabin photo source check - 27 October

The preserved PNG for the older photo placed in `20261027T144612968660Z` visibly contains the cassette player, rather than a uniform gray source image. Both board-eye checkpoints show a gray rectangle at the placed photo. The evidence narrows the question to loading or presentation but does not distinguish an unavailable file, stale material, back face or another cause; the game process texture lookup and true storage mapping remain unobserved. The owned photo and local hash evidence stay private.


### Photo selection follow-up - 27 October

Retained retry `20261027T144612968660Z` printed photo `13437586037990` but placed older photo `13437585700621`. The older ID originated in the preceding run and its PNG was absent from the restoring process's view. The workbench route now selects the photo it just printed and fails explicitly if it is absent. Offline review of the retained state confirms that the new ID was present; the corrected route has not been run and the gray rectangle's cause is not proven. The first run began with no paper photos even though the restoring process saw a board referencing two other IDs; the second began with the first run's IDs. Actual game storage and cleanup therefore remain unresolved.


### Title-cabin interaction retry - 27 October

The retained run `artifacts/bot/runs/20261027T144612968660Z` on development DLL `a1174b19694f` completed the scripted cassette, camera, note, typing, marker and photo-placement state checks. The first failed run targeted the note using the room pose from before moving the observer: its last commanded hand was approximately 275 mm from the later published notepad position. Refreshing the room and note pose let the retry acquire the note. This repairs the test route, not a demonstrated gameplay defect. Paired eye snapshots show a gray rectangle where the photo was placed; the marker grip is obscured. The selected photo ID was from the earlier run and does not match the restored studio filenames, so storage visibility and photo selection require investigation before assigning cause. No motion video was recorded and physical Quest remains unverified. Steam was retained and the owned simulator closed. The restoring process reported matching studio files, but the game-loaded photo IDs disagree with that view, so actual game storage mapping is not yet verified.


### Title-cabin interaction check - 27 October, later

On development DLL `a1174b19694f`, retained run `artifacts/bot/runs/20261027T144043760382Z` observed tape pickup, release, recovery, seating, ejection and recovery, plus camera pickup and a photo from each hand. It stopped because the scripted hand did not acquire a notepad sheet; the marker and photo-placement portions were not reached. This is a reproduced route failure, not yet a diagnosed interaction defect: hand-to-notepad contact and ownership need investigation. Both eyes were reviewed at the seated-tape and camera checkpoints; the view is steep, grips are obscured, and forearm ends dominate the foreground. These stills do not verify contact during motion. No video was recorded in this run. Test outputs were preserved and the restoring process reported matching files; later game-loaded photo IDs do not match that view, so the actual storage mapping remains under investigation. The owned simulator and game were closed and Steam retained. Physical Quest and the requested movie remain open.


### Cassette compartment geometry lead — 27 October

A static check clips the reconstructed cassette interaction box against the
owned player mesh. At the default closed carrier pose, eight stationary
triangles intersect the box; two form a broad plane about 0.47 mm from the
cassette center. At sampled open fractions 0.5, 0.75 and 1.0, no mesh-10
triangles intersect the idealized box. This is not a visible-clipping finding:
a further static check finds at least 204 actual cassette mesh triangles
crossing that plane, but material and dynamic eye occlusion are unverified.
A 5 mm hypothetical outward shift clears the
broad plane but still intersects side faces; 7 mm intersects the lid, so no
offset is justified. See `artifacts/opening-cassette-volume-lead-20261027.json`.
Review an actual close two-eye insertion and native material before changing
the working guide. The original hinge motion and finished movie remain open.


### Cassette-player model identification — 27 October

The owned `pcp0_main0_def_c00_bsm` cutscene-player texture bears the
inscription `STEREO CASSETTE-CORDER WM-R55`. Its corresponding cutscene
model has 478 vertex positions matching the cabin interior player to a
maximum 0.000193 mm after placement (see `artifacts/opening-player-model-comparison-20261026.json`).
This strongly supports a Sony WM-R55 physical reference for the cabin
model. It does not prove the interior texture binding, original hinge
travel, animation, or correct tape insertion. The owned texture and crop
remain private. [Sony product support](https://support.sony.jp/electronics/support/portable-music-players-other-portable-music-players/wm-r55)
confirms that model exists. Next inspect direct opening/loading footage and
the native animation before changing lid behavior; the movie remains open.


### Cabin weapon contact and rack cues — 27 October

The native cabin weapon path now forwards a tactile cue when the hand reaches
an eligible owned assembly. After moving that assembly away, returning it
within 8 cm of the saved mount with orientation agreement above 0.98 emits
a one-shot return cue; leaving the mount region rearms it. The cues use the
existing XR haptic output and do not change acquisition, loadout ownership,
cabin firing restrictions, or the existing automatic return on release. This
is not free placement or a completed physical re-holstering feature. Core
checks cover the cue state including initial contact, misalignment, rearming
and invalid data. All 58 groups and installer checks passed; candidate
`a1174b19694f` is installed in development and the published pin is unchanged.
Neither the cue nor the existing rifle path was tested on this candidate in
the simulator or physical Quest. The broader cabin interactions and movie
remain open; do not treat tactile design thresholds as headset acceptance.


### Expanded cabin interaction request — 27 October

The user wants a deeply interactive first-person cabin, including removing
wall-mounted guns and putting them back. Existing native cabin gear code
admits up to six verified owned equipment assemblies, acquires one at its
native root with either tracked hand, follows the solved palm, and restores
the parked native transform on grip release or interruption. Earlier build
`aaffbee70236` has both-eye, bounded carry/return evidence for a second rifle
(`artifacts/bot/runs/20261023T100324956937Z` and 062844); close views crop
the grip. This is automatic return, not a validated physical placement or
coverage of every wall object or loadout. Current candidate and physical Quest
remain unverified for this loop. Cassettes, the reconstructed player lid,
the camera, photos, paper and marker have separate existing interaction paths;
see earlier scoped reports. Fixed native cabin interior geometry is not proven
independently movable. Next map visible objects to native ownership and test
their existing interactions before changing working flows; design physical
return with safe interruption and loadout identity. Preserve native cabin
firing restrictions and the unfinished movie requirement.


### Cabin take and maintenance notice — 27 October

Candidate `789a8e11c795` completed cassette pickup, insertion and ejection,
both camera shutters and photo placement in `artifacts/bot/runs/20261027T133035987440Z`.
Body and eyepatch changes were requested and checked in both eye snapshots;
body-off snapshots show large black sleeve caps. The steep cassette shot remains
obstructed and is rejected as a finished movie. Source-eye recordings have 15
and 5 dropped samples in two segments; audio was not independently auditioned.
The marker change was not exercised. A server-maintenance popup blocked the
first attempt; a guarded startup confirmation for its witnessed popup advanced
the same live session. The existing bot contract suite passed. Personal settings
and studio files were restored, owned simulator closed and Steam retained.
See `visual-review.json` in the run; headset and continuous final-eye motion
remain unverified. Next audit the user-requested broader cabin interactions.


### Marker pickup continuity candidate — 27 October

A retained earlier actual-game trace showed the marker stationary in 15 samples
over 3.062 seconds; the last left controller pose coincided with its last
observed position, and the first held sample was 70.66 mm away. There was no
marker observation immediately before grip, so the exact pickup discontinuity
was not isolated. The code immediately replaced the acquired contact with a
fixed writing grip. Marker pickup now starts at the acquired pose and eases
to that writing grip over 300 ms while tracking hand movement; the correction
does not add throw velocity. Both-hand pickup, final grip and release checks
passed as part of all 58 test groups and installer checks. A subsequent core
check also passed for stationary early release during the transition with both
hands; it does not establish rendered or physical behavior. Development candidate
`789a8e11c795` is installed; the published pin is unchanged. The new candidate
has not been run in-game or in a headset. Writing during transition, actual
contact, release/throw and both-eye presentation need user validation. The
showcase movie remains unfinished. Evidence: `artifacts/opening-marker-continuity-20261027.json`.


### Diagonal cabin showcase attempt — 27 October

The retained bounded bot run `artifacts/bot/runs/20261027T131055498302Z`
observed tape pickup, insertion, eject/recovery, both camera shutters and photo
placement on candidate `1ed68066ab7c`. A diagonal slot viewpoint reduced the
scripted downward pitch to about 48 degrees. Sampled source-eye frames still
show sleeves obscuring the cassette and camera grip; paired final-eye stills
show the open player but do not prove moving contact. Time-neighbor pose
analysis found the cassette face approaching an 82-degree angle to the
view direction near seating, nearly edge-on; see `cassette-face-view-analysis.json`
in the run. A future view must account for the tracking-space slot normal
and be checked for reach and collision; no replacement has been tested. The recording is 30 fps
pre-compositor video with an AAC audio stream, 24 dropped source samples and 23
encoded repeats. Audio content was not independently auditioned. This take did
not demonstrate body or eyepatch toggles and is rejected as the finished movie.
No note interactions were run. Personal settings and the three-file studio tree
were restored; transient bot changes were removed, simulator closed, Steam kept.
See `visual-review.json` in the run for scope and limits. The finished showcase,
continuous final-eye motion and physical Quest remain open.


### Cassette showcase viewpoint diagnosis — 27 October

The recorded source-eye cassette transfer was reviewed against simulator pose
commands. The staged approach points nearly straight down at the player: the
initial target is 90 degrees down and the subsequent re-aim is 87.3 degrees
down, where heading becomes ill-conditioned. Playback shows a steep, poorly
readable interaction. This is a recording-route problem, not proof of a game
mechanism failure. Evidence: `artifacts/opening-hand-palette-20261026/cassette-viewpoint-analysis.json`.
For the next full showcase, use a reachable diagonal offset with horizontal
separation and a stable gravity-up heading; inspect motion in both final eyes.
The diagonal proposal was later exercised in the retained run described above;
its framing still obscures actions. The movie and physical Quest remain open.


### Final-eye camera framing review — 27 October

A private diagnostic projects a time-neighbor candidate hand mesh over retained
final-eye stills. The right-eye wireframe overlaps the hand and sleeve region;
the left-eye action is clipped at the frame edge. This is not proof of the
rendered hand mesh or grip: the samples are seconds apart, palette reads are
non-atomic, and the overlay has no scene depth. Evidence and timing are recorded
in `artifacts/opening-hand-palette-20261026/eye-overlay-review.json`. The
candidate camera pickup improvement is deployed, but clear hand contact,
continuous two-eye presentation, a finished movie and physical Quest acceptance
remain open. Do not install a speculative grip based on this overlay.


### Opposed-handle search and draw-identity check — 27 October

A multi-start opposed-side grip search using distal skin and full-finger
penalties produced an extreme modeled wrist rotation and over 60 mm translation;
full recombination still places 22 selected index vertices inside approximate
camera planes. It is rejected as a production pose; the search is not exhaustive
and its contact landmarks are hypotheses. Evidence:
`artifacts/opening-hand-palette-20261026/camera-opposed-elite-recombined.json`.
During the earlier palette session the log showed one uniquely admitted
`sna3_main1_def` forearm profile and a player-owned color draw, but the closest
observation puts that draw in the title scene before the ACC transition. It
therefore does not establish draw ownership for the later held-camera image.
A loaded buffer or shared skeleton is not a substitute for the required
current-eye draw and skin join. No candidate grip was installed. Next establish
current gameplay draw ownership and derive a supported hand/handle relationship;
review continuous eye motion and physical controller alignment. The movie and
physical Quest remain open.

### Camera grip visual geometry review — 27 October

A private static diagnostic rendered the candidate hand skin and the camera's
beveled body, base and handle from multiple angles. It is synthetic geometry
for analysis, not gameplay footage. The opposed-side grip candidates still
show modeled palm/handle overlap and large palm rotations; full recombination
reports up to 13.88 mm approximate palm-plane penetration for the selected pose.
Evidence and limits: `artifacts/opening-hand-palette-20261026/camera-opposed-visual-review.json`
and `camera-opposed-full-recombined.json` in the same folder. The candidate
mesh was observed loaded, not proven drawn, and the palette/camera samples are
non-atomic time-neighbors. The visualizations do not establish actual rendered
contact, so no production grip was changed. Next validate a draw-matched hand
and derive a supported pose that works for both hands, preserving controller
alignment, camera shutter and print behavior; then review both final eyes
through motion. The finished movie and physical Quest remain open.

### Finger palette composition validation — 26 October, later

Retained actual-game right-hand samples validate the offline palette-composition
convention for the thumb, middle, ring and little when grip changes from 0.08
to 1.0: after accounting for each actual parent transform, maximum difference
across 12 bones is 0.108 degrees and 0.001 mm. An independent older cabin
sample validates the index transition 0.08 to 0.42 to the displayed precision.
Both sets are non-atomic time-neighbor reads on earlier builds, not proof of
current draw ownership or a correct camera grasp. Evidence:
`artifacts/opening-hand-palette-20261026/finger-delta-validation.json`.
A constrained full-skin candidate search using that convention reduced modeled
intersections but also removed nearly all nearby finger contact; it is rejected
(`artifacts/opening-hand-palette-20261026/camera-articulated-union-recombined.json`).
The model still uses an unproven drawn mesh, approximate surface planes and no
physical wrist or motion validation. Next establish actual draw ownership and
reasonable finger/handle contact targets rather than optimizing only distance.
The grip, finished movie and physical Quest acceptance remain open.

### Articulated camera-grip exploration — 26 October, later

A private diagnostic reposed five weighted finger groups from the retained
nearby native skin palette while exploring palm rotation and translation. The
baseline reconstructed sample vertices match the previous projection exactly,
but the inferred bone-palette delta convention has not been validated against a
live re-pose. Recombining all candidate skin weights exposed intersections
missed by the sample-only search. An adaptive candidate removed estimated finger
intersections but retained 16 palm vertices inside the approximate handle/body
planes, up to 10.04 mm, and required a large wrist rotation. A search that
penalized every selected palm vertex reduced that overlap but introduced a
7.34 mm modeled little-finger intersection and left the index without nearby
contact. Evidence: `artifacts/opening-hand-palette-20261026/camera-articulated-adaptive-recombined.json`
and `artifacts/opening-hand-palette-20261026/camera-articulated-palm-recombined.json`.
Neither pose is a production fix: the mesh is loaded but not draw-proven,
the palette/camera join is not same-frame, planes approximate surface contact,
and ergonomics, skin triangles, control reach and motion are unverified. Next
validate the palette-delta convention in a bounded real pose and constrain
the actual drawn hand, camera surfaces and controller motion together. Both-eye
motion, physical Quest and the finished movie remain open.

### Projected full-hand grip search — 26 October, later

A static candidate-hand projection was grouped by thumb, four fingers and palm
using the retained loaded `sna3_main1` asset and nearby non-atomic skin sample.
An approximate beveled-camera surface search found a rigid socket adjustment
that reduced selected palm overlap, but the full selected-vertex review showed
new finger intersections. A stricter candidate reduced those intersections but
left the thumb without nearby contact and retained palm overlap. Evidence:
`artifacts/opening-hand-palette-20261026/camera-projected-hand-search.json` and
`artifacts/opening-hand-palette-20261026/camera-projected-hand-strict-search.json`.
Both are rejected for production: loaded asset is not proven drawn, the sample
is not same-frame, surface planes and weighted vertex subsets do not certify
skin collision, and a fixed rigid rotation does not establish physical wrist
comfort or a natural five-finger grasp. Next combine valid surface landmarks
with finger articulation and a draw-matched skin join, then test both eyes and
motion. Do not promote either pose from aggregate distance alone. The film and
physical headset remain unaccepted.

### Candidate current hand geometry — 26 October, later

The game log for the palette session reports `sna3_main1_def` forearm resources
loaded after the exact game process started. All three input-buffer hashes match
the retained owned `sna3_main1_def` asset; its mesh 18 has 42 vertices at least
half weighted to right index bone 42, 30 fully weighted. A non-atomic,
double-read-stable palette and a held-camera observation 4.52 ms apart project
the index bone origin within 0.058 mm of the published position. Applying that
palette to this candidate mesh yields all 42 selected vertex positions outside
the approximate camera body/base/handle bevels; the smallest signed-plane
distance is 50.75 mm (55.03 mm for fully bone-42-weighted vertices). Evidence:
`artifacts/opening-hand-palette-20261026/skin-projection-lead.json`.
This is a strong contact lead, not exact visual proof: resource load is not
draw ownership, the palette and observation are not the same render transaction,
and only a vertex subset was modeled. Positive plane distance is a lower bound,
not exact surface distance. Identify the drawn mesh and evaluate the full skin
and grasp through motion in both eyes before a repair or acceptance claim. The
raw asset and palette remain private; physical Quest and the movie remain open.

### Live camera-hand palette — 26 October, later

A combined actual-game take on `1ed68066ab7c` completed tape and camera/photo
actions while a bounded read-only skin-palette reader sampled a stationary
right-hand camera grip. There were 72 double-read-stable samples; 12 had
same-owner held-camera observations within 20 ms, with the closest 4.52 ms.
The live model code differs from the older `sna5` sleeve-analysis model, even
though their first 53 bone names and parents match. Shared skeleton does not
establish mesh identity. The reads are non-atomic and a time-neighbor is not
the same render transaction. See `artifacts/opening-hand-palette-20261026/skin-palette-identity.json`;
raw owned palette stays private. No mesh-contact or physical-headset pass is
claimed. The user's two photos and board were restored from
`private/opening-clean-film-baseline/thirteenth-trial`, the test prints archived
in `fourteenth-trial`, settings restored, the owned simulator closed, and Steam
retained. Next identify the exact current model/mesh and obtain a same-frame
skin-to-camera join; then review contact through motion in both final eyes.
The movie remains unfinished.

### Owned hand-mesh inventory — 26 October, later

A previously retained owned `sna5` mesh contains a right-hand mesh whose
23 vertices have at least 50 percent weight on bone 42; 17 are fully weighted.
Their bind-pose distance from that bone origin ranges from 5.38 to 25.11 mm
(`artifacts/opening-centered-camera-20261026/owned-index-mesh-inventory.json`).
This makes clear why a distal-bone-to-camera distance is not fingertip clearance.
The asset was used by an older sleeve analysis, but its identity and skinning
palette were not joined to the centered-camera render; no actual camera contact
or visible fingertip position follows from this inventory alone. The owned asset
remains private. Next capture matched model identity, skin palette and camera
pose from the same current render transaction and evaluate the deformed surface
in both eyes. Physical headset and the finished movie remain open.

### Correction: camera contact point — 26 October, later

The telemetry field `index_tip_local` is published from the position of the
third articulated index bone (`controller_rig.cpp`), not from a measured
skinned fingertip vertex. The 35.6 mm right and 23.5 mm left camera-box
distances below are therefore **distal bone-origin distances**, not direct
measurements of the visible fingertip. The earlier statements calling them
fingertip gaps are too strong. The modeled other fingers and earlier curl
searches also end at joint origins; they cannot establish visible skin contact.
Both-eye images still show an unclear grip, but exact finger-surface separation
or penetration remains unproven. Do not change the contact socket solely
from these distances. Next identify the actual owned hand mesh and its skin
weights for the matched render transaction, then compare visible finger
geometry to the camera surface through motion. The same naming limitation
also applies to historical paper distance reports; their original results are
retained with this qualification. Physical headset and finished movie remain open.

### Full-hand camera contact model — 26 October, later

The retained native-left 16-joint hand offsets, mirrored for the right, now
include thumb, index, middle, ring and little chains and their shared parent.
The camera surface analysis reconstructs body, base and side-handle bevel
triangle planes from the mod-authored geometry. The actual captured index tip
was within 1.9 mm (left) and 5.7 mm (right) of the nominal model at the
sampled print poses (`artifacts/opening-centered-camera-20261026/camera-full-hand-live-estimate.json`).
Other finger joints are modeled, not published measurements; negative plane
distance is only a centerline warning, not proof of skinned-mesh penetration.
An exploratory 150,000-candidate-per-hand search with hypothesized surface
landmarks still yielded large fingertip errors and some internal joints
(`artifacts/opening-centered-camera-20261026/camera-full-hand-search.json`).
The search is neither exhaustive nor evidence that a supported grip is
impossible, and its landmark targets are assumptions. No pose is promoted.
Next: obtain full actual hand contacts and establish valid camera-side contact
landmarks, then derive and test the hand/handle transform; verify motion and
both eyes before changing acceptance. Physical headset and the movie remain open.

### Camera grip geometry search — 26 October, later

An offline nominal-hand search compared index and thumb positions with boxes
approximating the mod-authored camera body, base and side handle. The first
low-tip-distance candidates put intermediate finger joints inside those boxes.
A second search penalized those intersections but converged to both tips on
the underside of the base with about 60 degrees of palm roll. These are not
accepted grips or gameplay fixes: they use nominal chains and boxes, omit other
fingers, skin and ergonomics, and were not exercised in the game. Evidence:
`artifacts/opening-centered-camera-20261026/camera-grip-exploration.json` and
`artifacts/opening-centered-camera-20261026/camera-grip-joint-search.json`.
Do not promote a pose merely because fingertip-to-box distance is small. Next
use exact camera-side surfaces and complete finger chains to derive a supported
grasp, then verify actual hand/controller motion and both eyes. Physical
headset comfort and the finished cabin movie remain open.

### Camera hand contact investigation — 26 October, later

The centered-camera run exposed a specific unresolved grip problem. Published
rendered index fingertips in the shutter poses were 35.6 mm (right) and 23.5 mm
(left) outside the conservative camera bounding box; the front/side final-eye
images show the right fingers below the camera. See
`artifacts/opening-centered-camera-20261026/camera-contact-analysis.json`.
The camera palm anchors are inside the modeled side-handle volume. An offline
nominal finger-chain calculation predicts that index curl alone would leave
about 29 mm right and 18 mm left outside even that conservative box. This is a
prediction for the sampled pose, not runtime proof, and bounding-box contact is
not exact mesh contact. Do not fix the gap by an arbitrary camera offset: that
may bury the palm. Next derive and test compatible palm orientation, handle
contact and articulation together, then inspect full hands through motion in
both eyes. Other grip poses, thumb contact and physical Quest remain unverified.

### Centered-camera take — 26 October, later

`artifacts/opening-centered-camera-20261026` exercised the current checked
candidate with a centered camera position and a deliberate cassette-face reveal.
Tape seat/eject, both camera shutters and photo placement were observed; the
source-eye recording had 11 dropped samples and 10 repeats. Both final-eye
print checkpoints were reviewed. The camera body is more central, but the
right sleeve hides the gripping hand and the cassette face remains largely
obscured during insertion. The take is rejected as a finished showcase; this
does not establish whether hand geometry is inside the camera or merely hidden
from the chosen viewpoint. Preserve that distinction when investigating contact.
The user's photo pair and board were restored from `private/opening-clean-film-baseline/eleventh-trial`,
new test prints archived in `twelfth-trial`, settings restored, and owned
simulator closed. Continuous final-eye motion and physical headset remain open.
Next: verify the camera-side grip geometry and a reachable viewpoint that exposes
the hand, and validate the cassette interaction without the covering arm.

### Camera pickup continuity repair — 26 October, later

A controlled stationary right-hand grip reproduced the camera moving 33.28 mm
in 116 ms (`artifacts/opening-stationary-camera-20261026`). Camera pickup now
starts at the acquired pose and eases camera attachment and rendered palm toward
the authored handle over 300 ms; contact easing is excluded from throw velocity.
Candidate `1ed68066ab7c` passed all 58 test groups and installer checks and was
installed in `build/dev`. In `artifacts/opening-camera-fix-verified-20261026`,
the equivalent 115 ms sample moved 9.94 mm, while the head stayed stationary.
This is a partial transition sample, not a claim of zero final adjustment. Tape
seat/eject, both camera shutters and photo placement completed in the same run.
Both final-eye pickup stills were reviewed but crop the hand; continuous final-eye
contact, different grip orientations, physical Quest and cinematic quality remain
unaccepted. The film still obscures tape insertion. The user's two fresh photos
and board were restored from `private/opening-clean-film-baseline/ninth-trial`;
test photos were archived in `tenth-trial`, settings were restored, the owned
simulator closed, and the published `play/` pin remains unchanged. Next: verify
full-view hand contact during motion and produce a readable cassette sequence.

### Camera displaced by interrupted test — 26 October, later

`artifacts/opening-cinematic-offset-20261026/camera-fall-cause.json` narrows
the camera-on-floor observation: after the simulated tape grip expired, the
script reissued right grip; the following sample showed the tape unheld and
the camera held. Cleanup released the camera, and the same-session retry then
found it on the floor. This is test-route contamination, not evidence of an
idle camera falling by itself. The interval does not identify exactly when tape
ownership was lost. The next film route must confirm tape ownership while
renewing a bounded grip and stop without re-grabbing if ownership is lost;
verify the camera is at its native resting location before recording. The
previously documented camera pickup movement remains a separate, unisolated
lead. No gameplay change or headset acceptance is inferred.

### Offset-view retry — 26 October, later

The first offset-view take (`artifacts/opening-cinematic-offset-20261026`)
stopped when its five-second scripted grip lease expired during slow observer
motion. It was a test-control failure, not a diagnosed headset interaction bug.
The same-session retry (`artifacts/opening-cinematic-offset-retry-20261026`)
renewed the bounded grip and observed tape pickup, seating and ejection, camera
shutters with both hands, photo placement and body/eyepatch requests. The native
source-eye recording reports four dropped samples and three repeated frames.
Visual review rejects the new angle: it hides the tape during insertion and
the camera is on the floor during approach, so it is not a cinematic showcase.
The prior two fresh photographs and matching board were restored from
`private/opening-clean-film-baseline/fifth-trial`; retry files were archived in
`sixth-trial`. Personal settings match their original hashes, Steam was retained
and the owned simulator closed. The original lid motion, both-eye motion quality
and physical Quest acceptance remain open. Do not repeat this route unchanged;
frame the grip and carrier from a reach-valid pose and reset the prop before filming.

### Revised cabin staging — 26 October, later

`artifacts/opening-cinematic-staged-20261026` records an actual ACC take on
the unchanged checked candidate. The test route now carries the cassette to
the player without its prior deliberate drop, eases observer motion, and derives
the two photo aims from the camera's acquired attachment and lens direction.
Both resulting PNGs show the cabin wall; the prior take photographed the floor.
Cassette seat/eject, both camera shutters, photo placement, body and eyepatch
requests were observed. Both eyes were inspected at seated tape and camera
print checkpoints. This is an improvement to demonstration staging, not a
production gameplay fix or a physical-headset pass. Review still finds the arm
crosses the cassette interaction, camera movement lacks cinematic composition,
and the 30 fps pre-compositor source-eye recording dropped 59 samples and
repeated 59 frames. Continuous final-eye quality and original lid motion remain
unproven. The live studio contains two fresh photos and two paper records;
the previous fresh pair is backed up in `private/opening-clean-film-baseline/fourth-trial`.
Personal INIs match their original hashes and the owned simulator is closed.
Next: solve the framing and movement from actual playback, then capture and
review both final eyes through motion; do not call this finished footage.

### Clean-set cabin take — 26 October, later

At the user's request, the prior custom photo and note collection was cleared;
its 47 PNGs and board were backed up under `private/user-cleared-cabin-studio-20261026`.
The live studio now contains two newly captured photo PNGs and two paper records.
`artifacts/opening-clean-final-attempt-20261026` records the actual ACC interaction
loop, cassette seating/ejection, camera use with both hands, photo placement and
requested body/eyepatch switches. The 30 fps recording is a native source-eye
capture with game-process audio, before compositor; eight samples were dropped
and seven encoded frames repeated. Review rejected it as the requested cinematic
showcase: abrupt viewpoint/hand changes obscure the action, and the photographs
are poorly framed. Final-eye stills do not establish continuous stereo or physical
Quest acceptance. Settings were restored and the owned simulator closed. Next:
resolve camera and hand staging and verify a continuous, readable final-eye take;
do not present this take as finished or treat the scripted loop as headset proof.

### Cabin showcase attempts — 26 October

### Cabin and controls completeness review - 27 October

On checked `9d646890a2b4`, retained `20261027T180104125768Z` completed the existing
24-state title workbench case, and `20261027T180305839994Z` completed ACC settings
and remapping. Both-eye review confirms visible props and usable panels but leaves
exposed forearm ends obscuring contact, initial ACC foreground geometry and
moving lid/contact acceptance open. See CURRENT for exact scope and cleanup.
The initial ACC obstruction is undiagnosed; its absence after VR off/on does not
identify a root cause. No visual or whole-cabin acceptance is promoted.

All 71 registered settings are exposed; three were edited/reverted live. Remaining
controls work includes broader guard/CQC, rescue/carry, item and mounted-type
integration and acceptance. Physical body grabbing, posture inference, mirrored
left-handed rig and hand-to-head NVG gesture remain missing features in the
feature checklist. Existing mappings are not all unimplemented. GZ separately
lacks first-person head, tracked arms, weapon aim and wrist UI adapters; its old
control file needs a version-aware migration when upgraded. No GZ pass inferred.

Multiple actual-game takes were attempted after the user requested a clear, human
showcase. A later side-angle take (`artifacts/opening-showcase-side-retry-20261026`)
completed at 30 fps with game audio but still obscured insertion behind the arm;
it was rejected as a finished demonstration. An opposite-hand retry
(`artifacts/opening-showcase-left-20261026`) completed the interaction loop,
but its recorded arm caps obscured insertion even more; it was also rejected.
Its test photos were archived and the studio baseline restored exactly
(`artifacts/opening-lefttake-restore-20261026.json`). The source-eye recorder
captured 30 fps with game-process audio;
this is pre-compositor footage, not final-headset video. The last complete
workbench take `artifacts/opening-showcase-close-20261026` observed cassette
seat/eject, camera printing with each hand, note editing and marker writing,
and photo/note board placement. Review rejected it as a finished showcase:
the player's insertion is obscured by hands/props and the motions do not read
clearly. The earlier reframe attempt stopped when an approaching left hand
grabbed a loose photo instead of the camera; it is a failed take, not proof of
a universal camera defect.

A separate native ACC take `artifacts/opening-showcase-body-20261026` recorded
full-body requested off/on/off with both final eyes sampled at each state. The
on state admitted the body; the off state showed arms. Both-eye review found
prominent forearm cut ends and incomplete body framing, so this does not certify
a polished headset presentation. The two recordings are separate takes and
must not be represented as one continuous scene or as a completed showcase.
The studio board and existing images matched their pre-test inventory exactly;
temporary photos were archived privately. Both user INIs matched their original
hashes after restoration, the owned simulator/game session closed and Steam was
retained. The checked development DLL did not change.

Next: improve the actual hand/prop view and visually demonstrate a clear
cassette insertion and eject, camera/photo/note handling and body switch with
sound; inspect the completed takes and both eyes before delivery. Physical Quest
and original native lid motion remain open.


### Follow-up contact evidence

Retained motion samples expose a contact regression in the scripted center-grip
poses: the previous authored attachment put the index tip within 3–6 mm but
snapped the sheet 8–9 cm and about 106 degrees; the current attachment avoids
that snap but leaves a measured 30–38 mm fingertip gap during the sampled holds
(`artifacts/opening-paper-contact-comparison-20261026.json`). Those scripted
poses are not naturally aligned pinch trials. A nominal finger-chain search
suggests the existing curl axes alone cannot close that gap in those poses; it
is not a full IK or visual acceptance result
(`artifacts/opening-paper-curl-feasibility-20261026.json`).

Additional leads, not diagnosed failures: camera handle alignment predicts a
33 mm pickup shift for the sampled right grip, while the sampled room-relative
camera shift was 32 mm; the trace lacks a tight stationary before/after bracket
(`artifacts/opening-camera-pickup-lead-20261026.json`). The marker's large
right-hand displacement coincided with a 58 cm input-to-rendered-palm separation;
a left-hand sample had close palm alignment but was not tightly bracketed
(`artifacts/opening-marker-pickup-leads-20261026.json`). Reproduce these in a
future combined pass with reachable, deliberately aligned grasps, inspect both
eyes and preserve typing, drawing, release and throw behavior. Do not infer
physical Quest results or change the existing flow solely from these leads.

## Opening cabin follow-up — 26 October

Checked/deployed development DLL `217df3f4b9be` includes a repair for a
reproduced stationary pickup jump: the pinned note and Polaroid previously
moved 8–9 cm and rotated about 106 degrees when gripped. Pickup now preserves
the selected hand-relative pose, with only a small aligned pinch adjustment;
contact adjustment does not manufacture throw velocity. In the combined native
run `artifacts/opening-paper-lid-validation-20261026`, stationary samples
moved about 1 mm and 0.09 degrees. The run completed cassette pickup, off-axis
rejection, seating, eject/recovery, camera printing with both hands, note
editing, marker writing, and note/photo board placement. All 58 build test
groups and installer checks passed. The user's board was restored byte-for-byte
and existing photos verified (`artifacts/opening-studio-validation-restore.json`).

Eight coincident lid end-face vertices previously stayed behind; the exact
native interior mesh now moves 76 lid-body vertices plus four window vertices
(`artifacts/opening-lid-end-seams-20261026.json`). The second native player bone
influences a small control, not the identified lid vertices; this does not
exclude other native animation mechanisms. Original lid travel remains unverified.
The paired-eye stills are too distant or obstructed by sleeves to establish
clean fingertip contact or the quality of the moving lid. Dynamic lid motion,
wider grab orientations, physical Quest testing and whole-scene acceptance
remain open. The test-owned session is closed and Steam retained.


## Opening cabin cassette and lid — 26 October

The user reports unnatural cassette insertion and questions the tape-player
model and lid motion; Polaroid and Post-it handling are also in scope. The
existing player body is owned native helicopter-interior geometry. A point-set
comparison of all 478 vertices against the separate owned `pcp0` cutscene player
matched within 0.0002 mm after the measured placement; this proves geometry
correspondence, not native animation or material parity. The white instant
camera is a separate mod-authored object. The lid uses reconstructed motion;
the original cutscene animation and exact travel remain unverified.

A live off-axis attempt reproduced an 89.36-degree cassette rotation at the
guide boundary (`artifacts/opening-guide-repro2-20261026/guide-snap.json`).
Source `4945ca9` preserves the hand-driven rotation, rejects a sideways entry,
introduces guide correction continuously and interpolates seating after release,
including reversed aligned tapes. The exact hashed interior mesh had ten lid
triangles mixing animated and stationary vertices; the previously identified lid components
then moved together (68 body vertices plus four window vertices; see follow-up above). Geometry audit:
`artifacts/opening-lid-topology-20261026.json`.

Checked/deployed candidate `d2341d57320d` passed all 58 test groups and
installer checks. Fresh native run `artifacts/opening-guide-verified-20261026`
measured zero rotation at the formerly snapping sideways guide boundary and
completed pickup, seat, eject and supported recovery. Both final-eye seated and
open-player images were reviewed; dynamic motion and physical headset comfort
remain unaccepted. Earlier paired workbench `20261027T011954036566Z` completed
Polaroid and Post-it pickup, writing and board placement on the prior candidate;
this is not proof of smooth contact at every orientation. In-game tests added
four photos and four strokes to an existing note; the pre-test library and
note stroke count were restored, test images retained privately, and other
paper records preserved byte-for-byte (`artifacts/opening-studio-cleanup.json`).

Next: review the reconstructed lid travel against a verified original native
animation or physical reference, and reproduce any remaining paper contact or
placement instability before editing those working paths. Physical Quest and
whole-scene acceptance remain open. Steam retained; owned session closed;
published play pin and personal control settings unchanged.


## Gameplay toggle demonstrations — 26 October

Source `52585ca` adds a 25–150% marked-enemy size control (60% default),
front-loads God Mode and common switches, and groups related settings in the
headset and launcher. A reproduced live-edit bug stowed binoculars when marker
settings changed; display/recon-only changes now preserve the active optic
after neutral release. Binding and other control changes retain the reset.

Checked/deployed dev DLL `4187a681cd4f` passed 58 test groups and installer
checks. `artifacts/toggle-showcase-20261026/field-kit-gameplay-showcase.mp4`
is an edited native right-eye gameplay recording with game audio; paired
final-eye checkpoints and exact scopes are in `coverage.json`. It demonstrates
body/eyepatch (previous candidate), binocular/world marker visibility and size,
close-muzzle firing allowed/blocked, and cover attachment/release/re-attachment.
The sandbag entry needed a lateral approach; lean/aim retained native cover at
night, with visual and physical acceptance still open. A second binocular glow
setup lost the bot's fresh tracked owner; glow remains unverified. God Mode
damage immunity, other switch effects, dual sights, physical Quest behavior,
daytime shifting shadows, and wider mounted interactions remain open. This is
not a complete all-toggle showcase or a whole-game acceptance claim.

Next: finish effect-based demonstrations for the remaining switches and
investigate the tracked-owner interruption; diagnose daytime shadow movement.


## Mounted spatial aim and daytime shadow report — 26 October

The user clarified that the daytime report is **larger light/shadow patches
shifting during head nods**. Trees never disappear. Do not diagnose this as
missing foliage/culling or tiny specular sparkles. The cause remains undiagnosed;
no rendering or graphics-setting change is claimed.

Retained `artifacts/foliage-20261026/baseline-lz` records the initial daylight
head-pitch sweep and paired final eyes. `daylight-lighting` in the same directory
records a noon fixture, exposure observations and both eyes; the original clock
was restored. `camp-lighting` occurred after sunset and is excluded from daytime
acceptance. These captures do not establish a shimmer fix or headset acceptance.

Source now extends the existing mortar `0x46` / machine-gun `0x47` handle adapter:
spatial hand displacement uses the actor's authored forearm length as an input
lever; wrist rotation remains additive; either hand operates and the other
supports/transfers at the live bearing. Right-stick trim adds to the target,
stops at the attained bearing on release, limits pending travel at native stops,
and does not rotate the viewer. Native mechanical limits, action ownership,
tracking-loss release and fresh-grip reacquisition remain in force. This is not
a newly verified physical emplacement pivot or universal mounted-gun adapter.

The retained mortar attempt `20261026T192853043999Z` refused the already destroyed
native fixture before mounting. It is a fixture refusal, not a new input failure
or an acceptance pass. The new spatial/trim behavior has contract coverage;
in-game hand contact, discharge/impact and physical responsiveness remain open.
Helicopter/anti-aircraft handle admission is still unverified. Initial Blast Arm
launch heading, recurring tutorial notices and previous physical limits remain.

Checked/deployed candidate `87186cb55ebe` / source `939d41a` passes all
58 test groups and installer checks. Final review also repaired the one-frame
hand-transfer fallback to camera turning. The initial handoff build failed for a
missing include; the corrected final build passes. New in-game/physical mounted
acceptance remains open. Use `Play-Dev.cmd` for the user's review.

Next: diagnose the reported daytime shadow patches and confirm actual native
helicopter/anti-aircraft contacts before extending admission. Do not substitute
a speculative shader patch or disable shadows and mark the report fixed.
Published play remains pinned; all 424 published and 434 development files,
installed DLL and personal settings verify. Owned simulator/input session is
closed, clock/poses restored, Steam retained and Meta 64-bit Link checked.
Receipt: `artifacts/mounted-spatial-preservation.json`; final build log:
`artifacts/mounted-spatial-final-build.log`. No whole-game/headset sign-off.

## Blast Arm tower destruction with game audio — 26 October

The user rejected take6's 3.3 fps capture and missing game audio. Replacement
`artifacts/rocket-proof-20261026/take7-native-av/field-kit-rocket-arm-game-audio.mp4`
retains a continuous 22.9-second native right-eye source and synchronized MGSV
process audio: 680 unique image transactions, 29.69 unique fps, eight dropped
samples, longest source gap 0.266 seconds. The 30 fps container includes repeated
frames; no interpolation. Full render FOV aspect is corrected, without cropping.
This is in-engine eye footage, not final-compositor video. Separate paired final
eye checkpoints are retained. No synthesized narration. Actual launch, socket
motion, gyro, stick and native return are shown; no demolition in this take.

Crouched A-star approach `20261026T181347204901Z` reached the outpost. The earlier
stance-input failure remains scoped to its own run. Simulator Thumbstick X/Y
writes were observed to replace one another, preventing diagonal radial choices;
this does not establish a physical-controller defect.

User authorized stopping the separate OpenNV test to free Meta XR. Its verified
process and child crash handler were stopped; Steam retained. Fresh MGSV process
34376 loaded the ACC, where Blast Arm was selected through the native sortie
loadout (retained `artifacts/rocket-tower-20261026/blast-equipped`). Supply-drop
waiting was abandoned. Deployment `20261026T184813917645Z`, approach
`20261026T185023101192Z` and flank `20261026T185239276285Z` are retained.

**Delivered:** `artifacts/rocket-tower-20261026/blast-shot2/field-kit-blast-arm-tower-game-audio.mp4`.
32.4 seconds, 970 unique native images (29.94 fps), two repeated CFR frames,
maximum source gap 0.0993 seconds. Synchronized 48 kHz stereo MGSV audio has no
reported capture gaps; mean -18.7 dB, peak -0.5 dB. No narration or interpolation.
Native hand ID 518 and God mode 1 are recorded. Launch, additive socket/gyro/stick
guidance and explosion collapse the wooden watchtower at about 24.5 seconds.
Both final eyes after smoke clears show the tower gone. No enemy casualty claimed.
Review/limits: `blast-shot2/visual-review.json` in the same retained directory.

First take `blast-shot1` missed: launch follows the native camera heading, not
HMD gaze. Existing native-smooth right-stick turning aligned the second shot.
This is an unresolved launch-aim contract gap, not a source repair or a perfect
rocket-arm pass. Next fix: investigate tracked LEFT socket aim at initial launch;
retain recurring tutorial notices and physical-headset acceptance as open.

Owned session closed, input/poses restored, Steam retained, Meta 64-bit Link
checked. All 424 published and 434 development manifest files, installed DLL and
personal settings match the earlier receipt. Published pin unchanged. Receipt:
`artifacts/rocket-tower-20261026/preservation.json`.


## Checked spatial controls and silent video — 26 October

Candidate `9d5e15c0a101` / source `e162ef6` passed all 58 test groups and installer
checks and is deployed to development. The new spatial socket channel, stronger
wrist gyro and joystick are additive. Live screen/socket/gyro/twist and fitting
settings remain available; the oval stays flipped up above the wrist.

Retained `artifacts/rocket-proof-20261026/take6` shows centered arm approach,
palm-down wrist, launch, spatial raise/wave with wrist rotation fixed, wrist
pitch/yaw/twist, all three controls together, downward guidance and native return.
All 77 left and 24 right captured frames reviewed. Capture cadence is 3.30/1.00
fps, so smoothness and physical headset acceptance remain open. Native horse
crosses the foreground. User accepts intentional right-eye patch overlap.
Take5 ended before completing all three inputs; it remains incomplete.

Delivery is `take6/field-kit-rocket-arm-no-voice.mp4`: continuous real left-eye
footage with Field Kit labels outside the image. Robotic narration was rejected
and removed; ffprobe confirms video only. No game audio was captured. Do not
add synthesized narration back to this delivery.

Recurring Choose a Rival Help remains unresolved despite saved FINISH state;
normal Back dismisses it. Latest retained arrival/arm selection route is
`20261026T171614902974Z`. No tower demolition or enemy impact is yet demonstrated.
Tower approach `20261026T173208372900Z` reached the ridge foot. Ascent
`20261026T173417070766Z` failed when requested physical input was not observed
by the native XR sampler; no shot or demolition occurred. Earlier wrong-height
goal refusal `20261026T172703692067Z` is retained separately. Cause of ascent
input failure is undiagnosed; no collision or gameplay repair is claimed.

Owned simulator/game session is closed, inputs released, Steam retained, Meta
64-bit Link runtime restored/checked. Both build slots and installed DLL verify;
personal settings and published pin are unchanged. Receipt:
`artifacts/rocket-spatial-preservation.json`. Next: user Play-Dev headset review;
retain tutorial persistence and tower-ascent input failure as unresolved. Older
sections below retain the historical stage and build they originally describe.

## Socket + gyro + joystick clarification — 26 October

User explicitly requests three concurrent controls: spatial forearm/socket aim,
stronger independent phantom-wrist gyro, and fine joystick correction. Prior
`0451221ea76d` demonstrates wrist gyro and joystick, but moving a socket with
unchanged palm orientation did not itself steer. Its centered take4 is retained
at `artifacts/rocket-proof-20261026/take4`: arm approach/palm-down pose, launch,
wrist rotation, translation, joystick, downward burst and native return; 22 s,
65 left/63 right frames at 2.95/2.86 capture fps. Both complete frame sequences
reviewed; left feed clear. User confirms the noticeable right-eye patch overlap
is intentional and acceptable, not a defect by itself. No physical acceptance.
Take3 timed out waiting for automatic return and is retained as incomplete.

New source adds the solved elbow-to-socket direction as a separate yaw/pitch
channel at gain 1, alongside the existing wrist gyro (default gain 2) and stick.
Socket roll is excluded from this channel to avoid duplicating wrist twist.
All three add before native bounds; none overrides/recenters another. A new
live Rocket Arm socket steering switch defaults on. There are 70 settings and
19 switches. Build/check/deploy and spatial-steering video are pending. Retain
the flipped-up oval, original personal settings and published play pin.

Latest user clarification: flip the oval UP above the socket, facing the pilot.
Source now lifts it 60 degrees from the dorsal wrist plane about its attached
near edge; the complete mount still follows the wrist. This supersedes the flat
plane requested earlier. Flat candidate `eca68f998fb9` passed 58 groups and
installer checks, but take2 ended during yaw before all controls were shown.
The flight/feed returned early; impact cause is unproven. Retain
`artifacts/rocket-proof-20261026/take2` as incomplete. Flipped-up `e56cff6352e9`
also passed 58 groups/installer and deployed. The following build synchronizes
launcher wording and this evidence record; flipped-up visual review is pending.


26 October video follow-up: `fbc50f53c4d3` launched and accepted phantom-hand
steering, but the upright rectangle failed the user's requested wrist plane.
Retained take1 is a visual failure, not presentation acceptance. Revised source
mounts an oval, shallow-beveled display flat on the dorsal wrist and retains
real camera pixels and both-eye source ownership. Build and corrected video
pending; physical feel/impact remain open. Recurring Choose a Rival Help was
closed with native Back; its saved tutorial state was already FINISH. No broad
tutorial persistence repair is claimed. See CURRENT for retained runs.

26 October Rocket Arm clarification: the requested phantom LEFT hand gyro,
socket-fixed rectangular camera and additive joystick correction differ from
the previously accepted forearm-axis/head-facing presentation. The new batch
implements those controls and live screen/gyro/twist/width/sensitivity settings;
focused contract/editor checks pass. Checked/deployed `fbc50f53c4d3` / `3421214`
passes all 58 groups and installer checks; preservation outcome is in CURRENT.
Physical feel, final-eye motion/readability, impact and return on this revision
remain unaccepted; the earlier flight evidence is not relabeled as this revision.

26 October live-settings audit: all 64 gameplay settings are exposed, including
15 on/off options. Gear now places body/eyepatch visibility on its first page
and all switches ahead of numeric tuning; launcher descriptions match the dark
translucent patch. This is a usability change, not closure of any field report.
Checked/deployed `c5900adb1a22` / `72b3636` passes all 58 groups and installer
checks, including edit/save/live-apply for every switch in both directions.
See CURRENT for preservation checks and the personal headset shortcut. Actual
headset review, existing frame repeats and unresolved field reports remain open.

Updated 25 October 2026 with the incoming headset batch and scoped gameplay
results. The original production-path audit baseline was `5622052` (DLL `17b044cba72e`).

**Implemented is not accepted everywhere; acceptance pending is not missing code.**
The previous checklist mixed these states. Its exact run narratives and checked
subcases remain in [FIELD_FIXES_HISTORY_2026-10-23.md](FIELD_FIXES_HISTORY_2026-10-23.md)
and [FREE_PLAY_ACCEPTANCE.json](FREE_PLAY_ACCEPTANCE.json). No evidence was erased
and no broad report was closed by source inspection.

[CURRENT.md](CURRENT.md) is the handoff. [RELEASE_PLAN.md](RELEASE_PLAN.md) is the
ordered execution plan. All supplied community reports remain in scope.

## Latest incoming reports — 25 October

**Deployment movement:** user confirmed movement stopped after helicopter exit.
Centered-stick departure moved native player and camera on `1e50576a0e7d`; that
does not reproduce the user's complete lock. The source did latch a stick held
through exit because cabin transit changed axis ownership. Checked/deployed
`27e9108f2a58` preserves locomotion ownership across that transition, retaining
the passenger's native-walk mask and menu/focus protections. Held-stick smoke
passes: forward axes survive exit and Snake moves 0.4035 units horizontally
without centering. Retained `20261025T225945448637Z/held-stick-exit`; broader
physical confirmation remains open. See CURRENT for exact runs.

First-person eyepatch follow-up: `422594fb5ef8` renders Snake's
owned native patch and front strap close to the right pupil with gray transparency.
Actual both-eye on/off/on and head-motion pictures are retained under
`20261025T211153118499Z/on-off-motion`; see CURRENT for placement corrections and
the arrival fixture's no-op assertion. Physical headset fit remains user review.
Current checked/deployed `1e50576a0e7d` removes the reflection-like face-atlas
detail from that near-eye draw and changes gray 48% opacity to matte black 72%.

The new physical-play batch (sandstorm spray, arm twist/reach, Rocket Arm socket
display, mounted machine-gun response, helicopter/D-Walker centering) is implemented
together on main; `f58ef4224995` was the preceding checked candidate. Scoped gameplay
checks pass D-Walker center/facing, helicopter exit, responsive MG grip aiming,
actual Rocket socket steering/screen, arm rotations and world-preserving storm
suppression. See CURRENT for retained runs, repaired failures and exact limits.
The optional character-model eyepatch toggle is in this batch; retained native
face captures confirm on/off/on appearance for the selected Snake face. Physical
Quest acceptance and other face variants remain pending. Native prone-entry eligibility,
all mount types and actual field-pickup boarding are not certified.


Previous playtest candidate: `62f696613e2b` / `5bb471f`. It adds native-terminal
stow routing while Help suspends camera presentation, retained exact-owner Help
acknowledgement, and consumption of the entire handheld Menu press. Forced-Help
stow/reopen passes retained 20261025T152037198735Z. It includes the on-board-to-field ownership
reset and Challenge Tasks mode16 post-stow Help cleanup.

- Sleeve pop during motion: a bounded same-owner camera/skin visibility continuity
  repair is deployed as a33bfd559b9e; scoped moving review passed. This does not close extreme
  cloth crowding or every outfit.
  The retained synthetic cross-head case asks for 1.069 m of shoulder-to-wrist
  reach from 0.539 m of native arm length. It cannot serve as a reachable-arm
  regression baseline; keep the current physical ordinary-motion report separate.
- Open iDroid while boarding field pickup: native passenger stow and deliberate
  on-board reopen are deployed with passing lifecycle cases and flight/field
  open/stow/reopen observations. Actual pickup boarding
  remains unverified because the current helicopter fixture did not land.

## Current candidate — 25 October

The active source batch expands exact forearm profiles to 20 owned outfits,
repairs paused-part cache lifecycle, separates mounted body/eye admission from
generic action input, and invalidates mounted aiming across action changes.
The moving-only intrusion is isolated to the stowed back weapon. Candidate
`1933aa81fc8e` did not fix it; the hip-stock hypothesis is reverted. The source
now conceals the owned stowed back assembly from main view and restores it on
draw/manipulation or leaving field presentation. Candidate `da4ae29de73b` /
`7273c25` also preserves concealment through camera-to-rig publication gaps.
Moving source-eye review and both-eye back-rifle draw review pass their scoped
visual checks; see CURRENT for retained runs and movement guard failures.
The terrain report now has
a regression clue (it began after the first-person rig change), not an exact
location or confirmed cause. These edits do not close FP04/FP16 or whole-game
and physical-headset acceptance.

Earlier candidate `d4b526e24cf5` / source `32f2ab0` included
the apparent third-arm correction, complete iDroid reopen pose/stereo handoff,
and recovery of forearm cropping after native object-buffer replacement. All
58 groups and installer checks passed; the user tests through `Play-Dev.cmd`. The cache fix
preserves exact outfit admission and is not all-outfit acceptance. Earlier
failed/interrupted runs remain failed; no repeated simulator soak is planned.

Candidate `a6dc5fb91151` / source `f11d0d0` adds the reproduced handheld
stale-skin correction. It passes 27 combined sustained/menu/reopen cases and
58 test groups plus installer checks. The earlier extended run failed and is
retained. Current frame repeats, physical Quest and wider field coverage remain
open; see CURRENT for measurements and exact scope.

## Body/arm candidate update — 24 October

The body/cuff batch `351d84672f0e` / source `5ba674f` flattens cuff rims,
separates cap shading and handles repeated native attribute-slot bindings.
Both body modes pass nine combined reach/return/left-iDroid/stow/reopen cases.
Both final eyes show the forearm-only crop with flat closed caps; the previous
`250884f4c156` selector regression is retained as a rejected intermediate result.
Extreme full-body cloth crowding, other outfits and physical Quest remain open.
See CURRENT and FREE_PLAY_ACCEPTANCE for exact scope and cleanup.

Candidate `1a64bb965bc6` / source `4392536` adds upper-sleeve clearance along the
whole upper arm and closes supported forearm-only cut loops using existing
native indexed geometry. Full-body reach/return and all seven forearm-only
reach/iDroid smoke cases have scoped results; native help/Daily Bonus interrupted
two earlier menu suites, whose failures remain recorded. See CURRENT.
That intermediate build's rough cuff rim and shading were corrected by the
later body/cuff batch above. Other outfits and physical Quest remain open;
there is no blanket FP17/body closure.

## Code audit and remaining scope

| Report | Implemented on main | Actual remaining work |
| --- | --- | --- |
| FP01 — idle/tracking camera | Runtime-valid inferred controller poses, complete visual hand-pose retention and owner/reference resets in [xr_runtime](../src/xr_runtime.cpp) and [arm_ik](../src/arm_ik.cpp). | Original physical idle-camera fallback was not reproduced in SIM. Verify physical idle/occlusion/recovery; do not invent a new camera fix. |
| FP02 — weapon/support loss | [controller_rig](../src/controller_rig.cpp) retains acquired weapon-relative contact and same-weapon muzzle calibration through reload; support fingers cup outside native manipulation. [WeaponTrackingContinuity](../include/mgs5vr/input_bridge.hpp) retains held readiness and requires fresh trigger release after tracking recovery. | Bolt cycle, continuous stereo reload and physical handling. General rifle movement/fire/reload and both primary-slot loss/recovery already have scoped evidence. |
| FP03 — forced contextual rotation | [VehicleViewHeading](../include/mgs5vr/vehicle_view.hpp), called by [head_camera](../src/head_camera.cpp), captures pre-Y/normal-action heading, tracks actual carrier turns and preserves exit yaw. | Four starting headings across Fulton/vehicle/table/sandbag actions, deliberate driving look/turn and physical seated/standing. Jeep and automatic ledge fixes are already implemented. |
| FP04 — corridor/body size | Fixed-length body, root-relative low-posture camera and cover-specific corrections exist. | Exact reported tight corridor remains undiagnosed; compare native capsule versus visible body with body on/off. No targeted corridor repair established. Do not weaken collision. |
| FP04 — cover | [native_cover](../src/native_cover.cpp) suppresses only automatic ready-to-peek movement, releases native cover when assistance is off, and preserves native readiness elsewhere. [input_bridge](../src/input_bridge.cpp) retains on-foot weapon routing; [head_camera](../src/head_camera.cpp) preserves low-posture footprint. | Wider surfaces/postures and physical exposure/native benefits; original figure identity unresolved. Do not diagnose restricted Mother Base lethal weapons as missing rendering. |
| FP05 — floating | [head_camera](../src/head_camera.cpp) lets helicopter-exit height settle; [arm_ik](../src/arm_ik.cpp) and [controller_rig](../src/controller_rig.cpp) preserve native leg lengths and solve shared pelvis/head/floor reach. | Physical standing/seated calibration and transitions. Scoped exit/posture corrections already passed; no leg scaling permitted. |
| FP06 — helicopter body | Mounted-body admission in controller_rig and carrier-relative seat/boarding fit in head_camera preserve native pelvis/legs and tracked upper body. | Extraction boarding and broader transit/headset continuity. Seated/disembark body repair is implemented, not an entirely open coding task. |
| FP07 — left iDroid | [controller_rig](../src/controller_rig.cpp), [idroid_attachment](../src/idroid_attachment.cpp) and [idroid_rig](../src/idroid_rig.cpp) use left cinematic grip/fingers and native connector/projector frames; [effect adapter](../src/idroid_effect_probe.cpp) fits the native cone. | Continuous both-eye readability/contact and physical orientation across configurations. Ordinary front/turned/stow observations do not certify all motion. |
| FP07/12 — stow/tutorial/camera | [native_actions](../src/native_actions.cpp) handles native stow ordering, close-input ownership, completed-guide cleanup and retained terminal scene handoff; head_camera handles retired-player/exit-notice ownership. | Forced unfinished lessons, earlier-account configurations and wider nested dialogs. Ordinary toggles and repaired exit notices already have scoped evidence; preserve native progress. |
| FP08 — Rocket Arm | [RocketArmSteering](../include/mgs5vr/rocket_arm.hpp) and xr_runtime steer from the left hand with stick override; render_camera/idroid paths retain flight view and handset. | Actual target impact, Blast Arm, wider contact/poses and physical review. Steering/display/return code exists. |
| FP09 — paper/pen | [cabin_studio](../src/cabin_studio.cpp) and controller_rig fit marker shaft/thumb-index contact and paper-edge pinch, with writing/typing/board pinning. | Wider hand orientations and prompt readability. Both-hand scoped contact/write/pin results retained. |
| FP10 — gallery/workbench/cassettes | cabin_studio retains front-slot prints, uses field-paper poses/rays and settles sheets flat; dropped markers use rotated extents. Physical cassette handling remains in [cabin_props](../src/cabin_props.cpp). | Wider stacking/cassette presentation and physical interaction; existing combined workbench passes are retained. |
| FP11 — ACC loadout holsters | controller_rig grabs existing native assemblies with either rendered palm, preserves native publication, returns exact mounts and requires fresh grip after interruptions. | Other loadouts and physical contact. Both rifle assemblies and both-hand interruption subcases already have retained coverage. |
| FP11/15 — mounted physical controls | controller_rig explicitly admits mortar `0x46` and machine gun `0x47`; [mounted_grip](../include/mgs5vr/mounted_grip.hpp) provides native-contact grab, aim servo, operating-hand ownership, release and stick override. | Additional types lack admission in this adapter. Confirm native mount/action/contact before extending; do not assume `0x45`. Mortar pitch/contact/impact and complete MG impact/contact remain unaccepted. |
| FP15 — mortar viewpoint | head_camera retains native mounted operator eye; controller_rig admits mounted body without forcing standing posture. | Wider headings, contact, translucent geometry, firing/impact and physical review. The 62.8 cm standing-eye mismatch is already repaired. |
| FP16 — small rocks | Native floor/posture/body support exists, but no targeted repair for the exact reported rock interruption was established by the audit. | Locate/reproduce in both directions; join floor, velocity, action and eye height. A route guard is not a diagnosed production defect. |
| FP17 — wrist coupling/reach | Acquired-supported-weapon-only torso correction, native clavicle reach, full arm/per-eye clearance and infeasible cross-head fallback in controller_rig/arm_ik. Garment driver translations follow solved arms. | Physical wrist isolation/reach and remaining sleeve crowding. These corrections exist; do not restart bare-wrist torso or cross-head-freeze implementation. |
| Latest body fallback | [forearm_visibility](../src/forearm_visibility.cpp) is connected to production draw hooks and hides upper sleeves for 20 exact admitted native outfit layouts when full body is off/unavailable. Native thigh/shin lengths stay fixed; garment branches follow solved joints. | Admission remains exact and outfit-specific; the 20 profiles expand implementation coverage, not live acceptance. Supported cuff loops have flat independently shaded caps and native attribute-slot aliases are handled. Other outfits/ambiguous boundaries and physical review remain open. The earlier startup-failing reconstruction remains excluded. |
| FP13 — free-roam route | Existing VR menu path: Missions -> Mission List -> Free Roam; [controls](CONTROLS.md) corrected. | Scoped resolved through on-foot arrival. No unlock/save modification or extra root menu required. Broader progression remains FP12. |
| FP14 — sortie head | [player_visibility](../src/player_visibility.cpp) restores native preview visibility and first-person concealment afterward. | Scoped resolved in development; preserve during adjacent transit/body review. |
| FP12 — remaining regressions | Physical binocular raised/marking events and native intel requests exist in [native_actions](../src/native_actions.cpp)/[optic_markers](../src/optic_markers.cpp); retained village marking advances the native lesson. Other systems remain inventoried in [GAMEPLAY_FEATURES](GAMEPLAY_FEATURES.md). | Full missions, other weapons/items/buddies/menus and historical reports need exact-build reconciliation. A lesson or source path is not a whole mission pass. |

## Next batch

Mounted adapter investigation, 25 October: owned `TppTutorial.lua` maps native
`OnPlayerGatling` to the `ANTI_AIRCRAFT` guide. The retained native emitter is
RVA `0x126d50b` inside the handler beginning at `0x126c570`. This is the event to
correlate with the next real anti-aircraft mount. It does not establish its
player action ID. The separate `0x45` writer belongs to another handler and has
not been connected to that event. Action `0x44` is associated with the verified
`OnPlayerSearchLight` handler; do not admit it as a stationary weapon.
The current adapter remains limited to the verified mortar/MG IDs. Next C++
work is to admit the anti-aircraft action only after correlating actual mounting,
its current native palm contacts and aim pose, then exercise both operating
hands, release, native aim limits and impact together. No candidate change or
new mounted acceptance is claimed by this offline investigation.

1. Prioritize the remaining body/arm presentation limits without undoing the
   fixed-length and tracked-garment repairs.
2. Diagnose intact mounted entry/native eligibility, then extend only confirmed
   missing type adapters. Use retained routes; do not repeat destroyed fixtures.
3. Reproduce exact rock/corridor and any newly observed progression failure.
4. Group justified repairs, build/check once, then review the changed groups and
   adjacent interactions together with physical Quest feedback.
5. Publish only the reviewed scope under RELEASE_PLAN's package/pin sequence.

Do not mark all rows complete from unit checks. Do not describe all rows as
unimplemented because hardware or breadth acceptance remains open.
