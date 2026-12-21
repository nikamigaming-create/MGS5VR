"""Draw one field throwable from the hip and observe its native release."""
import math
import time

from .combat import controller_pair, fresh_rig, mul, paired_aim_position
from .core import BotFault
from .live import channel, rotate
from .motion import _read
from .recon import MarkerLog
from .session import _controller_pose, preserved_tracking_poses


def field_throw(live):
    if not any(row['name'] == 'settings.hand_throw' and row['value'] == 1
               for row in live.bindings['settings']):
        raise BotFault('The hand throw option must be enabled for this case')
    ready = next(a for a in live.bindings['actions'] if a['name'] == 'gameplay.ready_weapon')
    if ready['bindings'][0]['inputs'] != ['right_grip']:
        raise BotFault('The throw fixture requires right grip as the ready binding')
    before, owner = fresh_rig(live)
    if (before['native'].get('mission') != 30010 or before['native'].get('not_alert') is not True
            or before['native'].get('status_NORMAL_ACTION') is not True):
        raise BotFault('The field throw requires ordinary free-roam at a clear landing zone')
    log = MarkerLog(live.game / 'mgs5vr.log')
    with preserved_tracking_poses(live):
        try:
            live.release()
            head = _read(live, 'get_head_pose', {'base_space': 'local'}, local_head=True)
            forward = rotate(head['orientation'], [0, 0, -1])
            yaw = .5 * math.atan2(-forward[0], -forward[2])
            upright = [0, math.sin(yaw), 0, math.cos(yaw)]
            pair = controller_pair(_controller_pose(live, 'right', 'grip', 'local'),
                                   _controller_pose(live, 'right', 'aim', 'local'))
            def place_hand(progress):
                arc = math.sin(math.pi * progress)
                offset = rotate(upright, [.23 + .05 * arc, -.53 + .30 * progress - .035 * arc,
                                          .03 - .54 * progress])
                position = [p + d for p, d in zip(head['position'], offset)]
                pitch = math.radians(-16 + 38 * progress) / 2
                aim = mul(upright, [math.sin(pitch), 0, 0, math.cos(pitch)])
                base = {'hand': 'right', 'base_space': 'local', 'duration_seconds': 0.}
                live.call('set_controller_pose', {**base, 'pose_type': 'aim', 'orientation': aim,
                          'position': paired_aim_position(position, aim, pair)})
                live.call('set_controller_pose', {**base, 'pose_type': 'grip', 'position': position,
                          'orientation': mul(aim, pair['orientation'])})

            place_hand(0)
            time.sleep(.16)
            live.input([channel('right_grip')], .1, lease_seconds=5.)
            until = time.monotonic() + 2.
            while True:
                state, _ = fresh_rig(live, owner)
                weapon = state['rendered']['weapon_native_observer']
                if (weapon['resource_accepted'] and weapon['flags'] & 0x1c0 == 0x80
                        and state['controls'].get('native_triggers') == [255, 0]):
                    break
                if time.monotonic() >= until:
                    raise BotFault('Hip grab did not equip a native throwable')
            time.sleep(.7)
            return release_with_swing(live,owner,log,place_hand,(weapon['support_identity']>>37)&0x7ff)
        finally:
            live.release()


def release_with_swing(live, owner, log, place_hand, expected):
    # Timed pose calls block separately for aim and grip. Sample both
    # on the same clock and open the hand *during* the forward stroke.
    started = time.monotonic()
    opened = False
    while True:
        t = min(1., (time.monotonic() - started) / .44)
        place_hand(t * t * (3. - 2. * t))
        if not opened and t >= .58:
            live.call('set_controller_input', {**channel('right_grip'), 'value': 0.})
            opened = True
        if t >= 1.:
            break
        time.sleep(.006)
    deadline = time.monotonic() + 2.
    observed=0
    while True:
        after, _ = fresh_rig(live, owner)
        weapon=after["rendered"]["weapon_native_observer"]
        if weapon.get("resource_accepted") and weapon.get("flags",0)&0x1c0==0x80:
            observed=weapon["support_identity"]
        actual = [line for line in log.read().splitlines()
                  if 'Controller throw requests=' in line and 'caller=1087b28 source=grip_release ' in line]
        neutral = after['controls'].get('native_triggers') == [0, 0]
        if (actual and neutral) or time.monotonic() >= deadline:
            break
        time.sleep(.03)
    live.events.emit('physical_throw_result', item=observed, native_release=actual)
    if (observed >> 37) & 0x7ff != expected:
        raise BotFault('Released Support item did not match the held item')
    if len(actual) != 1 or not neutral:
        raise BotFault('Expected one native throw and neutral controls after opening the hand')
    return {'item': observed, 'native_release': actual[0]}
