#!/usr/bin/env python3
"""Verify the actual native survey-map screenshots, not a synthetic renderer.
Run the ordinary ATLAS_CAVE_SURVEY_PROOF=1 cave tour first.
"""
from pathlib import Path
import argparse

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--directory', type=Path, default=Path('build/atlas-emulator'))
args = parser.parse_args()
header = b'P6\n240 160\n255\n'

def load(name):
    data = (args.directory / f'survey-map-{name}.ppm').read_bytes()
    assert data.startswith(header) and len(data) == len(header)+240*160*3
    return data[len(header):]

def block(data, dx, dy):
    # Exact fixed witness: cursor centred on actual cave approach (10,2),
    # native map window left8, TOP28, projection centre (28,12), 4px cells.
    x, y = 8+(28+dx)*4, 28+(12+dy)*4
    return tuple(tuple(data[(yy*240+xx)*3:(yy*240+xx)*3+3])
                 for yy in range(y,y+4) for xx in range(x,x+4))

before, after, continued = (load(n) for n in ('before', 'after', 'continued'))
for dx,dy in ((0,3),(-1,2),(1,2)):
    a,b,c = (block(img,dx,dy) for img in (before,after,continued))
    assert set(a) == {(0,0,0)}, (dx,dy,a)
    assert b == c and len(set(b)) == 1, (dx,dy,b,c)
    assert tuple(v>>3 for v in b[0]) == (17,16,13), (dx,dy,b)
expected={(x,y) for dx,dy in ((0,3),(-1,2),(1,2))
          for x in range(8+(28+dx)*4,8+(28+dx)*4+4)
          for y in range(28+(12+dy)*4,28+(12+dy)*4+4)}
def pixel(data,x,y):
    return data[(y*240+x)*3:(y*240+x)*3+3]
actual={(x,y) for x in range(8,232) for y in range(28,128) if pixel(before,x,y)!=pixel(after,x,y)}
assert actual==expected and len(actual)==48
assert all(pixel(after,x,y)==pixel(continued,x,y) for x in range(8,232) for y in range(28,128))
marker = tuple(block(img,0,0) for img in (before,after,continued))
assert marker[0] == marker[1] == marker[2]
assert any(tuple(v>>3 for v in rgb) == (23,26,28) for rgb in marker[0]), 'missing actual ladder rail'
assert any(tuple(v>>3 for v in rgb) == (31,18,3) for rgb in marker[0]), 'missing actual player marker'
print('PASS actual survey map raster: exactly the witnessed three cells changed from black to cave floor, retained after Continue; ladder/player marker pixels unchanged.')
