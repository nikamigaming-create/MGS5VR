# Runtime and game integration

## Where a frame comes from

| Responsibility | Entry points and ownership |
| --- | --- |
| Session and tracking | `src/xr_runtime.cpp` owns the OpenXR session and its reference spaces. `src/xr_body_tracking.cpp` owns the session’s FB body tracker, requests META high fidelity and reads the chest, neck, shoulder and elbow positions at predicted display time. |
| Input | `src/controls.cpp` loads the effective mapping and indexes competing chords. Frame updates resolve the current context. `src/input_bridge.cpp` publishes the resulting game input. |
| Snake’s body | `src/arm_ik.cpp` fits native-length chains. `src/controller_rig.cpp` reads the native palette, applies the solves and restores the game’s animation after skinning. `src/player_visibility.cpp` owns draw visibility. |
| Stereo | `src/render_camera.cpp` supplies the game’s eye views. `src/mailbox.cpp` transfers a complete pair, `src/eye_resampler.cpp` handles size conversion and `src/xr_runtime.cpp` submits the layers. |
| Optics and UI | `src/retail_model.cpp` decodes owned FMDL and DDS files. `src/optic_renderer.cpp` builds GPU resources and draws the optic. `src/ui_renderer.cpp` draws native UI surfaces. |
| Installation and launch | `tools/workspace.py` checks and deploys development and published slots. `tools/launcher.cpp` and the launcher PowerShell commands handle player launch and settings. `tools/nightly.py` verifies the public nightly payload. |
| Gameplay checks | `tools/gameplay_bot/live.py` connects to the game and operator. `input_evidence.py` interprets observed native inputs. `semantic_action.py` drives and verifies a single binding. `motion.py` validates and applies controller poses. |

The core includes independent transforms for a native hand's palm frame and for
placing native UI clip coordinates on a world-space panel. The palm frame uses
the wrist and index/little knuckles, with a provisional center 55% of the way
from wrist to knuckle midpoint. It follows the [OpenXR grip-axis convention](https://registry.khronos.org/OpenXR/specs/1.0-khr/html/xrspec.html#semantic-paths-standard-pose-identifiers).
It does not calibrate from the camera or an activation pose. Panel math retains
the native UI's homogeneous layout coordinates while giving each eye its own
view and projection. Tests cover rigid-transform invariance, palm placement,
panel extent/depth, and eye disparity. These primitives alone do not establish
an accepted hand fit or a working in-game wrist HUD.

The arm solver can explicitly transport wrist roll into the forearm while
preserving its solved long axis. Existing callers retain the earlier swing-only
behavior unless they opt in. The independent equipment modifier maps native
equipment directions and shoulder actions, suppressing movement and held button
leakage until release. Contract tests cover both primitives; their runtime
integration and the visual rig still require simulator acceptance.

The installed executable baseline is SHA256 `085c2f82d1c963c40b3d2d55786661dfee2b18cbbf388a710c00fa76c5e9bb45`, file version 1.0.15.4, Steam build 24176213. Engine offsets from 1.0.15.3 must not be applied to it. `profiles/tpp-1.0.15.4.json` deliberately records unverified hooks as null.

## Default theatre pixel path

```text
Game D3D11 Present, before real Present
  -> immediate-context CopyResource / MSAA resolve
  -> shared keyed-mutex texture (key 0 -> 1), epoch + sequence
  -> separate compositor thread and D3D11 device on the XR adapter
  -> consumer-owned cache (key 1 -> 0)
  -> acquired/waited OpenXR sRGB swapchain image
  -> released swapchain image
  -> world-anchored composition quad in LOCAL space
  -> xrEndFrame
```

The producer never waits for the compositor. If the mailbox is occupied, it drops the new capture. The consumer retains valid pixels when the producer stops; XR event polling, tracking and frame submission run independently. Game immediate-context pipeline bindings are untouched. Resize/reset creates a new texture epoch; no backbuffer reference is retained across Present. Both devices must have the same adapter LUID. RGBA8/BGRA8 desktop output and a matching sRGB runtime format are required; HDR/color conversion and cross-GPU capture are unsupported.

The hidden probe locates the factory used for the native game swapchain.
Only the game receives a capture interface from CreateSwapChain. Present
and ResizeBuffers forward to the underlying DXGI object without changing
its method table or entry points. Other graphics clients retain their own
interfaces. Resizing blocks capture while releasing the capture mutex before
entering DXGI, so nested window callbacks can finish.

The default mode is a mono video surface in a stereo environment. Rendered cinematics and videos appear on that surface. The opt-in native scene mode uses the separate path below. Native iDroid/pause can switch to the screen and return to the same player camera; complete cinematic/loading classification remains unfinished.

## Experimental native stereo pixel path

```text
One native camera publication + one OpenXR tracking snapshot
  -> native scene-draw hook, inside the native render job
  -> eye 0: native world/view + centered enclosing projection, native scene draw, GPU copy
  -> eye 1: same transaction, second native camera/draw/copy
  -> restore native matrices; keep one desktop present registration
  -> observe exact FinishCommandList identities for each eye copy
  -> observe native ExecuteCommandList for both copies
  -> atomic shared texture array + immutable source eye poses/render FOVs/requested FOVs
  -> XR consumer cache -> prepare both eye swapchains -> publish both
  -> crop each eye to its requested optics -> projection layer
```

Both draws use the same source, tracking and activation identifiers. Different native frames cannot be paired. The scene replay does not advance the game update, and checks that camera publication has not advanced during the pair. No alternate-eye scheduling, mono duplication, generated image or depth reconstruction is used. During active stereo, a present without a new complete pair retains the preceding stereo mailbox instead of replacing it with mono. The XR gate rejects missing, mismatched or stale pairs.

The centered render FOV encloses each runtime view. The source metadata retains
both this render FOV and the requested runtime FOV. Submission selects the latter's
pixel region through `XrSwapchainSubImage.imageRect`; the submitted FOV describes
that integer-rounded region exactly. The wider centered FOV is not submitted over
the full image. Tests compare source pixel rays against projection rays across
both crops. This removed the sampled sky rectangle in SIM; physical stereo,
native source/culling projection and shared temporal resources remain unaccepted.

Start a draw only with a current camera and samples at most 150 ms old.
Carry the same sample time, source, tracking sequence, activation and original
eye poses through command execution, both mailbox copies and XR submission.
Both swapchains must be ready before releasing either new image.

Ordinary delivery also expires at 150 ms. GZ player views and the TPP playable
cabin can deliver a completed draw up to 500 ms from its original sample when
the camera, player, tracking space, focused session and native menu generation
still match. The source needs an exact skin join. Recheck ownership after
nonblocking swapchain acquisition. Reject repeated or regressing tagged
draws. Delayed delivery cannot provide fresh aim, tracking or lighting input.

An already accepted pair can remain visible during a stall. Retain its actual
poses and FOVs. A graphics reset, changed reference space or retired camera
invalidates ordinary reuse. Short, separately checked handoffs cover a native
shot change, physical Continue and GZ weapon transitions. The presentation
log separates delayed pairs, pending menu frames, empty frames and image age.
The performance log counts new projected sources, including delayed pairs.

## Native listener publication

The version-gated camera publisher selects its listener at publisher+0x60. Its
camera getters feed primary setter 0x1d6a490 (return 0x438132) and virtual setter
0x1d6a550 (return 0x43814e). The primary setter calls the native audio API, then
copies the accepted pose to listener+0x20/+0x30; the virtual setter copies to
+0x40/+0x50. The adapter passes an aligned copy of the same center-head pose used
by the source camera. It leaves raw camera storage and observer getters unchanged.

Only the exact primary caller, source camera pointer and unchanged source pose
qualify. Explicit alternate primary transforms stay native. The virtual call must
follow a successful primary update on the same listener and camera publication.
Both require active, fresh, matching stereo tracking. Theatre, pending activation,
tracking suspension and unmatched callers retain the original setter arguments.
Diagnostic evidence records the exact submitted and native-consumed poses, not
just invocation counts. Headset output, HRTF, occlusion and perceived localization
remain separate physical acceptance gates.

This prototype produced complete pairs and full-eye native gameplay in Meta XR Simulator. It still needs broader visual acceptance. Native temporal resources are shared: previous camera matrices are provisionally set to the current eye, but per-eye temporal effects, wider-FOV culling and scopes are unverified. The default-off [controller rig](CONTROLLER_RIG.md) modifies native skin publication, pins the eye source to that tracking packet, and supplies the ordinary firearm solver with an authored barrel-axis target. The optional weapon/status wrist HUD shares that source. Complete menu, weapon and physical acceptance remain outstanding.

## Camera diagnostics

The player-camera publication also supplies the player's world transform and animated
head-bone transform. The opt-in head camera validates these rigid transforms and joins
the derived head position to the exact native camera object and source pose before
applying the HMD delta. It replaces the third-person boom position without holding ADS.
Tracked poses older than 150 ms suspend new camera writes while preserving
the origin and activation. Fresh tracking resumes the camera. Camera identity
or matrix mismatches still cancel.

Player visibility follows the camera's player pointer to its appearance component and
bounded model collection, checking the ownership backlink and expected runtime types.
The separate head model is hidden only when it contains the head group and no body or
arm group. Verified normal-only group functions remove the body and head from the
main draw list while preserving their native shadow list and global visibility mask.
The normal-only function is independently identified by the engine's SHADOW_ONLY
draw-mode caller; no shadow geometry is synthesized. Arm groups remain visible.
Restoration checks the same ownership and expected named-group flags, so an appearance
replacement or native visibility change is not overwritten. It never enables a
native-disabled shadow. Anatomical palm frames,
head-relative shoulder anchors and restored animation inputs now reduce the
observed sleeve intrusion. Garment polish and full rig acceptance remain open.

The experimental UI adapter carries the source eye, view and solved forearm panel
through native UI job enqueue and worker execution. It requires an exact camera
identity and fresh active generation. Scene-camera UI uses the captured view even
if the shared native camera has since been restored. Under `wrist_hud_experiment`,
verified artificial layout-camera orders 146-148 draw actual weapon/status pixels
through a projection onto the left forearm. The native context-action icon layer
uses a separate area beside it. Both retain the captured rig/eye transaction and
front-facing tracking guards; other flat gameplay UI is suppressed and never
falls back to a head-locked panel.
The back of the panel is culled. No duplicate HUD texture, fabricated values or
new overlay pose is substituted. Full menus use the large-screen mode; pointer
interaction and spatial damage/subtitle/context feedback are still incomplete.

The optional private camera evidence directory enables bounded owner snapshots and getter-consumer records. The caller and instruction signatures are checked against the exact executable baseline; diagnostic getters return the native pointer unchanged. Observations distinguish camera publication from downstream reads, but are sampled summaries without a shared render-frame identifier. They must not be used as the source transaction for a tracked rig or HUD.

Native first-person aiming changes which pose one conditional getter returns. This is not sufficient to classify first-person gameplay, since title cameras can select the same storage. Affine pose conversion, inverse view, viewport publication and perspective builders are integrated under exact executable signatures. The current rig and weapon HUD join that source transaction; unsupported gameplay states remain unverified.

## Contracts prepared for the engine adapter

- Poses are right handed, in meters, quaternion xyzw, +X right, +Y up, -Z forward. `compose(A_from_B, B_from_C)` yields `A_from_C`.
- Wrist pointer rays are transformed into the display plane, reject back-face/parallel/out-of-range/invalid hits, and map into actual texture pixels. Entry/exit hysteresis and dwell/cooldown guard visibility. These rules are unit tested and are not connected to the game's HUD.
- Source pose history joins on `(epoch, sequence)`. Missing, reset, overwritten, and duplicated histories cannot be substituted with the newest pose.
- Weapons derive a root from a calibrated authored primary-grip socket; the muzzle shares that root. Uncalibrated sockets and missing tracking return no solution. Retail skeletons, animation transitions, scopes, ballistics, and secondary grips still need investigation.
- A cinematic skip is a fresh, focused input edge for a stable cinematic generation with engine skip readiness. It must call the native semantic completion path, preserving mission cleanup and state. The implementation never guesses a skip RVA or simulates a desktop keypress.

## Work needed for full VR

1. Complete visual and timing acceptance of same-transaction native eye draws. Verify world scale, culling, temporal resources, scoped views, and fast six-axis motion.
2. Recover authoritative cinematic/video state and native skip completion. Test each cinematic class, including scripted mission gates and unskippable sequences, for progression integrity.
3. Extend the existing weapon/status forearm interface to interactive iDroid, spatial contextual feedback and cursor interaction. Preserve world/background rendering during wrist use.
4. Bind controller aim to weapon presentation **and** gameplay muzzle/ballistics. Calibrate authored sockets and compatible hand/arm animations for every weapon family. Cover recoil, reload, ADS, scopes, throwing, melee/CQC, vehicle/mounted weapons and tracking loss.
5. Exercise the complete acceptance matrix in the simulator and then in a physical headset. A correct screenshot or advancing frame count does not establish motion stability or interaction correctness.

## Sources inspected

- [IHHook](https://github.com/TinManTex/IHHook), MIT, revision `71801f1cb861a1e1ebad051be222e34a5355b4fc`: documents the DirectInput proxy approach and targets executable 1.0.15.3. Used as research context; its engine addresses and Lua hooks were not incorporated.
- [Khronos D3D11 example](https://github.com/KhronosGroup/OpenXR-SDK-Source/blob/main/src/tests/hello_xr/graphicsplugin_d3d11.cpp) and [session example](https://github.com/KhronosGroup/OpenXR-SDK-Source/blob/main/src/tests/hello_xr/openxr_program.cpp): reference for graphics requirements, session lifecycle, actions and swapchains.
- Exact executable inspected locally using Ghidrust. Private evidence lives outside the repository and distribution. No game binary or extracted assets are included.
