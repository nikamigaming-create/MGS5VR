# Current MGS5VR work — 21 December 2026

**Hold 1.0 for both games.** Use the [inventory](STATUS.md) and the
[combined play sequence](RELEASE_PLAN.md). The next check is a wired Quest
Link playthrough on the development slot with personal bindings. Verify
each installed DLL against `build/dev/BUILD.json`. The published pin stays
at `b627c7cacc9a`. Windows still names Virtual Desktop globally. Choose
Quest Link in Field Kit or pass `-MetaLink`.

## December 21 field update for testers

Use [Play-Dev.cmd](../Play-Dev.cmd) on the local machine. Public testers can
install the [matching nightly](NIGHTLIES.md). Compare the commit in the
nightly manifest with the source commit in `build/dev/BUILD.json`. The
nightly uses public defaults. In free play, raise the left forearm with
both grips released. Tap **Field Kit** and enable **Body holsters**,
**Manual** reload, **On empty** cycling and **Hand throw**. The original
picker, Commands and left grip plus B remain available.

In the simulator, `3d0615cd0ae9` reached free roam after the sortie fade.
All three loadout guns topped up. The AM MRS-71 stayed locked through a
redraw after the last round, then fired after the handle stroke. The empty
magazine launched from pocket 1 and the prior Support selection returned.
The [ledger](FREE_PLAY_ACCEPTANCE.json) distinguishes that run from the
subsequent wrist, sleeve and missing-photo display changes. Check a raised
finger in front of both eyes, a steep crouched draw and a quick sequence
of taps on Link. Preserve the five existing release holds.

## Earlier wired headset handoff

Use [Play-Dev.cmd](../Play-Dev.cmd) for TPP and the development Field Kit
with `MgsGroundZeroes.exe` and Quest Link for GZ. The 21 December development
DLL `14b492060c1e` matched both installations by hash. All 63 local CTest
groups and installer checks passed. The published pin, original controls
and seven personal board files matched their pre-test hashes.
The TPP equipment work is described in [Field fixes](FIELD_FIXES.md) and
the [body gear contract](BODY_GEAR_PLAN.md). The
[per-build record](FREE_PLAY_ACCEPTANCE.json) separates the earlier workbench
film from the two reload videos captured on the installed TPP build.

* **TPP field gear** — Compare the three equipped weapons and both pocket
  banks against the sortie screen. Try the thigh draw, shoulder and hip,
  binoculars and the left-hand iDroid with real body tracking. Check how much
  of the pistol the jacket covers from a normal look down and while crouching.
  Use the wrist picker as usual.
* **Reloading** — [Manual reload](CONTROLS.md#manual-reloading-in-the-phantom-pain)
  remains opt-in. Test the yellow pouch tab, a partial and an empty magazine,
  the action and first shot on the exact weapon and magazine. All three
  top-ups increased the loaded count by one with no increase in total
  ammunition. On the SR00, FOX automatically refilled from zero. The VR
  trigger stayed locked through a redraw and became usable after cycling
  the action. The normal shortcut also worked. Other combinations need
  their own live checks.
* **Cabin** — Keep the physical deck and native panel available. Try Eject
  with either hand, the two camera handles, a print and a note. Check for
  a second grab when setting the camera down next to the deck. On departure,
  inspect both eyes through the ACC fade. The last run captured a clean
  black left frame and stopped before its right counterpart. Both eyes
  showed the loading prompt and the helicopter on the retained route.

Physical Link, live IOBT, haptic feel and full progression remain open.
Use the [combined play sequence](RELEASE_PLAN.md) for both titles.

## 19 December development baseline

The earlier DLL `30b7bd0d6ae5` was deployed to TPP and GZ after all 63
CTest groups and installer checks passed.

* **Cabin 3D space, tapes and equipment (19 December batch)** — Repaired
  upright ACC/title cabin origin, world-anchored CabinStudio rendering
  across snap turns and walking, recenter/rebase cabin persistence,
  menu-open lean wall bounds, `snapYaw` transition resets, cabin-side
  and Side-B cassette slot guidance/latching, fingertip/trigger Eject,
  presented-tape re-trap, missed-pulse retry, per-hand pouch grip
  ownership, `PouchDraw`/`CabinGear` 1-second grace windows,
  `SKL_620_ITEM_SIM`-free pouch publishing, arms-only hip camera
  holster, stowed-selected receiver handoff, right/left draw cancel
  isolation, non-`hg10` sidearm holster contact, chest-binocular
  iDroid coexistence, GZ wrist equipment picker timestamping, and GZ
  instant-camera FREEZE lockup guard. Physical Quest Link feel and
  both-eye live verification remain open. See [FIELD_FIXES.md](FIELD_FIXES.md).

Earlier December observations below belong to their original DLLs (`4309830f1621`
and preceding builds):

* **TPP** — The last cabin replay used `090e169210cb`. Continue reached
  the ACC with no empty submissions. The completed FOB notice refreshed
  both left arm parts. Two handset cycles and a 0.244 m walk returned
  control. Recheck the first guide and the sleeve in motion, stow, reopen
  immediately, then test an unfinished lesson on an appropriate save.
* **GZ** — Both map closes, weapon raise and lower, and Pause return
  had zero empty submissions across 40 measured five-second windows.
  The previous rifle check showed the magazine fall from 30 to 29.
  Verify impact, reload, rescue, extraction and the next playable scene.
* **Pacing** — GZ delivered a median 37.48 fresh pairs/s before Pause.
  Maximum measured image age was 156 ms. The runtime target was 90 Hz.
  Compare these simulator samples with actual wired Link timing.
  Check for a blank or held view during loading, map return and zoom.

All five release gates remain blocked. See the [per-build ledger](FREE_PLAY_ACCEPTANCE.json)
and [remaining play sequence](RELEASE_PLAN.md). The results below describe
earlier builds, including failures that prompted the later changes.

## Earlier December checks

### Game swapchain replay — 19 December 2026

Both titles started on `3aaebe5f1b5b` with Steam running. TPP reached the
ACC and completed both handset cycles and a 0.243 m walk. During the FOB
notice the matching one-joint forearm shell differed from the October
model. GZ reached the overlook, showed the left-hand map, wrist and rifle,
and answered a binocular Call. Map stow still interrupted both eyes.
See [timings and limits](FREE_PLAY_ACCEPTANCE.json).

The follow-up admits the second verified cuff and follows the last live
GZ map into its first closed generation. Check those transitions in both
eyes. A separate 38.21 s runtime submission stall occurred during GZ
startup under high system memory pressure. Keep performance blocked.

### Startup and guide follow-up — 19 December 2026

Do not use intermediate DLL `f9a099f7f794` for headset play. Its TPP
Continue transition reached the ACC without an empty submission. The
first FOB notice exposed a missing hand and device publication and a
separate stationary cuff. After the notice, both handset cycles and
walking worked. GZ re-entered capture during startup resize and exited.
See the [paired observations](FREE_PLAY_ACCEPTANCE.json).

The follow-up keeps the DXGI capture interface local to the game. A
native tutorial pause now waits for an actual skin before replacing an
accepted handheld view. Verify both game starts, the paused prosthetic
and both GZ stows before relying on those changes.

### Second replay — 19 December 2026

On `9d7e8dea0191` the GZ player projection appeared 337 ms after the first
head join. All 79 complete five-second windows had new pairs. The median
was 24.38 new pairs/s and a repeated image reached 557 ms. Both map stows
had a short interruption. TPP failed in its first native Present before
OpenXR started. See [the session records](FREE_PLAY_ACCEPTANCE.json).

The follow-up changes how capture forwards Present and ResizeBuffers, and
limits GZ map-close continuity to a tracked VR stow. Verify startup in both
games, Continue into the ACC, and repeated map stows at the night overlook.
The five release gates stay open.

### Pre-headset replay — 19 December 2026

On `902653ffafb8`, TPP Continue reached mission 40010. Both eyes showed all
four Development grids across the session. Native notices and loading changed
the route. Back, immediate reuse and one-tap stow returned control in the
reviewed sequence. One moving-hand sample was interrupted by Pause. The
completed save did not test an unfinished tutorial. No purchase was made.

GZ reached the night overlook. Weapon draw and lower no longer reproduced
the earlier empty submissions in this sample. **Picture stalls remain the
priority.** GZ took 121.653 seconds to show the first player projection and
later held a picture for 131.990 seconds. The TPP cabin reached 47.655 seconds.
See the [measured windows and interruptions](FREE_PLAY_ACCEPTANCE.json).

That run prompted the bounded transfer change and the Continue guard for
five empty submissions between a confirmed tape and title closure.

### Cabin and field checks — 19 December 2026

On `f767bdf69464` the simulator reached the ACC from Continue. Both eyes
showed the iDroid on the left palm and all four Development grids. A single
Menu tap closed and reopened the terminal. Back recovered control. Native
notices interrupted navigation and the completed FOB save could not test
an unfinished guide. No purchase or sortie was attempted.

Ground Zeroes reached the night overlook through the normal mission menu.
Both eyes showed the physical binoculars, a 79 m guard, radio response,
mark removal, left-hand map, wrist display, weapon and Pause. The first
combined clear attempt failed. A separate clear worked. There were empty
frames at weapon transitions and long stalls with binoculars equipped.
These are [pre-change observations](FREE_PLAY_ACCEPTANCE.json). No operation
or continuous stereo pass was recorded.

The subsequent [repair batch](FIELD_FIXES.md) covers cabin input ownership,
walking, hand contact, workbench use, iDroid stow and native notice handling.
GZ recon now checks the source player and query lifetime. The renderer avoids
redundant lens work and limits the weapon transition fallback to the same
tracked scene. Repeat the failing transitions on the checked slot before
changing any acceptance status. The five automatic gates remain blocked.

### Earlier launch and inventory checks — 19 December 2026

On DLL `f767bdf69464` both installations passed explicit Meta Link preflight.
With the existing Steam client, GZ reached the autosave notice. Both final
simulator eyes showed the startup logo and later the notice. The native buffer
remained 3840 × 2160 with a 1280 × 720 desktop preview. This was an input-free
startup check. No mission, physical headset or continuous stereo verdict follows.
The GZ settings matched their original hashes, the session closed, Steam stayed
open and scratch images were removed. Windows still names Virtual Desktop
globally. Choose Quest Link in Field Kit or pass `-MetaLink`.

Start with the [1.0 inventory](STATUS.md) and [next combined play session](RELEASE_PLAN.md).
Development DLL `587f4fb7de08` matched the installed game and starting source
before the hygiene pass. The published pin was `b627c7cacc9a`. Use the slot
manifests for subsequent builds. Earlier statements about what is installed
are historical. The optic exposure state now has an isolated byte-level test.
The five release gates remain blocked and no new gameplay acceptance is claimed.

## Historical observations — 29 November 2026

### Body-mounted field gear

Play-Dev currently selects `af2d80aa8bb3`. The saved profile enables head-and-controller full-body IK. On the leather-jacket sortie the physical Support and Item draws use the closed cargo trousers. The eight internal addresses per side are VR inputs. The sortie shows the Geist P3 in Snake's right hand. The field holster is an added right-thigh mount for that equipped receiver. Both stock long-gun attachments are used when their native assemblies are admitted. [Garment and equipment details](BODY_GEAR_PLAN.md)

In a crouch in Afghanistan, a straight look down showed the stowed grip in both compositor eyes. The right hand carried it 4.8 cm during the measured partial draw, then handed off to the native Geist P3 and returned it. The back and hip primaries, binoculars and left iDroid also drew in the same sequence. Both eyes showed all eight Support and seven Item entries in the hand during their individual draw, turn and return checks. At a steep angle over the crouched right hip, the jacket sleeve still crosses part of the left-eye view. Standing also completed the draw and return. The jacket can obscure the grip when standing upright and looking straight down. The empty magazine selected Support index 1 and the goggles selected Item index 3 with night vision active in both eyes. Both selections and the original crouch were restored. Physical Quest Link fit remains open.

The November 29 arms-only check used development `a427f72633d4`. All 63 test groups and packaged installer checks passed. The Afghanistan sortie and the field agreed on three firearms, eight Support stacks and seven Item stacks.

In field gameplay the right hand drew all eight Support entries and the left bionic hand drew all seven Items. Each retained its native ID while the wrist turned and returned to its original compartment. The final compositor eyes showed the larger props during the pull and the individual tablets when the palm faced the player. The hip primary, back primary, sidearm, chest binocular and left iDroid completed one sequence. Both eyes showed each firearm in the right hand and the native map in the left. The sidearm uses the saved holster position when MGSV hides its receiver. Releasing the empty magazine clear selected its exact Support index. Releasing the goggles activated night vision in both eyes. Both original selections were restored. [Field controls](CONTROLS.md) · [Body gear and limitations](BODY_GEAR_PLAN.md)

### Cassette print

Development `89e11a7521cd` is installed for Play-Dev. The cabin cassette now uses its authored horizontal orientation on both printed faces. The previous shell mirrored the SONY and BHF lettering while the separate menu labels read correctly. All 63 test groups and the installer checks passed.

At the reboot checkpoint the SONY print was readable in the running game. The left bionic hand acquired the cassette from the near edge while seated on the aisle side. During insertion the tape stayed about 5–6 cm short of the open carrier as the controller advanced. Resume at that reach limit. The previous right-hand take seated and ejected successfully, but the user rejected that staging. The current edit, camera originals, markers and the two corrected-print takes are in `private/showcase/field-dispatch/current/`. Its `timeline.json` is a working assembly and still references the earlier cassette sequence. The exported trailer predates the corrected aisle take. All owned sessions were closed.

### Field draw candidate

Development `575b896f54be` passed 63 test groups and the installer checks and was installed for testing. The four teachable right-controller positions select hip primary, back primary, sidearm and the last Support item. The field throw now starts from current controller tracking and can retain the last matching throwable and palm across a short skin gap. A disposable profile test also saved and reloaded a taught sidearm position. In Afghanistan, right-hand draws switched the active native slot to 1, 2, 0 and 3 in order while inventory stayed [871, 873, 875]. With hand throwing enabled, the Support pouch selected the last item. Both grade-two stun grenade 374 and empty magazine 349 produced one native hand-directed projectile launch each. The grenade stock moved from 12 to 11 on the ordinary control throw and from 11 to 10 on the swing. The magazine kept its unlimited stock. Landing locations, guard reactions, other variants and physical headset fit remain open.

On `aa670674f687` Snake pulled a dropped rifle from 4.016 m in Afghanistan. Hip equipment changed from 871 to 27, back and sidearm remained 873 and 875, and the original hip weapon appeared in the native world pickup service. The optional hand throw drew a grade-two stun grenade without an observed hand-directed launch. The native inventory read establishes the rifle swap. The case's final firearm-aim predicate failed with Support selected.

### Development build and simulator handoff — 21 November 2026

The revised release handshake on `95ca0f1e21b1` failed in a third Afghanistan field attempt. The native Support resource stayed identical through the swing. Every sampled trigger pair from 42 ms after grip release through the observation window was neutral, and no hand-directed launch was recorded. The follow-up measures swing velocity over the last 75 ms and retains same-owner input across short skin publication gaps. The glove also queries the dropped-pickable service and requests the native swap when the game selects that exact world instance. The actual swap, grenade and magazine launches, landing reactions, loose debris and remote carry remain open.

Development `5f976a1605a1` collected two distinct Golden Crescent plants near the Afghanistan landing zone through the left glove. The second pull selected the expected live locator from 9.39 m and changed its native repopulation count from 0 to 255. The initial fixture labeled the first plant wormwood because its private vector reader used a 12-byte stride for a 16-byte position. MGSV reported Golden Crescent for both. The glove uses the live game lookup. Dropped weapons, loose rigid bodies and shoulder carry require separate native owners.

Both hip grabs selected or held a native Support throwable. Neither swing produced a recorded hand-velocity launch. The follow-up waits for the skin to acknowledge the specific release, then holds its trajectory through the delayed projectile request. Its live launch and individual item effects remain open.

On `2a3a528ace7b`, the Sloped West gun turned into the firing position with a stationary headset. Gun and view settled at 115.2085° and 115.2076°. Both eyes showed the gun ahead. The type-81 mortar 002 route reached the selected operating spot at full health. Interact left Snake on foot. The Stun Rocket Arm returned and its last pre-trigger socket pointed 6.54° from the first measured travel direction. The launch instant and impact were outside that sample.

The next checked batch includes optional hip draw and hand-release throwing for the native Support throwable class. Same-frame OpenXR origin changes now use the runtime transform when available, so a simultaneous physical reach remains in the new space. The two local game logs contain 14 simulator sessions and no identifiable physical session for the reported loss of center. Physical drift, native hand release for each throwable, field gravity pickup and guard distraction require gameplay verification.

A second camera reproduction used seated mode, a 45 cm reach, a 30° tracking-space turn, a physical return to center and the reverse turn. Four cycles left approximately 93 cm of accumulated offset with the previous implementation. The camera now gives back the turn's positional correction as the head returns. The failing regression passed after the change. The local profile uses seated mode and native smooth field turning. The cabin also uses tracking-space turning.

On `8e4fdc46e343`, crouched Snake entered cover at Sloped West, slid 0.374 m with native cover active on all 22 samples, and detached on the first movement away. Both eyes were reviewed. At the mounted gun the game selected action `0x47` and the VR rig acquired both handles. Each hand could steer the gun about 11.4° on a 12° request while viewer yaw stayed fixed. The trigger produced a visible muzzle flash and dismount restored ordinary crouch.

A side approach exposed a separate entry-facing error. The development follow-up takes the native facing as Snake moves into the emplacement and ends that adjustment when the player takes a handle or uses look. The same follow-up exposes the solved left forearm socket before the Rocket Arm trigger. The preceding flight showed 49–56° between the socket and early flight direction before steering. Trigger-frame alignment, impact and post-change side entry still need field checks. Earlier observations below retain their original DLL scope.

The development DLL `871ad607d6e2` includes the high-fidelity OpenXR tracker, precomputed input chords, single-pass native joint inheritance and direct sampling of the stereo eye cache. The first title-to-cabin check at 2960×3220 per eye used `6a0554a72e05`. The 57 empty submissions seen while waiting for the first rig on the preceding build did not recur. One separate empty submission coincided with native title closure. On the new build, the same Continue route reached the ACC with zero empty submissions across 5,840 frames in 13 complete windows. Both eyes were reviewed at Press Start, Continue and arrival. All 63 CTest groups and installer checks passed. The [architecture guide](ARCHITECTURE.md) lists the code owners.

The same DLL completed the left-iDroid Afghanistan free-roam sortie through landing. Both eyes were reviewed during mission preparation, flight and disembark. The approach timers expired 15.8 m from the cover fixture and 8.6 m from the Sloped West mounted gun. The gun's streamed ID had changed from 41984 to 41991. The field checker now resolves the authored gun in the current process and verifies its class before accepting a mount.

A longer field pass reached the Sloped West barrier. With automatic cover enabled, crouched Snake entered on a leftward stick input and detached on a rightward stick input. Native `BEHIND` changed false → true → false, and both eyes were reviewed on entry and exit. The lateral probe stopped before input because it required ordinary on-foot movement.

At the Sloped West gun, one interaction moved Snake to the operating position and cleared ordinary action. Snake stayed crouched. All 54 observations still showed on-foot input and no tracked mounted grips. The next candidate lets a crouched player acquire mounted controls when the local action identifies a mortar or machine gun. Cover, carrying and ordinary crouch keep their existing controls. The live run did not expose the raw action ID. Mounted aim, fire, recenter and dismount on this fixture remain open.

### Coco's remote camera and crawl follow-up — 21 November 2026

The preceding Phantom Pain candidate was `6faeb8d8db6c`. All 62 CTest
groups and the packaged installer checks passed. The Rocket Arm feed uses
the native projectile viewpoint's visibility planes and near plane. Its
exposure has its own resource identity. An unavailable socket skips the
remote replay. The test flew the Stun Rocket Arm for 6.2 s with left-hand
steering and returned to first person. Both eyes showed the wrist feed.
Exhaust remained visible in its lower corner. Initial launch alignment and
the reported intermittent camera behavior remain open.

A missing field posture now keeps the visible body concealed during a
possible crawl transition. Upper-body tracking and the native shadow path
continue. Both final eyes of the simulator crouch → prone → crouch → stand
check showed arms-only prone with ground shadows. The simulator test used
Full Body off. The automated guard also covers missing posture with Full Body
requested and tracked upper-body data.

On the previous `7e9729b4376a` build, from `(44.37, 330.88, 150.31)`, the
optics acquired and explicitly marked the exposed watchtower guard at
Sloped West. Two obscured soldiers did not acquire. Both eyes reviewed.
The alternate mortar route halted at that observation point on detection,
with life unchanged and no mount input. See [FIELD_FIXES.md](FIELD_FIXES.md).

The same checked build flew and completed the same Afghanistan sortie at
2368×2576 and 2960×3220 native pixels per eye. In settled simulator windows,
median delivery fell from 89.68 to 72.20 fresh stereo pairs/s. Median window
GPU scene mean increased from 6.62 to 11.79 ms against an 11.11 ms refresh
interval. Repeats increased from 36 in 18 windows to 1,306 in 17 windows.
The 1280×720 desktop preview and the simulator output size were fixed. The
original per-eye source profile was restored byte-for-byte. The higher-size
performance loss is reproduced and unresolved.

### Coco's checked field candidate — 20 November 2026

Phantom Pain development `7e9729b4376a` is installed. All 62 CTest groups and
the packaged installer checks passed. The native on-foot adapter limits the
locomotion step after verified XR stick release, before the game's gravity
and collision sweep finish the step. On the repeated flat free-roam probe,
maximum horizontal carry after the first neutral observation was 0.006 m
forward crouched, 0.017 m right crouched and 0.039 m forward standing. The
first candidate measured 0.470 m, 0.356 m and 0.308 m respectively. It had
compared the decimal XInput caller RVA to the wrong hexadecimal address.
Crouch, crawl and return to standing passed. On the 35° ridge segment the
root gained 0.30 m while the rendered heading stayed within 0.02° across the
fixed-head sample. Maximum horizontal carry there was 0.045 m.

The prone clavicle fit adds reach about the native pivot with floor clearance
and unchanged arm lengths. On `879ece154ca9`, the same equipped sniper
acquired support in three crouched and three prone trials after the firing
hand was moved 12 cm forward. Both eyes were reviewed at a held contact.
The binocular check now casts to the selected person before acquiring or
explicitly marking them. The corrected build's test from the landing zone
acquired none of the three sampled outpost soldiers, zoomed from 2× to 4×,
and stowed. A visible control target and explicit occlusion test remain open.

The sampled Stun Rocket Arm flight steered and returned to first person.
Exhaust still crowded the visible wrist view. The 96.7 s simulator sortie
also retained 0–16 repeated submissions per five-second transit window.
The stealth route from the ridge to mortar 002 stopped when Snake was
detected at `(42.68, 331.30, 125.88)` with full health and no mount input.
The complete scope and remaining issues are in [FIELD_FIXES.md](FIELD_FIXES.md).

### Native stopping and steep-ground follow-up — 20 November 2026

On checked Phantom Pain development `e920ed9db8c7`, the native direct and
processed stick axes returned to zero while the player root continued to
move. One downhill sample moved another 0.38 m horizontally from the first
neutral position. An uphill reversal moved another 0.38 m after native
neutral. The active character controller continued publishing movement
steps after the input stage. Ground and collision checks run later in the
same native controller transaction. The stop path still needs a change
scoped to authored locomotion before it joins other motion sources.

The Afghanistan rock shoulder near `(57.7, 320.8, 249.0)` was traversable
in both directions. At the second ridge near `(33.5, 329.3, 255.9)`, the
native ascent gained 0.77 m over 1.18 m horizontally. Both final eyes were
reviewed. During a short reverse-direction probe at that ridge, the native
body yaw went from +20° to −74° between samples 62 ms apart, after release.
The rendered heading stayed within 0.05° of −74°. The body reached the
commanded bearing. An unsolicited view turn on a fixed heading remains open.

The simulator observation timed out after the native debugger probe. The
owned game and simulator were closed and the runtime lease restored. All
15 reports have dispositions in [FIELD_FIXES.md](FIELD_FIXES.md). The
checked build remains the current development candidate.

### Coco’s movement follow-up — 20 November 2026

On Phantom Pain development `fa22e70d2446`, a 100 ms forward crouch pulse at
45% stick travelled about 0.75 m on flat native ground. The first neutral
position to settled position added 0.58 m while the game’s XInput poll
received all four axes at zero. The motion was predominantly forward.
Standing also retained some post-release travel. The candidate softens the
low-stick crouch response. It preserves the native minimum working range,
stick bearing and the high-input gait. Native stopping distance and the
reported uncommanded sideways step require further diagnosis.

The baseline crossed a low rock in both directions with fixed headset yaw.
The body faced the reverse input while the rendered view stayed steady. This
does not reproduce the reported steep-rock turn. Both final eyes were
reviewed in crawl and at the equipped sniper’s crouched and prone support
grips. Forward two-hand extension remains open. The complete 15-item status
and the scope of the simulator flight timing are in [FIELD_FIXES.md](FIELD_FIXES.md).
The guarded mortar approach stopped at native detection before fixture entry.
The native sortie reached its normal Afghanistan checkpoint. The owned test
session was closed and the runtime lease restored.

### Phantom Pain body tracking and crawl visibility — 20 November 2026

The OpenXR session requests high-fidelity body tracking when the runtime
advertises the extensions. Current tracked chest, shoulders and elbows feed
the existing native-length rig in both visual modes. Native stance, head and
grip targets, foot contacts and authored mounted contacts stay authoritative.
An unavailable or invalid sample uses the existing hand IK. The Full Body
setting affects first-person geometry only. Native prone always draws hands
and forearms while the body skin continues to drive the native shadow pass.
This implementation covers The Phantom Pain.

Development DLL `fa22e70d24463510f9bf3ccd8de5505d8b38a17f595519c8ef5555a2708d9f04`
is the candidate for hardware review. Coco’s complete November 12 nightly feedback is
recorded in [FIELD_FIXES.md](FIELD_FIXES.md).

### Cabin gravity gloves and physical handling — 18 November 2026

The title cabin and ACC can retrieve loose tapes, the studio camera, the
marker and loose notes/prints with either hand. Aim, squeeze Grip for a
lock pulse, then quickly pull back and hold Grip through the catch. A catch
joins the existing physical hand path. The cassette must still be aligned
and released into the carrier for its native action. The film slot, photo
wall and cassette carrier keep direct pickup. Gravity gloves use the current
cabin support model. Native rats use their existing floor and palm contact
with a new close squeeze to complete pickup. An occupied hand cannot also
claim a loose prop or rat.

Studio drops use bounded substeps and arrest outward wall velocity. The
camera settles in cabin coordinates through tracking-origin changes. The
room and fixture collision models are approximate. Native fixture motion,
both-eye contact in live play and physical Quest feel remain open.
See [cabin controls](CABIN_STUDIO.md) and the acceptance ledger.

Development DLL `6fe805ac6e208cdd18eb8428cadacc3bbc7da3d5e5e695c059711728e68f41eb`
is installed in Phantom Pain. All 62 CTest groups and the packaged installer
checks passed. Play-Dev uses Meta Link. No gameplay session was started.
Both slots verified after restoring 116 missing launcher media files to the
published slot from an existing local package by exact manifest hash.

Subsequent Meta XR Simulator footage on that DLL caught one loose title
cassette in the right hand, lifted it and released it to the floor. Native
state recorded rest, flight, held and released states. The 5.8-second portrait
delivery uses the right composited eye from a clean 22-frame take sampled at
3.8 fps. Associated paired checkpoints show partial sleeve occlusion at the
catch. Native rats appear on the floor. Rat pickup, other props, insertion
and physical Quest handling remain open on this candidate. The owned
simulator session was closed and its runtime lease restored.

### Prologue resume — 11 November 2026 (verified local section bookmark)

`prologue-escape-bookmark` now returns to the first playable hospital escape
after a real process restart, without replaying avatar creation or the opening
scenes. On unchanged development `3f82200547cb`, process42892 was closed, the six
hash-verified bookmark files activated, and process9856 selected native Continue
and loading Resume. Retained `20261111T194752680054Z` restores mission10010,
`Seq_Game_EscapeFromAwakeRoom`, story0, checkpoint1437554836 and the native rail.
Ishmael is present and movement is unlocked. Ordinary VR movement advances4.051m
in27.828s and triggers `Seq_Demo_Heli`; a later read reaches AfterHeliDemo. Both
settled gameplay eyes and the following cinematic eyes were reviewed. Immediate
transition captures include a blank fade; that case failure remains retained.

This is a reusable **native section bookmark**, not an exact mid-rail save or a
new shipped save system. The captured live position was later in AfterHeliDemo;
the saved checkpoint sequence was41 (EscapeFromAwakeRoom). Native
CanSaveAsCheckPoint is false during both tested crawl sections. Never label the
archive with its live capture position as its resume destination. The earlier
hospital startup timeout stopped at the special hospital title before Continue;
it did not prove that the stored checkpoint was lost or that the whole opening
had to replay. Avatar restoration was also verified in `20261111T192745220779Z`.

Use [PROLOGUE_BOOKMARKS.md](PROLOGUE_BOOKMARKS.md) for the retained return workflow.
Evidence and exact cleanup: `artifacts/prologue-resume-20261111/`. Original six
campaign/personal files and personal controls/config/Meta64 runtime hashes match
the pre-test backup. The previous field probe's remaining311340 mirror was
hash-verified and deleted through the native file API; both app directories are
clear. Owned game/simulator/input runners are closed; Steam and play pin retained.
No production binary changed. Next: implement transaction-safe bookmarks and VR
selection, with explicit section semantics for prologue rails; extend restore
proof to later hospital sections and eligible manual save positions.

### Persistent mission resume — 11 November 2026 (private feasibility proof)

The requested feature must survive closing the game/restarting the PC. One
isolated Afghanistan free-roam bookmark now has a real process-restart proof on
unchanged checked development `3f82200547cb`. The native current-position
checkpoint was written to a separate file, MGSV exited, and a new MGSV process
read/version-checked that file and explicitly restored/reloaded its mission.
Run `20261111T184636809945Z` returns to the same mission30010, sequence, XYZ,
story, health and primary weapon; facing changes by1 degree. Both final eyes
were reviewed. `20261111T184721543360Z` then moves0.626m through ordinary VR input.
No fixture-position override exists in the restarted process. Stock Continue
instead returns to ACC40010, so file backups alone do not solve direct resume.

This is a private prototype, not a shipped save system, exact memory snapshot,
PC-reboot test, completed mission, or full-game/prologue acceptance. Bounded run
`20261111T184951669656Z` fails its startup deadline at the hospital title in
`Seq_Demo_StartHasTitleMission`, before Continue (see the later correction above).
A fresh read reports
`CanSaveAsCheckPoint=true` while mission-playable=false and non-playable-demo=true;
that single eligibility flag is insufficient. No forced hospital checkpoint was
created. Retain this limitation rather than treating the historical profile name
as proof of its cold-start destination.

All six original campaign/personal files were restored byte-for-byte from
`before-save-resume-20261111`. Personal controls/config and Meta64 game runtime
hashes match; owned game/simulator/readers closed, Steam retained. Only the two
new probe-slot files were removed from the account after verified private copies.
Evidence: `artifacts/save-resume-20261111/`, especially
`field-cold-resume-comparison.json` and `cleanup.json`. Next: transaction-safe
bookmark creation/restore with rollback and VR selection, then genuine mission
progress/enemy/quest tests and specific hospital sequence adapters. Do not expose
the exploratory pipe scripts as a finished general-purpose save feature.

Nightly delivery was independently verified at committed main `c0c5b13c287a`:
https://github.com/nikamigaming-create/MGS5VR/releases/tag/nightly-2026-11-11-c0c5b13c287a
This contains the prior sight/cockpit repairs, not the private resume experiment.
Daily/manual Actions publication requires pushed commits, passes59 hosted tests
and packaging checks, and does not promote the local play pin or auto-update users.

### Sight alignment — 9 November 2026 (checked development)

Development `3f82200547cb4aa9668f15f2e1646eda5cc2756a2e3fadf858b9f97aa8e887e8`
is installed from `ad4f1f49f21f18a5fb24debb3225647c87713787`. All 62 CTest
groups and installer checks passed (`artifacts/sight-alignment-20261109/reticle-build.log`).
The published play pin and personal settings are unchanged. Retained live recheck
`20261110T032300298199Z` passes the narrow duplicate-point repair: both final eyes
retain glass/housing and the native laser, while the correct right-eye dot remains
stable through +/-10mm head shifts and release/re-grip. Independent pixel review
finds the former finite-depth point absent at all predicted positions.

Retained pre-repair `20261110T025330205866Z` reproduces two red references in the
current st02 1x sight: a correct collimated VR point and a native finite-depth point
that shifts with the glass. Independent pixel/projection review identifies both
within 0.65 pixels during fixed-weapon, +/-10mm head motion. The repair suppresses
only that exact native reticle group for the current physical 1x replacement and
tracks native Show/Hide requests to restore intended visibility on teardown.
Housing, glass, laser and native ballistics are preserved. Three source reviewers
challenged ownership, native visibility restoration and unrelated setter behavior.

The approximately 109mm sight-over-bore offset is not itself a diagnosed error;
no speculative zero or bullet-steering change was made. Baked dot-sight receiver
ownership, other optic families, actual impact agreement and physical Quest remain
open. Adjacent retained `20261110T030409761070Z` shows the saved [2,4,8,1] scope
at 2x through head motion; it does not prove reticle/laser/impact agreement.
Exact evidence and remaining family rows: `artifacts/sight-alignment-20261109/`.

Retained firing run `20261110T032741381764Z` passes four select/level/alignment/
discharge cases with the controller pose held fixed during the trigger case;
ammo40->38 confirms two rounds, not target-hit accuracy. Its continuous native
RIGHT-eye recording is before runtime composition and omits compositor-only
reticle overlays; it cannot substitute for the paired final-eye sight evidence.
Actual hit agreement remains unaccepted. Mobile discharge clip (native eye, not all-sights proof):
[24-second recording](https://drive.google.com/file/d/1C4dXKxfRgxNflwVO-Zixt4Diz22Bcwzm/view?usp=drivesdk). Test inputs/poses were restored, the
owned game/simulator closed, Steam retained, and personal settings hashes match.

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

### Cabin, controls and Ground Zeroes completeness review - 27 October

The user clarified this as a completeness review of the promised controls, then
explicitly requested simulator use. On unchanged checked DLL `9d646890a2b4`,
retained `20261027T180104125768Z` completed 24 workbench state checks: cassette
pickup/release/seat/eject/recovery, both-hand camera photos, note pickup/typing,
both-hand marker strokes and board placement. All 16 paired image checkpoints
were reviewed; the cassette-ejection pair was also viewed separately. The world,
props and placed TAPE note are visible, but large exposed forearm ends obscure
several contacts. Dark photo subjects and sparse endpoints do not establish a
finished showcase, correct moving grips or authentic lid travel.

In the same session, retained `20261027T180305839994Z` completed the existing ACC
controls-editor case: all 71 gameplay settings listed; boolean, numeric and enum
proposal/cancel/save/revert; VR off/on; chord capture, conflict rejection, actual
remapped binocular equip, automatic binocular context, stow and close. All 17
paired panel checkpoints were reviewed. Early ACC images contain large
orange/brown foreground cabin geometry; later VR-on images clear it, with a
different native source camera. This is an undiagnosed visual obstruction, not
proof of its cause or of a repair. Only three settings were edited in this live
case; listing all 71 does not test every setting's gameplay effect.

The checked controls export contains 105 actions, ten axes and 71 settings
(19 on/off). Eight selected existing controls/editor/launcher/core checks passed.
Personal TPP bindings validate, including the two-stick-click settings chord.
GZ's older installed control file validates with its own checker but conflicts
with today's parser (`equip_binoculars` versus `horse.reload`); migrate it when
upgrading rather than silently copying TPP controls. GZ still lacks player-head
first person, tracked arms, weapon aim and wrist UI adapters. Its stereo research
and exact executable are retained; no GZ gameplay or full settings parity is
claimed by these TPP runs.

The controls guide now includes cassette, camera/gallery, note, marker, pinning
and deletion instructions. No new gameplay failure was diagnosed or source repair
invented. Original controls and all seven pre-test studio files were restored
with matching hashes; two exact test images were archived privately then removed.
Both reviewed runs contain restoration receipts and are pinned as evidence.
Owned game/simulator closed, Steam retained, per-game 64-bit Meta Link restored
and headset launch check passed. Development remains installed; published play
is unchanged. Next: diagnose the retained cabin obstruction/contact presentation
and implement GZ's separate native adapters; physical acceptance remains open.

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


## Oval wrist display follow-up — 26 October

The requested final-eye video reproduced the mounting mistake on `fbc50f53c4d3`:
the rectangle stood at the socket end instead of lying on top of the wrist.
Retained continuous take `artifacts/rocket-proof-20261026/take1` shows real launch,
phantom-hand pitch/yaw/twist, translation, joystick input and native return, but
is rejected for the requested presentation. Left/right capture cadence is only
3.38/3.33 fps; it does not establish smooth headset motion or impact.

The user clarified a dorsal wrist plane and then requested an OVAL with a shallow
beveled rim. The revised display follows the socket rigidly, lies 25 mm above its
centerline and extends forward from its near edge. A 64-segment oval aperture
crops camera corners without stretching the feed; a graphite three-slope rim
adds depth. This replaces the previous rectangle contract, not its history.
Build/deploy and a corrected bounded video are pending. Preserve left-hand gyro,
additive joystick and live settings. Physical headset acceptance remains open.

The route also reproduced recurring Choose a Rival Help. Native FOB tutorial
state is already FINISH (127); ordinary B/Back dismisses it and deployment then
completes. Retained failed confirm route `20261026T161740178213Z` and successful
Back dismissal `20261026T161941318842Z` distinguish Help from lost tutorial save
progress. Persistence of all tutorial notices remains unresolved; no save flags
were changed. Landing/selection route `20261026T162112602837Z` is retained.

## Rocket Arm requested interaction — 26 October

The user clarified that the LEFT controller remains the missing hand: wrist
rotation controls guidance, the screen attaches to the socket, and joystick
correction works alongside physical steering. Baseline `c5900adb1a22` did not
implement that exact contract: it discarded independent wrist rotation, used
stick override/rebasing, and floated a head-facing screen 12 cm above the wrist.
The earlier `f58ef4224995` steering/display evidence retains its original scope;
it cannot accept this new behavior.

The new batch fixes the rectangle's lower edge to the solved left wrist endpoint,
with screen up along forearm dorsal and its normal back along the forearm. It
keeps native camera aspect and both-eye source-transaction ownership. Guidance
uses that publication's solved phantom LEFT palm rotation at the socket; yaw,
pitch and optional wrist twist drive native two-axis steering. Joystick correction
adds within native bounds without recentering the hand. Pure socket translation
moves the screen without injecting angular steering. Real tracking loss, flight
exit/menu ownership and gyro-off clear steering; short publication gaps still
suppress input while preserving the neutral for at most 150 ms.

New live options: Rocket Arm screen, screen width (10–35 cm, default 20), left-hand
gyro, wrist twist, and gyro sensitivity (0.25–4, default 2). The three switches
default on. There are now 69 gameplay settings, including 18 switches.
Focused core/editor checks pass, including rigid rectangle attachment, resizing,
phantom-wrist motion, stick blending, reference/loss resets, all-switch save/live
round trips and fractional sensitivity adjustment. The first combined run passed
57/58 groups; the launcher bridge test retained a hardcoded 64-setting count and
rejected the new 69-row schema. Deployment did not run. That expectation is
updated with explicit Rocket option/default/range checks; failure log retained
as `artifacts/rocket-socket-build-failed.log`.

Checked/deployed **`fbc50f53c4d3` / source `3421214`** passes all 58 groups and
installer checks in `artifacts/rocket-socket-build.log`. Installed DLL and both
slot manifests verify. Personal controls/runtime files are byte-identical and
the published manifest is unchanged (`artifacts/rocket-socket-preservation.json`).
64-bit Meta Link CheckOnly passes, Steam is retained, and no game/simulator or
test input was started. No obsolete build targets remain. Outcome prose is newer
than the packaged docs; no runtime source changed after this checked build.

No new in-game/final-eye or physical headset acceptance is claimed. Follow the
latest delivery direction: one checked deployment for the user's headset review,
without restarting per-case simulator loops. Existing field limitations remain.

## Live settings and headset handoff — 26 October

The settings audit found all 64 gameplay settings exposed in the headset Gear
editor and launcher, including 15 on/off options with production consumers.
Eyepatch already controls native model visibility and the first-person patch
live; the retained on/off/motion evidence below remains its visual scope.
Gear now puts Seated mode, Full body and Eyepatch immediately after Immersive VR,
then the other toggles before numeric fitting. Launcher copy describes the
current matte dark patch and explains body/cinematic options. No new gameplay
or rendering repair is inferred from this usability change.

Personal binding audit: hold BOTH stick clicks for 650 ms opens the editor;
select Gear, toggle, check to save, then release buttons/grips/triggers and center
sticks. Allow about two seconds for the file poll. Runtime/graphics setup still
requires a restart. Saved eyepatch=1, full_body=0 and seated_mode=1 are preserved.
Checked/deployed development: **`c5900adb1a22` / source `72b3636`**. All 58 groups
and installer checks passed in `artifacts/live-settings-build.log`. The editor
check passed every gameplay switch through save and live reload in both
directions, held-trigger deferral, and personal-binding retention. Both slots
verify; installed DLL matches development. Personal controls/runtime files are
byte-identical and published play's manifest is unchanged (receipt:
`artifacts/live-settings-preservation.json`). Meta Link CheckOnly selects the
64-bit Oculus runtime. Steam is running; no owned game/simulator was launched.
No obsolete build targets remain. Use Play-Dev for the user's physical review.
This outcome prose is newer than the packaged docs; runtime source is unchanged.

The previous deployed DLL is `27e9108f2a58`. It includes the held-stick exit repair;
the user's broader physical movement report remains open. Remaining concrete
scope: undiagnosed exact rock/corridor snags, physical arm fit/extreme cloth and
other outfits, additional mounted adapters beyond verified mortar/MG, actual
field-pickup boarding, wider progression/weapon and headset/performance coverage.
Previously measured frame repeats remain a performance limitation; no fresh
performance or final-eye claim is made for this settings-only change.
Do not describe these as universally fixed. Next is the user's Play-Dev headset
review, without restarting simulator/soak loops. Published play stays pinned.

## New blocker: movement unavailable after deployment

User reports "we couldn't move once deployed" after the eyepatch review.
User confirmed this happens after getting out of the helicopter. Prior disembark
acceptance did not include a subsequent walking segment. The centered-stick
route on `1e50576a0e7d` clears passenger mode and moves both the native player
and camera: retained route `20261025T225131890400Z`, movement
`20261025T225445132506Z`, follow-up `20261025T225603602110Z`. The movement probe
failed its 0.75-unit envelope at 0.7635 units, not a no-progress check; do not
label that run a pass or the user's lock resolved from it.

Source diagnosis: the cabin-transit bit changed stick ownership on disembark,
latching any held stick off until centered. Candidate `27e9108f2a58` removes
transit from that identity; the existing passenger mask still prevents native
walking aboard, and ACC/menu/loading/focus protections retain their owners.
Build and installer checks passed; deployed development only. Retained run
`20261025T225945448637Z/held-stick-exit` passes the targeted held-stick disembark:
effective movement stick held at 0.45 before exit, native forward axes remain
nonzero after passenger mode clears, and horizontal displacement reaches 0.4035
units without a centering cycle. Inputs are zero after release. Both final-eye
captures retained; owned simulator closed, Steam retained and Meta Link restored.
This verifies the held-stick latch repair; the user's physical session has not
been replayed. No collision or rig geometry was changed.

## First-person eyepatch — current picture request

The user clarified that the eyepatch must be visible from inside VR, gray and
translucent so both eyes remain usable. External model visibility did not satisfy
that request. Development `422594fb5ef8` added the exact owned face0 mesh20
(142 vertices / 137 triangles, patch and strap) with its original UVs and native
face diffuse texture. A gray transparency treatment is applied only to this
first-person draw. No generated substitute shape is used. The existing eyepatch
setting controls both presentations.

Current candidate `1e50576a0e7d` addresses the user's reflection/darkness feedback:
the first-person shader no longer samples the face atlas's baked detail. It uses
constant matte near-black at 72% opacity (previously gray at 48%). Native geometry,
stereo placement and the character-model appearance remain unchanged. Build and
installer checks passed in `artifacts/eyepatch-matte-build.log`; development is
deployed and the published pin is unchanged. Fresh simulator pictures and an
explicitly illustrative binocular composite accompany this material revision:
retained run `20261025T212952693176Z` arrived in the cabin and captures both eyes.
`eyepatch-matte-stereo.png` preserves the eye images; the separate
`eyepatch-binocular-approximation.png` blends them 50/50 after registering the
cabin background. That edited illustration is not a prediction of human fusion
or stereo evidence. The actual eye images show dark translucent native geometry
without the earlier baked atlas detail. Owned simulator closed and Steam retained.

The same captured head/right-pupil pose and the enclosing render FOV project the
surface before the runtime's per-eye crop, including clipping straps that extend
behind the eyes. Native scale is retained; the patch is close to the right pupil,
with its edge and front strap visible from the left eye. The rest of the
native head remains hidden. The importer obtains the exact model/texture from
the user's game archives; those assets are not included in the mod package.
All 58 build groups and installer checks passed; published play is unchanged.
Actual simulator pictures are retained in `20261025T211153118499Z`, including
`eyepatch-vr-on.png` and `on-off-motion/`. On/off/on removes and restores the
patch; the head-translation/yaw capture retains its eye-relative placement.
World remains visible through the gray patch. Physical headset distance and
comfort remain for user review. The earlier `20261025T210608859981Z` capture
exposed mirrored placement and wrapping straps; the current candidate corrects
the imported X basis, render-FOV projection and rear-strap clipping. The latest
arrival bot's no-op outcome assertion failed after arrival; its screenshots are
retained as pictures, not a passed arrival test. The separate toggle/motion
capture completed. Owned simulator closed, eyepatch=1/full_body=0 retained,
Steam retained and Meta Link restored. Use Play-Dev for this candidate.

## Earlier incoming headset batch — 25 October

The latest batch fixes the reported sandstorm camera spray, forearm twist/reach,
Rocket Arm socket display/guidance, mounted machine-gun response, and helicopter/
D-Walker centering. It also adds the default-on character-model eyepatch option.
All changes are on main. Published `play/` is unchanged.

Previous checked/deployed candidate: **`f58ef4224995`**. Build and installer
results: `artifacts/release-playtest-final-build.log`. Use `Play-Dev.cmd` for
physical review. The owned test session is closed, test input released, original
`full_body=0` restored, Steam retained, and per-game Meta Link restored.

### Delivered gameplay changes

- D-Walker mounting now recognizes native ridden type 44 even when the engine
  leaves ON_VEHICLE/ON_HORSE false and retains the entry crouch flag. Native seat
  eyes/body and mount-forward tracking replace on-foot placement. Entry clears
  positional origin, snap pivot and cached view; subsequent physical leaning
  remains available. This does not add car pedals to D-Walker controls.
- Helicopter deployment clears virtual cabin walking and positional tracking;
  mounted placement no longer depends on full-body visibility or on-foot height.
- Stationary machine-gun aiming no longer feeds rotating native player-root yaw
  back into the VR viewer. Physical grip response is increased while preserving
  native limits, joystick override, and separate mortar tuning.
- Rocket Arm has no borrowed iDroid. A 20 cm guidance display sits 12 cm above
  the solved left wrist endpoint in gravity-up and faces the viewer. That same
  forearm socket axis steers the projectile; wrist roll does not redirect it.
  Short camera/skin publication gaps emit zero input while retaining the neutral
  reference up to 150 ms. Real hand tracking loss clears it immediately.
- Arm solving uses authored bind segment lengths in both visibility modes and
  bounds/unwraps corrective skin twist; tracked palm contacts and native leg
  lengths remain intact.
- Suppress only the exact native sandstorm camera emitter, preserving world
  weather. Eyepatch visibility affects reviewed native face0/3/4 patch geometry,
  not either eye's VR image or character save data.

### Gameplay results and limits

| Area | Retained run | Result |
| --- | --- | --- |
| D-Walker entry/exit | `20261025T184019469888Z` | Crouched, turned approach with -20 cm room-scale offset centers on native seat; view/root yaw both 2.96872 degrees. Native prone entry eligibility is not established. |
| Mounted body/lean | `20261025T181031988326Z` | Down/left/right/lean phases pass; native seat and authored legs retained. |
| Machine gun | `20261025T184154219366Z` | Four 12-degree hand requests produce 11.40–11.46 degrees native gun movement, zero induced viewer yaw; both-hand grip, stick override and release pass. Firing/impact was outside this case. |
| Helicopter | `20261025T183116920712Z` | Off-center sortie disembark passes. This is not field-pickup boarding acceptance. |
| Rocket Arm | `20261025T185436979277Z` | Screen visible above socket in both final eyes; actual projectile elevation changes +3.43 degrees and left yaw +12.42 degrees from arm movement; stick override and native return pass. |
| Arm presentation (historical; raw run no longer retained) | `20261025T174010920773Z`, `20261025T180234717411Z` | Reviewed rotations in forearm-only and full-body modes. Extreme cloth/all outfits remain open. |
| Sandstorm (historical; raw run no longer retained) | `20261025T175335820470Z` | Exact suppression hook exercised; world storm remains visible. Temporary weather request cancelled. |

Final gameplay checks span the batch and targeted repairs: c219d25e7567 covered
mounts/MG; 91ee741d93a1 covered the repaired Rocket steering continuity. The final
build additionally rejects cached socket steering immediately on raw tracking
loss, using the already tested immediate-reset branch. The whole suite was not
replayed after that guard. Build checks do not substitute for physical review.

The retained failed MG run `20261025T181213677630Z` exposed roughly 75-degree gun
response and rotating viewer; the root-yaw feedback repair corrected it. Rocket
run `20261025T184458811736Z` showed the screen but intermittent hand guidance;
its procedural flight completion did not establish steering. The final run
above checks actual projectile angle response. These failures remain retained.

Eyepatch follow-up `20261025T190403353416Z` verifies on/off/on configuration
round-trip and live settings application. Reviewing the retained
`model-toggle-turn/view-2` face pixels resolves the earlier whole-frame
inconclusive assessment: the right eyepatch and strap disappear when disabled
and return when enabled, while the face and bandanna remain. The labeled
`eyepatch-face-review.png` magnifies those original pixels 5x and increases
brightness 4x for inspection; unmodified source images remain alongside it.
This covers the selected native Snake face in ordinary native-camera
presentation, not every face variant or physical stereo acceptance. The later
close-up operator timeout remains a failed attempt and does not invalidate the
already captured toggle. Eyepatch=1, full_body=0 and Meta Link are restored;
the owned session is closed. Candidate code and installed DLL are unchanged.

Retention audit: the original arm/storm run directories 174010920773,
180234717411 and 175335820470 are no longer present. Their run logs and this
handoff preserve the observations made during the batch, but they must not be
cited as currently retained image evidence. The mount, MG, final Rocket and
eyepatch runs listed above are present and retained. Do not repeat completed
working flows solely to reconstruct missing archives or inflate coverage.

This named repair batch is implemented, built, deployed and smoke-tested;
follow-up findings in MG aiming and Rocket guidance were fixed. Physical Quest
comfort/arm behavior, actual iDroid-open field-pickup boarding, exact rock/corridor
reproduction and broader progression/weapon coverage remain open in FIELD_FIXES.
Do not claim every mount, outfit, mission or physical headset has passed. The
next step is the user's Play-Dev review and targeted repair of actual findings.

## Previous playtest candidate — native terminal Help stow

**`62f696613e2b` / source `5bb471f` is built, checked and deployed for Play-Dev.**
All 58 groups and installer checks passed in
`artifacts/release-help-terminal-build.log`. Retained
`20261025T152037198735Z` passes Challenge Tasks Help Menu stow, immediate
reopen and restow, following normal ACC sortie/disembark. Both final stow eyes
show the menu cleared. Reopen captures straddle screen allocation; they do not
establish continuous stereo readiness. Published play is unchanged.

The owned game/simulator are closed, inputs released, Steam retained and the
per-game Meta Link preference restored. `Play-Dev.cmd` is ready for the user's
physical test; `Play.cmd` retains the published release. The release goal remains
open for exact terrain/corridor reproduction, extreme cloth crowding, actual
field-pickup boarding and the broader field/headset scope in FIELD_FIXES.

The retained synthetic cross-head sleeve case is not a reachable-arm baseline.
Reconstructing the requested wrist through the production tracking transform and
the sampled palm-to-wrist frame gives 1.069 m from its fitted shoulder, versus
0.284 m upper arm plus 0.255 m forearm. The solved wrist is 0.616 m from that
request. `20261025T145002391598Z/sleeve-reach-constraint.json` retains the values
and the roughly 7 ms palette/observation separation. The arm solver and tracking
transform are unchanged between that run and the current candidate. Do not tune
clearance from this impossible reach or treat it as an ordinary-motion failure.
The physical arm-pop report still needs feedback on the current candidate.

Pickup follow-up cleared the arrival point through native walking
(`20261025T152529456360Z`), but the called helicopter stayed hovering
(`20261025T152644554491Z`). It also hovered in the bounded native-camera comparison
(`20261025T153018416570Z`); immersive presentation was restored. The return route
(`20261025T153124762503Z`) stopped against the parked jeep, visible in the final
eye capture. This is not a terrain-hang diagnosis or boarding acceptance.
The first comparison fixture was rejected before toggle input because it omitted
the required target presentation; that failed record is retained too.

### Reproduction and correction

Candidate `4d5dbdf92e06` / `e842c7c` passed required build checks but retained
`20261025T151404474920Z` reproduced a remaining Challenge Tasks Help stow failure.
Its Menu diagnostic reports `live=0`, `ui_only=1`, tutorial 16 while native
terminal state remains open. Help suspended the camera's iDroid presentation;
using that flag skipped the stow branch entirely. The follow-up uses actual
native terminal state for Menu, held-Back recovery and deferred close. It does
not broaden the admitted Help owners. The failed run is retained; owned game
and simulator were closed, Steam retained and Meta restored before rebuilding.

The field UI-only Menu/held-Back request previously reached the one-shot native
close mailbox while Help still blocked terminal closing. The source now uses
the existing exact-owner Help acknowledgement before retaining and delivering
terminal stow for a field handset, as it already does for the cabin. A handheld
Menu press also remains consumed until physical release, so closing its terminal
cannot turn the rest of that same press into native START. Unknown Help owners
and unrelated native pauses remain excluded. This extension now has the scoped
live Help-to-stow/reopen result above.

## Previous development candidate — lifecycle follow-up

**`994c6d57762a` / source `3fc9cdc` is built, checked and deployed for Play-Dev.**
All 58 check groups and installer checks passed in
`artifacts/release-lifecycle-followup-build.log`. Retained
`20261025T150300810232Z` passed fresh flight opening, disembark with the handset
still open, and field stow without a leftover menu. Runtime logs confirm the
on-board-to-field ownership reset. The sequential eye captures straddle the
exit animation and differ in scale; this is not continuous stereo acceptance.
The first route attempt was rejected by a contradictory private scene predicate
before disembark input; its failure is retained. Challenge Tasks mode 16 cleanup
has contract checks and the retained pre-fix reproduction; its new live tutorial
path is not yet accepted. Game/simulator are closed, Steam retained, Meta Link
restored and published play unchanged. Play-Dev is ready for physical testing.
Two related corrections are included. A handset deliberately
opened on a helicopter returns to field ownership after a confirmed on-foot exit;
the next pickup can therefore stow it instead of inheriting a permanent exemption.
Challenge Tasks tutorial mode 16 now participates in the existing exact-owner
post-stow Help cleanup. Retained 20261025T143421433785Z reproduced its Exit Tutorial
notice remaining after terminal stow; 20261025T143543140256Z acknowledged it manually.
The correction does not mark a lesson complete or modify save/progress flags.

Current sleeve diagnosis: retained 20261025T145002391598Z joins read-only native
palette samples with the owned sna5 mesh and stereo eye observations within 8 ms.
The nearest sampled right-sleeve vertex is about 9.8 cm from the right eye in the
extreme cross-head pose (about 22 cm neutral). It is entirely elbow-weighted.
This does not establish eye penetration or justify increasing clearance blindly;
full-body occlusion in extreme poses remains a presentation limitation. The
reach reconstruction above identifies this particular fixture's infeasible
target; it does not establish ordinary-use crowding. The native
animation channels are restored after the skin hook; no movement-capsule write
was found in the rig/camera audit. Exact terrain failures remain unlocalized.

## Previous development candidate — arm/pickup batch

**`a33bfd559b9e` / source `f5dfb37` is built, checked and deployed for
Play-Dev.** All 58 groups and installer checks passed in
`artifacts/release-arm-pickup-build.log`. Published play is unchanged.

The C++ visibility change retains an accepted full-body policy across the
camera-to-skin publication gap, bounded by owner/model, activation, reference,
presentation/menu generation and 150 ms age. Failed solves still clear it.
Native leg lengths and collision are unchanged. Four full-body forward/back
segments completed in retained `20261025T143642333671Z`; review of all 596
encoded native-source-eye frames at the left arm found no visibility-mode pop.
Four forearm-only segments completed in `20261025T143743590555Z`; both final
compositor eyes and 5 fps source-eye review preserve hands/forearms without
upper sleeves while disabled. Settings restored. This is one outfit/posture,
not every reach or physical Quest acceptance. Extreme cloth crowding remains open.

C++/Lua now stows the field-owned iDroid on verified native helicopter passenger
entry, releases its old borrow/open ownership, and permits a deliberate fresh
on-board terminal with UI-only stow. The fresh flight open/turn/stow/reopen/restow
and disembark cases passed in `20261025T143046727537Z`; both-eye checkpoints were
reviewed. Ground open/turn/stow/reopen/restow and back-rifle draw/stow passed in
`20261025T143543140256Z`, with both-eye checkpoints reviewed. Native Challenge
Tasks Help and its Exit Tutorial notice interrupted earlier field cases; they
were acknowledged through VR controls, without changing progress flags.

**Actual field pickup entry remains unaccepted.** The native pickup call returned
but the helicopter hovered above the LZ; no boarding was reached. Setup movement
in `20261025T144059390254Z` stopped after a released segment exceeded its bounded
envelope. This is neither boarding acceptance nor a reproduced terrain hang.
The Lua ownership cases test the handoff contract; they do not replace that
missing gameplay observation. Earlier pre-input fixture rejects and interrupted
cases remain retained and enumerated in FREE_PLAY_ACCEPTANCE.

Source-eye recordings precede compositor crop/composition. Final-eye images
were inspected separately. Do not repeat the completed motion/handset cases
just for pass counts. Continue diagnosed gameplay changes; remaining terrain,
extreme cloth, pickup entry and broader FIELD_FIXES coverage stay explicit.

## Previous stock candidate and retained results

**`da4ae29de73b` / source `7273c25` is built, checked and deployed for
`Play-Dev.cmd`.** The moving back-stock intrusion has scoped visual acceptance.
The visibility policy survives camera-to-rig publication gaps and updates at
the accepted rig publication; drawing restores the native back assembly.

- Retained `20261025T134726758222Z`: four forward/back crouched segments completed.
  All 430 recorded native-source-eye frames were reviewed at the affected
  upper-left edge; no stock flash was visible.
- Retained `20261025T134807665938Z`: physical wrist selection chose native back
  equipment 873, then draw/release completed. Both final eyes show the held
  rifle, including its stock, receiver and optic.
- Retained `20261025T134844370944Z`: all 374 recorded post-stow frames at that
  edge are clear, and released final eyes show both arms without the back stock.
  Three segments completed; the next stopped because native position did not
  settle promptly after neutral input. This is not a traversal pass or a
  reproduced terrain hang. All physical inputs were released.
- Source-eye recordings are not final-compositor stereo video. Physical Quest,
  other back weapons, extended handling and the broader FIELD_FIXES scope remain
  open. Do not turn this scoped visual repair into whole-game acceptance.

The build passed 58 groups and installer checks; log:
`artifacts/release-back-publication-build.log`. The transport run
`20261025T134415368151Z` passed loading but timed out at the simulator input
connection on disembark. After confirming neutral controls and unchanged flight,
`20261025T134703812123Z` completed disembark without replaying the route.
That transport failure remains retained. Game/simulator were closed through
`stop-sim`; Steam remained running. Published `play/` was not changed.

Next: physical review through Play-Dev, localize the exact rock/corridor failure,
and continue only diagnosed remaining gameplay repairs under FIELD_FIXES. Do not
repeat the stock walk, ACC soak or ordinary iDroid route to accumulate passes.

## Active combined correction batch

Candidate `971dfff38c29`, source `c8a7a29`, built, checked and deployed the following batch:

- Paused modular-arm cache covers all 32 admitted owned parts, retires replaced
  models and invalidates frozen poses on resource changes.
- Forearm-only rendering has 20 exact owned outfit buffer profiles instead of
  one sna5 profile. Each profile supplies native partitions, LODs, attribute
  layout and elbow plane; female elbows remain at 0.432 m, male at 0.472 m.
  Bilateral partitions reserve both arms' retained vertices when closing cuffs.
  Index and vertex variants are joined as one resource transaction. No native
  geometry is distributed. Other outfits and visual acceptance remain open.
- Body/camera mounted admission uses the actual native action ID, independently
  of input focus. Generic NORMAL_ACTION transitions cannot select a mounted eye
  or skip the on-foot floor fit merely because they use native action controls.
- Mounted grip leases include action identity; the input consumer rejects aim
  left over from another weapon action. Mortar/MG admission remains 0x46/0x47;
  no guessed gatling action has been added.

User clarification: terrain worked before the first-person rig transition.
The exact small-rock/corridor failure remains unlocalized; the action-admission
correction is not yet established as its cause. Native movement still owns
actor collision, stairs and slopes; IK changes render channels and restores
animation inputs after publication. Do not replace that controller speculatively.

Controller design references reviewed: [Godot CharacterBody3D](https://docs.godotengine.org/en/stable/classes/class_characterbody3d.html),
[Jolt CharacterVirtual](https://jrouwe.github.io/JoltPhysicsDocs/5.3.0/class_character_virtual.html),
and [Unity XR Body Transformer](https://docs.unity3d.com/Packages/com.unity.xr.interaction.toolkit@3.1/manual/xr-body-transformer.html).
They distinguish collision-constrained movement from grounding/presentation.
Applying that separation here is an engineering decision, not evidence that
MGSV has a particular collision defect. Keep native locomotion authoritative.

Candidate `1933aa81fc8e` / `4538bc7` built and deployed, but its attempted
hip-stock safeguard did **not** remove the reported intrusion. Retained moving
run `20261025T131456983791Z` still shows it; adjacent weapon draw/release in
`20261025T131546151339Z` passed. Do not claim that candidate fixes this report.

Native slot isolation `20261025T132017913994Z` hides only PRIMARY_BACK during
four forward/backward segments: the intrusion disappears. Native visibility was
restored in cleanup. This diagnostic is not acceptance. The back assembly is
already attached to the fitted body; its stowed stock crosses the first-person
eye during crouched gait. The earlier hip-stock hypothesis is reverted.

The correction now in source uses native main-view group concealment for the
owned stowed custom back assemblies (1/4), preserving their shadows. Drawing or
manipulating the selected back weapon restores its groups. Cabin inspection,
scripted presentation, other actors and other weapon slots retain their existing
ownership. Typed player/service/interface/resource joins and the verified native
part resolver identify every assembly part; no arbitrary nearby mesh is hidden.
Candidate `77a2fe7c9dc2` / `bc0984d` built and deployed; all 58 groups and
installer checks passed. Back-rifle selection/draw/release in retained run
`20261025T133824547414Z` shows native equipment 873 and the held rifle in both
final eyes. Moving review **failed**: 5 fps upper-left crops in retained runs
`20261025T133744460062Z` and `20261025T133919295859Z` reveal stock flashes that
the initial 2 fps full-frame review missed. Do not claim this candidate fixes it.

The camera callback publishes a new native source before asking for the last
rig; movement retires that rig until its matching skin arrives. The correction
now preserves owned concealment across that gap and applies visibility again
immediately after the accepted rig publication. Building and reviewing this
timing correction together with moving stow and back-weapon draw/stow was the
next step; its completed result is recorded at the top of this document.
Transport run `20261025T133444697660Z` retained a blank right compositor frame
during loading; native loading continued and arrival resumed from flight without
replaying the menu route. This remains a recorded failure, not a transition pass.
Published `play/` remains unchanged.

The earlier combined route `20261025T125553142316Z` reported ten completed
cases: forearm fallback poses, left iDroid, Rival Help dismissal, free-roam
selection, loading and disembark. Selected arm/iDroid eyes were inspected.
That scratch run expired before retention, so it is a work observation rather
than retained acceptance evidence; do not repeat it just to replenish a count.

Retained traversal `20261025T125843318333Z` completed six segments before native
displacement exceeded the bot bound after release. This was excess movement,
not a terrain hang. Four forward/backward segments in the retained moving-stock
recording completed with valid full-body fitting. The exact terrain hang remains
unlocalized. The peripheral fixture `20261025T130109341945Z` dispatched no motion
because its outcome was already satisfied; it remains a failed fixture.

The moving/held-weapon review is now recorded above. Continue remaining
diagnosed work without ACC soak repeats.
Do not publish or advance the play pin from a build alone.

## Previously checked candidate

**Candidate `d4b526e24cf5` is built and deployed from source `32f2ab0`.
All 58 groups and installer checks passed. Use `Play-Dev.cmd` for the user's
physical test. No new simulator/game session was launched. Full-game and
physical-headset acceptance remain open.**
Work on main only. `build/dev/BUILD.json` identifies the checked candidate;
`play/` remains the last published release. [FIELD_FIXES.md](FIELD_FIXES.md)
separates implemented repairs from unresolved reports and acceptance gaps.

## Batch contents — 25 October

- The owned rigid bionic shell follows the same paused forearm palette as the
  articulated hand, fixing the reported apparent third arm.
- iDroid reopening preserves the last accepted hand/device camera publication
  until its new skin arrives. The compositor now recognizes that wait as an
  expected handoff: retain the accepted stereo image, reject new unjoined pixels,
  and resume on the fresh rig. Camera/reference/presentation identities must match.
  Native Help/Pause continues to use its existing spatial fallback.
- Forearm-only cropping previously retained the first sixteen native object
  buffers forever. Later replacement buffers could never register, leaving
  shoulder geometry uncropped. The bounded cache now recycles the least recently
  used completed entry and never evicts a mapped buffer. This is a source-level
  lifecycle correction; it does not expand the admitted outfit geometry.

Build/check/deploy completed with `tools/build.ps1 -SkipBootstrap -Deploy`.
The exact outcome is in `artifacts/release-batched-candidate-outcome.json`,
FREE_PLAY_ACCEPTANCE and the development manifest. The first contract run
exposed fixtures missing the required new skin publication; their sequencing
was corrected before the successful combined checks. No live loop was run.
Physical testing belongs to the user through `Play-Dev.cmd`; no pin or release
publication is part of this candidate deployment.

## Duplicate left forearm — 25 October

The user's screenshot is reproduced in both final eyes during the native
"Choose a Rival" iDroid Help state. The owned prosthetic contains an articulated
34-bone hand and a separate rigid shell (`84a051ef13b1e379`, one LFOREARM bone,
root parent -1). The refresh required both LFOREARM and LHAND, so it updated the
hand but rejected the shell. The sampled shell was about 20 cm behind the
body's forearm matrix, creating the apparent third arm.

The correction admits that exact owned shell/rig and joins it to the same
native body palette. It does not hide or delete the shell. The original model
ownership, matching root, arm group and native bone-length checks remain.
Regression coverage includes admission, rejection of foreign single-bone parts,
and rigid/idempotent pose transfer. All 58 groups and installer checks pass.
Current both-eye endpoints cover hand raise/return and head pitch in the exact
forced Help state and ordinary Pause. All 135 frames of the 45-second, 3 fps
left-eye motion capture were inspected chronologically. No stationary duplicate
shell remains in those samples. Sparse single-eye video and stereo endpoints
do not establish full-rate stereo or physical-headset acceptance.

Evidence: `artifacts/duplicate-left-arm-report/` contains the user image,
current both-eye captures and read-only native model/pose inventory. Retained
run `20261025T112301566248Z` failed when the first opening entered forced Help.
The reviewed native Close and stow then passed in `20261025T113207144511Z`.
Current run `20261025T114234180520Z` passed 13 cases before an optional legacy
Help fixture rejected its entry context; it dispatched no input for that case.
Keep the overall run failed. The exact forced-Help motion cases already passed.
Run `20261025T114651540109Z` passed eight sustained cases before a native
Daily Bonus notice consumed Back during cycle three; cleanup closed iDroid.
Run `20261025T115331588265Z` also passed eight cases before Daily Bonus
consumed Back in cycle six. Final run `20261025T115918951584Z` passed the
seventh cycle and first immediate reopen/stow, then caught an unjoined camera
publication at the second reopening. All three overall runs remain failed.
Visual record: `artifacts/release-rigid-shell-visual-review.json`.

## Reopen failure and source correction

Run `20261025T115918951584Z` reports `menu_idroid=true`, `rig_sequence=0`
and no device transform at the second immediate reopening. Stereo already
rejected that unjoined frame, but camera resolution overwrote the accepted
hand/device anchor. The original empty-rig correction also used a mismatch
status that rejected retained stereo. This batch keeps the anchor and explicitly
permits only the previously accepted stereo image during the expected wait.
The focused regression covers retained pixels, rejection of the old stowed skin,
fresh-skin recovery and the existing native Help/Pause fallback. These contracts
passed in the completed build; no new native gameplay pass is claimed.

## Sustained iDroid correction and result

The first extended run (`20261025T042919220986Z`, candidate `351d84672f0e`)
failed in cycle six: a 432.981 ms native frame interval let the anchored-menu
fallback publish new eyes with retained palms but no tracked handset transform.
The later failure images show recovery, not the transient itself. Keep that run
failed. The correction holds the accepted image transaction until a matching
fresh handheld skin arrives; ordinary Pause/Help panels keep their fallback.
A deterministic regression checks rejection and automatic recovery.

Corrected candidate `a6dc5fb91151` passes retained run `20261025T044511277442Z`:
27 of 27 cases, seven sustained left-iDroid cycles, Pause open/close and two
immediate open/stow round trips. Bounded observation totals 667.83 seconds.
Both final eyes reviewed for Pause, turned iDroid and final reopening. Valid body
samples retain leg scales 1, 1. This is ACC state/endpoint acceptance, not every
forced guide, continuous stereo, whole mission or physical-headset acceptance.

Current timing now exists: settled window medians are about 90 submissions/sec,
with 75.83 fresh stereo pairs/sec open/front, 76.12 turned and 62.42 stowed.
Frame repeats remain an explicit performance limit. These are logged window
statistics, not per-frame percentiles or physical display measurements.
Details: `artifacts/release-handheld-stall-outcome.json` and
`artifacts/release-handheld-stall-performance.json`.

## Frame-handoff comparison on the corrected candidate

The shared producer fence lets XR admit a completed copy without waiting for
another native Present. Ownership transitions remain atomic; EVENT fallback,
GPU completion checks and the three-slot bound remain. GPU regressions cover
future markers, no-more-Present delivery and concurrent pixel/lineage reuse.

Current partial settled-window medians are 88.49 fresh pairs/sec front, 88.68
turned and 87.30 stowed at about 90 submissions/sec, versus 75.83/76.12/62.42
on the a6dc baseline. Config, effective bindings, game executable, eye FOVs and
body mode match. The current online page/notice state differs from the earlier
session, so the stowed comparison is the stronger scene match. These window
statistics support reduced repeats in this ACC sample, not universal frame
pacing or physical display acceptance. The later completed windows retain the improvement (about 89 fresh pairs/sec);
the interrupted runs do not certify a clean integrated soak.
Details: `artifacts/release-rigid-shell-performance.json`.

Microsoft API contracts: [shared fence creation](https://learn.microsoft.com/en-us/windows/win32/api/d3d11_3/nf-d3d11_3-id3d11fence-createsharedhandle)
and [opening on the receiving device](https://learn.microsoft.com/en-us/windows/win32/api/d3d11_4/nf-d3d11_4-id3d11device5-opensharedfence).

## Earlier sustained gameplay review (preceding candidate)

- Reviewed DLL: `a6dc5fb91151ed40c58a4ea4a67543112bf62ebc14cd5f45ea29bfef708128f6`.
- Gameplay source: `f11d0d0878268a59e4c06d5c334078610a5f21ef`; body/cuff batch `5ba674f`.
- All 58 groups and installer checks passed. Both retained build slots verify.
- Published play remains `b627c7cacc9a` / October 19.1. No package, publication
  or pin change. Outcome documentation is newer than the checked gameplay build;
  do not rebuild solely for prose. Reconcile package source before publication.

## Delivered in this correction batch

Forearm-only cut rims fit the native elbow plane. Caps use separate normals and
one native fabric sample instead of stretching the shoulder atlas across them.
Dead native vertex slots and exclusive removed triangle slots preserve buffer
sizes, skin weights, distal geometry and overlapping LOD draws. The game creates
107 cap triangles for the admitted owned sna5 geometry.

Combined visual review rejected intermediate `250884f4c156`: full-body-off was
active, but upper sleeves remained visible. The owned model binds normal/tangent,
skinning and UV groups through repeated slots of its attribute buffer; the new
selector incorrectly rejected aliases. The final correction replaces/restores
**every** matching slot, preserving native offsets and 28/32/36-byte attribute
strides. The owned player draw now selects the crop. Full-body and shadow draws
retain original buffers. Existing fixed native thigh/shin lengths, pelvis fit,
sleeve clearance and tracked garment repairs remain intact.

## Prior body/arm review (body code unchanged)

- Forearm-only: retained `20261025T040914930453Z`, all nine cases passed.
- Full body: retained `20261025T040959528958Z`, all nine cases passed.
- Each group covers both-arm reach/return, left iDroid front/turned/stow,
  immediate reopening and restow. Body mode is asserted in the cases.
- Both final eyes reviewed: upper sleeves are absent with full body off; cuffs
  are flat and closed; left bionic forearm/hand and the handheld iDroid remain.
  Full-body geometry returns with the setting on. Both leg scales remain1.
- These are scoped state and endpoint-visual results. They do not establish
  continuous-motion, every-outfit, whole-mission or physical-headset acceptance.
- Earlier failed/interrupted runs remain recorded. Startup autosave/offline
  notices and a loading-transition capture were setup interruptions, not newly
  repaired gameplay defects. The game was offline during the final session.

## Remaining release limits

1. Physical Quest Link: scale/reach, wrist isolation, headset movement, sight and
   handset comfort/readability still need actual feedback on this candidate.
2. Full-body extreme cross-head cloth still crowds part of the view. Other
   outfits remain outside exact forearm geometry admission. Do not call all
   body/arm reports closed.
3. Terrain: descending Afghanistan traversal did not reproduce the reported
   small-rock stop. Exact rock/corridor cases remain undiagnosed. No collision
   change was justified by a route deadline or combat interruption.
4. Mounted: field anti-air gun remained intact, but native entry was not reached.
   Combat and a short-movement bound stopped approach. No live action45/contact
   was observed; the adapter still admits mortar46 and machine-gun47. A new
   attempt needs a changed fixture/prerequisite, not another identical route.
5. Broader forced lessons, other weapons, mission completion and sustained
   performance remain unaccepted; current repeats are measured above. The five conservative catalog gates remain;
   no release-gate waiver or universal playability claim.

## Extreme-reach follow-up — retained evidence only

The two final runs retain requested controller grips and rendered palms. Neutral
return error is below1mm; extreme cross-head error is44–59cm. This is not, by
itself, a new tracking or mesh-penetration defect: the captured native regression
fixture has28.4cm/25.5cm arm segments and asks for a wrist106cm from its shoulder.
Its reach-only lower bound is52.1cm of clamping. An independent200,000-direction
comparison of the existing head-clearance fallback improved target distance by
only0.9–1.2mm, depending on stereo padding. No solver rewrite was justified.

That older captured fixture establishes reach infeasibility, not the current
cloth's exact eye distance. Current endpoint records lack a joined full bone
palette, so mesh penetration is unproven. Keep the extreme-view comfort limit
explicit; require a reachable-pose reproduction or physical feedback before
another clearance change. The reach solver remains unchanged in the current candidate. Analysis is
retained in `artifacts/release-reach-position-audit.json` and
`artifacts/release-reach-feasibility-audit.json`.

## Cleanup and launch readiness

Full_body is1. The owned game/simulator and bounded bots are closed; no test
menu remains. Steam30812 is retained. Both Play
commands explicitly use Meta Link, the saved HeadsetRuntime is Meta, and the
shared headset launcher's Meta CheckOnly succeeds.

Windows' global 64-bit OpenXR registration currently names Virtual Desktop.
Restoring Meta there was denied by registry permissions. This is distinct from
the verified explicit Meta selection in both MGS5VR Play commands; do not claim
that the global registration was restored or switch either launcher away from Meta.

Review details: `artifacts/release-completion-progress.json`; retained evidence:
[FREE_PLAY_ACCEPTANCE.json](FREE_PLAY_ACCEPTANCE.json). Continue from
[RELEASE_PLAN.md](RELEASE_PLAN.md), with the current physical-feedback request
pending. Source and published pin are preserved.
