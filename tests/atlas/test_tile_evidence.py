"""Check the survey against native layouts, including cross-bank and edge cases."""
from collections import Counter
import csv
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]


def survey(tileset, *ids):
    result = subprocess.check_output(
        [sys.executable, 'dev_scripts/atlas_tile_neighbors.py', '--evidence',
         '--tileset', tileset, *ids], cwd=ROOT, text=True)
    totals = Counter()
    pairs = {}
    for row in csv.DictReader(result.splitlines()):
        assert row['tileset'] == tileset and row['example_layout']
        assert int(row['x']) >= 0 and int(row['y']) >= 0
        direction = row['id'], row['direction']
        totals[direction] += int(row['count'])
        pairs[(*direction, row['neighbor_set'], row['neighbor_id'])] = int(row['count'])
    for row in csv.DictReader(result.splitlines()):
        assert totals[row['id'], row['direction']] == int(row['placements'])
    assert len(totals) == 8 * len({tile for tile, direction in totals})
    return pairs


cave = survey('Cave')
assert cave['0x23E', 'N', 'Cave', '0x211'] == 5
assert cave['0x23E', 'SE', 'Cave', '0x211'] == 3
assert cave['0x202', 'S', 'boundary', ''] == 2
roots = survey('Fortree', '0x208')
assert roots['0x208', 'N', 'General', '0x015'] == 320
assert roots['0x208', 'E', 'boundary', ''] == 3
print('PASS eight-direction evidence, placement totals, bank identity and layout boundaries')
