"""Generate HD glyph atlases without modifying the original disc or its metrics."""
import csv
from pathlib import Path
import struct
import subprocess

import extract


def generate(folder):
    work = extract.root / 'workspace/hd/full'
    with (work / 'inventory.csv').open(newline='') as stream:
        sheets = {int(row['chunk']): folder / row['png'] for row in csv.DictReader(stream)
                  if row['archive'] == 'GLOBALS.IFF' and row['type'] == 'FONT'}
    if len(sheets) != 2:
        raise ValueError('Expected infofont and sysfont in GLOBALS.IFF')
    blocks = list(extract.chunks((extract.fs / 'GLOBALS.IFF').read_bytes()))
    metrics = []
    for index in sheets:
        data = extract.unpack(blocks[index])
        end = extract.u(data, 0)
        metrics.append(str(extract.u(data, end + 20)))
        # Space has only an advance. Printable glyphs start at !.
        for slot in range(94):
            rect = struct.unpack_from('<4I', data, end - 95 * 28 + 8 + slot * 28)
            metrics.append(' '.join(map(str, rect)))
    subprocess.run(['swift', '-module-cache-path', work / 'swift-cache',
                    Path(__file__).with_name('Fonts.swift'), *sheets.values()],
                   input='\n'.join(metrics) + '\n', text=True, check=True)


if __name__ == '__main__':
    generate(extract.root / 'workspace/hd/full/anime')
