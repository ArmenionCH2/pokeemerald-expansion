"""Survey premade Emerald tile groups before assigning Atlas terrain roles.

Example: python3 dev_scripts/atlas_tile_neighbors.py 0x15 0x1ec 0xd
Use --tileset Fortree for a secondary ID such as 0x208.
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parents[1]
DIRECTIONS = {'N': (0, -1), 'E': (1, 0), 'S': (0, 1), 'W': (-1, 0)}


def survey(target, tileset):
    layouts = json.loads((ROOT / 'data/layouts/layouts.json').read_text())['layouts']
    counts = Counter()
    neighbors = {direction: Counter() for direction in DIRECTIONS}
    scanned = 0
    for layout in layouts:
        primary = layout['primary_tileset'].removeprefix('gTileset_')
        secondary = layout['secondary_tileset'].removeprefix('gTileset_')
        if tileset != (primary if target < 512 else secondary):
            continue
        scanned += 1
        w, h = layout['width'], layout['height']
        data = (ROOT / layout['blockdata_filepath']).read_bytes()
        # Odd-sized layouts may have a trailing halfword for alignment.
        if len(data) not in (2*w*h, 2*w*h + 2):
            raise ValueError(layout['name'])
        ids = [word & 1023 for word in struct.unpack_from(f'<{w*h}H', data)]
        for index, tile in enumerate(ids):
            if tile != target:
                continue
            counts[layout['name'].removesuffix('_Layout')] += 1
            y, x = divmod(index, w)
            for direction, (dx, dy) in DIRECTIONS.items():
                label = 'boundary'
                if 0 <= x+dx < w and 0 <= y+dy < h:
                    other = ids[index + dy*w + dx]
                    bank = primary if other < 512 else secondary
                    label = f'{bank}/0x{other:03X}'
                neighbors[direction][label] += 1
    print(f'{tileset}/0x{target:03X}  {sum(counts.values())} placements in {len(counts)} of {scanned} layouts')
    for name, count in counts.most_common():
        print(f'  {name} {count}')
    for direction, counter in neighbors.items():
        print(direction, ' '.join(f'{name}={count}' for name, count in counter.most_common()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('ids', nargs='+', type=lambda value: int(value, 0))
    parser.add_argument('--tileset', default='General')
    args = parser.parse_args()
    for target in args.ids:
        if not 0 <= target < 1024:
            parser.error('Metatile IDs must fit in 10 bits')
        survey(target, args.tileset)
