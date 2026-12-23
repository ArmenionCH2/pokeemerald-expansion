"""Build the ten-actor social experiment and export both deterministic replays."""
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'build/meeting'
OUT.mkdir(parents=True, exist_ok=True)
exe = OUT / 'meeting'
modules = ['sight','duel','vitals','actor_identity','tactics','calls','relations','social','roam','orchard','ecology','diet','water_food','land_food','group']
subprocess.run([os.getenv('CC','cc'), '-DATLAS_MEETING_TEST', '-std=c99', '-O1',
                '-Wall', '-Wextra', '-Werror', '-Wno-unused-parameter',
                '-fsanitize=address,undefined', '-Itests/atlas/mocks', '-Iinclude',
                *[f'src/atlas_{m}.c' for m in modules], 'tests/atlas/meeting.c',
                '-o', str(exe)], cwd=ROOT, check=True)

def replay(mute):
    result = subprocess.check_output([exe,'10','5',str(mute),'0'], text=True)
    rows = [list(map(int,line.split())) for line in result.splitlines()]
    assert len(rows)==550
    frames = []
    for t in range(55):
        batch = rows[t*10:t*10+10]
        assert len({tuple(r[2:4]) for r in batch})==10
        for i,(step,slot,x,y,face,known,greet,fear,heard,seen) in enumerate(batch):
            assert (step,slot)==(t,i) and 0<=x<15 and 0<=y<11
            assert not known & (1<<i)
            if heard>=0:
                assert not mute and not seen and heard!=i
        frames.append([r[2:] for r in batch])
    return frames

live, quiet = replay(0), replay(1)
assert live[:28]==quiet[:28]
assert all(not r[3] for r in live[0])
assert all(any(frame[i][4] for frame in live[:28]) for i in range(10))
assert live[28][6][6]==3 and live[29][6][5] and not quiet[29][6][5]
listeners = {i for frame in live for i,r in enumerate(frame) if r[6]>=0}
assert len(listeners)==4
page=(ROOT/'tests/atlas/meeting.html').read_text().replace('/*DATA*/',json.dumps([live,quiet]))
(OUT/'First-meeting.html').write_text(page)
print('PASS 10 strangers, 10 greetings before arrival, 4 distinct listeners, matched silent control')
