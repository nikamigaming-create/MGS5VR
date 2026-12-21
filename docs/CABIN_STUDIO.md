# Physical cabin workbench and camera

With `[opening] interactive_cabin=1` and the local cassette assets installed,
tap the iDroid binding (Menu by default) at the native title to reach the
workbench. Tap it again to return to the panel. In the ACC this binding still
opens iDroid. A short pulse and amber corners identify a nearby loose prop.

The workbench releases both hands and stops drawing as the sortie screen
closes for deployment. This keeps the cassette labels and camera display
out of the native fade. Continue responding to any native prompt as usual.

Either hand can retrieve a loose cassette, camera, marker, note or print from
across the cabin. Point at it with an empty hand, squeeze Grip until you feel
the lock pulse, then quickly pull the hand back and keep Grip down through the
catch. Release Grip during the pull to drop the prop. Items in the cassette
carrier, film slot or pinned to the board are picked up by direct contact.
Bring a caught cassette to the carrier and release it while aligned to seat
it. The native menu handles the resulting action.

For a native cabin rat, offer a low, upward-facing palm and wait for it to
settle onto your hand. A fresh squeeze at close palm contact also completes
the pickup. Lift with the palm up and lower to the floor to let the rat go.

The six title tapes rest on the brown helicopter seat. Grip either face of a
labelled tape, carry it to the player beside iDroid and slide it straight
into the open carrier. The amber rails guide the last few centimetres.
Release Grip when they turn green and the hand pulses. Keep the rack in
focus through closing. Switching to the native panel cancels a pending selection.

**Continue** and **Options** select the matching native choice once the lid
closes. For **Download MGSV: GZ Save Data**, **Online**, **Delete Save Data**
or **Quit**, press PLAY with an empty index finger or bring the hand to PLAY
and squeeze Trigger. This opens the matching native row. Release the controls,
then decide on the game's own panel. The deck never confirms those four actions.
If focus is lost or the row is unavailable, eject and try again or use Menu.

Touch EJECT with the index finger of an open, empty hand, then grip the
presented tape. A nearby Trigger press also works when fingertip tracking is
unavailable. A tape released away from the carrier can fall onto the seat,
case or floor. The mod handles this motion and drives the player's cover.

The instant camera rests on the case in the cabin and is available at the hip
in the field. With an admitted on-foot body, the resting camera and its pickup
target follow the native right hip in that body's render publication. On the
leather jacket the camera appears on pickup to leave the pistol in view.
Arms-only mode uses the right side of the fitted belt when available.
Return the camera upright and release gently near its spot on the case.
The feet settle beside the cassette player even when you aim a handle
at the centre of the spot. Keep the printed photo clear of the door.
Grab either side handle with Grip. The index finger rests over that side's
shutter. Trigger takes a photograph using a
separate native scene view from the camera's actual lens. The rear finder shows
that view. It is not a desktop screenshot. Camera input is consumed while held
so the shutter does not also fire Snake's weapon. The camera is mod-authored:
no suitable native instant-camera model has been confirmed in the item catalog.

The square finder sits beside the status display. Move your free index finger
in from a couple of centimetres above a raised button, or point at it and
press Trigger. Lift clear between presses. The display names the targeted
button. Dim buttons are unavailable.

The arrows browse the shared gallery. The printer makes another paper copy.
The camera icon returns to Live. Pause bars request Freeze and change to a
play triangle for Resume. To delete a saved photo, use two separate Trigger
presses, first on the trash can and then on the check mark. X cancels.
Touch alone cannot delete a photo.
Deleting a saved photo never removes, changes or annotates an existing print.
Prints have their own object IDs, locations, captions and marker drawings.

Freeze stops the native game world under a separate mod-owned pause while
head, hand, lens and native tracked-skin rendering keep moving. It does not open
the stock Pause screen. Press Resume on the same button to release it. Stowing
the camera, losing XR focus/tracking or changing scene also releases only the
camera's pause. Freeze is available in accepted gameplay/ACC, with the game
closed to native menus; the launch/title cabin's authored backdrop stays live.
Taking a photo normally leaves the field live. Capture uses the native lens
scene; mod-added props and tracked hands are not baked into the photo.

Photographs become grabbable prints in the cabin. Wait for the print to feed
out of the front slot and take it by the exposed edge with Grip. Stowing it keeps it in the cabin collection
for the next visit. The same gallery is shared by the launch cabin, native ACC,
Mother Base and ordinary field scenes, without a mission-number whitelist.
Mounted vehicles, cutscenes, native menus and equipped binoculars own their
existing controls; stow/close those before picking up the camera.

Grip peels a sticky note from the stack. Aim an empty hand at a held note or
print and press Trigger to open the spatial keyboard. Tap individual keys
with the free index finger or point and press Trigger. The display above
the keys shows the end of the caption. Done, Back and Clear affect only
that paper. Press Trigger on Trash, then press Trigger again on DELETE to
discard the paper or choose KEEP to cancel. Confirmed disposal removes that
note or print permanently. Notes have no digital library or recycle bin.
Hold Trigger and touch the marker tip to the paper. A short pulse signals
the start of a stroke. Move the sheet to the photo wall with its front facing
into the cabin. Green corners preview its final position. Release Grip to pin
it there. Grip pulls it off again.

Captions use the Apache-2.0 Permanent Marker font from
[Google Fonts](https://github.com/google/fonts/tree/main/apache/permanentmarker).
Its font, license and metadata are bundled in `assets/fonts/permanent-marker/`.
Text supports the current keyboard's ASCII characters, up to 96 per paper.
The studio keeps at most 32 papers, 512 saved photographs and bounded freehand
strokes. A full paper collection does not prevent saving another photograph.
Paper state
and PNGs live in `%LOCALAPPDATA%/MGS5VR/CabinStudio`; they do not modify MGSV saves.
Writes and PNG encoding run off the render thread. Reloaded papers retain their
photo identity, caption, drawing and board placement.

Props and hands use the same native render publication. Physical props join
verified native scene depth from the exact eye camera and projection; the
native pixel scene's inverse view is checked before accepting that depth.
Held tapes, camera, marker and papers follow the solved native palms, including
the arm's reach and surface limits. The camera has an authored side-palm socket;
paper is held at its edge with a matching native-chain thumb/index pinch. Native firearm wrist aiming cannot override a held
studio prop. Native left-hand iDroid contact remains its existing cinematic fit.
World enemy labels are masked by the physical binocular housing. Binocular
reticles and native acquired marks remain inside their actual optical view.

The retained actual-game workbench loop on DLL `7cf6b1b01747` passed pickup,
drop/recovery, insertion/ejection, camera shutter/PNG, keyboard caption,
freehand stroke and paper attachment/detachment: all 16 phases in retained run
`20261012T191009165360Z`. Both camera and attached-board eyes were reviewed.
The mismatched hand/prop poses were reproduced: the test reached over 1.7 m
while the arm correctly limited its reach. The bot now approaches the furniture,
reads the updated cabin anchor and preserves measured controller grip/aim pairs.
Separately, the shared box-face triangulation omitted half of a quad; that was
corrected, removing the broken pad, film-slot and paper-back geometry.

DLL `369a855abe1c` retains those fixes and enlarges short handwritten captions.
After a fresh game launch, run `20261012T193243872218Z` restored the exact pinned
note, drawing and Polaroid identity; both eyes show their board placement and
readable TAPE caption. The earlier cold-start attempt checked before the cabin
rig was ready; the case now waits for that same native cabin owner.

Retained field run `20261012T193635692919Z` on that DLL passed native Continue,
2x/4x physical binocular zoom, acquisition, clear, no automatic re-mark on
look-away/return, explicit moving-target re-mark and a native-scene camera photo
with no native weapon trigger. Both-eye clear/return/mark/zoom and camera images
were reviewed. The left hand remains at the supported side cup for binocular
captures and rests below the camera afterward. These scoped views do not certify
every wrist angle, all foreground occlusion, native player-lid animation or
physical headset ergonomics. Failed investigations are not accepted outcomes.
Run `20261012T193959514809Z` additionally passed left-hand iDroid opening,
translation/turn, ordinary stow and immediate reopening. All four both-eye pairs
were reviewed for retained native palm contact and connected forearms; forced
tutorial stow and every wrist angle remain separate obligations.

Use `tools/workspace.py bot --command bench --seconds 120` for the reversible
cabin loop and the isolated mission 10195 `studio-field` case for field optics
and camera checks. `studio-board` checks reload without altering saved papers;
`studio-hands` reviews native left-hand iDroid contact and ordinary stow/reopen.
Retain reviewed runs before recording them as evidence.
`studio-manager --suite <policy.json>` runs bounded gallery, independent-print
reload, owned Freeze or ACC binocular-routing cases in a declared native scene.
The current retained gallery/Freeze runs and scoped limits are in
[the acceptance ledger](FREE_PLAY_ACCEPTANCE.json).
Preview stays 1280 x 720; actual eye targets and FOVs come from OpenXR. Simulator
results do not certify physical headset ergonomics or whole-game readiness.
`Play-Dev.cmd` tests the candidate; `Play.cmd` keeps the published build.

The October 12 anatomical-eye review found the field camera mostly hidden
behind Snake's belt at its first native hip placement. Its center is now at
least 35 cm to the right of the pelvis and 4 cm forward of the right hip,
retaining the native hip height. The captured standing shoulder/arm chain
has about 3 cm of reach remaining at that pickup socket. This calibration
still requires both-eye visibility and same-socket pickup on the candidate;
other bodies, outfits and physical-headset reach remain separate checks.
