"""Staged controller movement for recorded on-foot scenes."""
import math
import time
from contextlib import contextmanager

from .combat import controller_pair, mul, paired_aim_position, pointing
from .live import rotate
from .motion import _blend
from .session import _controller_pose, preserved_tracking_poses


class FieldHands:
    def __init__(self, live):
        self.live = live
        head = live.text_result(live.call('get_head_pose', {'base_space': 'local'}))['pose']
        forward = rotate(head['orientation'], [0., 0., -1.])
        self.origin = head['position']
        self.heading = pointing([forward[0], 0., forward[2]])
        self.pairs = {hand: controller_pair(_controller_pose(live, hand, 'grip', 'local'),
                                            _controller_pose(live, hand, 'aim', 'local'))
                      for hand in ('left', 'right')}

    def relative(self, hand, offset, pitch):
        position = [p+d for p, d in zip(self.origin, rotate(self.heading, offset))]
        aim = mul(self.heading, [math.sin(pitch/2), 0., 0., math.cos(pitch/2)])
        return {'position': position, 'orientation': aim}

    def move(self, targets, duration):
        # Interpolate in elapsed time and keep the measured grip/aim separation
        # on every frame, including when an operator call takes longer.
        starts = {}
        for hand in targets:
            starts[hand] = {'position': _controller_pose(self.live, hand, 'grip', 'local')['position'],
                            'orientation': _controller_pose(self.live, hand, 'aim', 'local')['orientation']}
        started = time.monotonic()
        while True:
            t = min(1., (time.monotonic()-started)/duration)
            ease = t*t*t*(10.+t*(-15.+6.*t))
            for hand, end in targets.items():
                pose = _blend(starts[hand], end, ease)
                point, aim, pair = pose['position'], pose['orientation'], self.pairs[hand]
                for kind, position, rotation in (
                    ('grip', point, mul(aim, pair['orientation'])),
                    ('aim', paired_aim_position(point, aim, pair), aim),
                ):
                    self.live.call('set_controller_pose', {'hand': hand, 'base_space': 'local',
                                   'pose_type': kind, 'position': position, 'orientation': rotation})
            if t == 1.:
                return
            time.sleep(.01)

    def rest(self):
        targets = {hand: self.relative(hand, [side*.24, -.51, -.12], -.47)
                   for hand, side in (('left', -1), ('right', 1))}
        self.move(targets, .7)


@contextmanager
def relaxed_stance(live):
    with preserved_tracking_poses(live):
        hands = FieldHands(live)
        hands.rest()
        try:
            yield hands
        finally:
            live.release()
