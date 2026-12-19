"""Render matched outdoor terrain windows from the Atlas host generator.

Static native palettes, no weather, actors, lighting or field effects.
Coordinates identify the top-left metatile. Output stays under build/.
"""
import argparse
from functools import lru_cache
import os
from pathlib import Path
import re
import struct
import subprocess
import tempfile

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "build/atlas-preview"


def compile_sampler(exe):
    modules = "terrain mountain tiles tiles_data stream plan climate region habitat water geo ocean"
    subprocess.run([
        os.environ.get("CC", "cc"), "-std=c99", "-O2", "-Wall", "-Wextra",
        "-Wno-unused-parameter", "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
        "-Itests/atlas/mocks", "-Iinclude",
        *(f"src/atlas_{module}.c" for module in modules.split()),
        "tools/atlas-preview/sample.c", "-o", str(exe),
    ], cwd=ROOT, check=True)


def native_renderer():
    source = (ROOT / "src/atlas_tiles_data.c").read_text()

    def array(name):
        body = re.search(r"\b" + name + r"\[[^;=]+\]\s*=\s*\{(.*?)\};", source, re.S)
        return [int(n, 16) for n in re.findall(r"0x[0-9a-fA-F]+", body[1])]

    tiles = Image.open(ROOT / "data/tilesets/primary/general/tiles.png")
    words = array("gAtlasPrimaryMetatiles") + array("gAtlasNatureMetatiles")
    colors = [tuple(((c >> shift) & 31) * 255 // 31 for shift in (0, 5, 10))
              for c in array("gAtlasNaturePalettes")]
    raw = b"".join(struct.pack("<I", w) for w in array("gAtlasNatureTiles"))

    @lru_cache(maxsize=1024)
    def render(tile, warm):
        result = Image.new("RGB", (16, 16), colors[0])
        for q, word in enumerate(words[8*tile:8*tile+8]):
            if warm and word >> 12 == 2:
                word &= 0xFFF
            n = word & 1023
            for y in range(8):
                for x in range(8):
                    u = 7-x if word & 1024 else x
                    v = 7-y if word & 2048 else y
                    if n < 512:
                        c = tiles.getpixel((8*(n % 16)+u, 8*(n // 16)+v))
                    else:
                        byte = raw[(n-512)*32 + 4*v + u//2]
                        c = (byte >> (4*(u % 2))) & 15
                    if c:
                        result.putpixel((8*(q % 2)+x, 8*((q//2) % 2)+y), colors[(word >> 12)*16+c])
        return result
    return render


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("seed", type=lambda v: int(v, 0))
    parser.add_argument("x", type=int)
    parser.add_argument("y", type=int)
    parser.add_argument("--width", type=int, default=24)
    parser.add_argument("--height", type=int, default=16)
    parser.add_argument("--generations", type=int, nargs="+", default=None)
    parser.add_argument("--compare-foliage", action="store_true",
                        help="Show original and shaded vegetation for one generation (default 31)")
    args = parser.parse_args()
    if not 1 <= args.width <= 128 or not 1 <= args.height <= 128:
        parser.error("Dimensions must be 1 to 128 metatiles.")
    if args.generations is None:
        args.generations = [31] if args.compare_foliage else [30, 31]
    if args.compare_foliage and len(args.generations) != 1:
        parser.error("Choose one generation for a foliage comparison.")
    if len(args.generations) > 4:
        parser.error("Choose up to four generations.")
    OUT.mkdir(parents=True, exist_ok=True)
    render = native_renderer()
    width, height = args.width, args.height
    count = 2 if args.compare_foliage else len(args.generations)
    panel = Image.new("RGB", ((16*width+4)*count-4, 16*height), "#20262f")
    with tempfile.TemporaryDirectory(dir=OUT) as directory:
        exe = Path(directory) / "sample"
        compile_sampler(exe)
        for i, generation in enumerate(args.generations):
            command = [exe, *map(str, (generation, args.seed, args.x, args.y, width, height))]
            data = subprocess.check_output(command)
            for index, (entry, warm) in enumerate(struct.iter_unpack("<HB", data)):
                x, y = index % width, index // width
                if args.compare_foliage:
                    panel.paste(render(entry & 1023, False), (16*x, 16*y))
                column = 1 if args.compare_foliage else i
                panel.paste(render(entry & 1023, warm), (column*(16*width+4)+16*x, 16*y))
    versions = "-".join(map(str, args.generations))
    versions += "_foliage" if args.compare_foliage else "_shaded"
    path = OUT / f"{args.seed}_{args.x}_{args.y}_{width}x{height}_g{versions}.png"
    panel.save(path)
    print(path)


if __name__ == "__main__":
    main()
