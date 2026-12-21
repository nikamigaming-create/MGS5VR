"""One bounded actual-game cassette, camera, note and board interaction loop."""
import math
import time
from .core import BotFault, atomic_json
from .live import rotate
from .combat import inverse, mul, pointing
from .motion import _blend
from .session import preserved_tracking_poses, _controller_pose
from .startup import advance_startup, wait_for_continue_rack


def compose(parent, child):
    offset=rotate(parent['orientation'],child['position'])
    return {'position':[a+b for a,b in zip(parent['position'],offset)],
            'orientation':mul(parent['orientation'],child['orientation'])}


def shifted(pose, offset):
    return compose(pose,{'position':offset,'orientation':[0.,0.,0.,1.]})


def inverse_pose(pose):
    q=inverse(pose['orientation'])
    return {'position':rotate(q,[-p for p in pose['position']]),'orientation':q}


def workbench(live, timeout=90., film=False, on_ready=None, source_film=False, cassette_closeup=False, camera_chapter=False):
    state=wait_for_continue_rack(live,advance_startup(live,timeout=timeout))
    ready_until=time.monotonic()+30.
    while not (state.get('opening_focus',{}).get('ready')
            and state.get('opening_bench',{}).get('layout',{}).get('verified')):
        if time.monotonic()>ready_until or state.get('scene')!='title':
            raise BotFault('The physical native cabin did not finish becoming ready')
        time.sleep(.1);state=live.observe()
    if state.get('opening_native_menu'):
        live.execute({'op':'action','name':'system.idroid'})
    until=time.monotonic()+5.
    while state.get('opening_native_menu') or not state.get('rendered',{}).get('studio',{}).get('available'):
        if time.monotonic()>until:raise BotFault('Optional prop mode did not open')
        time.sleep(.05);state=live.observe()
    if state.get('scene')!='title' or 3 in state.get('opening_focus',{}).get('actions',[]):
        raise BotFault('Workbench uses an unavailable GZ import tape; this title does not admit that safe case')
    # A requested source-eye/audio recording starts only after the native
    # workbench is ready and before the first scripted interaction. The
    # recorder independently verifies its first frame and fails closed.
    if on_ready:on_ready()
    captures=[];outcomes=[];started=time.monotonic()
    movie=None
    if film:
        if source_film:
            class SourceFilm:
                def __init__(self):self.takes=[];self.active=None
                def begin(self,name):
                    self.end();self.active={'name':name,'source':'native source eye before compositor','markers':[]}
                    self.mark('chapter-start')
                def mark(self,label):
                    if self.active is None:raise BotFault('Source film marker has no active chapter')
                    event=live.events.emit('source_film_marker',chapter=self.active['name'],label=label)
                    self.active['markers'].append({'label':label,'qpc_100ns':event.get('qpc_100ns')})
                def end(self):
                    if self.active is not None:self.takes.append(self.active);self.active=None
            movie=SourceFilm()
        else:
            from .cabin_film import CabinFilm
            movie=CabinFilm(live)
    aim_from_grip={}
    for hand in ('left','right'):
        grip=_controller_pose(live,hand,'grip','local')
        aim=_controller_pose(live,hand,'aim','local')
        aim_from_grip[hand]=compose(inverse_pose(grip),aim)
    def observe():
        s=live.observe()
        until=time.monotonic()+2.
        while s.get('scene')=='title' and not s.get('opening_focus',{}).get('ready'):
            # The extra native camera render can briefly outlive the title
            # publication's freshness window. Wait released of new actions;
            # do not replay the shutter or accept a different scene owner.
            if time.monotonic()>until:break
            time.sleep(.03);s=live.observe()
        if s.get('scene')!='title' or not s.get('opening_focus',{}).get('ready'):
            live.events.emit('workbench_owner_changed',state=s)
            raise BotFault('Native title ownership changed during the reversible workbench loop')
        return s
    def studio():
        value=(observe().get('rendered') or {}).get('studio') or {}
        if not value.get('available') or not value.get('cabin'):raise BotFault('Source-published studio is unavailable')
        return value
    def wait(predicate,label,seconds=5.):
        end=time.monotonic()+seconds
        while time.monotonic()<end:
            s=observe()
            if predicate(s):
                outcomes.append({'phase':label,'state':s})
                atomic_json(live.events.output/'workbench-progress.json',{'outcomes':outcomes,'captures':captures})
                return s
            time.sleep(.04)
        raise BotFault('Workbench did not observe '+label)
    def move(hand, target, seconds=.40):
        before=_controller_pose(live,hand,'grip','local');began=time.monotonic()
        if source_film and cassette_closeup:
            distance=math.dist(before['position'],target['position'])
            agreement=abs(sum(a*b for a,b in zip(before['orientation'],target['orientation'])))
            seconds=min(.95,max(.20,.14+distance*1.24,.12+.49*(1.-agreement)))
        elif movie:seconds=max(seconds,1.0 if source_film else .70)
        steps=6
        fraction=0.
        while fraction<1.:
            fraction=min(1.,max(.001,(time.monotonic()-began)/seconds)) if source_film else min(1.,fraction+1/steps)
            blend=fraction**3*(10.+fraction*(-15.+6.*fraction)) if source_film else fraction
            pose=_blend(before,target,blend)
            for kind,value in (('grip',pose),('aim',compose(pose,aim_from_grip[hand]))):
                live.call('set_controller_pose',{'hand':hand,'pose_type':kind,'base_space':'local',**value})
            if fraction<1.:time.sleep(.012 if source_film else seconds/steps)
    def aim_at(hand,target,seconds=.40):
        move(hand,compose(target,inverse_pose(aim_from_grip[hand])),seconds)
    def approach(target,offset=None):
        # Move the observer into ordinary arm reach before touching native
        # furniture. This is tracked room motion, never a two-meter arm.
        if offset is None:
            # The case is under the right wall. A fixed LOCAL +Z approach
            # repeatedly drove the tracked head through that wall as the
            # native sweep clipped the eye and shifted the tracking origin.
            # Stand on the aisle side in the actual cabin's current basis.
            space=studio()['room']
            x=compose(inverse_pose(space),target)['position'][0]
            offset=rotate(space['orientation'],[min(.0,.46-x),.32 if source_film else .48,.35])
        before=live.text_result(live.call('get_head_pose',{'base_space':'local'}))['pose']
        position=[a+b for a,b in zip(target['position'],offset)]
        end={'position':position,'orientation':pointing([a-b for a,b in zip(target['position'],position)])}
        delta=[a-b for a,b in zip(position,before['position'])]
        hands={hand:_controller_pose(live,hand,'grip','local') for hand in ('left','right')}
        def torso(pose):
            forward=rotate(pose['orientation'],[0.,0.,-1.])
            return {'position':pose['position'],'orientation':pointing([forward[0],0.,forward[2]])}
        if source_film:
            base=torso(before)
            relative={hand:compose(inverse_pose(base),p) for hand,p in hands.items()}
            destination=torso(end)
        steps=20 if source_film else 8
        for n in range(1,steps+1):
            fraction=n/steps
            if source_film:fraction=fraction*fraction*(3-2*fraction)
            live.call('set_head_pose',{'base_space':'local',**_blend(before,end,fraction)})
            for hand,original in hands.items():
                pose=(compose(_blend(base,destination,fraction),relative[hand]) if source_film else
                      {**original,'position':[a+b*fraction for a,b in zip(original['position'],delta)]})
                for kind,value in (('grip',pose),('aim',compose(pose,aim_from_grip[hand]))):
                    live.call('set_controller_pose',{'hand':hand,'pose_type':kind,'base_space':'local',**value})
            time.sleep(.06 if source_film else .04)
        time.sleep(.20)
        return end
    def rest(hand):
        head=live.text_result(live.call('get_head_pose',{'base_space':'local'}))['pose']
        forward=rotate(head['orientation'],[0.,0.,-1.])
        yaw=math.atan2(-forward[0],-forward[2])
        upright={**head,'orientation':[0.,math.sin(yaw/2),0.,math.cos(yaw/2)]}
        if not source_film:
            pose=shifted(upright,[-.24 if hand=='left' else .24,-.48,-.25])
            pose['orientation']=mul(pose['orientation'],[.5,0.,0.,.8660254])
            move(hand,pose,.25)
            return
        pose=shifted(upright,[-.23 if hand=='left' else .23,-.45,-.13])
        # Calibrate against the simulator's measured aim-to-grip orientation.
        # Pitching a grip as if it were an aim ray bends the virtual wrist.
        aim=mul(upright['orientation'],[-.16,0.,0.,.987117])
        pose['orientation']=mul(aim,inverse(aim_from_grip[hand]['orientation']))
        move(hand,pose,.25)
    def paper_grip(hand,body,photo=False):
        # Measure the current sheet relative to its input grip. The rendered
        # palm now has a separate corner pinch, like the camera side handle.
        rendered=observe()['rendered'];current=rendered['studio']
        paper=next(p for p in current['papers'] if p['hand']==(1 if hand=='right' else 0))
        pose=paper['field_pose'] if paper['field'] else compose(current['room'],paper['pose'])
        grip=_controller_pose(live,hand,'grip','local')
        attachment=compose(inverse_pose(grip),pose)
        return compose(body,inverse_pose(attachment))
    def hold(*channels):
        live.input([{'hand':hand,'component':component,'value':1.} for hand,component in channels],.1,lease_seconds=5.)
        time.sleep(.10)
    def camera_view(hand,head):
        # Rejoin the held camera to its actual tracked grip after the pickup
        # easing finishes; aim the lens at the cabin board rather than using
        # the controller's current orientation as a camera orientation.
        current=studio()
        grip=_controller_pose(live,hand,'grip','local')
        attachment=compose(inverse_pose(grip),current['camera'])
        target=compose(current['room'],current['board'])['position']
        camera=shifted(head,[.085 if hand=='right' else -.085,-.078,-.32])
        camera['orientation']=pointing([b-a for a,b in zip(camera['position'],target)])
        return compose(camera,inverse_pose(attachment))
    def return_camera(hand):
        # The two side grips are a palm-width off centre. Returning the
        # controller to the body centre parks the camera on the tape deck.
        current=studio()
        if current['camera_hand']!=(1 if hand=='right' else 0):
            raise BotFault('Camera grip was lost before the return')
        grip=_controller_pose(live,hand,'grip','local')
        target=compose(current['room'],current['camera_home'])
        correction=compose(inverse_pose(current['camera']),grip)
        move(hand,compose(target,correction))
        time.sleep(.15)
    def marker_grip(body):
        rendered=observe()['rendered'];current=rendered['studio']
        side='right' if current['marker_hand']==1 else 'left'
        tracking_from_native=compose(rendered['head_pose'],compose(
            {'position':[0.,0.,0.],'orientation':[0.,1.,0.,0.]},inverse_pose(rendered['native_pose'])))
        palm=compose(tracking_from_native,rendered[side+'_palm'])
        attachment=compose(inverse_pose(palm),compose(current['room'],current['marker']))
        return compose(body,inverse_pose(attachment))
    def checkpoint(label):
        # The operator acknowledgement precedes the engine/compositor consuming
        # a changed head pose. Require a fresh native publication of that pose.
        target=live.text_result(live.call('get_head_pose',{'base_space':'local'}))['pose']
        stable_since=None;last_tracking=0;deadline=time.monotonic()+5.
        while time.monotonic()<deadline:
            rendered=observe().get('rendered') or {};actual=rendered.get('head_pose') or {}
            q=actual.get('orientation',[]);position=actual.get('position',[])
            matched=(len(q)==4 and len(position)==3
                and sum((a-b)**2 for a,b in zip(position,target['position']))<.000025
                and abs(sum(a*b for a,b in zip(q,target['orientation'])))>.9999)
            tracking=rendered.get('tracking_sequence',0)
            if matched and tracking>last_tracking:
                stable_since=stable_since or time.monotonic()
                if time.monotonic()-stable_since>.45:break
            else:stable_since=None
            last_tracking=tracking;time.sleep(.05)
        else:raise BotFault('The submitted head pose did not settle before '+label)
        if movie:
            movie.mark(label);time.sleep(1.25)
            if source_film and not live.held:captures.extend(live.capture(label,static_grips=True))
        else:captures.extend(live.capture(label,static_grips=True))
    anchor_deadline=time.monotonic()+5.
    while 'opening_position' not in state or 'opening_orientation' not in state:
        if time.monotonic()>anchor_deadline:raise BotFault('Opening anchor did not publish before take')
        time.sleep(.05);state=observe()
    anchor={'position':state['opening_position'],'orientation':state['opening_orientation']}
    layout=state.get('opening_bench',{}).get('layout',{})
    if not layout.get('verified'):raise BotFault('The actual native seat anchor is unavailable')
    with preserved_tracking_poses(live):
        def shoot_cassette():
            nonlocal anchor,layout
            hand="left" if cassette_closeup else "right"
            side=0 if cassette_closeup else 1
            live.release()
            seat=compose(anchor,layout['seat'])
            head=live.text_result(live.call('get_head_pose',{'base_space':'local'}))['pose']
            gaze=pointing([b-a for a,b in zip(head['position'],seat['position'])])
            live.call('set_head_pose',{'base_space':'local','position':head['position'],'orientation':gaze})
            if movie:movie.begin('cassette-insert-and-eject')
            checkpoint('native-seat-workbench')
            tape=observe()['opening_bench']['tapes'][1]
            tape_pose={'position':tape['position'],'orientation':tape['orientation']}
            home=compose(anchor,tape_pose)
            if cassette_closeup:
                rest('left');rest('right')
                # One seated viewpoint on the open (positive Z) side of the
                # native cushion. The tape is by the left shoulder and the
                # deck is to its right. Looking over never moves the seat.
                station=shifted(seat,[.09,.46,.265])['position']
                def look_from_aisle(prop):
                    offset=[a-b for a,b in zip(station,prop['position'])]
                    return approach(prop,offset)
                head=look_from_aisle(home)
                rest('left');rest('right')
                movie.mark('read-cassette-on-rack');time.sleep(1.6)
            else:
                head=approach(home)
            s=observe();anchor={'position':s['opening_position'],'orientation':s['opening_orientation']}
            tape=s['opening_bench']['tapes'][1]
            home=compose(anchor,{'position':tape['position'],'orientation':tape['orientation']})
            grip_target=home
            if cassette_closeup:
                forward=rotate(head['orientation'],[0.,0.,-1.])
                heading=pointing([forward[0],0.,forward[2]])
                def seated_grip(position,pitch):
                    aim=mul(heading,[math.sin(pitch/2),0.,0.,math.cos(pitch/2)])
                    return {'position':position,'orientation':mul(aim,inverse(aim_from_grip[hand]['orientation']))}
                edge=min((shifted(home,p) for p in ((-.045,0.,0.),(.045,0.,0.),(0.,-.027,0.),(0.,.027,0.))),
                         key=lambda edge:math.dist(edge['position'],station))
                grip_target=seated_grip(edge['position'],-.40)
            move(hand,grip_target);hold((hand,'Grip'))
            wait(lambda s:s['opening_bench']['tapes'][1]['hand']==side,'tape-picked-up')
            grip_from_tape={'position':[0.,0.,0.],'orientation':[0.,0.,0.,1.]}
            if cassette_closeup:
                current=observe();t=current['opening_bench']['tapes'][1]
                anchor={'position':current['opening_position'],'orientation':current['opening_orientation']}
                tape=compose(anchor,{'position':t['position'],'orientation':t['orientation']})
                grip=_controller_pose(live,hand,'grip','local')
                grip_from_tape=compose(inverse_pose(tape),grip)
                # Keep the edge contact as the printed face turns toward the eye.
                # Use the measured tape-to-hand offset throughout the close-up.
                chest={'position':head['position'],'orientation':heading}
                # Bring the tape up on the same side as the reaching arm.
                carry=shifted(chest,[-.062,-.23,-.265])
                carry['orientation']=pointing([a-b for a,b in zip(carry['position'],head['position'])])
                flipped=compose(carry,{'position':[0.,0.,0.],'orientation':[0.,0.,1.,0.]})
                neutral=seated_grip(carry['position'],-.12)['orientation']
                def comfort(target):
                    q=compose(target,grip_from_tape)['orientation']
                    return abs(sum(a*b for a,b in zip(q,neutral)))
                face=max((carry,flipped),key=comfort)
                move(hand,compose(face,grip_from_tape));hold((hand,'Grip'))
                movie.mark('cassette-face-in-hand')
                inspect=compose(face,{'position':[.021,.018,.024],'orientation':[0.,.106,0.,.994366]})
                move(hand,compose(inspect,grip_from_tape))
                time.sleep(.59);hold((hand,'Grip'))
            else:
                lifted={'position':[home['position'][0],home['position'][1]+.17,home['position'][2]],'orientation':home['orientation']}
                move(hand,lifted);live.release();time.sleep(1.7)
                dropped=wait(lambda s:s['opening_bench']['tapes'][1]['hand']<0,'tape-released-and-settled')
                checkpoint('tape-on-native-seat')
                t=dropped['opening_bench']['tapes'][1]
                move(hand,compose(anchor,{'position':t['position'],'orientation':t['orientation']}));hold((hand,'Grip'))
                wait(lambda s:s['opening_bench']['tapes'][1]['hand']==side,'dropped-tape-recovered')
            slot=compose(anchor,layout['slot'])
            if cassette_closeup:
                hold((hand,'Grip'))
                # Step alongside the deck with the tape, leaving room for
                # the bionic forearm between the eye and the work surface.
                station=shifted(seat,[.415,.535,.184])['position']
                head=look_from_aisle(slot)
                s=observe()
                anchor={'position':s['opening_position'],'orientation':s['opening_orientation']}
                layout=s['opening_bench']['layout'];slot=compose(anchor,layout['slot'])
                if math.dist(station,slot['position'])>.78:
                    raise BotFault('Deck is beyond a seated reach from the aisle')
                # The carrier accepts either end of a cassette. Take the
                # orientation closest to the acquired grip to spare the wrist.
                other=compose(slot,{'position':[0.,0.,0.],'orientation':[0.,0.,1.,0.]})
                current=_controller_pose(live,hand,'grip','local')['orientation']
                def alignment(p):
                    q=compose(p,grip_from_tape)['orientation']
                    return abs(sum(a*b for a,b in zip(q,current)))
                reverse=alignment(other)>alignment(slot)
                if reverse:slot=other
            elif source_film:
                for attempt in range(2):
                    normal=rotate(slot['orientation'],[0.,0.,1.])
                    hold((hand,'Grip'))
                    head=approach(slot,[normal[0]*.38,normal[1]*.38+.08,normal[2]*.38])
                    s=observe()
                    if s['opening_bench']['tapes'][1]['hand']!=side:raise BotFault('Cassette grip lost during framing')
                    anchor={'position':s['opening_position'],'orientation':s['opening_orientation']}
                    layout=s['opening_bench']['layout'];slot=compose(anchor,layout['slot'])
                    d=[a-b for a,b in zip(s['rendered']['head_pose']['position'],slot['position'])]
                    distance=math.sqrt(sum(x*x for x in d));normal=rotate(slot['orientation'],[0.,0.,1.])
                    facing=sum(a*b for a,b in zip(d,normal))/distance if distance else -1.
                    live.events.emit('cassette_framing',attempt=attempt+1,distance=distance,facing=facing)
                    if .30<distance<.75 and facing>.5:break
                else:raise BotFault('Cassette face could not be framed at a reachable distance')
            else:
                head=approach(slot)
                s=observe();anchor={'position':s['opening_position'],'orientation':s['opening_orientation']}
                layout=s['opening_bench']['layout'];slot=compose(anchor,layout['slot'])
            for height in (.12,.05,0.):
                move(hand,compose(shifted(slot,[0.,0.,height]),grip_from_tape))
                hold((hand,'Grip'))
            if cassette_closeup:
                # Align the cassette itself. The rendered hand may settle at a
                # different offset after moving from the rack to the deck.
                for _ in range(5):
                    sample=observe();bench=sample['opening_bench'];t=bench['tapes'][1]
                    if t['hand']!=side:raise BotFault('Lost the cassette before seating')
                    anchor={'position':sample['opening_position'],'orientation':sample['opening_orientation']}
                    actual=compose(anchor,{'position':t['position'],'orientation':t['orientation']})
                    slot=compose(anchor,bench['layout']['slot'])
                    if reverse:slot=compose(slot,{'position':[0.,0.,0.],'orientation':[0.,0.,1.,0.]})
                    delta=math.dist(actual['position'],slot['position'])
                    live.events.emit('cassette_alignment',state=t['state'],distance=delta)
                    if delta<.009:break
                    grip=_controller_pose(live,hand,'grip','local')
                    move(hand,compose(slot,compose(inverse_pose(actual),grip)),.35)
                    hold((hand,'Grip'))
                else:raise BotFault('Held tape did not reach the open carrier')
            live.release();time.sleep(.45)
            wait(lambda s:s['opening_bench']['inserted']==1,'tape-seated-without-native-import')
            rest(hand)
            checkpoint('player-tape-seated')
            if movie:movie.mark('touch-eject')
            live.release()
            target=compose(anchor,layout['eject'])
            move(hand,shifted(target,[0.,.08,0.]))
            for _ in range(8):
                sample=observe().get('rendered') or {}
                if not sample.get(hand+'_index_tip_tracked'):
                    raise BotFault('Rendered index fingertip is unavailable for physical eject')
                tip=sample[hand+'_index_tip_local']['position']
                delta=[a-b for a,b in zip(target['position'],tip)]
                if math.dist(tip,target['position'])<.006:break
                grip=_controller_pose(live,hand,'grip','local')
                move(hand,{**grip,'position':[a+b for a,b in zip(grip['position'],delta)]},seconds=.2)
            else:raise BotFault('Index fingertip could not reach the physical eject button')
            time.sleep(.50)
            ejected=wait(lambda s:s['opening_bench']['inserted']==-1,'tape-ejected')
            presented=wait(lambda s:s['opening_bench']['tapes'][1]['state']==6,'ejected-tape-supported-in-carrier')
            position=presented['opening_bench']['tapes'][1]['position']
            time.sleep(.75)
            retained=observe()['opening_bench']['tapes'][1]
            if retained['state']!=6 or math.dist(position,retained['position'])>.002:
                raise BotFault('Ejected cassette fell or drifted out of its carrier')
            rest(hand);checkpoint('player-lid-open-cassette-presented')
            if movie:movie.mark('tape-ejected');time.sleep(1.)
            t=retained
            pickup=compose(anchor,{'position':t['position'],'orientation':t['orientation']})
            move(hand,{**pickup,'position':[pickup['position'][0],pickup['position'][1]+.15,pickup['position'][2]]})
            # Keep fingers open while passing other objects on the case.
            move(hand,pickup)
            hold((hand,'Grip'))
            wait(lambda s:s['opening_bench']['tapes'][1]['hand']==side,'ejected-tape-recovered')
            move(hand,{'position':[home['position'][0],home['position'][1]+.06,home['position'][2]],'orientation':home['orientation']})
            live.release();time.sleep(.40)
            if cassette_closeup:
                wait(lambda s:all(t['state'] not in (4,5,6) for t in s['opening_bench']['tapes']),
                     'carrier-clear-for-continue')
                movie.end()
                return {'status':'observed_cassette_insert_eject','outcomes':outcomes,'captures':captures,
                        'film':movie.takes,'visual_acceptance':'pending_both_eye_review'}
        def shoot_camera():
            if movie:movie.begin('instant-camera-and-polaroid')
            camera=studio()['camera'];head=approach(camera)
            camera=studio()['camera']
            move('right',shifted(camera,[.05,-.025,0.]));hold(('right','Grip'))
            wait(lambda s:s['rendered']['studio']['camera_hand']==1,'physical-camera-grabbed')
            if movie:time.sleep(.4);hold(('right','Grip'))
            if source_film:
                # The board is over the photographer's left shoulder at the
                # workbench. Turn to face it before raising the camera.
                current=studio()
                framed=compose(current['room'],current['board'])
                offset=[a-b for a,b in zip(head['position'],framed['position'])]
                hold(('right','Grip'))
                head=approach(framed,offset)
                hold(('right','Grip'))
            camera_target=camera_view('right',head) if movie else shifted(head,[.16,-.10,-.42])
            if movie:movie.mark('camera-shutter')
            previous_photo=studio()['photo']
            move('right',camera_target);hold(('right','Grip'),('right','Trigger'))
            printed=wait(lambda s:s['rendered']['studio']['photo']>previous_photo,'camera-native-scene-printed',seconds=8.)
            printed_photo=printed['rendered']['studio']['photo']
            live.release(keep=(('right','Grip',None),));rest('left');checkpoint('camera-live-view-and-print')
            grip=_controller_pose(live,'right','grip','local')
            camera=studio()['camera']
            attachment=compose(inverse_pose(grip),camera)
            # Turn the lens toward the viewer with the handle on the
            # forearm side. A full 180 degree wrist flip reverses the
            # handle and forces the emerging print through the elbow.
            # With the photographer facing the subject the right handle
            # must arc *away* from the eye to show the emerging print.
            turn=.8660254 if source_film else -.8660254
            front={**camera,'orientation':mul(camera['orientation'],[0.,turn,0.,.5])}
            move('right',compose(front,inverse_pose(attachment)));hold(('right','Grip'))
            checkpoint('instant-camera-front-and-side-grip')
            move('right',grip);hold(('right','Grip'))
            if source_film:
                current=studio()
                home=compose(current['room'],current['camera_home'])
                hold(('right','Grip'))
                head=approach(home)
                hold(('right','Grip'))
            return_camera('right')
            live.release();time.sleep(.30)
            rest('right')
            if not camera_chapter:
                camera=studio()['camera'];head=approach(camera)
                # Keep the hand open while it travels across the table: a loose
                # print can otherwise be picked up before the hand reaches the camera.
                live.release()
                move('left',studio()['camera'])
                hold(('left','Grip'))
                picked=studio()
                if any(p['hand']==0 for p in picked['papers']) or picked['marker_hand']==0:
                    raise BotFault('Left hand acquired another object at camera contact')
                wait(lambda s:s['rendered']['studio']['camera_hand']==0,'left-camera-grip-before-contact')
                previous_photo=studio()['photo']
                if movie:time.sleep(.4);hold(('left','Grip'))
                move('left',camera_view('left',head) if movie else shifted(head,[-.16,-.10,-.42]))
                hold(('left','Grip'),('left','Trigger'))
                printed=wait(lambda s:s['rendered']['studio']['photo']>previous_photo,'left-camera-native-scene-printed',seconds=8.)
                printed_photo=printed['rendered']['studio']['photo']
                live.release(keep=(('left','Grip',None),))
                checkpoint('left-camera-live-view-and-print')
                return_camera('left')
                live.release();time.sleep(.30);rest('left')
            if not movie:
                current=studio()
                room=current['room']
                existing_note_ids={p['id'] for p in current['papers'] if not p['photo']}
                if any(not p['photo'] and not p['pinned'] for p in current['papers']):
                    raise BotFault('Workbench note test would rewrite an existing note; collection preserved')
                note_home=compose(room,current['notes_home'])
                head=approach(note_home)
                # Moving the observer can republish the cabin in a new pose.
                # Rejoin the notepad to the fresh room.
                current=studio();room=current['room']
                note_home=compose(room,current['notes_home'])
                hold(('right','Grip'))
                move('right',note_home)
                # Persistent loose prints can cover the notepad after earlier
                # physical runs. Move an encountered print aside through the same
                # grip/release path; never delete or rewrite the collection.
                for _ in range(3):
                    acquired=wait(lambda s:any(p['hand']==1 for p in s['rendered']['studio']['papers']),
                                  'notepad-contact-acquired')
                    held_paper=next(p for p in acquired['rendered']['studio']['papers'] if p['hand']==1)
                    if not held_paper['photo']:break
                    move('right',compose(studio()['room'],{'position':[.20,-2.0,-1.10],'orientation':[0.,0.,0.,1.]}))
                    live.release();time.sleep(.25)
                    current=studio()
                    move('right',compose(current['room'],current['notes_home']))
                    hold(('right','Grip'))
                right_note=wait(lambda s:any(p['hand']==1 and not p['photo'] for p in s['rendered']['studio']['papers']),
                                'right-sticky-note-grip-before-contact')
                right_note_id=next(p['id'] for p in right_note['rendered']['studio']['papers'] if p['hand']==1 and not p['photo'])
                if right_note_id in existing_note_ids:
                    raise BotFault('Workbench acquired an existing note; refusing to rewrite it')
                move('right',paper_grip('right',shifted(head,[.12,-.18,-.45])))
                checkpoint('right-hand-sticky-note')
                move('right',paper_grip('right',note_home))
                live.release()
                wait(lambda s:any(p['id']==right_note_id and p['hand']<0 for p in s['rendered']['studio']['papers']),
                     'right-sticky-note-released')
                rest('right')
                current=studio();note_home=compose(current['room'],next(p for p in current['papers'] if p['id']==right_note_id)['pose'])
                head=approach(note_home)
                current=studio();room=current['room'];note_home=compose(room,next(p for p in current['papers'] if p['id']==right_note_id)['pose'])
                move('left',note_home);hold(('left','Grip'))
                picked=wait(lambda s:any(p['hand']==0 and not p['photo'] for p in s['rendered']['studio']['papers']),'sticky-note-peeled')
                note=next(p for p in picked['rendered']['studio']['papers'] if p['hand']==0 and not p['photo'])
                note_id=note['id']
                if note_id!=right_note_id or note_id in existing_note_ids:
                    raise BotFault('Workbench did not reacquire its own new note; refusing to rewrite it')
                note_pose=shifted(head,[-.10,-.18,-.45])
                move('left',paper_grip('left',note_pose));hold(('left','Grip'))
                aim_at('right',shifted(note_pose,[0.,0.,.25]));hold(('left','Grip'),('right','Trigger'))
                wait(lambda s:s['rendered']['studio']['editor']==note_id,'vr-note-keyboard-opened')
                live.release(keep=(('left','Grip',None),))
                keys=['Q','W','E','R','T','Y','U','I','O','P','7','A','S','D','F','G','H','J','K','L','8','9',
                      'Z','X','C','V','B','N','M','.',',','5','6','SPACE','BACK','CLEAR','DONE','0','1','2','3','4','-','TRASH']
                for letter in ('CLEAR','T','A','P','E','DONE'):
                    current=studio();key=keys.index(letter)
                    target=compose(current['room'],shifted(current['keyboard'],[(key%11-5)*.045,(.5-key//11)*.045,.25]))
                    aim_at('right',target,.15);hold(('left','Grip'),('right','Trigger'))
                    live.release(keep=(('left','Grip',None),));time.sleep(.08)
                typed=wait(lambda s:any(p['id']==note_id and p['text']=='TAPE' for p in s['rendered']['studio']['papers']),'sharpie-note-caption')
                marker_pose=compose(room,typed['rendered']['studio']['marker'])
                move('right',marker_pose);hold(('left','Grip'),('right','Grip'))
                wait(lambda s:s['rendered']['studio']['marker_hand']==1,'physical-marker-grabbed')
                for dx in (-.020,-.010,0.,.010,.020):
                    move('right',marker_grip(shifted(note_pose,[dx,-.025,.08])),.12)
                    hold(('left','Grip'),('right','Grip'),('right','Trigger'))
                live.release(keep=(('left','Grip',None),('right','Grip',None)))
                wait(lambda s:any(p['id']==note_id and p['strokes']>0 for p in s['rendered']['studio']['papers']),'freehand-marker-stroke')
                checkpoint('marker-tip-and-grip-writing-pose')
                move('right',marker_grip(compose(room,studio()['marker_home'])))
                live.release(keep=(('left','Grip',None),))
                board=studio()['board']
                board_note=compose(room,shifted(board,[-.09,0.,.006]))
                board_world=compose(room,board)
                normal=rotate(board_world['orientation'],[0.,0.,1.])
                # The native seated shoulder can be 25 cm behind the eye.
                # Put the sheet within bent-arm reach of the board instead
                # of asking the bionic hand to span almost 80 cm.
                head=approach(board_world,[n*.39+(.10 if i==1 else 0.) for i,n in enumerate(normal)])
                room=studio()['room'];board_world=compose(room,board)
                board_note=compose(room,shifted(board,[-.09,0.,.006]))
                gaze=pointing([b-a for a,b in zip(head['position'],board_world['position'])])
                live.call('set_head_pose',{'base_space':'local','position':head['position'],'orientation':gaze})
                rest('right')
                hold(('left','Grip'));move('left',paper_grip('left',compose(room,shifted(board,[-.09,0.,.065]))))
                checkpoint('note-held-in-front-of-native-board')
                hold(('left','Grip'));move('left',paper_grip('left',board_note));live.release();time.sleep(.12)
                wait(lambda s:any(p['id']==note_id and p['pinned'] for p in s['rendered']['studio']['papers']),'note-attached-to-native-board')
            else:
                movie.begin('attach-photo-to-wall')
                current=studio();room=current['room'];board=current['board']
                board_world=compose(room,board)
                normal=rotate(board_world['orientation'],[0.,0.,1.])
            photo=next((p for p in studio()['papers'] if p['photo']==printed_photo),None)
            if photo is None:raise BotFault('The photo just printed is no longer available for placement')
            head=approach(compose(room,photo['pose']))
            room=studio()['room']
            photo=next(p for p in studio()['papers'] if p['id']==photo['id'])
            move('left',compose(room,photo['pose']));hold(('left','Grip'))
            wait(lambda s:any(p['id']==photo['id'] and p['hand']==0 for p in s['rendered']['studio']['papers']),'polaroid-picked-up')
            if movie:movie.mark('polaroid-in-hand')
            head=approach(board_world,[n*.39+(.10 if i==1 else 0.) for i,n in enumerate(normal)])
            room=studio()['room'];board_world=compose(room,board)
            # Avoid silently placing a new print on top of an existing paper.
            # Board and paper poses are both room-local here.
            occupied=[]
            for paper in studio()['papers']:
                if paper['pinned']:
                    local=compose(inverse_pose(board),paper['pose'])['position']
                    half=(.044,.0535) if paper['photo'] else (.038,.038)
                    occupied.append((local,half))
            locations=((.09,0.),(0.,.14),(0.,-.14),(-.13,.14),(.13,.14),(-.13,-.14),(.13,-.14),(-.09,0.))
            placement=next(((x,y) for x,y in locations if all(
                abs(x-p[0])>=.044+h[0]+.005 or abs(y-p[1])>=.0535+h[1]+.005
                for p,h in occupied)),None)
            if placement is None:raise BotFault('No clear board space for the printed photo')
            hold(('left','Grip'));move('left',paper_grip('left',compose(room,shifted(board,[*placement,.006])),True))
            live.release();time.sleep(.12)
            wait(lambda s:any(p['id']==photo['id'] and p['pinned'] for p in s['rendered']['studio']['papers']),'polaroid-attached-to-native-board')
            board_world=compose(room,board)
            gaze=pointing([b-a for a,b in zip(head['position'],board_world['position'])])
            live.call('set_head_pose',{'base_space':'local','position':head['position'],'orientation':gaze})
            rest('left');rest('right')
            checkpoint('native-board-polaroid' if movie else 'native-board-polaroid-and-sharpie-note')
            if not movie:
                current=studio();marker_world=compose(current['room'],current['marker'])
                approach(marker_world);current=studio()
                move('left',compose(current['room'],current['marker']));hold(('left','Grip'))
                wait(lambda s:s['rendered']['studio']['marker_hand']==0,'left-marker-grabbed')
                current=studio();paper=next(p for p in current['papers'] if p['id']==note_id)
                paper_world=compose(current['room'],paper['pose'])
                # With the native seated shoulders 25 cm behind the eye,
                # a 55 cm viewing distance leaves the pen well short of the
                # wall. Lean in and put the left shoulder in line with the note.
                approach(paper_world,rotate(paper_world['orientation'],[.10,.11,.29]))
                current=studio();paper=next(p for p in current['papers'] if p['id']==note_id)
                stroke_count=paper['strokes'];paper_world=compose(current['room'],paper['pose'])
                for dx in (-.020,-.010,0.,.010,.020):
                    move('left',marker_grip(shifted(paper_world,[dx,.01,.08])),.12)
                    hold(('left','Grip'),('left','Trigger'))
                live.release(keep=(('left','Grip',None),))
                wait(lambda s:any(p['id']==note_id and p['strokes']>stroke_count for p in s['rendered']['studio']['papers']),
                     'left-marker-board-stroke')
                checkpoint('left-marker-tip-and-grip-writing-pose')
                current=studio();approach(compose(current['room'],current['marker_home']))
                move('left',marker_grip(compose(studio()['room'],studio()['marker_home'])));live.release()
            if movie:movie.end()
            return {'status':'observed_workbench_loop','outcomes':outcomes,'captures':captures,
                    'film':movie.takes if movie else None,
                    'elapsed_seconds':time.monotonic()-started,'visual_acceptance':'pending_both_eye_review'}
        try:
            if not camera_chapter:
                tape_result=shoot_cassette()
                if tape_result:return tape_result
            return shoot_camera()
        finally:
            live.release()
            if movie:movie.end()


def inspect_persisted_board(live, timeout=90.):
    """Read and view the saved physical board after a fresh game launch."""
    state=wait_for_continue_rack(live,advance_startup(live,timeout=timeout))
    ready_until=time.monotonic()+30.
    while not ((state.get('rendered') or {}).get('studio',{}).get('available')
            and (state.get('rendered') or {}).get('studio',{}).get('cabin')):
        if time.monotonic()>ready_until or state.get('scene')!='title':
            raise BotFault('The restarted native cabin did not finish becoming ready')
        time.sleep(.1);state=live.observe()
    saved=(state.get('rendered') or {}).get('studio') or {}
    papers=[p for p in saved.get('papers',[]) if p['pinned']]
    if not saved.get('cabin') or len(papers)<2:
        raise BotFault('The restarted cabin did not restore its note and Polaroid')
    with preserved_tracking_poses(live):
        try:
            live.release()
            for _ in range(2):
                studio=live.observe()['rendered']['studio']
                board=compose(studio['room'],studio['board'])
                normal=rotate(board['orientation'],[0.,0.,1.])
                position=[p+n*.65+(.12 if i==1 else 0.) for i,(p,n) in enumerate(zip(board['position'],normal))]
                head={'position':position,'orientation':pointing([a-b for a,b in zip(board['position'],position)])}
                live.call('set_head_pose',{'base_space':'local',**head,'duration_seconds':.5})
                time.sleep(.75)
            for hand,side in (('left',-1),('right',1)):
                grip=shifted(head,[side*.24,-.45,-.20])
                for kind in ('grip','aim'):
                    live.call('set_controller_pose',{'hand':hand,'pose_type':kind,'base_space':'local',**grip})
            time.sleep(.75)
            state=live.observe();current=state['rendered']['studio']
            restored=[p for p in current['papers'] if p['pinned']]
            if restored!=papers or current['camera_hand']>=0 or current['marker_hand']>=0:
                raise BotFault('The restored board changed during its read-only viewing check')
            return {'status':'observed_persisted_board','papers':restored,
                    'captures':live.capture('restored-native-board',static_grips=True),
                    'visual_acceptance':'pending_both_eye_review'}
        finally:
            live.release()
