"""Survey premade Emerald tile groups before assigning Atlas terrain roles.

Example: python3 dev_scripts/atlas_tile_neighbors.py 0x15 0x1ec 0xd
Use --tileset Fortree for a secondary ID such as 0x208.
"""
import argparse
import csv
import sys
from collections import Counter
import json
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parents[1]
DIRECTIONS = {'N': (0, -1), 'E': (1, 0), 'S': (0, 1), 'W': (-1, 0)}


def read_ids(layout):
    w, h = layout['width'], layout['height']
    data = (ROOT / layout['blockdata_filepath']).read_bytes()
    # Odd-sized layouts may have a trailing halfword for alignment.
    if len(data) not in (2*w*h, 2*w*h + 2):
        raise ValueError(layout['name'])
    ids = [word & 1023 for word in struct.unpack_from(f'<{w*h}H', data)]
    return w, h, ids


def evidence(tileset, targets):
    """Count all eight directions in one pass, preserving both tileset names."""
    directions = {**DIRECTIONS, 'NE': (1,-1), 'SE': (1,1), 'SW': (-1,1), 'NW': (-1,-1)}
    placements = Counter()
    counts = Counter()
    examples = {}
    layouts = json.loads((ROOT / 'data/layouts/layouts.json').read_text())['layouts']
    for layout in layouts:
        primary = layout['primary_tileset'].removeprefix('gTileset_')
        secondary = layout['secondary_tileset'].removeprefix('gTileset_')
        if tileset not in (primary, secondary):
            continue
        w, h, ids = read_ids(layout)
        for index, tile in enumerate(ids):
            if (primary if tile < 512 else secondary) != tileset or (targets and tile not in targets):
                continue
            placements[tile] += 1
            y, x = divmod(index, w)
            for direction, (dx, dy) in directions.items():
                bank, other = 'boundary', None
                if 0 <= x+dx < w and 0 <= y+dy < h:
                    other = ids[index + dy*w + dx]
                    bank = primary if other < 512 else secondary
                key = tile, direction, bank, other
                counts[key] += 1
                examples.setdefault(key, (layout['name'], x, y))
    for (tile, direction, bank, other), count in counts.items():
        yield (tileset, f'0x{tile:03X}', direction, bank, '' if other is None else f'0x{other:03X}',
               count, placements[tile], *examples[tile, direction, bank, other])


def survey(target, tileset, group=None, width=1):
    examples = {}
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
        w, h, ids = read_ids(layout)
        for index, tile in enumerate(ids):
            if tile != target:
                continue
            y, x = divmod(index, w)
            name = layout['name'].removesuffix('_Layout')
            if group:
                if x + width > w or y + len(group)//width > h:
                    continue
                if any(ids[index + (i//width)*w + i%width] != tile_id
                       for i, tile_id in enumerate(group)):
                    continue
                counts[name] += 1
                examples.setdefault(name, (x, y))
                continue
            counts[name] += 1
            for direction, (dx, dy) in DIRECTIONS.items():
                label = 'boundary'
                if 0 <= x+dx < w and 0 <= y+dy < h:
                    other = ids[index + dy*w + dx]
                    bank = primary if other < 512 else secondary
                    label = f'{bank}/0x{other:03X}'
                neighbors[direction][label] += 1
    if group:
        print(f'{tileset} {width}x{len(group)//width}', ' '.join(f'0x{n:03X}' for n in group))
        print(f'{sum(counts.values())} complete groups in {len(counts)} of {scanned} layouts')
        for name, count in counts.most_common():
            print(f'  {name} {count}  first at {examples[name]}')
        return
    print(f'{tileset}/0x{target:03X}  {sum(counts.values())} placements in {len(counts)} of {scanned} layouts')
    for name, count in counts.most_common():
        print(f'  {name} {count}')
    for direction, counter in neighbors.items():
        print(direction, ' '.join(f'{name}={count}' for name, count in counter.most_common()))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('ids', nargs='*', type=lambda value: int(value, 0))
    parser.add_argument('--tileset', default='General')
    parser.add_argument('--group-width', type=int, help='Match one rectangular group of IDs in row order')
    parser.add_argument('--evidence', action='store_true',
                        help='Export eight-direction CSV for specified IDs or every used ID in the tileset')
    args = parser.parse_args()
    if not args.ids and not args.evidence:
        parser.error('Supply tile IDs or use --evidence')
    for target in args.ids:
        if not 0 <= target < 1024:
            parser.error('Metatile IDs must fit in 10 bits')
    if args.evidence:
        if args.group_width is not None:
            parser.error('Choose either group matching or directional evidence')
        writer = csv.writer(sys.stdout, lineterminator='\n')
        writer.writerow(('tileset','id','direction','neighbor_set','neighbor_id','count',
                         'placements','example_layout','x','y'))
        writer.writerows(evidence(args.tileset, set(args.ids)))
    elif args.group_width is not None:
        if args.group_width < 1 or len(args.ids) % args.group_width:
            parser.error('Specify complete rows of positive width')
        if len({n // 512 for n in args.ids}) != 1:
            parser.error('Use one tileset per group')
        survey(args.ids[0], args.tileset, args.ids, args.group_width)
    else:
        for target in args.ids:
            survey(target, args.tileset)
