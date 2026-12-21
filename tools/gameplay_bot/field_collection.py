"""Pull a reviewed Afghanistan herb and check its own native repopulation flag."""
import math
import time

from .combat import fresh_rig, inverse, mul, normalized, pointing
from .core import BotFault
from .live import channel, rotate
from .recon import MarkerLog
from .session import preserved_tracking_poses


def pull_dropped_weapon(live, equipment, position):
    """Pull an observed world rifle and require its native inventory transition."""
    state, owner = fresh_rig(live)
    native = state['native']
    if (native.get('mission') != 30010 or native.get('status_NORMAL_ACTION') is not True
            or native.get('not_alert') is not True or type(equipment) is not int
            or not 0 < equipment < 2047 or len(position) != 3 or not all(map(math.isfinite, position))):
        raise BotFault('Dropped-rifle test requires a known field rifle in ordinary free roam')
    slots = "return string.format('[%d,%d,%d]',vars.weapons[0],vars.weapons[1],vars.weapons[2])"
    original = live.native.read(slots)[0]
    player = [native['player_' + axis] for axis in 'xyz']
    distance = math.dist(player, position)
    if equipment in original or not 1.5 < distance < 12:
        raise BotFault('Rifle must be outside pickup range and absent from the current three slots')
    camera = state['rendered']['native_pose']
    basis = mul(normalized(camera['orientation']), [0, 1, 0, 0])
    target = rotate(inverse(basis), [p-c for p,c in zip(position, camera['position'])])
    start = [-.26, -.16, -.45]
    direction = normalized([p-h for p,h in zip(target, start)])
    hand = {'hand':'left', 'base_space':'view', 'orientation':pointing(direction)}
    with preserved_tracking_poses(live):
        try:
            live.release()
            for kind in ('aim','grip'):
                live.call('set_controller_pose', {**hand, 'pose_type':kind, 'position':start})
            time.sleep(.18)
            live.input([channel('left_grip')], .09, lease_seconds=2.)
            time.sleep(.09)
            back = [p-.17*d for p,d in zip(start,direction)]
            live.call('set_controller_pose', {**hand, 'pose_type':'grip', 'position':back})
            time.sleep(1.35)
            live.release()
            fresh_rig(live, owner)
            final = live.native.read(slots)[0]
            live.events.emit('glove_rifle_swap', equipment=equipment, position=position, range_metres=distance,
                             inventory_before=original, inventory_after=final)
            if equipment not in final or sum(a!=b for a,b in zip(original,final))!=1:
                raise BotFault(f'Expected a single native rifle swap, observed {original} to {final}')
        finally:
            live.release()


def pull_golden_crescent(live):
    location = [78.05058, 313.51514, 251.40842]
    uid = 0xae77f5
    query = ('return string.format(\'{"repop":%d}\', '
             f'TppCollection.RepopCountOperation("GetAt",{uid}))')
    state, owner = fresh_rig(live)
    native = state['native']
    position = [native['player_' + axis] for axis in 'xyz']
    if (native.get('mission') != 30010 or native.get('not_alert') is not True
            or not 2. < math.dist(position, location) < 12.):
        raise BotFault('Golden Crescent case needs a clear landing zone within glove reach')
    if live.native.read(query)[0]['repop']:
        raise BotFault('The selected Golden Crescent has already been harvested')
    camera = state['rendered']['native_pose']
    basis = mul(normalized(camera['orientation']), [0, 1, 0, 0])
    target = rotate(inverse(basis), [p - c for p, c in zip(location, camera['position'])])
    target[1] += .14
    start = [-.26, -.16, -.45]
    direction = normalized([p - h for p, h in zip(target, start)])
    hand = {'hand': 'left', 'base_space': 'view', 'orientation': pointing(direction)}
    marker = MarkerLog(live.game / 'mgs5vr.log')
    with preserved_tracking_poses(live):
        try:
            live.release()
            for kind in ('aim', 'grip'):
                live.call('set_controller_pose', {**hand, 'pose_type': kind, 'position': start})
            time.sleep(.15)
            live.input([channel('left_grip')], .1, lease_seconds=1.)
            time.sleep(.09)
            back = [p - .17*d for p, d in zip(start, direction)]
            live.call('set_controller_pose', {**hand, 'pose_type': 'grip', 'position': back})
            time.sleep(.18)
            live.release()
            fresh_rig(live, owner)
            repop = live.native.read(query)[0]['repop']
            log_match = f'Field glove native harvest type=100 uid={uid}' in marker.read()
            live.events.emit('native_glove_harvest', unique_id=uid, metres=math.dist(position, location),
                             repop_before=0, repop_after=repop, native_harvest=log_match)
            if not repop or not log_match:
                raise BotFault('No native harvest and repopulation change for the selected Golden Crescent')
        finally:
            live.release()
