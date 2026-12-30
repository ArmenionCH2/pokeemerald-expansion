#!/usr/bin/env python3
"""Summarize native hill-edge PC samples alongside exact linked nm -S symbols.

Usage: python3 tests/atlas/hill_profile_summary.py symbols.txt hill-edge-pc.tsv
Only the longest sampled transaction per route length is summarized. One
sample is every 256 stepped instructions, not 256 GBA cycles. Exact observed
instruction and display-frame counts are logged by emulator_hill_expedition.
"""
from bisect import bisect_right
from collections import Counter
from pathlib import Path
import argparse
import json


def summarize(symbols, samples):
    ranges = []
    for line in symbols.read_text().splitlines():
        parts = line.split()
        if len(parts) == 4 and parts[2] in ('T', 't') and int(parts[1], 16):
            ranges.append((int(parts[0], 16) & ~1, int(parts[1], 16), parts[3]))
    ranges.sort()
    starts = [address for address, _, _ in ranges]

    def resolve(raw):
        address = int(raw, 16) & ~1
        i = bisect_right(starts, address) - 1
        if i >= 0 and ranges[i][0] <= address < ranges[i][0] + ranges[i][1]:
            start, _, name = ranges[i]
            return name, address - start
        return f'unknown@0x{address >> 16:x}', 0

    segments = []
    for line in samples.read_text().splitlines():
        fields = line.split('\t')
        if len(fields) != 6:
            raise ValueError(f'Invalid sample: {line}')
        route, index = int(fields[0]), int(fields[1])
        if index < 256 or index % 256 or fields[4:] not in (['0', '1'], ['1', '1'], ['1', '0']):
            raise ValueError(f'Invalid observation: {line}')
        if not segments or route != int(segments[-1][-1][0]) or index <= int(segments[-1][-1][1]):
            segments.append([])
        segments[-1].append(fields)
    if not segments:
        raise ValueError('No native PC samples')
    longest = [max((part for part in segments if part[0][0] == route), key=len)
               for route in sorted({part[0][0] for part in segments}, key=int)]
    all_samples = [record for segment in longest for record in segment]
    pc = Counter(resolve(record[2])[0] for record in all_samples)
    lr = Counter(resolve(record[3])[0] for record in all_samples)
    div_calls = Counter((resolve(record[2])[0], *resolve(record[3]))
                        for record in all_samples
                        if any(op in resolve(record[2])[0] for op in ('modsi3', 'divsi3')))
    return {
        'longest_sampled_transactions': [{'route_cells': int(part[0][0]),
                                          'pc_samples': len(part),
                                          'instruction_lower_bound': int(part[-1][1])}
                                         for part in longest],
        'samples_total': len(all_samples),
        'pc_functions': pc.most_common(12),
        'lr_functions': lr.most_common(12),
        'division_callers': [[routine, caller, offset, count]
                             for (routine, caller, offset), count in div_calls.most_common(12)],
        'wildlife_marker_samples': sum(record[4] == '1' for record in all_samples),
    }


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('symbols', type=Path)
    parser.add_argument('samples', type=Path)
    args = parser.parse_args()
    print(json.dumps(summarize(args.symbols, args.samples), indent=2))
