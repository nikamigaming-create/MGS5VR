"""Dispatch one effective VR binding and verify its native hold and release."""
import math
import time

from .core import (ActionPrerequisiteChanged, BotFault, REVIEWED_MENU_BUTTONS, matches,
                   reviewed_action_contract)
from .input_evidence import (
    authoritative_controls, channel, fresh_control_observation,
    held_input_evidence, require_presentation_transition, reviewed_action_packet,
    scripted_horse_fire_owner, static_grip_capture_allowed, vehicle_weapon_test_drawn,
    vehicle_weapon_test_owner, vehicle_weapon_test_ready, vehicle_wheel_test_owner,
)


def execute_action(live, step):
    name = step["name"]
    action = next((a for a in live.bindings["actions"] if a["name"] == name), None)
    if not action or not action["bindings"]:
        raise BotFault("Action unavailable/disabled: " + name)
    # Captures and loading transitions can briefly interrupt the XR
    # publication. Reacquire it before input instead of terminating the
    # whole queue on one stale sample. All eligibility guards below use
    # this fresh state; the 250 ms freshness limit is unchanged.
    state, control_sample = fresh_control_observation(live.observe, native=bool(step.get("native_before")))
    if step.get("state_before") and not matches(state, step["state_before"]):
        raise ActionPrerequisiteChanged("Observed action prerequisite changed")
    if name == "system.toggle_vr":
        require_presentation_transition(state, step.get("target_presentation"))
    # Scene labels do not distinguish equipment, Commands, optics, vehicles,
    # and native button routing. Use the fresh context published by the
    # compiled resolver, and fail closed when it is missing.
    context = control_sample["context"]
    admission_sample_ms = state.get("now_ms", control_sample["sample_ms"])
    if step.get("native_before"):
        if not matches(state["native"], step["native_before"]):
            raise ActionPrerequisiteChanged("Native action prerequisite changed")
    if context not in action["contexts"]:
        raise BotFault(f"{name} is not available in observed {context}")
    binding = action["bindings"][0]
    ready_binding = None
    vehicle_fire = name == 'vehicle.fire'
    horse_fire = step.get('scripted_horse_burst') is True
    if horse_fire and (name != 'gameplay.fire_or_cqc' or step.get('include_ready') is not True
                       or not scripted_horse_fire_owner(state, step.get('native_before'))):
        raise BotFault('Long scripted fire requires the exact native horse chase and physical ready binding')
    vehicle_owner = None
    wheel_pair = step.get('include_left_wheel') is True
    wheel_owner = wheel_root = None
    if vehicle_fire and step.get('include_ready') is not True:
        raise BotFault('Vehicle fire requires include_ready; a lone trigger owns the accelerator')
    if step.get("include_ready") is True:
        scope_zoom = name == 'gameplay.zoom'
        ready_name = 'vehicle.ready_weapon' if vehicle_fire else 'gameplay.ready_weapon'
        expected_context = 'vehicle' if vehicle_fire else 'gameplay'
        ready = next((a for a in live.bindings["actions"] if a["name"] == ready_name), None)
        if (name not in ("gameplay.fire_or_cqc", "gameplay.zoom", "vehicle.fire") or context != expected_context
                or not ready or not ready.get("modifier") or context not in ready["contexts"]
                or not ready.get("bindings") or step.get("include_support")
                or state.get("scene") != "gameplay" or state.get("camera_active") is not True
                or state.get("menu") is not False or state.get("idroid") is not False
                or state.get("gamepad") is not False or control_sample.get("rig_input") is not True):
            raise BotFault("Ready/fire inspection requires the current matching VR weapon owner")
        if vehicle_fire:
            vehicle_owner = vehicle_weapon_test_owner(state, step.get('native_before'))
            if vehicle_owner is None:
                raise BotFault('Vehicle fire requires the exact stationary native driver and released pedals')
        ready_binding = ready["bindings"][0]
        if (binding["gesture"] != ('press' if scope_zoom else 'level') or ready_binding["gesture"] != "level"
                or not ready_binding["inputs"]
                or not set(ready_binding["inputs"]).issubset({"left_grip", "right_grip"})
                or set(binding["inputs"]) & set(ready_binding["inputs"])
                or binding["inputs"] != (['right_stick_up'] if scope_zoom else ['right_trigger'])):
            raise BotFault("Ready/action inspection requires the effective grip-ready and physical action bindings")
        binding = {**binding, "inputs": list(dict.fromkeys(ready_binding["inputs"] + binding["inputs"]))}
    if step.get("include_support") is True:
        support = next((a for a in live.bindings["actions"] if a["name"] == "gameplay.support_grip"), None)
        if name != "gameplay.ready_weapon" or not support or not support.get("modifier") or context not in support["contexts"] or not support["bindings"]:
            raise BotFault("Support inspection requires both established weapon-ready and support modifiers")
        extra = support["bindings"][0]
        if binding["gesture"] != "level" or extra["gesture"] != "level":
            raise BotFault("Support inspection requires level grip modifiers")
        inputs = list(dict.fromkeys(binding["inputs"] + extra["inputs"]))
        if set(inputs) != {"left_grip", "right_grip"}:
            raise BotFault("Static support inspection requires grip-only effective bindings")
        binding = {**binding, "inputs": inputs}
    if wheel_pair:
        left = next((a for a in live.bindings['actions'] if a['name'] == 'vehicle.wheel_grip'), None)
        if (name != 'vehicle.right_wheel_grip' or context != 'vehicle'
                or step.get('include_ready') or step.get('include_support') or step.get('static_grip_capture')
                or live.held or not action.get('modifier') or len(action['bindings']) != 1
                or not left or not left.get('modifier') or context not in left['contexts']
                or len(left.get('bindings', [])) != 1):
            raise BotFault('Two-hand wheel inspection requires the exact effective wheel modifiers and released input')
        extra = left['bindings'][0]
        if (binding['gesture'] != 'level' or binding['inputs'] != ['right_grip']
                or extra['gesture'] != 'level' or extra['inputs'] != ['left_grip']):
            raise BotFault('Two-hand wheel inspection requires LG/RG-only effective bindings')
        wheel_owner = vehicle_wheel_test_owner(state, step.get('native_before'))
        if wheel_owner is None:
            raise BotFault('Two-hand wheel inspection requires a tracked native driver with all controls neutral')
        wheel_root = tuple(state['native']['player_' + axis] for axis in 'xyz')
        # Form the left wheel contact before RG, whose off-wheel meaning
        # is weapon-ready. The game still decides actual contact ownership.
        binding = {**binding, 'inputs': extra['inputs'] + binding['inputs']}
    threshold = binding["milliseconds"] / 1000
    default_duration = threshold + .1 if binding["gesture"] == "hold" else .12
    if name == "system.idroid" and binding["gesture"] == "tap":
        # A real 120 ms Start pulse was sampled by XR/native XInput but
        # missed ACC entry on a warm run. Keep a bounded, longer tap below
        # the effective personal hold threshold; never retry implicitly.
        default_duration = min(.30, threshold * .6)
    duration = float(step.get("seconds", default_duration))
    if horse_fire and not .03 <= duration <= 2.:
        raise BotFault('Scripted horse ready/fire requires a bounded 0.03..2 second hold')
    if ready_binding and not horse_fire and not .03 <= duration <= .35:
        raise BotFault("Ready/fire inspection requires a bounded 0.03..0.35 second burst")
    if wheel_pair and not .03 <= duration <= 2.5:
        raise BotFault('Two-hand wheel inspection requires a bounded 0.03..2.5 second hold')
    reviewed_only = step.get("reviewed_action_only") is True
    if reviewed_only:
        reviewed_step = {key:value for key,value in step.items() if key != "reviewed_action_only"}
        guard = {**step.get("state_before", {}),
                 **{"native."+key:value for key,value in step.get("native_before", {}).items()}}
        reviewed_action_contract({"reviewed_action_only":True, "before":guard, "after":guard,
                                  "steps":[reviewed_step]})
        if (getattr(live, "supervised", False) is not True or binding["gesture"] != "level"
                or len(binding["inputs"]) != 1 or binding["inputs"][0] not in ("a", "b", "x", "y")):
            raise BotFault("Reviewed action requires one effective level face button in supervised mode")
        if not reviewed_action_packet(state, name):
            raise ActionPrerequisiteChanged("Reviewed action requires a sampled fully neutral native packet")
    if binding["gesture"] == "tap" and duration >= threshold:
        raise BotFault("Tap duration crosses the configured hold boundary")
    if binding["gesture"] == "hold" and duration <= threshold:
        raise BotFault("Hold duration does not reach configured threshold")
    live.events.emit("semantic_action", action=name, label=action["label"], binding=binding,
                     context=context, scene=state["scene"], duration=duration)
    evidence = None
    sampled_hold = binding["gesture"] == "hold" or (binding["gesture"] == "level" and duration >= .5)
    hold_since = None
    during = step.get("while_held")
    if during is not None and (not isinstance(during, dict) or not during):
        raise BotFault("A while-held outcome needs a nonempty predicate")
    if during and binding["gesture"] == "tap":
        raise BotFault("A tap cannot be extended to wait for a held outcome")
    during_count = 0
    observed = None
    native_during = bool(during and any(key.startswith("native.") for key in during))
    try:
        if wheel_pair:
            admission_sample_ms = _wait_for_stationary_wheel(
                live, step['native_before'], wheel_owner, wheel_root, control_sample['sample_ms'])
        if ready_binding:
            admission_sample_ms = _raise_weapon(
                live, ready_binding["inputs"], step.get("native_before"), admission_sample_ms,
                expected_context, vehicle_owner, scope_zoom=scope_zoom, vehicle_fire=vehicle_fire)
        if (name in ("system.pause", "system.idroid") and state.get("menu") is False
                and state.get("scene") != "title"):
            # Record ownership before dispatch so an interrupted opening
            # still has cleanup. Never close a user's pre-existing menu.
            live.opened_menu = "idroid" if name == "system.idroid" else "pause"
        lease_seconds = min(5., duration + 2.) if sampled_hold or during else duration
        if ready_binding:
            lease_seconds = min(2.85, duration + .8) if horse_fire else min(.6, duration + .2)
        if wheel_pair:
            # input() adds a 150 ms modifier tail; actual backend timers
            # therefore remain <= 3 s even if this runner stops responding.
            lease_seconds = min(2.85, duration + 1.)
        edge_started = time.monotonic()
        live.input([channel(t) for t in binding["inputs"]], duration, lease_seconds=lease_seconds)
        live.events.emit("action_channels_held", action=name, duration=duration)
        # Slow xrEndFrame can delay action sampling by several hundred ms.
        # A host-side .7s sleep may never produce a native 550ms hold. Long
        # gestures use the resolver's sampled clock, with a hard wall limit.
        dispatched = edge_started if reviewed_only else time.monotonic()
        deadline = dispatched + (min(5., duration + 2.) if sampled_hold or during else duration)
        if ready_binding or wheel_pair:
            deadline = dispatched + lease_seconds
        while True:
            held_state = live.observe(native=native_during or vehicle_fire or wheel_pair or horse_fire)
            if horse_fire and not scripted_horse_fire_owner(held_state, step['native_before']):
                raise BotFault('Scripted chase owner changed during the bounded trigger hold')
            if wheel_pair and vehicle_wheel_test_owner(held_state, step['native_before'],
                    root=wheel_root, grips=True) != wheel_owner:
                raise BotFault('Two-hand wheel owner, stationary root, or neutral pedals changed during grip lease')
            if vehicle_fire and (vehicle_weapon_test_owner(held_state, step['native_before']) != vehicle_owner
                                 or not vehicle_weapon_test_ready(held_state, vehicle_owner)):
                raise BotFault('Vehicle weapon owner or native readiness changed during trigger lease')
            current = held_input_evidence(held_state, binding["inputs"],
                                          after_sample_ms=admission_sample_ms)
            if reviewed_only:
                held_guard = {**step["state_before"], "controls.native_buttons":REVIEWED_MENU_BUTTONS[name]}
                if (time.monotonic() > deadline or not matches(held_state, held_guard)
                        or not reviewed_action_packet(held_state, name, binding["inputs"][0])):
                    current = None
            if evidence is None and current is not None:
                evidence = current
                live.events.emit("action_input_audit", action=name, admitted_context=context,
                                 admission_sample_ms=admission_sample_ms, **evidence)
            duration_complete = time.monotonic() - dispatched >= duration
            if sampled_hold:
                duration_complete = False
                if current is None:
                    # An absent/stale publication is not a sampled release.
                    # Keep the first held timestamp, but credit no elapsed
                    # time until another fresh held sample arrives. A fresh
                    # contradictory physical sample does break the hold.
                    try:
                        sample = authoritative_controls(held_state)
                        if sample["sample_ms"] > admission_sample_ms:
                            hold_since = None
                    except BotFault:
                        pass
                else:
                    if hold_since is None:
                        hold_since = current["sample_ms"]
                    elapsed = current["sample_ms"] - hold_since
                    if elapsed >= math.ceil(duration * 1000):
                        duration_complete = True
            if during:
                during_count = during_count + 1 if current and matches(held_state, during) else 0
            if duration_complete and (not during or during_count >= 2):
                if sampled_hold:
                    live.events.emit("action_hold_completed", action=name,
                                     first_sample_ms=hold_since, last_sample_ms=current["sample_ms"],
                                     sampled_milliseconds=elapsed)
                if during:
                    live.events.emit("action_outcome_while_held", action=name,
                                     predicate=during, state=held_state)
                    # Explicit stationary grip inspections permit bounded
                    # final-eye captures. Movement, buttons, triggers and
                    # arbitrary remaps still use a state-only checkpoint.
                    captures = []
                    if step.get("inspection_pose") is not None:
                        # One explicitly requested cabin grip movement, owned by
                        # this same expiring input lease. No second input runner.
                        pose=step["inspection_pose"]
                        if (step.get("static_grip_capture") is not True or held_state.get("cabin") is not True
                                or not static_grip_capture_allowed(live.held,held_state,live.bindings)
                                or not isinstance(pose,dict) or set(pose)!={"hand","position","orientation"}):
                            raise BotFault("Cabin inspection motion requires an owned grip-only capture")
                        live.execute({"op":"pose",**pose})
                        held_state=live.observe(native=native_during)
                        if not static_grip_capture_allowed(live.held,held_state,live.bindings) or not matches(held_state,during):
                            raise BotFault("Cabin grip ownership changed during inspection motion")
                    if step.get("static_grip_capture") is True:
                        if not static_grip_capture_allowed(live.held, held_state, live.bindings):
                            raise BotFault("This action is not a stationary weapon/support grip inspection")
                        captures = live.capture(step["capture_while_held"], static_grips=True)
                        held_state = live.observe(native=native_during)
                        if not static_grip_capture_allowed(live.held, held_state, live.bindings) or not matches(held_state, during):
                            raise BotFault("Grip inspection expired or its native outcome changed during capture")
                    source = ("native_source_eye_recording" if live.background_check
                              else "state_only_no_held_video")
                    if captures:source="final_compositor_static_grips"
                    checkpoint = live.events.emit("held_visual_checkpoint", action=name,
                                                  label=step.get("capture_while_held"), source=source,
                                                  final_compositor_capture=bool(captures))
                    observed = {"state": held_state, "captures": captures,
                                "visual_checkpoint": checkpoint}
                break
            remaining = deadline - time.monotonic()
            if remaining <= 0:
                if during:
                    raise BotFault("Requested while-held native outcome was not observed before release")
                if sampled_hold:
                    raise BotFault("XR samples did not establish the requested hold duration before its deadline")
                break
            time.sleep(min(.025, remaining))
    finally:
        if getattr(live, '_menu_focus_sequence_active', False):
            live.release(keep=live._menu_focus_keep)
        else:
            live.release()
    if evidence is None:
        raise BotFault("Requested physical input was never observed held by the native XR control sampler")
    if reviewed_only:
        return _verify_menu_release(live, step, evidence, duration)
    return observed


def _wait_for_stationary_wheel(live, native_before, wheel_owner, wheel_root, stationary_since):
    # Neutral pedals alone do not prove that the vehicle stopped.
    # Observe an advancing native sample before dispatch; any root
    # drift over 5 cm or owner/input change aborts without gripping.
    stationary_deadline = time.monotonic() + 1.
    while True:
        stationary = live.observe(native=True)
        if vehicle_wheel_test_owner(stationary, native_before, root=wheel_root) != wheel_owner:
            raise BotFault('Two-hand wheel driver moved or lost neutral ownership before dispatch')
        stamp = stationary['controls']['sample_ms']
        if stamp - stationary_since >= 100:
            live.events.emit('vehicle_wheel_stationary_before_grip', state=stationary,
                             sampled_milliseconds=stamp-stationary_since)
            return stationary['now_ms']
        if time.monotonic() >= stationary_deadline:
            raise BotFault('Two-hand wheel inspection did not observe a stationary native driver')
        time.sleep(.025)


def _raise_weapon(live, ready_inputs, native_before, admission_sample_ms, expected_context, vehicle_owner,
                  *, scope_zoom, vehicle_fire):
    # Establish the physical ready modifier before the trigger.
    # Simultaneous RPC dispatch can otherwise produce CQC while
    # the native weapon is still being raised. Both leases remain
    # independently bounded and the finally block clears both.
    live.input([channel(t) for t in ready_inputs], .25,
               lease_seconds=2.5 if vehicle_fire else 2.)
    ready_deadline = time.monotonic() + (1.8 if vehicle_fire else 1.)
    ready_since = None
    while True:
        raised = live.observe(native=bool(native_before))
        audit = held_input_evidence(raised, ready_inputs, after_sample_ms=admission_sample_ms)
        owner = (raised.get("scene") == "gameplay" and raised.get("menu") is False
                 and raised.get("idroid") is False and raised.get("gamepad") is False
                 and raised.get("camera_active") is True
                 and raised.get("controls", {}).get("context") == expected_context
                 and raised.get("controls", {}).get("rig_input") is True)
        if vehicle_fire:
            owner = owner and vehicle_weapon_test_owner(raised, native_before) == vehicle_owner
        if not owner or (native_before and not matches(raised.get("native", {}), native_before)):
            raise BotFault("Weapon owner changed before trigger dispatch")
        scope_ready = (not scope_zoom or raised.get('rendered', {}).get('scope_tracked') is True)
        native_ready = (vehicle_weapon_test_drawn(raised, vehicle_owner) if vehicle_fire else
            raised.get("rendered", {}).get("native_firearm") is True
            and raised.get("controls", {}).get("native_triggers") == [255, 0])
        if audit and scope_ready and native_ready:
            ready_since = audit["sample_ms"] if ready_since is None else ready_since
            if audit["sample_ms"] - ready_since >= 200:
                live.events.emit('vehicle_weapon_ready_before_fire' if vehicle_fire else
                                 'weapon_ready_before_zoom' if scope_zoom else "weapon_ready_before_fire", state=raised,
                                 sampled_milliseconds=audit["sample_ms"] - ready_since)
                return raised.get("now_ms", audit["sample_ms"])
        else:
            ready_since = None
        if time.monotonic() >= ready_deadline:
            raise BotFault("Native weapon readiness was not sampled before trigger dispatch")
        time.sleep(.025)


def _verify_menu_release(live, step, evidence, duration):
    # The requested single-channel lease has already expired/released.
    # Wait only for a fresh neutral native packet, never another edge.
    deadline = time.monotonic()+1.
    neutral_since = None
    released_guard = {key:value for key,value in step["state_before"].items()
                      if not key.startswith("controls.")}
    while time.monotonic() < deadline:
        released, controls = fresh_control_observation(live.observe, native=True,
            timeout=max(0., deadline-time.monotonic()))
        if (controls["context"] != "menus" or not matches(released, released_guard)
                or not matches(released.get("native", {}), step["native_before"])):
            raise BotFault("Reviewed action lost its released native menu owner")
        if controls["sample_ms"] > evidence["sample_ms"] and reviewed_action_packet(released, step["name"]):
            neutral_since = controls["sample_ms"] if neutral_since is None else neutral_since
            if controls["sample_ms"]-neutral_since >= 100:
                result = {"scope":"physical_input_and_release_only", "held_evidence":evidence,
                          "released_state":released, "requested_lease_seconds":duration,
                          "released_neutral_milliseconds":controls["sample_ms"]-neutral_since,
                          "page_outcome_proven":False, "page_outcome_pending":True, "visual_review_required":True}
                live.events.emit("reviewed_action_released", action=step["name"], **result)
                return result
        else:
            neutral_since = None
        time.sleep(.025)
    raise BotFault("Reviewed action did not establish sampled neutral input after release")
