#!/usr/bin/env python3
"""Summarize ATLAS_FOOTWORK_TRACE from an actual stationary-camera native duel.

Compare two ROMs with the same tour/seed. Base sprite coordinates exclude
recoil and projectile offsets. Count only consecutive observed frames; never
silently classify skipped observer frames as standing still. Warning,
recovery and reposition are free beats, not cast/guard/stagger time.
"""
import argparse
import csv
from collections import Counter
from pathlib import Path

def measure(path):
    rows=list(csv.DictReader(path.open()))
    previous={}
    stats=Counter()
    active_frames=set()
    moving_frames=set()
    for row in rows:
        s={key:int(v) for key,v in row.items()}
        i,t=s['actor'],s['frame']
        p=previous.get(i)
        previous[i]=s
        if p is None or t!=p['frame']+1:
            continue
        active_frames.add(t)
        delta=abs(s['px']-p['px'])+abs(s['py']-p['py'])
        change=abs(s['x']-p['x'])+abs(s['y']-p['y'])
        # Older traces had no schedule fields and used flat stock strides.
        # Only a proven quick evasion can physically push 3 or 4 pixels.
        peak=4 if s.get('speed')==8 and 1<=s.get('age',0)<=8 else 2
        if change>1 or delta>peak:
            raise ValueError(f'{path.name}: unexpected native motion {t=} {i=} {delta=} {change=}')
        stats['samples']+=1
        stats['steps']+=change
        stats['pixels']+=delta
        if change and 'face' in s and s['face']!=s['walkdir']:
            stats['gaze_steps']+=1
        stats['moving']+=bool(delta)
        if s['phase'] in (1,3,4):
            stats['free']+=1
            stats['free_moving']+=bool(delta)
        if delta:
            moving_frames.add(t)
        if p['phase']==s['phase']==2:
            if s['aimx']!=p['aimx'] or s['aimy']!=p['aimy'] or change:
                raise ValueError(f'{path.name}: committed origin or aim changed, {t=} {i=}')
        if s['phase']==2 and p['phase']!=2:
            stats['windups']+=1
        if s['hp']<p['hp']:
            stats['wounds']+=1
    if not stats['samples'] or not stats['free']:
        raise ValueError('no consecutive native combat samples or free beats')
    return stats,len(moving_frames),len(active_frames)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('trace',nargs='+',type=Path)
    for path in parser.parse_args().trace:
        stats,moving,frames=measure(path)
        print(f'{path.name}: at least one fighter traveling {moving}/{frames} observed frames; '
              f'{stats["steps"]} reserved tiles, {stats["pixels"]} native pixels; '
              f'{stats["free_moving"]}/{stats["free"]} free actor-frames moving; '
              f'{stats["windups"]} windups, {stats["wounds"]} HP decreases; '
              f'{stats["gaze_steps"]} native steps facing independently of travel (when logged).')
