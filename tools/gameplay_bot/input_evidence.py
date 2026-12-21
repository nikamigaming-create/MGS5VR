"""Interpret native input samples, ownership, and release evidence for bounded gameplay tests."""
import math
import re
import time

from .core import BotFault, REVIEWED_MENU_BUTTONS, matches


def scripted_horse_fire_owner(state, native_before):
    """Own a longer diagnostic grip/trigger hold only in the retail chase."""
    required = {'mission':10010, 'location':30, 'story':0,
                'sequence':'Seq_Game_VolginRide', 'game_over':0, 'popup':False,
                'hospital_volgin_ride':True, 'weapon_PRIMARY_HIP':70}
    if not isinstance(native_before, dict) or not matches(native_before, required):
        return False
    return (matches(state.get('native', {}), required)
            and state.get('scene') == 'gameplay' and state.get('camera_active') is True
            and all(state.get(k) is False for k in ('menu','pause','idroid','gamepad'))
            and state.get('controls', {}).get('context') == 'gameplay'
            and state.get('controls', {}).get('rig_input') is True)


def channel(token):
    if token.endswith("_touch") or token in ("left_thumbrest", "right_thumbrest"):
        raise BotFault("The installed simulator operator cannot synthesize capacitive touch inputs: " + token)
    faces = {"a": ("right", "A"), "b": ("right", "B"), "x": ("left", "X"),
             "y": ("left", "Y"), "menu": ("left", "Menu")}
    if token in faces:
        hand, component = faces[token]
        return {"hand": hand, "component": component, "value": 1.}
    match = re.fullmatch(r"(left|right)_(grip|trigger|stick_click|stick_up|stick_down|stick_left|stick_right)", token)
    if not match:
        raise BotFault("Unsupported physical input token: " + token)
    hand, kind = match.groups()
    components = {"grip": "Grip", "trigger": "Trigger", "stick_click": "ThumbstickClick"}
    if kind in components:
        return {"hand": hand, "component": components[kind], "value": 1.}
    direction = kind.removeprefix("stick_")
    return {"hand": hand, "component": "Thumbstick", "sub_component": "Y" if direction in ("up", "down") else "X",
            "value": 1. if direction in ("up", "right") else -1.}


class ControlSampleUnavailable(BotFault):
    """A control publication can be reacquired before dispatching any input."""


def authoritative_controls(state):
    """Require the current, fresh sample from the native XR control resolver."""
    controls = state.get("controls")
    if not isinstance(controls, dict):
        raise ControlSampleUnavailable("Native control context is unavailable or stale")
    age = controls.get("age_ms")
    sample_ms = controls.get("sample_ms")
    context = controls.get("context")
    if type(age) is not int or not 0 <= age <= 250 or type(sample_ms) is not int or sample_ms < 0:
        raise ControlSampleUnavailable("Native control context is unavailable or stale")
    if context not in {"gameplay", "equipment", "commands", "binoculars", "menus", "horse", "vehicle", "nativeButtons"}:
        raise BotFault("Native control context is unknown")
    now_ms = state.get("now_ms")
    if now_ms is not None:
        if type(now_ms) is not int or now_ms < sample_ms:
            raise BotFault("Native control sample timestamp is invalid")
        if now_ms - sample_ms > 250 or now_ms - sample_ms != age:
            raise BotFault("Native control sample age is inconsistent")
    return controls


def vehicle_weapon_test_owner(state, native_before, *, steering=False):
    """Exact, stationary driver owner for the bounded semantic firearm probe."""
    required = ('mission', 'location', 'sequence', 'player_vehicle_id', 'status_ON_VEHICLE', 'popup', 'saving')
    if (not isinstance(native_before, dict) or any(key not in native_before for key in required)
            or type(native_before['player_vehicle_id']) is not int
            or not 0 <= native_before['player_vehicle_id'] < 65535
            or native_before['status_ON_VEHICLE'] is not True
            or native_before['popup'] is not False or native_before['saving'] is not False):
        return None
    controls = authoritative_controls(state)
    axes = controls.get('native_axes')
    axes_valid = (isinstance(axes, list) and len(axes) == 4 and axes[1:] == [0, 0, 0]
                  and type(axes[0]) is int and -32767 <= axes[0] <= 32767
                  and (steering or axes[0] == 0))
    frame, native = state.get('rendered') or {}, state.get('native') or {}
    guarded_native = {key: native_before[key] for key in required}
    guarded_native.update({key: value for key, value in native_before.items()
                           if key == 'not_alert' or key.startswith('weapon_')})
    if (state.get('scene') != 'gameplay' or state.get('menu') is not False
            or state.get('idroid') is not False or state.get('gamepad') is not False
            or state.get('camera_active') is not True or state.get('camera_suspended') is not False
            or controls.get('context') != 'vehicle' or controls.get('travel_mode') != 3
            or controls.get('rig_input') is not True or controls.get('native_triggers') != [0, 0]
            or controls.get('native_buttons') != 0 or not axes_valid
            or not matches(native, guarded_native) or frame.get('presentation_focused') is not True
            or any(frame.get('raw_right_' + kind + '_tracked') is not True for kind in ('grip', 'aim'))):
        return None
    owner, activation = frame.get('player_owner'), frame.get('activation')
    stamp, now = frame.get('sample_ms'), state.get('now_ms')
    if (type(owner) is not int or owner <= 0 or type(activation) is not int or activation <= 0
            or state.get('activation') != activation or type(stamp) is not int or type(now) is not int
            or not 0 <= now - stamp <= 150):
        return None
    return owner, activation, native['mission'], native['location'], native['sequence'], native['player_vehicle_id']


def vehicle_weapon_test_ready(state, owner):
    """Native acknowledgement stays authoritative during a bounded shot."""
    frame = state.get('rendered') or {}
    weapon = frame.get('vehicle_weapon') or {}
    stamp, now = weapon.get('time'), state.get('now_ms')
    return (owner is not None
            and all(weapon.get(key) is True for key in ('available', 'requested', 'ready', 'eligible'))
            and (weapon.get('player'), weapon.get('activation')) == owner[:2]
            and type(stamp) is int and type(now) is int and 0 <= now-stamp <= 150)


def vehicle_weapon_test_drawn(state, owner):
    """A native ready request alone does not establish completed weapon draw."""
    observer = (state.get('rendered') or {}).get('weapon_native_observer') or {}
    stamp, now = observer.get('sample_ms'), state.get('now_ms')
    mode, resource = observer.get('mode'), observer.get('resource_handle')
    return (vehicle_weapon_test_ready(state, owner)
            and (state.get('rendered') or {}).get('native_firearm') is True
            and observer.get('source') == 'retained_native_skin_sampling'
            and all(observer.get(key) is True for key in ('sampled', 'component_accepted',
                'instance_index_matched', 'resource_accepted', 'muzzle_matrix_read',
                'attachment_valid', 'muzzle_socket_valid', 'muzzle_solved'))
            # Retail exposes the accepted resource and authored attachment;
            # weapon_model is deliberately null in this observer's schema.
            and type(resource) is int and 0 < resource < 0xffff0000
            and type(mode) is int and mode & 0x04000000 == 0
            and type(stamp) is int and type(now) is int and 0 <= now-stamp <= 150)


def vehicle_wheel_test_owner(state, native_before, *, root=None, grips=False, steering=False):
    """Two-grip inspection owns only a stationary, native wheeled driver."""
    owner = vehicle_weapon_test_owner(state, native_before, steering=steering)
    controls, frame, native = state.get('controls') or {}, state.get('rendered') or {}, state.get('native') or {}
    weapon = frame.get('vehicle_weapon') or {}
    position = tuple(native.get('player_' + axis) for axis in 'xyz')
    if (owner is None or controls.get('native_packet_source') != 'xr_runtime_final_mapped_packet'
            or native.get('player_vehicle_is_vehicle') is not True
            or native.get('player_vehicle_is_helicopter') is not False
            or frame.get('driver_wheel_tracked') is not True
            or any(frame.get('raw_left_' + kind + '_tracked') is not True for kind in ('grip', 'aim'))
            or weapon.get('requested') is not False or weapon.get('ready') is not False
            or any(not finite_number(value) for value in position)
            or (root is not None and math.dist(position, root) > .05)):
        return None
    for key, length in (('physical', 11), ('sticks', 4)):
        values = controls.get(key)
        if not isinstance(values, list) or len(values) != length:
            return None
        for index, value in enumerate(values):
            allowed_grip = grips and key == 'physical' and index in (7, 8)
            if not finite_number(value) or (not 0 <= value <= 1 if allowed_grip else abs(value) > .001):
                return None
    return owner


def fresh_control_observation(observe, *, native=False, timeout=2., clock=None, sleep=None):
    """Wait only for a fresh publication; never replay a gameplay action."""
    clock, sleep = clock or time.monotonic, sleep or time.sleep
    started = clock()
    if not finite_number(started) or not finite_number(timeout) or timeout < 0:
        raise BotFault("Control observation clock or timeout is invalid")
    deadline = started + timeout
    if not finite_number(deadline):
        raise BotFault("Control observation clock or timeout is invalid")
    prior_read_finished = started
    while True:
        read_started = clock()
        if not finite_number(read_started) or read_started < prior_read_finished:
            raise BotFault("Control observation clock is invalid")
        state = observe(native=native)
        read_finished = clock()
        if not finite_number(read_finished) or read_finished < read_started:
            raise BotFault("Control observation clock is invalid")
        prior_read_finished = read_finished
        try:
            controls = authoritative_controls(state)
            # inspect-bot-state precedes the synchronous native Lua query.
            # Include all read latency conservatively, without rewriting the
            # native now/sample/age fields into a different clock domain.
            if controls["age_ms"] + (read_finished - read_started) * 1000 > 250:
                raise ControlSampleUnavailable("Native control publication aged during observation")
            return state, controls
        except ControlSampleUnavailable:
            remaining = deadline - read_finished
            if remaining <= 0:
                raise
            sleep(min(.025, remaining))


def authoritative_context(state):
    """Require the current, fresh context from the native XR control resolver."""
    controls = authoritative_controls(state)
    return controls["context"]


def reviewed_action_packet(state, action, held_token=None):
    """Exact action-mapped A/B or complete sampled release; no RPC-only proof."""
    if action not in REVIEWED_MENU_BUTTONS:
        return False
    controls = authoritative_controls(state)
    if (controls["context"] != "menus"
            or controls.get("native_packet_source") != "xr_runtime_final_mapped_packet"
            or type(controls.get("native_buttons")) is not int
            or controls["native_buttons"] != (REVIEWED_MENU_BUTTONS[action] if held_token else 0)):
        return False
    faces = {"a":0, "b":1, "x":2, "y":3}
    if held_token is not None and held_token not in faces:
        return False
    for name, count in (("physical", 11), ("sticks", 4), ("native_axes", 4), ("native_triggers", 2)):
        values = controls.get(name)
        if not isinstance(values, list) or len(values) != count:
            return False
        for index, value in enumerate(values):
            target = 1. if name == "physical" and held_token and index == faces[held_token] else 0.
            if not finite_number(value) or abs(value-target) > .08:
                return False
    return True


def released_cinematic_pause_return(state, opened_menu):
    """Recognize a closed test Pause returning to a fresh, neutral native movie.

    This is menu cleanup ownership, never pixel or gameplay acceptance.
    iDroid stow still requires its ordinary live player/rig owner.
    """
    if (opened_menu != 'pause' or state.get('scene') != 'cinematic'
            or state.get('demo') is not True
            or any(state.get(k) is not False for k in ('title', 'loading', 'menu', 'idroid', 'pause',
                'gamepad', 'camera_suspended', 'camera_awaiting_player', 'camera_native_menu'))
            or state.get('camera_active') is not True):
        return False
    native, frame = state.get('native') or {}, state.get('rendered') or {}
    now, sampled, activation = state.get('now_ms'), frame.get('sample_ms'), state.get('activation')
    if (type(native.get('mission')) is not int or native['mission'] <= 0
            or not isinstance(native.get('sequence'), str) or not native['sequence'].startswith('Seq_Demo_')
            or native.get('demo') is not True or native.get('demo_nonplayable') is not True
            or any(native.get(k) is not False for k in ('title', 'popup', 'tutorial_pause', 'saving'))
            or type(native.get('game_over')) is not int or native['game_over'] != 0
            or frame.get('presentation_focused') is not True
            or type(now) is not int or type(sampled) is not int or not 0 <= now-sampled <= 150
            or type(activation) is not int or activation <= 0 or frame.get('activation') != activation):
        return False
    try:
        controls = authoritative_controls(state)
    except BotFault:
        return False
    if (controls.get('context') != 'menus' or controls.get('rig_input') is not False
            or controls.get('native_packet_source') != 'xr_runtime_final_mapped_packet'
            or type(controls.get('native_buttons')) is not int or controls['native_buttons'] != 0):
        return False
    for key, count in (('physical', 11), ('sticks', 4), ('native_axes', 4), ('native_triggers', 2)):
        values = controls.get(key)
        if (not isinstance(values, list) or len(values) != count
                or any(not finite_number(v) or abs(v) > .001 for v in values)):
            return False
    return True


def released_startup_observation(state, held):
    """Admit a longer observation at the reproduced, released title splash."""
    if (held or state.get("scene") != "title" or state.get("title") is not True
            or state.get("title_menu") is not False or state.get("camera_active") is not False
            or any(state.get(key) is not False for key in ("menu", "idroid", "pause"))):
        return False
    try:
        controls = authoritative_controls(state)
    except BotFault:
        return False
    fast_seconds = state.get("transport", {}).get("seconds")
    if (controls["context"] not in ("menus", "nativeButtons")
            or not finite_number(fast_seconds) or fast_seconds < 0
            or controls["age_ms"] + fast_seconds * 1000 > 250
            or type(controls.get("native_buttons")) is not int or controls["native_buttons"] != 0):
        return False
    for key, count in (("physical", 11), ("sticks", 4), ("native_axes", 4), ("native_triggers", 2)):
        values = controls.get(key)
        if (not isinstance(values, list) or len(values) != count
                or any(not finite_number(value) or abs(value) > .001 for value in values)):
            return False
    touches = controls.get("touches")
    return (isinstance(touches, dict) and len(touches) == 10
            and all(finite_number(value) and abs(value) <= .001 for value in touches.values()))


def static_grip_capture_allowed(held, state, bindings):
    """Permit sampled input consumed by an inspection or mapping owner.

    Grips must resolve only to the established weapon-ready/support modifiers
    in the effective layout. The actual XR sample must contain no face button,
    trigger or stick input. The mapping editor instead owns all controls and
    must deliver a neutral native packet. Input expires independently of RPCs.
    """
    editor=state.get('rendered',{}).get('controls_editor') or {}
    if held and editor.get('visible') is True and editor.get('owns_input') is True:
        try:controls=authoritative_controls(state)
        except BotFault:return False
        # The mapping panel consumes every sampled input. Held inspection is
        # allowed only while no native button, stick or trigger is delivered;
        # capture rechecks this owner separately before each compositor eye.
        if (state.get('camera_active') is True and state.get('loading') is False
                and state.get('gamepad') is False and controls.get('native_buttons')==0
                and controls.get('native_axes')==[0,0,0,0] and controls.get('native_triggers')==[0,0]
                and editor.get('live_inputs',0) and controls.get('age_ms',1000)<150):
            return True
    studio=state.get('rendered',{}).get('studio') or {}
    if held and studio.get('available') and state.get('camera_active') is True and state.get('menu') is False \
            and state.get('loading') is False and state.get('gamepad') is False:
        try:controls=authoritative_controls(state)
        except BotFault:return False
        mask=studio.get('input_mask',0);owned=set()
        for side,hand in enumerate(('left','right')):
            if mask&(1<<side):owned.add(hand)
        if owned and all(v.get('hand') in owned and v.get('component')=='Grip' and not v.get('sub_component')
                and finite_number(v.get('value')) and 0<v['value']<=1 for v in held.values()):
            physical=controls['physical'];sticks=controls['sticks']
            if (all(abs(v)<=.01 for i,v in enumerate(physical[:11]) if i not in (7,8))
                    and all(abs(v)<=.01 for v in sticks) and controls.get('native_buttons')==0
                    and controls.get('native_triggers')==[0,0]
                    and held_input_evidence(state,[v['hand']+'_grip' for v in held.values()])):
                return True
    if state.get('controls',{}).get('context')=='binoculars':
        from .binocular_presentation import static_support_capture_allowed
        if set(held)=={('right','Grip',None)}:
            frame=state.get('rendered') or {}
            controls=state['controls']
            mapped=any('binoculars' in action.get('contexts',[]) and any(
                binding.get('inputs')==['right_grip'] for binding in action.get('bindings',[]))
                for action in bindings.get('actions',[]))
            return (not mapped and state.get('scene')=='gameplay' and state.get('camera_active') is True
                    and all(state.get(k) is False for k in ('gamepad','loading','idroid','menu'))
                    and frame.get('binocular_held') is True and frame.get('presentation_focused') is True
                    and controls.get('rig_input') is True and controls.get('native_buttons')==0
                    and controls.get('native_triggers')==[0,0] and controls.get('native_axes')==[0,0,0,0]
                    and all(abs(v)<=.01 for i,v in enumerate(controls.get('physical',[])) if i!=8)
                    and all(abs(v)<=.01 for v in controls.get('sticks',[]))
                    and bool(held_input_evidence(state,['right_grip'])))
        return static_support_capture_allowed(held,state,bindings)
    handheld_free = (state.get('menu') is True and state.get('idroid') is True
        and state.get('idroid_ui_only_owner') is True and state.get('idroid_handheld') is True
        and state.get('idroid_menu_control') == 1 and state.get('idroid_menu_input_ready') is True
        and state.get('idroid_tutorial_mode') == 0 and state.get('pause') is False
        and state.get('native', {}).get('popup') is False
        and state.get('gamepad') is False and state.get('loading') is False)
    if not held or state.get("camera_active") is not True or (state.get("menu") is not False and not handheld_free):
        return False
    try:
        controls = authoritative_controls(state)
    except BotFault:
        return False
    if controls["context"] != "gameplay" or controls.get("rig_input") is not True:
        return False
    tokens = set()
    for value in held.values():
        if value.get("hand") not in ("left", "right") or value.get("component") != "Grip" or value.get("sub_component"):
            return False
        if not finite_number(value.get("value")) or not 0 < value["value"] <= 1:
            return False
        tokens.add(value["hand"] + "_grip")
    cabin_grips=(state.get('cabin') is True and state.get('rendered',{}).get('cabin_play') is True
        and state.get('menu') is False and state.get('idroid') is False
        and state.get('loading') is False and state.get('gamepad') is False
        and controls.get('native_buttons')==0 and controls.get('native_axes')==[0,0,0,0]
        and controls.get('native_triggers')==[0,0])
    mounted = (state.get('rendered', {}).get('mounted_weapon_tracked') is True
        and state['rendered'].get('mounted_weapon_action') in (0x46, 0x47)
        and state['rendered'].get('mounted_weapon_hands') ==
            ((1 if 'left_grip' in tokens else 0) | (2 if 'right_grip' in tokens else 0))
        and controls.get('travel_mode') == 4 and controls.get('native_axes') == [0,0,0,0]
        and controls.get('native_triggers') == [255,0]
        and state.get('menu') is False and state.get('idroid') is False)
    rendered=state.get("rendered") or {}
    pouch_left=(tokens=={"left_grip"} and state.get("idroid") is False and state.get("menu") is False
                and rendered.get("pouch_hand")==0 and bool(rendered.get("pouch_held_id"))
                and controls.get("native_triggers")==[0,0])
    if ("right_grip" not in tokens and not mounted and not cabin_grips and not pouch_left) or not held_input_evidence(state, sorted(tokens)):
        return False
    support_borrowed=(handheld_free and tokens=={'left_grip','right_grip'}
            and state.get('rendered',{}).get('idroid_stowed') is True
            and state.get('rendered',{}).get('weapon_support_attached') is True)
    support_without_terminal=(state.get('menu') is False and state.get('idroid') is False
            and tokens=={'left_grip','right_grip'}
            and state.get('rendered',{}).get('weapon_support_attached') is True)
    manual_part=(state.get('menu') is False and state.get('idroid') is False
            and state.get('gamepad') is False and state.get('loading') is False
            and tokens=={'left_grip','right_grip'} and rendered.get('native_firearm') is True
            and rendered.get('reload_gun') and rendered.get('reload_phase') in
            ('moving','extracting','holding_old','lifting','carrying','guided','seated','pulling','returning')
            and controls.get('native_triggers')==[255,0] and controls.get('native_axes')==[0,0,0,0])
    # A bounded controller-loss fixture must be able to show detached support.
    # Require a neutral native packet and no terminal instead of requiring the
    # attachment whose disappearance is being investigated.
    faulted_support=(state.get('menu') is False and state.get('idroid') is False
            and state.get('loading') is False and state.get('gamepad') is False
            and tokens=={'left_grip','right_grip'}
            and state.get('tracking_fault_mask') in (4,8,12)
            and state.get('head_tracking_fault_mask') == 0
            and state.get('rendered',{}).get('native_firearm') is True
            and controls.get('travel_mode') == 1
            and controls.get('native_axes') == [0,0,0,0]
            and controls.get('native_triggers') == [0,0])
    if handheld_free:
        if (tokens!={'right_grip'} and not support_borrowed) or controls.get('native_triggers')!=[255,0]:
            return False
    physical, sticks = controls["physical"], controls["sticks"]
    if any(abs(value) > .01 for index, value in enumerate(physical[:11]) if index not in (7, 8)) or any(abs(value) > .01 for value in sticks):
        return False
    if controls.get("native_buttons") != 0:
        return False
    for index, token in ((7, "left_grip"), (8, "right_grip")):
        if token not in tokens and abs(physical[index]) > .01:
            return False
    allowed = {"gameplay.ready_weapon", "gameplay.support_grip"}
    matched = set()
    for action in bindings.get("actions", []):
        if "gameplay" not in action.get("contexts", []):
            continue
        for binding in action.get("bindings", []):
            inputs = set(binding.get("inputs", []))
            mapped_touches = [token for token in inputs if token.endswith("_touch") or token.endswith("_thumbrest")]
            if any(not finite_number(controls.get("touches", {}).get(token))
                   or abs(controls["touches"][token]) > .09 for token in mapped_touches):
                return False
            if inputs and inputs <= tokens:
                # The same LEFT level modifier focuses the terminal away
                # from a gun. The sampled native support owner explicitly
                # stows that terminal, so this one inactive focus mapping
                # does not make a stationary support capture a menu action.
                # Closed ACC inspection has no terminal to focus and requires
                # a sampled neutral native packet before admitting either grip.
                if ((support_borrowed or support_without_terminal or manual_part or faulted_support or mounted or cabin_grips or pouch_left)
                        and action.get('name') == 'system.idroid_focus'
                        and action.get('modifier') is True and binding.get('gesture') == 'level'):
                    continue
                if action.get("name") not in allowed or action.get("modifier") is not True:
                    return False
                matched.add(action["name"])
    return "gameplay.ready_weapon" in matched or ((mounted or cabin_grips or pouch_left) and "gameplay.support_grip" in matched)


def require_presentation_transition(state, target):
    """A missing player camera is not a request to turn immersive mode off."""
    if target not in ("immersive", "quad"):
        raise BotFault("system.toggle_vr requires target_presentation=immersive or quad")
    if state.get("camera_available") is not True:
        raise BotFault("VR presentation is unavailable")
    requested = any(state.get(key) is True for key in
                    ("camera_active", "camera_pending", "camera_awaiting_player"))
    if target == "immersive":
        if requested:
            raise BotFault("Immersive mode is already requested; a missing player camera must not trigger a toggle")
        # HeadCameraStop::manual=1; tracking/camera faults are not manual quad.
        if state.get("camera_reason") != 1 or any(state.get(key) is not False for key in
                ("camera_active", "camera_pending", "camera_awaiting_player")):
            raise BotFault("Cannot restore immersive from an unidentified presentation state")
    elif state.get("camera_active") is not True:
        raise BotFault("A deliberate quad transition requires an active immersive camera")


def held_input_evidence(state, inputs, *, after_sample_ms=None):
    """Return an audit only when the requested physical channels were sampled held.

    `native_buttons` is the XR layer's gamepad sample published to the mailbox;
    it does not establish which input source the game ultimately consumed.
    """
    controls = state.get("controls")
    if not isinstance(controls, dict) or not isinstance(inputs, (list, tuple)) or not inputs:
        return None
    try:
        authoritative_controls(state)
    except BotFault:
        return None
    sample_ms = controls["sample_ms"]
    if after_sample_ms is not None and (type(after_sample_ms) is not int or sample_ms <= after_sample_ms):
        return None
    physical = controls.get("physical")
    sticks = controls.get("sticks")
    if (not isinstance(physical, list) or len(physical) < 11
            or not isinstance(sticks, list) or len(sticks) != 4):
        return None
    sampled_values = physical[:11] + sticks
    if any(not finite_number(value) for value in sampled_values):
        return None
    buttons = {"a": 0, "b": 1, "x": 2, "y": 3, "menu": 4,
               "left_stick_click": 5, "right_stick_click": 6,
               "left_grip": 7, "right_grip": 8,
               "left_trigger": 9, "right_trigger": 10}
    axes = {"left_stick_up": (1, 1.), "left_stick_down": (1, -1.),
            "left_stick_left": (0, -1.), "left_stick_right": (0, 1.),
            "right_stick_up": (3, 1.), "right_stick_down": (3, -1.),
            "right_stick_left": (2, -1.), "right_stick_right": (2, 1.)}
    for token in inputs:
        if token in buttons:
            value = physical[buttons[token]]
            if isinstance(value, bool) or not isinstance(value, (float, int)) or value < .5:
                return None
        elif token in axes:
            index, expected = axes[token]
            value = sticks[index]
            if isinstance(value, bool) or not isinstance(value, (float, int)) or value * expected < .5:
                return None
        else:
            return None
    published_buttons = controls.get("native_buttons")
    if type(published_buttons) is not int or not 0 <= published_buttons <= 0xffff:
        return None
    return {
        "sampled_context": controls["context"],
        "sample_ms": sample_ms,
        "age_ms": controls["age_ms"],
        "physical": {"buttons": physical[:11], "sticks": sticks},
        "xr_published_gamepad": {"buttons": published_buttons},
        "requested_inputs": list(inputs),
    }


def finite_number(value):
    if isinstance(value, bool) or not isinstance(value, (float, int)):
        return False
    try:
        return math.isfinite(value)
    except (OverflowError, TypeError):
        return False


def sampled_release_keys(state):
    """Channels needing release in a fresh, complete native XR input sample.

    None means the audit cannot replace the initial full neutralization. Held
    leases are always released separately, even if their last sample was zero.
    """
    try:
        controls = authoritative_controls(state)
    except BotFault:
        return None
    latency = state.get('transport', {}).get('seconds')
    # Native Help/iDroid takes menu ownership while the XR sampler stays live.
    # Its rig_input=False disables gameplay rig controls, not physical input
    # observation. This exception only acknowledges release; it admits no action.
    xr_menu_owner = controls.get('rig_input') is False and controls['context'] == 'menus'
    if ((controls.get('rig_input') is not True and not xr_menu_owner)
            or controls.get('native_packet_source') != 'xr_runtime_final_mapped_packet'
            or not finite_number(latency) or latency < 0
            or controls['age_ms'] + latency * 1000 > 250):
        return None
    tokens = ('a', 'b', 'x', 'y', 'menu', 'left_stick_click', 'right_stick_click',
              'left_grip', 'right_grip', 'left_trigger', 'right_trigger',
              'left_stick_left', 'left_stick_up', 'right_stick_left', 'right_stick_up')
    physical, sticks = controls.get('physical'), controls.get('sticks')
    if (not isinstance(physical, list) or len(physical) != 11
            or not isinstance(sticks, list) or len(sticks) != 4
            or any(not finite_number(v) for v in physical + sticks)):
        return None
    result = set()
    for token, value in zip(tokens, physical + sticks):
        if value != 0:
            item = channel(token)
            result.add((item['hand'], item['component'], item.get('sub_component')))
    return result


def released_field_state(state):
    """A released live field can be handed to the next bounded case."""
    if not isinstance(state, dict):
        return False
    try:
        controls = authoritative_controls(state)
    except BotFault:
        return False
    native = state.get('native', {})
    frame = state.get('rendered', {})
    if (state.get('scene') != 'gameplay' or state.get('camera_active') is not True
            or state.get('camera_available') is not True
            or any(state.get(key) is not False for key in ('menu', 'pause', 'idroid', 'loading', 'title', 'demo'))
            or controls.get('context') != 'gameplay' or controls.get('rig_input') is not True
            or native.get('popup') is not False or native.get('demo') is not False
            or native.get('game_over') != 0 or native.get('saving') is not False
            or not finite_number(native.get('player_life')) or native['player_life'] <= 0
            or not isinstance(native.get('sequence'), str) or not native['sequence'].startswith('Seq_Game_')
            or frame.get('presentation_focused') is not True or not frame.get('player_owner')
            or controls.get('native_buttons') != 0):
        return False
    transport = state.get('transport', {}).get('seconds')
    if (not finite_number(transport) or transport < 0
            or controls['age_ms'] + transport * 1000 > 250):
        return False
    for key, count in (('physical', 11), ('sticks', 4), ('native_axes', 4), ('native_triggers', 2)):
        values = controls.get(key)
        if (not isinstance(values, list) or len(values) != count
                or any(not finite_number(value) or abs(value) > .001 for value in values)):
            return False
    return True
