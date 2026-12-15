"""Build and validate the local Anime 6B pack for the US disc."""
import argparse
import csv
from pathlib import Path
import subprocess
import tempfile
from zipfile import ZipFile

from PIL import Image

import extract
import fonts

work = extract.root / 'workspace/hd/full'
pack = work / 'anime'


def verify(folder):
    with (work / 'inventory.csv').open(newline='') as stream:
        sizes = {row['png']: (int(row['width']), int(row['height']))
                 for row in csv.DictReader(stream)}
    if len(sizes) != 720:
        raise ValueError(f'Expected 720 US disc textures, got {len(sizes)}')
    for directory in (work / 'source', folder):
        if {p.name for p in directory.glob('*.png')} != sizes.keys():
            raise ValueError(f'Files in {directory} differ from inventory')
    transparent = 0
    for name, size in sizes.items():
        with Image.open(work / 'source' / name) as src, Image.open(folder / name) as hd:
            if src.size != size or hd.size != (4 * src.width, 4 * src.height):
                raise ValueError(f'Invalid dimensions for {name}')
            if hd.format != 'PNG' or hd.mode != 'RGBA':
                raise ValueError(f'Invalid PNG format for {name}')
            alpha = src.getchannel('A').getextrema()
            result = hd.getchannel('A').getextrema()
            if (alpha[0] == 255) != (result[0] == 255) or (alpha[1] == 0) != (result[1] == 0):
                raise ValueError(f'Alpha lost for {name}')
            transparent += alpha[0] < 255
    print(f'{len(sizes)} verified, {transparent} with transparency')
    return sorted(sizes)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--engine', type=Path, help='Directory with realesrgan-ncnn-vulkan and models/')
    mode.add_argument('--verify-only', action='store_true')
    parser.add_argument('--zip', action='store_true', help='Also export a local ZIP')
    args = parser.parse_args()
    if args.engine:
        engine = args.engine.resolve()
        extract.main()
        with tempfile.TemporaryDirectory(dir=work) as tmp:
            subprocess.run([engine / 'realesrgan-ncnn-vulkan', '-i', work / 'source',
                            '-o', tmp, '-m', engine / 'models', '-n', 'realesrgan-x4plus-anime',
                            '-s', '4', '-f', 'png'], check=True)
            fonts.generate(Path(tmp))
            names = verify(Path(tmp))
            pack.mkdir(exist_ok=True)
            for name in names:
                (Path(tmp) / name).replace(pack / name)
    else:
        names = verify(pack)
    if args.zip:
        target = work.parent / 'Floigan-Bros-Anime-6B-4x.zip'
        with ZipFile(target, 'w') as archive:
            for name in names:
                archive.write(pack / name, 'anime/' + name)
        with ZipFile(target) as archive:
            if archive.testzip() is not None:
                raise ValueError('ZIP verification failed')
        print(target)


if __name__ == '__main__':
    main()
