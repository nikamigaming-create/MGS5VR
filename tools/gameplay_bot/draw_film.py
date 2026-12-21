"""Perform one of the player's calibrated draws using tracked controller input."""
import math
import time

from .combat import fresh_rig, support_poses
from .core import BotFault
from .live import channel
from .field_performance import relaxed_stance
from .recon import MarkerLog


def perform(live, slot):
    names = ('hip', 'back', 'sidearm', 'support')
    values = {s['name']: s['value'] for s in live.bindings['settings']}
    if slot not in names or not values['settings.body_draw'] or values['settings.teach_draw_position']:
        raise BotFault('Choose an enabled, calibrated draw slot')
    state, owner = fresh_rig(live)
    if state['native'].get('status_NORMAL_ACTION') is not True or state['native'].get('mission') != 30010:
        raise BotFault('A body draw requires ordinary Afghanistan free play')
    spot = [values[f'settings.draw_{slot}_{axis}_cm']*.01 for axis in 'xyz']
    log = MarkerLog(live.game/'mgs5vr.log')
    with relaxed_stance(live) as hands:
        def reach(offset, pitch, duration):
            hands.move({'right':hands.relative('right',offset,pitch)},duration)
        try:
            live.release()
            reach(spot,-.18,.6)
            live.input([channel('right_grip')],.1,lease_seconds=5.)
            reach([spot[0]*.74,spot[1]+.12,spot[2]-.09],0.,.35)
            reach([.15,-.22,-.38],-.05,.58)
            after,_=fresh_rig(live,owner)
            item=after['rendered']['weapon_native_observer']
            pouch=(slot=='support' and values.get('settings.hand_throw') and
                   item.get('resource_accepted') and item.get('flags',0)&0x1c0==0x80 and
                   after['controls'].get('native_triggers')==[255,0])
            if not pouch and f'Body draw slot {names.index(slot)} requested' not in log.read():
                raise BotFault('The native slot request did not follow the '+slot+' draw')
            frame=after['rendered']
            if slot in ('hip','back') and frame.get('weapon_support_tracked'):
                grip,aim=support_poses(frame,hands.pairs['left'])
                if math.dist(grip['position'],hands.origin)<.74:
                    hands.move({'left':{'position':grip['position'],'orientation':aim['orientation']}},.58)
                    live.input([channel('left_grip'),channel('right_grip')],.09,lease_seconds=5.)
            live.events.emit('filmed_body_draw',slot=slot,resource=item.get('resource'),
                             support_identity=item.get('support_identity'))
            time.sleep(1.35)
            live.release()
            reach([.23,-.32,-.32],-.22,.44)
        finally:
            live.release()
