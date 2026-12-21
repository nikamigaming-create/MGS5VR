# MGS5VR 1.0 readiness

**Hold 1.0.** Both The Phantom Pain and Ground Zeroes single-player are required
on wired Quest Link with Meta OpenXR. Freeze additions while we finish
the campaign path and fix interruptions to normal play. Preserve existing
optional interactions and personal bindings. Binocular material
effects and the iDroid cone remain experimental. Multiplayer, FOB and MGO stay
outside scope. No new gear families, film work or general rig rewrite is needed
to make this decision.

The [December 19 gameplay review](FIELD_FIXES.md) reached all four TPP
Development grids and the GZ night overlook in the simulator. The follow-up
on `902653ffafb8` showed ordinary stow, reopening and GZ weapon transitions.
It also reproduced long image stalls in both games and empty frames during
Continue. The GZ replay on `9d7e8dea0191` delivered new stereo throughout
the measured windows, with a median of 24.38 new pairs/s. Two map closes
briefly lost stereo and TPP failed during startup. Both games then started
on `3aaebe5f1b5b`. The guide, arm shell and GZ stow findings are in the
[session ledger](FREE_PLAY_ACCEPTANCE.json). On `090e169210cb` the completed
FOB notice refreshed both arm parts. The latest GZ return from the map is
covered in the [headset handoff](CURRENT.md#wired-headset-handoff). Physical
fit, forced lessons, sustained performance and campaign coverage remain open.

## What ships today in development

| Area | Existing capability | What still needs attention |
| --- | --- | --- |
| Getting in and out | Launcher, owned asset import, editable controls, stereo, Continue and prologue bookmark | A normal save, quit, resume and next-scene handoff on the same candidate. Check idle blackout and tracking recovery separately from title loading. |
| Ground Zeroes | Independent camera, arms, weapon aim, left-hand map, wrist ammo, binocular acquisition, marking, clearing and radio intel | Check all seven operations on both difficulties, including rescue, guards, vehicles, optics, mission-specific equipment and return to mission select. Use the [GZ checklist](RELEASE_PLAN.md#ground-zeroes). |
| Body and movement | First-person camera, arms-only and full-body modes, tracked hands, calibration, posture, cover and recenter | Jacket obstructs the sidearm in some poses. Check physical reach, tracking loss, crawl and shadows. Reproduce the specific rock, corridor, ladder and unwanted turn reports before changing locomotion. |
| Combat and recon | Physical firearms, support grip, scopes, binoculars, marking, body draws, pouches, hand throws and field pickup | Test the picked-up rifle through fire and reload, solid-wall marking, throw landing and guard response, Rocket Arm launch through impact. A slot change proves only selection. |
| UI and progression | Left bionic hand iDroid, wrist HUD, spatial Pause, native menus, tutorial events, sortie and free roam | Readability during motion, stow and immediate reuse, forced lessons, Development navigation and return to control. Recheck supply cues and intermittent weapon selection in context. |
| World and cabin | Context actions, vehicles, horse, buddies, mounted gun and mortar paths, cabin props and workbench | Confirm mortar entry before HUD-off aim and impact. Verify vehicle, Fulton and climb headings. Keep new mount types and glove extensions out of the critical path unless required for progression. |
| Rendering | Per-eye stereo, optics, transitions and head audio | Repeated frames were measured on earlier builds. Check fresh pairs and stalls at runtime resolution in flight and field. Investigate yellow edges, moving shadows and cutscene reports in their actual scenes. |

## How to read the numbers

The December 19 [catalog](../tests/vr_regression_catalog.json) snapshot counts
37 gameplay, six runtime and five tooling families. Its gates are **5 blocked,
36 pending, 2 experimental and 5 tooling-only**. Families vary in size and
include many existing interactions. No current-candidate continuous or physical
passes are recorded. The [TPP ledger](MISSION_ACCEPTANCE.json) has **0 of 51**
complete passes, two partial debug playthroughs and 49 unproven entries. These
figures measure recorded coverage. They cannot estimate the percentage playable.

The [release plan](RELEASE_PLAN.md) gives the next play sequence and exit
criteria. [Field fixes](FIELD_FIXES.md) and the [free-play ledger](FREE_PLAY_ACCEPTANCE.json)
keep the original build scopes. See [controls](CONTROLS.md) for bindings and
[gameplay systems](GAMEPLAY_FEATURES.md) for native interactions.
Use local `build/dev/BUILD.json` and `play/BUILD.json` for exact slot identities.

## Historical snapshot — 24 October 2026

Body/arm candidate `1a64bb965bc6` is checked and ready through `Play-Dev.cmd`.
It adds sleeve-aware head clearance and native-index cuff closure. All 58 groups
and installer checks pass; one combined simulator session covers both body modes,
arm reach/return and adjacent iDroid. Native notice interruptions remain recorded.
Cuff rim/texture, extreme reach, other outfits and physical review remain open.

[CURRENT.md](CURRENT.md) has exact identity, results and next action;
[FIELD_FIXES.md](FIELD_FIXES.md) separates implemented repairs from remaining work;
[RELEASE_PLAN.md](RELEASE_PLAN.md) is the single durable plan.
Published play is unchanged. Test sessions are closed; Meta Quest Link restored.
Historical measurements remain in [STATUS_HISTORY.md](STATUS_HISTORY.md).
