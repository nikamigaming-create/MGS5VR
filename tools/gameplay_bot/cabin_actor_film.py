"""Frame the realized ACC animals and operate the physical hand path."""
import math
import time

from .cabin_workbench import compose, inverse_pose
from .combat import pointing
from .core import BotFault
from .session import _controller_pose, preserved_tracking_poses


def shoot(live, subject, stroke=False):
    def state():
        s=live.observe(native=True)
        if s['scene']!='cabin' or s['native']['mission'] not in (40010,40020,40050) or s['menu']:
            raise BotFault('The interactive ACC is required')
        return s['rendered']
    def animals():
        if subject=='dog':
            d=live.native.read('inspect-animal-touch')[0]
            if not d.get('dog') or not all(isinstance(d.get(k),list) for k in ('bone5','bone26')):
                raise BotFault('No positioned native D-Dog in this cabin')
            return d, [a*.7+b*.3 for a,b in zip(d['bone5'],d['bone26'])]
        d=live.native.read('inspect-small-animals')[0]
        rows=d.get('rats',[])
        if {r.get('id') for r in rows}!={0,1} or {r.get('id') for r in d.get('cabin',[])}!={0,1}:
            raise BotFault('Two realized cabin rats are required')
        return d, [sum(r['position'][i] for r in rows)/2 for i in range(3)]
    def joined(f):
        return compose(f['head_pose'],compose({'position':[0,0,0],'orientation':[0,1,0,0]},inverse_pose(f['native_pose'])))
    def position(join,p):
        return compose(join,{'position':p,'orientation':[0,0,0,1]})['position']
    with preserved_tracking_poses(live):
        try:
            live.release()
            for _ in range(3):
                frame=state();data,point=animals()
                join=joined(frame);target=position(join,point)
                camera=frame['head_pose']['position']
                dx,dz=camera[0]-target[0],camera[2]-target[2]
                distance=math.hypot(dx,dz)
                if distance<.03:dx,dz,distance=0.,1.,1.
                if subject=='dog':
                    muzzle=position(join,data['bone5'])
                    rump=position(join,data['bone26'])
                    lateral=[rump[2]-muzzle[2],muzzle[0]-rump[0]]
                    scale=.62/max(.001,math.hypot(*lateral))
                    if lateral[0]*dx+lateral[1]*dz<0:scale=-scale
                    end=[target[0]+scale*lateral[0],target[1]+.26,target[2]+scale*lateral[1]]
                else:
                    end=[target[0]+.84*dx/distance,target[1]+.56,target[2]+.84*dz/distance]
                delta=[b-a for a,b in zip(camera,end)];length=math.dist(camera,end)
                if length>2.4:raise BotFault('Animal outside the reachable cabin seating area')
                end=[a+d*min(1.,.40/max(.001,length)) for a,d in zip(camera,delta)]
                orient=pointing([t-h for t,h in zip(target,end)])
                for hand in ('left','right'):
                    for kind in ('grip','aim'):
                        original=_controller_pose(live,hand,kind,'local')
                        p=[v+b-a for v,a,b in zip(original['position'],camera,end)]
                        live.call('set_controller_pose',{'hand':hand,'pose_type':kind,'base_space':'local',
                                  **original,'position':p,'duration_seconds':.85})
                live.call('set_head_pose',{'base_space':'local','position':end,'orientation':orient,'duration_seconds':.85})
                time.sleep(1.0)
                if length<.04:break
            frame=state();data,point=animals()
            eyes=live.capture('native-'+subject+'-in-cabin')
            live.events.emit('framed_cabin_actor',subject=subject,actor=data,eyes=eyes)
            time.sleep(1.5)
            if stroke:
                before=data['physicalPetResponses']
                for along in (.12,.22,.33,.45,.53):
                    frame=state();data,_=animals()
                    target=[a+(b-a)*along for a,b in zip(data['bone5'],data['bone26'])]
                    target[1]+=.055
                    if math.dist(target,frame['native_pose']['position'])>.77:
                        raise BotFault('D-Dog moved outside arm reach')
                    tip=[(data['rightIndex'][i]+data['rightMiddle'][i]+data['right'][i])/3 for i in range(3)]
                    join=joined(frame);a=position(join,tip);b=position(join,target)
                    for kind in ('grip','aim'):
                        grip=_controller_pose(live,'right',kind,'local')
                        p=[v+y-x for v,x,y in zip(grip['position'],a,b)]
                        live.call('set_controller_pose',{'base_space':'local','hand':'right','pose_type':kind,
                                  **grip,'position':p,'duration_seconds':.56})
                    time.sleep(.63)
                data,_=animals()
                if data['physicalPetResponses']<=before:raise BotFault('No native pet response during the stroke')
                time.sleep(1.)
            return {'status':'observed','subject':subject,'eyes':eyes,'native':data}
        finally:
            live.release()
