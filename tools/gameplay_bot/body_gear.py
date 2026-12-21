"""Observe the real mounted loadout without gating on unrelated foot clearance."""
import math
import time

from .core import BotFault, atomic_json
from .combat import pointing
from .idroid import device_orientation
from .session import preserved_tracking_poses, _controller_pose
from .cabin_workbench import compose, shifted
from .cabin_workbench import inverse_pose


def _simulated_upper_body(rendered):
    """Use measured, fitted joint locations in OpenXR LOCAL. Never override real tracking."""
    status=rendered.get('body_tracking') or {}
    if (status.get('active') is not False or status.get('enabled') is not True
            or not (rendered.get('full_body') or {}).get('valid')):
        raise BotFault('Simulated upper body requires an inactive tracker and a measured full body')
    tracking=compose(compose(rendered['head_pose'],{'position':[0,0,0],'orientation':[0,1,0,0]}),
                     inverse_pose(rendered['native_pose']))
    def joint(key):
        return compose(tracking, rendered[key])['position']
    left,right=joint('left_shoulder'),joint('right_shoulder')
    neck=[.4*(l+r)+.2*h for l,r,h in zip(left,right,joint('body_head'))]
    joints=[joint('body_chest'),neck,left,right,joint('left_elbow'),joint('right_elbow')]
    if not all(math.isfinite(v) for point in joints for v in point):
        raise BotFault('Non-finite tracked joint')
    return 'diagnostics:iobt-test:'+' '.join(f'{v:.7f}' for point in joints for v in point)+' 12000'


def _receiver_ready(state,equipment):
    rendered=state.get('rendered') or {}
    weapon=rendered.get('weapon_native_observer') or {}
    return (weapon.get('resource_accepted') and (weapon.get('resource_handle',0)>>5)&0x7ff==equipment
            and rendered.get('native_firearm') is True and weapon.get('muzzle_solved') is True
            and (state.get('controls') or {}).get('native_triggers')==[255,0])


def _inspect_reload(live, frame, move, results, slot, equipment, policy):
    """Operate the fitted magazine, with the same Grip leases as a field draw."""
    from .combat import mul,pointing
    flowing=bool(getattr(live,'pose_recording',False) and policy.get('source_eye_film'))
    right={'hand':'right','component':'Grip','value':1.}
    held=None
    renew=0.
    index=('hip','back','sidearm').index(slot)
    def squeeze(channel=None):
        nonlocal held,renew
        values=[right]
        if channel:values.append({'hand':'left','component':channel,'value':1.})
        live.input(values,.05,lease_seconds=5.)
        if held and held!=channel:
            live.release(keep=(('right','Grip',None),))
        held=channel
        renew=time.monotonic()+2.
        time.sleep(.078 if flowing else .11)
    def read():
        if time.monotonic()>=renew:squeeze(held)
        f=frame()
        if 'reload_gun' not in f or (f.get('weapon_native_observer',{}).get('resource_handle',0)>>5)&0x7ff!=equipment:
            raise BotFault('Ready assembly or its magazine changed during '+slot+' reload: '+str(f.get('reload_rounds')))
        return f
    def tracking(f):
        return compose(compose(f['head_pose'],{'position':[0,0,0],'orientation':[0,1,0,0]}),
                       inverse_pose(f['native_pose']))
    def sample(key,phase,*,eyes=True):
        f=read()
        if f['reload_phase']!=phase:
            raise BotFault(f"{key} expected {phase}, observed {f['reload_phase']}, touch={f['reload_touch']}")
        row={'slot':slot,'phase':key,'pose':f['reload_phase'],'ammo':f['reload_ammo'],
             'weapon':f['reload_model'],'action':f['reload_action'],'length':f['reload_travel'],
             'travel':f['reload_stroke'],'visual_updates':f['reload_visual_updates'],'rounds':f['reload_rounds'][index]}
        results.append(row)
        if eyes and not flowing:
            squeeze(held)
            row['eyes']=live.capture('reload-'+slot+'-'+key,static_grips=True)
        return f
    def reach(target,tolerance=.014,rotation=False,*,wrist=None,arc=None):
        for _ in range(9):
            f=read()
            desired=target(f) if callable(target) else f[target]
            palm=f['left_palm']
            difference=compose(inverse_pose(palm),desired)
            distance=math.dist(desired['position'],palm['position'])
            if distance<tolerance and (not rotation or abs(difference['orientation'][3])>.99) and wrist is None:return f
            local=tracking(f)
            actual=compose(local,palm)
            wanted=compose(local,desired)
            if not rotation:wanted['orientation']=actual['orientation']
            goal=compose(wanted,compose(inverse_pose(actual),f['left_grip']))
            if flowing:
                if wrist is not None:
                    yaw,roll,pitch=wrist
                    goal['orientation']=mul(mul([0.,math.sin(yaw/2),0.,math.cos(yaw/2)],
                                                 [0.,0.,math.sin(roll/2),math.cos(roll/2)]),
                                            [math.sin(pitch/2),0.,0.,math.cos(pitch/2)])
                dt=min(.60,.085+1.12*distance)
                move('left',goal,dt,arc=arc)
                arc=wrist=None
                time.sleep(.046)
            else:
                dt=min(.36,max(.09,1.3*distance))
                move('left',goal,dt)
                time.sleep(.14)
        raise BotFault(f"Off-hand missed {target if isinstance(target,str) else 'reload path'} by {distance:.3f} m")
    squeeze()
    start=read()
    before=start['reload_rounds'][index]
    if start['reload_action'] not in ('slide','handle','bolt','pump'):
        raise BotFault('This bounded check needs a matching detachable magazine and action')
    head=start['head_pose']
    def glanced(yaw,pitch):
        local=mul([0.,math.sin(yaw/2),0.,math.cos(yaw/2)],
                  [math.sin(pitch/2),0.,0.,math.cos(pitch/2)])
        return compose(head,{'position':[0.,0.,0.],'orientation':local})
    filming=getattr(live,'pose_recording',False)
    if not flowing:
        live.call('set_head_pose',{'base_space':'local',**compose(head,{'position':[0,0,0],
            'orientation':pointing([-.06,-.78 if filming else -.55,-1.])})})
        time.sleep(.27)
    try:
        sample('dock','idle')
        if policy.get('move_pouch') and slot==policy.get('fixed_slots',['hip'])[0]:
            # Simulator head edits also update the controller aim spaces.
            # Publish the entire gun pair while glancing at the pouch.
            if flowing:move('right',start['right_grip'],.41,look=glanced(.135,-.162))
            reach('reload_tab',wrist=(-.36,-.22,.94) if flowing else None)
            base=read()
            localTab=compose(inverse_pose(base['field_draw_reference']),base['reload_tab'])
            squeeze('Grip')
            sample('grabbing-tab','moving',eyes=False)
            reach(lambda f:compose(f['field_draw_reference'],shifted(localTab,[-.07,-.03,.085])))
            sample('dragging','moving')
            squeeze()
            parked=sample('parked','idle')
            actual=compose(inverse_pose(parked['field_draw_reference']),parked['reload_tab'])
            if math.dist(actual['position'],localTab['position'])<.055:
                raise BotFault('Pouch failed to remain at the newly parked location')
            # Look back to the receiver as the controls reader observes
            # the parked tab. Keep the support hand clear of both grips.
            if flowing:
                free=shifted(parked['left_grip'],[-.026,.080,.050])
                move('left',free,.42,arc=[-.014,.016,-.008])
                move('right',start['right_grip'],.45,look=head)
            else:time.sleep(1.9)
            squeeze()
        if flowing:
            # Bring the well into the reach of the support hand. Move the
            # entire grip/aim pair as a unit before measuring the next reach.
            ready=read()['right_grip']
            tilt=mul([0.,0.,-.046,.9989414],ready['orientation'])
            presented=shifted(ready,[-.019,.018,.022])
            presented['orientation']=tilt
            move('right',presented,.34,arc=[.006,.014,.003],look=glanced(.046,.039))
            time.sleep(.09)
        reach('reload_well',wrist=(-.85,-.13,1.07) if flowing else None,arc=[-.03,-.07,-.026])
        squeeze('Grip')
        sample('well-contact','extracting',eyes=False)
        reach('reload_mouth',.009)
        sample('removed','holding_old')
        reach('reload_grip',.03,arc=[-.02,-.064,.026])
        squeeze()
        sample('returned','empty')
        if flowing:
            # Open the palm above the pouch, then close on the spare.
            base=read()['left_grip']
            move('left',shifted(base,[0,.035,.033]),.14)
        reach('reload_grip',wrist=(-1.02,-.18,1.13) if flowing else None)
        squeeze('Grip')
        grabbed=sample('spare','lifting',eyes=False)
        lift=shifted(grabbed['reload_grip'],[0,.12,0])
        reach(lambda f:lift,.024)
        carried=sample('lift','carrying')
        if filming and not flowing:time.sleep(.31)
        palmFromAmmo=compose(inverse_pose(carried['left_palm']),carried['reload_loose'])
        def insert(f,ratio):
            mag=f['reload_magazine']
            dest=[a+(b-c)*ratio for a,b,c in zip(mag['position'],f['reload_mouth']['position'],f['reload_well']['position'])]
            return compose({**mag,'position':dest},inverse_pose(palmFromAmmo))
        reach(lambda f:insert(f,1.),.017,True,arc=[-.008,-.046,.035])
        sample('aligned','guided')
        if not flowing:
            reach(lambda f:insert(f,.49),.011,True)
            sample('inserting','guided')
        reach(lambda f:insert(f,0.),.014,True)
        sample('seated','seated')
        squeeze()
        if policy.get('cycle',True):
            waiting=sample('waiting','need_action')
            # Roll the bionic hand across the top of the slide, with
            # the forearm display facing away from the player's eye.
            reach('reload_handle',wrist=(-.94,-.68,.92) if flowing else None,arc=[-.139,.022,-.035])
            use_trigger=slot in policy.get('trigger_slots',[])
            squeeze('Trigger' if use_trigger else 'Grip')
            sample('grasp','pulling',eyes=False)
            # The simulator's pose RPC blocks through each interpolation.
            # Inspect the actual receiver-relative arc before releasing.
            if policy.get('sample_travel'):
                for ratio in (.23,.5,.76):
                    def along(f):
                        p=f['reload_handle']
                        q=f['reload_stop']
                        return {**p,'position':[a+(b-a)*ratio for a,b in zip(p['position'],q['position'])]}
                    reach(along,.005)
                    sample(f'travel-{int(100*ratio)}','pulling',eyes=False)
            reach('reload_stop',.005)
            pulled=sample('pulled','returning',eyes=not use_trigger)
            if pulled['reload_stroke']<.84:raise BotFault('Incomplete chamber travel')
            if waiting['reload_action'] in ('bolt','pump'):reach('reload_handle',.005)
            squeeze()
            if flowing:
                # Follow through clear of the receiver as the spring returns.
                palm=frame()['left_grip']
                to={**palm,'position':[-.248,-.342,-.345],
                    'orientation':mul([0.,-.148,0.,.9889874],[.425,0.,0.,.90519335])}
                move('left',to,.44,arc=[-.046,.056,-.064])
                move('right',ready,.40,arc=[.018,.008,-.006],look=head)
        # The game can reject a full clip. Report acknowledgement separately
        # from reaching the end of the physical motion.
        deadline=time.monotonic()+3.3
        peak=before
        manipulated=False
        while time.monotonic()<deadline:
            if time.monotonic()>=renew:squeeze()
            state=live.observe()
            current=state.get('rendered') or {}
            controls=state.get('controls') or {}
            if (state.get('scene')!='gameplay' or state.get('pause') or state.get('idroid')
                    or (controls.get('native_triggers') or [0,0])[1]):
                raise BotFault('Unexpected firing or field interruption')
            w=current.get('weapon_native_observer') or {}
            manipulated|=bool(w.get('mode',0)&0x04000000)
            peak=max(peak,current.get('reload_rounds',[-1]*3)[index])
            if (peak>before or (flowing and time.monotonic()>deadline-2.2)) and _receiver_ready(state,equipment):break
            time.sleep(.08)
        results.append({'phase':'native-reload','slot':slot,'before':before,'after':peak,'manipulation':manipulated,
                        'acknowledged':peak>before,'eyes':live.capture('reload-'+slot+'-native',static_grips=True)})
    finally:
        live.release()
        live.call('set_head_pose',{'base_space':'local',**head})
        time.sleep(.17)


def inspect_pouch_draws(live, seconds, policy):
    """Draw each occupied compartment, inspect it, then return it without using a consumable."""
    from .combat import mul
    deadline = time.monotonic() + min(seconds, 150.)
    results = []
    override=None
    renew_at=0.
    def frame():
        nonlocal renew_at
        if override and time.monotonic()>=renew_at:
            renew_at=time.monotonic()+6.
            applied,_=live.native.read(override)
            if not applied.get('simulated'):
                raise BotFault('Failed to apply simulated upper-body sample')
        state = live.observe()
        if (time.monotonic() >= deadline or state.get('scene') != 'gameplay'
                or any(state.get(k) is not False for k in ('pause','idroid','loading','demo','gamepad'))):
            raise BotFault('Pouch inspection lost active field gameplay or reached its time limit')
        rendered=state.get('rendered') or {}
        if override and not (rendered.get('body_tracking') or {}).get('simulated'):
            raise BotFault('Field gear lost simulated body tracking')
        if policy.get('full_body') is True and not (rendered.get('full_body_requested') and (rendered.get('full_body') or {}).get('valid')):
            raise BotFault('Full-body pelvis was unavailable during the requested draw')
        return rendered

    filming=bool(getattr(live,'pose_recording',False) and policy.get('source_eye_film'))
    def move(side,pose,duration=0.,*,arc=None,look=None):
        def set_hand(value,dt=0.):
            for kind,target in (('grip',value),('aim',compose(value,aim_from_grip[side]))):
                live.call('set_controller_pose', {'hand':side,'pose_type':kind,'base_space':'local',
                          **target, 'duration_seconds':dt})
        if not duration:
            set_hand(pose,duration)
            return
        # Operator duration is blocking per pose. Sending two timed calls
        # leaves the aim at the old angle while the hand is moving. Update
        # both members of the measured pair together on an elapsed clock.
        from .motion import _blend
        if side:start=_controller_pose(live,side,'grip','local')
        if look:before=live.text_result(live.call('get_head_pose',{'base_space':'local'}))['pose']
        began=time.monotonic()
        while True:
            t=min(1.,(time.monotonic()-began)/duration)
            eased=t*t*t*(10.+t*(-15.+6.*t))
            if look:
                # Gaze leads the hand by a fraction of the reach.
                g=min(1.,1.15*t)
                head=_blend(before,look,g*g*(3.-2.*g))
                live.call('set_head_pose',{'base_space':'local',**head})
            if side:
                v=_blend(start,pose,eased)
                if arc:
                    lift=4.*eased*(1.-eased)
                    v['position']=[p+lift*d for p,d in zip(v['position'],arc)]
                set_hand(v)
            if t>=1.:break
            time.sleep(.004)

    def reach_target(key,side,offset=(0,0,0)):
        # Measure the rendered palm-to-compartment residual in tracking space.
        # Repeat against fresh skins as the torso fits posture and the arm solves.
        for _ in range(18):
            f = frame()
            mount = f.get(key)
            if not mount:
                raise BotFault('Field rig lost '+key)
            tracking = compose(compose(f['head_pose'], {'position':[0,0,0],'orientation':[0,1,0,0]}),
                               inverse_pose(f['native_pose']))
            palm = compose(tracking,f[side+'_palm'])
            target = compose(tracking,shifted(mount,offset))
            delta = [a-b for a,b in zip(target['position'],palm['position'])]
            distance=math.sqrt(sum(v*v for v in delta))
            tight=f.get('sortie_cargo_pockets') and key.startswith('pouch_') and not f.get('pouch_held_id')
            if distance < (.017 if tight else .035):
                return
            grip=f[side+'_grip']
            step=min(.99,.52/distance) if filming else min(.65,.14/distance)
            goal={'position':[a+step*b for a,b in zip(grip['position'],delta)], 'orientation':grip['orientation']}
            if filming:
                move(side,goal,min(.62,.09+1.08*distance),arc=[.075,-.016,.023] if distance>.14 else None)
                time.sleep(.048)
            else:
                move(side,goal)
                time.sleep(.16)
        raise BotFault('The rendered '+side+' palm could not reach '+key)

    def look_at_mount(key):
        # The native stance can settle after the preceding draw. Recompute
        # against the posed thigh in the same skin as the two eye cameras.
        for _ in range(4):
            f=frame()
            tracking=compose(compose(f['head_pose'],{'position':[0,0,0],'orientation':[0,1,0,0]}),
                             inverse_pose(f['native_pose']))
            target=compose(tracking,f[key])['position']
            head=f['head_pose']
            # A low crouch can place the belt behind the eyes. Look down
            # and to the side instead of spinning 170 degrees to centre it.
            origin=initial['head_pose']
            local=compose(inverse_pose({**origin,'position':head['position']}),{**head,'position':target})
            x,y,z=local['position']
            radius=math.hypot(x,z)
            if y<0 and radius>.001:
                # Side lean and neck flexion compound. Tip the downward
                # view towards the thigh by at most 26 degrees, keeping
                # a comfortable turn instead of reversing the eye line.
                half=.5*min(math.radians(26),math.atan2(radius,-y))
                scale=math.sin(half)/radius
                tilt=[-z*scale,0.,x*scale,math.cos(half)]
                s=math.sqrt(.5)
                down=mul([0.,-math.sin(.36),0.,math.cos(.36)],[-s,0.,0.,s])
                gaze=mul(origin['orientation'],mul(tilt,down))
            else:
                gaze=pointing([a-b for a,b in zip(target,head['position'])])
            if abs(sum(a*b for a,b in zip(head['orientation'],gaze)))>.999:break
            move(None,None,.32,look={**head,'orientation':gaze})
            time.sleep(.10 if filming else .20)
        return frame()

    with preserved_tracking_poses(live):
        try:
            live.release()
            aim_from_grip={side:compose(inverse_pose(_controller_pose(live,side,'grip','local')),
                                        _controller_pose(live,side,'aim','local')) for side in ('left','right')}
            initial=frame()
            if policy.get('simulated_iobt') is True:
                override=_simulated_upper_body(initial)
                renew_at=time.monotonic()+6.
                applied,_=live.native.read(override)
                if not applied.get('simulated'):
                    raise BotFault('Simulated body tracking was rejected')
                time.sleep(.25)
                initial=frame()
                results.append({'phase':'simulated_upper_body','status':initial['body_tracking']})
            if policy.get('fixed_gear') is True:
                controls={v['name']:v['value'] for v in live.bindings.get('settings',[])}
                native=live.observe(native=True)['native']
                fixed=[]
                for slot,name in [('hip','PRIMARY_HIP'),('back','PRIMARY_BACK'),('sidearm','SECONDARY')]:
                    equipment=native.get('weapon_'+name)
                    if type(equipment)==int and equipment>0:
                        fixed.append(('field_receiver_'+str(equipment),equipment,slot))
                for key,equipment,slot in fixed+[('field_binocular',0,'binocular'),('field_idroid',0,'idroid')]:
                    if slot not in policy.get('fixed_slots',['hip','back','sidearm','binocular','idroid']):
                        continue
                    side='left' if slot=='idroid' else 'right'
                    try:
                        offset=[.085,-.008,0] if slot=='binocular' else [0,0,0]
                        inspect_holster=slot=='sidearm' and policy.get('look_at_holster') is True
                        if inspect_holster:
                            # Lower both hands after inspecting the long guns.
                            # A wrist left at rifle-ready crosses the eye-to-hip
                            # line before the player even reaches for the pistol.
                            from .field_performance import FieldHands
                            FieldHands(live).rest()
                            f=frame()
                            if key not in f or 'field_sidearm_mesh' not in f:
                                raise BotFault('Stowed sidearm model and contact are unavailable')
                            down=compose(initial['head_pose'],{'position':[0,0,0],'orientation':pointing([0,-1.,-.18])})
                            free=shifted(initial['head_pose'],[.493,-.46,-.093])
                            free['orientation']=mul([0.,.103,0.,.9946814],f['right_grip']['orientation'])
                            move('right',free,.64,arc=[.02,.036,-.03],look=down)
                            time.sleep(.12 if filming else .30)
                            results.append({'slot':slot,'phase':'at_rest','eyes':[] if filming else live.capture('field-sidearm-at-rest')})
                            # Check ordinary neck look, then lean over the
                            # same hip as a player inspecting the holster.
                            f=frame() if filming else look_at_mount(key)
                            results.append({'slot':slot,'phase':'look_down','eyes':[] if filming else live.capture('field-sidearm-look-down')})
                            tracking=compose(compose(f['head_pose'],{'position':[0,0,0],'orientation':[0,1,0,0]}),
                                             inverse_pose(f['native_pose']))
                            hip=compose(tracking,f['body_pelvis'])['position']
                            mount=compose(tracking,f[key])['position']
                            if math.dist(mount,hip)<.04:raise BotFault('The thigh mount has no offset')
                            # Lean outboard in the original player frame. A
                            # bent knee points forward even when the entire
                            # thigh is behind the eyes in the stealth crouch.
                            origin=initial['head_pose']
                            local=compose(inverse_pose(origin),{**f[key],'position':mount})
                            lean=[.28,0.,.105] if local['position'][2]>.2 else [.195,0.,-.175]
                            leaned={**f['head_pose'],'position':shifted(origin,lean)['position']}
                            if filming:
                                leaned['orientation']=mul(down['orientation'],[-.044985,0.,0.,.9989877])
                            move('right',free,.57,look=leaned)
                            time.sleep(.13)
                            f=frame() if filming else look_at_mount(key)
                            results.append({'slot':slot,'phase':'holstered','body':f.get('full_body'),
                                            'eyes':live.capture('field-sidearm-holstered')})
                        if key not in frame() and equipment:
                            key='field_draw_reference'
                            offset=[float(controls['settings.draw_'+slot+'_'+a+'_cm'])*.01 for a in 'xyz']
                        reach_target(key,side,offset)
                        time.sleep(.055 if filming else .18)
                        reach_target(key,side,offset)
                        live.input([{'hand':side,'component':'Grip','value':1.}],.12,lease_seconds=5.)
                        time.sleep(.095 if filming else .15)
                        if inspect_holster:
                            contact=frame()
                            if 'field_sidearm_mesh' not in contact:
                                raise BotFault('Squeezing selected the pistol before lifting it')
                            if not contact.get('field_sidearm_gripped'):
                                raise BotFault('The right palm did not take ownership of the holstered pistol')
                            results.append({'slot':slot,'phase':'contact','eyes':[] if filming else live.capture('field-sidearm-contact',static_grips=True)})
                            grip=contact[side+'_grip']
                            lift={**grip,'position':list(grip['position'])}
                            lift['position'][1]+=.045
                            live.input([{'hand':side,'component':'Grip','value':1.}],.12,lease_seconds=5.)
                            move(side,lift,.18)
                            time.sleep(.055 if filming else .25)
                            partial=frame()
                            def receiver_in_holster(f):
                                return compose(inverse_pose(f['field_sidearm_holster']),f['field_sidearm_mesh'])['position']
                            distance=math.dist(receiver_in_holster(contact),receiver_in_holster(partial))
                            if not .012<distance<.085:
                                raise BotFault('Pistol did not follow the partial draw')
                            results.append({'slot':slot,'phase':'lift','distance_m':distance,
                                            'eyes':[] if filming else live.capture('field-sidearm-lift',static_grips=True)})
                            if not filming:live.call('set_head_pose',{'base_space':'local',**initial['head_pose']})
                            live.input([{'hand':side,'component':'Grip','value':1.}],.12,lease_seconds=5.)
                        hand_pose=shifted(initial['head_pose'],[.12 if side=='right' else -.12,-.14,-.38])
                        if equipment:
                            # Preserve the measured grip/aim pair. An identity
                            # grip points the barrel at the floor on Touch.
                            from .combat import effective_pitch
                            angle=math.radians(effective_pitch(live.bindings))*.5
                            direction=[-.19,-.10,-1.]
                            if policy.get('manual_reload') and getattr(live,'pose_recording',False):
                                # Present the well broadside. Keeping a long
                                # gun shouldered covers the off-hand in the
                                # recording eye during the magazine change.
                                pistol=slot=='sidearm'
                                hand_pose=shifted(initial['head_pose'],[.155,-.225,-.365 if pistol else -.335])
                                direction=[-.86,.12,-.57] if pistol else [-.96,.16,-.45]
                            aim=mul(pointing(direction),[-math.sin(angle),0.,0.,math.cos(angle)])
                            hand_pose['orientation']=mul(mul(initial['head_pose']['orientation'],aim),
                                                        inverse_pose(aim_from_grip[side])['orientation'])
                        elif slot=='idroid':
                            hand_pose['orientation']=mul(initial['head_pose']['orientation'],device_orientation())
                        if filming and equipment:
                            gaze=compose(initial['head_pose'],{'position':[0,0,0],'orientation':pointing([.02,-.68,-1.])})
                            move(side,hand_pose,.62,arc=[.064,.07,.018],look=gaze)
                        else:move(side,hand_pose,.25)
                        time.sleep(.20 if filming else .42)
                        state=live.observe(native=True)
                        if equipment:
                            # A selected resource can still be in its holster.
                            # Require the actual native gun and solved muzzle under
                            # the original grip lease, without ever firing.
                            until=min(deadline,time.monotonic()+1.8)
                            while not _receiver_ready(state,equipment) and time.monotonic()<until:
                                if state.get('scene')!='gameplay' or any(state.get(k) for k in ('pause','loading','idroid','demo','gamepad')):
                                    raise BotFault('Weapon handoff lost on-foot gameplay')
                                time.sleep(.08)
                                state=live.observe(native=True)
                        if slot=='idroid':
                            until=min(deadline,time.monotonic()+2.)
                            while not (state.get('idroid') and (state.get('rendered') or {}).get('idroid_device_tracked')) and time.monotonic()<until:
                                time.sleep(.10)
                                state=live.observe(native=True)
                        rendered=state.get('rendered') or {}
                        if override and not (rendered.get('body_tracking') or {}).get('simulated'):
                            raise BotFault('Body tracking changed before '+slot+' handoff')
                        if equipment:
                            selected=_receiver_ready(state,equipment)
                        elif slot=='binocular':
                            selected=rendered.get('binocular_held')
                        else:
                            selected=state.get('idroid') and rendered.get('idroid_device_tracked')
                            live.release()
                        if policy.get('full_body') is True and not (rendered.get('full_body_requested') and (rendered.get('full_body') or {}).get('valid')):
                            raise BotFault('Fitted body was unavailable at the '+slot+' handoff')
                        if inspect_holster and 'field_sidearm_mesh' in rendered:
                            raise BotFault('Stowed sidearm was still drawn at native handoff')
                        if not selected:
                            raise BotFault('Native handoff unconfirmed for '+slot)
                        eyes=[] if filming else live.capture('field-draw-'+slot,static_grips=side=='right')
                        results.append({'slot':slot,'phase':'draw','eyes':eyes})
                        if equipment and policy.get('manual_reload') is True:
                            _inspect_reload(live,frame,move,results,slot,equipment,policy)
                    except (KeyError,BotFault) as error:
                        results.append({'slot':slot,'phase':'failed','error':str(error)})
                    finally:
                        live.release()
                        if slot=='idroid' and live.observe().get('idroid'):
                            live.execute({'op':'action','name':'system.idroid','seconds':.12})
                        time.sleep(.25)
                    if slot=='sidearm' and policy.get('look_at_holster') and results[-1]['phase'] in ('draw','native-reload'):
                        until=min(deadline,time.monotonic()+3.)
                        while 'field_sidearm_mesh' not in frame() and time.monotonic()<until:
                            time.sleep(.10)
                        if 'field_sidearm_mesh' not in frame():
                            raise BotFault('Sidearm did not return after releasing Ready')
                        if filming:
                            free=shifted(initial['head_pose'],[.475,-.46,.08])
                            free['orientation']=initial['right_grip']['orientation']
                            move('right',free,.68,arc=[.052,-.022,.008],look=leaned)
                        else:
                            live.call('set_head_pose',{'base_space':'local',**leaned})
                            time.sleep(.25)
                            look_at_mount(key)
                        results.append({'slot':slot,'phase':'restowed','eyes':live.capture('field-sidearm-restowed')})
                        if filming:move(None,None,.68,look=initial['head_pose'])
                        else:live.call('set_head_pose',{'base_space':'local',**initial['head_pose']})
                failures=[row['slot']+' '+row['error'] for row in results if row['phase']=='failed']
                if failures:
                    raise BotFault('Fixed gear handoff failed ' + ' / '.join(failures))
                return {'status':'observed_draws','phases':results,'visual_acceptance':'requires_pixel_review'}
            slots=policy.get('slots',list(range(16)))
            if not isinstance(slots,list) or len(slots)>16 or any(type(i)!=int or not 0<=i<16 for i in slots):
                raise BotFault('Invalid pouch selection')
            inventory=live.observe(native=True)['native']
            entries=[]
            for i in slots:
                source=('support_weapon_' if i<8 else 'item_')+str(i%8)
                equipment=inventory.get(source)
                if type(equipment)!=int or initial.get('pouch_'+str(i)+'_id',0)!=equipment:
                    raise BotFault('Rendered compartment differs from MGSV inventory at '+source)
                if equipment:
                    entries.append((i,equipment))
            if not entries:
                raise BotFault('No occupied physical pouch was published by this outfit')
            belt_view=compose(initial['head_pose'],{'position':[0,0,0],'orientation':pointing([0,-1.,-.18])})
            live.call('set_head_pose',{'base_space':'local',**belt_view})
            time.sleep(.35)
            results.append({'phase':'mounted','eyes':live.capture('pouch-mounted')})
            head=compose(initial['head_pose'],{'position':[0,0,0],'orientation':pointing([0,-.60,-.80])})
            def inspect_entry(index,equipment,equip=False,throw_empty=False):
                side='right' if index<8 else 'left'
                live.call('set_head_pose',{'base_space':'local',**belt_view})
                time.sleep(.20)
                across=-.055 if side=='right' else .045
                inspect_pose=shifted(head,[across,.05,-.32])
                # Look across the palm. An extended wrist aimed straight away
                # from the eyes hides a grenade behind the sleeve in both eyes.
                inspect_pose['orientation']=mul(head['orientation'],[0,.70710678 if side=='right' else -.70710678,0,.70710678])
                reach_target('pouch_'+str(index),side)
                squeeze=[{'hand':side,'component':'Grip','value':1.}]
                live.input(squeeze,.12,lease_seconds=5.)
                time.sleep(.18)
                if frame().get('pouch_held_id')!=equipment:
                    raise BotFault('Contact did not acquire expected equipment '+str(equipment))
                results.append({'index':index,'id':equipment,'phase':'contact',
                                'eyes':live.capture(f'pouch-{index}-{equipment}-contact',static_grips=True)})
                grip=frame()[side+'_grip']
                lift=[start+(end-start)*.35 for start,end in zip(grip['position'],inspect_pose['position'])]
                live.input(squeeze,.12,lease_seconds=5.)
                move(side,{**grip,'position':lift},.18)
                time.sleep(.23)
                if frame().get('pouch_held_id')!=equipment:
                    raise BotFault('Item lost while clearing the compartment')
                results.append({'index':index,'id':equipment,'phase':'lift',
                                'eyes':live.capture(f'pouch-{index}-{equipment}-lift',static_grips=True)})
                live.call('set_head_pose',{'base_space':'local',**head})
                live.input(squeeze,.12,lease_seconds=5.)
                move(side,inspect_pose,.25)
                time.sleep(.32)
                angles=[('draw',[0,0,0,1]),('turn',[0,0,.76604444,.64278761])]
                if policy.get('inspect_small') is True:
                    angles.extend([('palm',[0,1,0,0]),('edge',[.70710678,0,0,.70710678])])
                if equipment in (451,483,484,485):
                    angles.append(('reverse',[1,0,0,0]))
                for label,rotation in angles:
                    live.input(squeeze,.12,lease_seconds=5.)
                    move(side,{**inspect_pose,'orientation':mul(inspect_pose['orientation'],rotation)},.15)
                    time.sleep(.20)
                    if frame().get('pouch_held_id')!=equipment:
                        raise BotFault('Item lost before inspection')
                    eyes=live.capture(f'pouch-{index}-{equipment}-{label}',static_grips=True)
                    if frame().get('pouch_held_id')!=equipment:
                        raise BotFault('Item lost during stereo capture')
                    results.append({'index':index,'id':equipment,'phase':label,'eyes':eyes})
                if throw_empty:
                    from .combat import fresh_rig
                    from .hand_throw import release_with_swing
                    from .recon import MarkerLog
                    from .motion import _blend
                    live.input(squeeze,.12,lease_seconds=5.)
                    start={'position':[.28,-.29,-.04],'orientation':[.5,0,0,.8660254]}
                    end={'position':[.25,-.14,-.60],'orientation':[.66913,0,0,.743145]}
                    move('right',start,.58,arc=[.08,.02,0],look=initial['head_pose'])
                    state,owner=fresh_rig(live)
                    if (state['native'].get('mission')!=30010 or not state['native'].get('not_alert')
                            or not state['native'].get('status_NORMAL_ACTION')
                            or index>=8 or equipment!=349 or state['rendered'].get('pouch_held_id')!=349):
                        raise BotFault('Pocket swing requires the held empty magazine in clear free roam')
                    result=release_with_swing(live,owner,MarkerLog(live.game/'mgs5vr.log'),
                        lambda t:move('right',_blend(start,end,t)),349)
                    results.append({'index':index,'phase':'pocket-throw',**result})
                    live.release()
                    return
                if not equip:
                    live.input(squeeze,.12,lease_seconds=5.)
                    live.call('set_head_pose',{'base_space':'local',**belt_view})
                    time.sleep(.20)
                    reach_target('pouch_'+str(index),side)
                live.release()
                time.sleep(.12)
                if frame().get('pouch_held_id'):
                    raise BotFault('Item did not return to its compartment')

            failures=[]
            if policy.get('select_nvg') is True:
                # This case restores the retail empty Item entry after the
                # comparison. A full pocket always remains a physical draw.
                original=inventory.get('item_cursor_candidate')
                target=next((i for i,id_ in entries if i>=8 and id_==492),None)
                if type(original)!=int or not 0<=original<8 or inventory.get('item_'+str(original))!=0 or target is None:
                    raise BotFault('Night vision comparison requires equipped goggles and an initially empty Item selection')
                def item_index():
                    return live.observe(native=True)['native'].get('item_cursor_candidate')
                try:
                    inspect_entry(target,492,True)
                    # Let both eyes settle after the native gain transition.
                    time.sleep(2.)
                    if item_index()!=target%8:
                        raise BotFault('Released NVGs did not select their retail Item index')
                    results.append({'phase':'native_nvg_selection','index':target%8,'eyes':live.capture('field-nvg-selected')})
                finally:
                    if item_index()!=original:
                        live.native.read('Player.SetCurrentSlot{slotType=PlayerSlotType.ITEM,subIndex='+str(original)+'} return "true"')
                        time.sleep(.4)
                    if item_index()!=original:
                        raise BotFault('Original empty Item selection was not restored')
                return {'status':'observed_item_selection','phases':results}
            if policy.get('select_support') is True:
                def current_support():
                    return live.native.read('return tostring(vars.currentSupportWeaponIndex)')[0]
                original=current_support()
                throw_empty=policy.get('throw_empty_mag') is True
                if throw_empty and not any(v['name']=='settings.hand_throw' and v['value']==1
                                           for v in live.bindings['settings']):
                    raise BotFault('Pocket swing requires the hand throw setting')
                target=next((i for i,id_ in entries if i<8 and i!=original and (not throw_empty or id_==349)),None)
                if target is None or type(original)!=int or 'pouch_'+str(original)+'_id' not in initial:
                    raise BotFault('A reversible Support selection requires two occupied entries')
                try:
                    inspect_entry(target,initial['pouch_'+str(target)+'_id'],True,throw_empty)
                    if current_support()!=target:
                        raise BotFault('Native Support subindex did not change to the released item')
                    results.append({'phase':'native_selection','index':target})
                finally:
                    live.release()
                    if current_support()!=original:
                        inspect_entry(original,initial['pouch_'+str(original)+'_id'],True)
                    if current_support()!=original:
                        raise BotFault('Native Support selection was not restored')
                return {'status':'observed_native_selection','phases':results}
            for index,equipment in entries:
                try:
                    inspect_entry(index,equipment)
                except BotFault as error:
                    live.release()
                    if time.monotonic()>=deadline or frame().get('pouch_'+str(index)+'_id')!=equipment:
                        raise
                    failures.append({'index':index,'id':equipment,'error':str(error)})
                    results.append({'phase':'failed',**failures[-1]})
                atomic_json(live.events.output/'pouch-draws.json',results)
            live.call('set_head_pose',{'base_space':'local',**belt_view})
            time.sleep(.25)
            results.append({'phase':'returned','eyes':live.capture('pouch-returned')})
            if failures:
                raise BotFault('Pouch checks failed for '+', '.join(str(f['index']) for f in failures))
        finally:
            try:
                live.release()
            finally:
                if override:
                    cleared,_=live.native.read('diagnostics:iobt-test:off')
                    if cleared.get('active') is not False:
                        raise BotFault('Could not release simulated body tracking')
            atomic_json(live.events.output/'pouch-draws.json',results)
    return {'status':'observed_draws','phases':results,'visual_acceptance':'requires_pixel_review'}


def inspect(live, seconds):
    deadline = time.monotonic() + min(seconds, 90.)
    result = {'status': 'running', 'phases': [], 'visual_acceptance': 'not_reviewed',
              'interaction_acceptance': 'not_tested', 'headset_acceptance': 'not_tested'}
    scene = None

    def observe():
        state = live.observe(native=True)
        if (time.monotonic() >= deadline or state.get('scene') not in ('cabin', 'gameplay')
                or (scene is not None and state['scene'] != scene)
                or any(state.get(k) is not False for k in ('pause', 'idroid', 'loading', 'demo', 'gamepad'))):
            raise BotFault('Body gear observation lost its bounded native scene')
        return state

    with preserved_tracking_poses(live):
        try:
            live.release()
            state = observe()
            scene = state['scene']
            head = live.text_result(live.call('get_head_pose', {'base_space': 'local'}))['pose']
            hands = [_controller_pose(live, side, kind, 'local')
                     for side in ('left', 'right') for kind in ('grip', 'aim')]
            for label, direction in (('front', [0., -.6, -1.]),
                                     ('belt', [0., -1., -.25]),
                                     ('left', [-.7, -.8, -.25]),
                                     ('right', [.7, -.8, -.25])):
                target = compose(head, {'position': [0., 0., 0.], 'orientation': pointing(direction)})
                live.call('set_head_pose', {'base_space': 'local', **target})
                for hand in hands:
                    live.call('set_controller_pose', hand)
                until = min(deadline, time.monotonic() + 6.)
                while True:
                    state = observe()
                    frame = state.get('rendered') or {}
                    pose = frame.get('head_pose') or {}
                    if (state.get('camera_active') and not state.get('camera_suspended')
                            and 0 <= state['now_ms'] - frame.get('sample_ms', -1000) < 150
                            and math.dist(pose.get('position', [999.]*3), target['position']) < .001
                            and abs(sum(a*b for a, b in zip(pose.get('orientation', []), target['orientation']))) > .99999):
                        break
                    if time.monotonic() >= until:
                        raise BotFault('Body gear head pose did not reach the rendered frame')
                    time.sleep(.05)
                result['phases'].append({'label': label, 'state': state,
                                         'eyes': live.capture('body-gear-' + label)})
                atomic_json(live.events.output / 'body-gear-progress.json', result)
            result['status'] = 'observed_body_gear'
        except Exception as error:
            result.update(status='failed', error=str(error))
            raise
        finally:
            live.release()
            atomic_json(live.events.output / 'body-gear-progress.json', result)
    return result


def inspect_camera_grab(live, seconds):
    """Touch/drift/grab/return only; no shutter, settings or inventory writes."""
    deadline = time.monotonic() + min(seconds, 60.)
    result = {'status': 'running', 'phases': [], 'headset_acceptance': 'not_tested'}

    def observe():
        state = live.observe()
        studio = (state.get('rendered') or {}).get('studio') or {}
        if (time.monotonic() >= deadline or state.get('scene') != 'gameplay'
                or any(state.get(k) is not False for k in ('pause', 'idroid', 'loading', 'demo', 'gamepad'))
                or not studio.get('available') or studio.get('cabin')):
            raise BotFault('Mounted camera test lost field ownership')
        return state, studio

    def move(pose):
        for kind in ('grip', 'aim'):
            live.call('set_controller_pose', {'hand': 'right', 'pose_type': kind, 'base_space': 'local', **pose})

    with preserved_tracking_poses(live):
        try:
            live.release()
            _, initial = observe()
            if initial.get('camera_hand') != -1:
                raise BotFault('Mounted camera test requires an unheld camera')
            for label, delay, expected in (('grace', .5, 1), ('expired', 1.2, -1)):
                _, studio = observe()
                mount = studio['camera']
                contact_until=min(deadline,time.monotonic()+4.)
                while True:
                    move(mount)
                    time.sleep(.1)
                    _, studio = observe()
                    if studio.get('camera_candidate_mask',0)&2:
                        mount=studio['camera']
                        break
                    if time.monotonic()>=contact_until:
                        raise BotFault('No confirmed contact with the current body camera mount')
                    mount=studio['camera']
                move(shifted(mount, [.173, 0., 0.]))
                time.sleep(delay)
                before, _ = observe()
                result['phases'].append({'label': label + '-before-grip', 'state': before})
                atomic_json(live.events.output / 'camera-grab-progress.json', result)
                live.input([{'hand': 'right', 'component': 'Grip', 'value': 1.}], .12, lease_seconds=3.)
                # input() starts an expiring lease; it does not wait for XR
                # polling or a new completed native skin publication.
                time.sleep(.2)
                state, studio = observe()
                result['phases'].append({'label': label, 'state': state,
                    'eyes': live.capture('camera-grab-' + label, static_grips=True)})
                if studio.get('camera_hand') != expected:
                    raise BotFault('Mounted camera ' + label + ' did not match expected ownership')
                live.release()
                time.sleep(.12)
                state, studio = observe()
                if studio.get('camera_hand') != -1:
                    raise BotFault('Released camera did not return')
                result['phases'].append({'label': label + '-released', 'state': state})
                move(shifted(mount, [.4, 0., 0.]))
                time.sleep(.1)
            result['status'] = 'observed_camera_grab_window'
        except Exception as error:
            result.update(status='failed', error=str(error))
            raise
        finally:
            live.release()
            atomic_json(live.events.output / 'camera-grab-progress.json', result)
    return result
