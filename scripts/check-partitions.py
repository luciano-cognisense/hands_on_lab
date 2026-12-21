#!/usr/bin/env python3
"""Validate an ESP-IDF CSV layout without modifying flash or user data."""
import argparse
import csv
from pathlib import Path


def validate(path, flash_size=0x1000000):
    entries = []
    labels = set()
    for row in csv.reader(path.read_text().splitlines()):
        if not row or row[0].lstrip().startswith('#'):
            continue
        name, kind, subtype, offset, size = [x.strip() for x in row[:5]]
        if not offset:
            raise ValueError(f'{name}: explicit offset required for reproducibility')
        start, length = int(offset, 0), int(size, 0)
        alignment = 0x10000 if kind == 'app' else 0x1000
        if name in labels or start % alignment or length <= 0 or length % 0x1000:
            raise ValueError(f'{name}: duplicate label or invalid alignment/size')
        if start < 0x9000 or start + length > flash_size:
            raise ValueError(f'{name}: outside usable flash')
        labels.add(name)
        entries.append((start, start + length, name, kind, subtype))
    entries.sort()
    for left, right in zip(entries, entries[1:]):
        if left[1] > right[0]:
            raise ValueError(f'overlap: {left[2]} / {right[2]}')
    return entries


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv', type=Path)
    args = parser.parse_args()
    for start, end, name, kind, subtype in validate(args.csv):
        print(f'{name:16} {kind:5} {subtype:8} {start:#010x}..{end:#010x} {end-start} bytes')
