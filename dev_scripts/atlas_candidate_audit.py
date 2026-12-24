#!/usr/bin/env python3
"""Static graphics-chain qualification, NOT native admission evidence."""
import argparse
import csv
import json
import re
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
LEGACY_CATALOG = ROOT/"data/atlas/habitat_expansion_150.csv"
LAND_300_CATALOG = ROOT/"data/atlas/habitat_expansion_300.csv"
LAND_400_CATALOG = ROOT/"data/atlas/habitat_expansion_400.csv"
AQUATIC_CATALOG = ROOT/"data/atlas/water_expansion.csv"
LAND_500_WARM_CATALOG = ROOT/"data/atlas/habitat_expansion_500_warm.csv"
LAND_500_COOL_CATALOG = ROOT/"data/atlas/habitat_expansion_500_cool.csv"
AQUATIC_500_CATALOG = ROOT/"data/atlas/water_expansion_500.csv"
ADDITIONS_500 = (LAND_500_WARM_CATALOG, LAND_500_COOL_CATALOG, AQUATIC_500_CATALOG)
AQUATIC_HABITATS = {"SEA", "OFFSHORE_SEA", "DEEP_SEA", "RIVER", "LAKE", "COLD_LAKE", "COLD_SEA"}

def require(ok, msg):
    if not ok:
        raise ValueError(msg)

def find(pattern, text, label):
    m = re.search(pattern, text, re.M)
    require(m is not None, label)
    return m

def palette(path):
    lines = path.read_text().splitlines()
    require(lines[:3] == ["JASC-PAL", "0100", "16"] and len(lines) == 19, str(path))
    colors = [tuple(map(int, line.split())) for line in lines[3:]]
    require(all(len(rgb) == 3 and all(0 <= c <= 255 for c in rgb) for rgb in colors), str(path))
    return colors

def audit(rows, prior_species=(), *, aquatic=False):
    src = "\n".join(p.read_text() for p in sorted((ROOT/"src/data/pokemon/species_info").glob("gen_*_families.h")))
    parts = re.split(r"^\s*\[SPECIES_(\w+)\]\s*=", src, flags=re.M)
    bodies = dict(zip(parts[1::2], parts[2::2]))
    pictures = (ROOT/"src/data/object_events/object_event_pic_tables_followers.h").read_text()
    graphics = (ROOT/"src/data/graphics/pokemon.h").read_text()
    constants = (ROOT/"include/constants/species.h").read_text()
    ids = dict(re.findall(r"^\s*SPECIES_(\w+)\s*=\s*(\d+)\s*,", constants, re.M))
    aliases = dict(re.findall(r"^\s*SPECIES_(\w+)\s*=\s*SPECIES_(\w+)\s*,", constants, re.M))
    dex = set(re.findall(r"\bNATIONAL_DEX_(\w+)\b", (ROOT/"include/constants/pokedex.h").read_text().split("enum NationalDexOrder")[1].split("};")[0]))
    with (ROOT/"data/atlas/habitats.csv").open() as f:
        base = list(csv.DictReader(f))
    baseline = {r["species"] for r in base}
    for line in (ROOT/"include/atlas_water_species.def").read_text().splitlines():
        if line.startswith("ATLAS_FISH("):
            baseline.update(line[11:-1].split(", ")[1:])
    habitats = AQUATIC_HABITATS if aquatic else {r["habitat"] for r in base}
    tiers = {"COMMON", "UNCOMMON", "RARE", "VERY_RARE"}
    def resolve(n):
        return ids.get(n, ids.get(aliases.get(n)))
    seen = {resolve(n) for n in baseline}
    for n in prior_species:
        sid = resolve(n)
        require(sid is not None and sid not in seen, "invalid or duplicate preceding species: "+n)
        seen.add(sid)
    results = []
    for row in rows:
        n = row["species"]
        sid = resolve(n)
        require(row["habitat"] in habitats and row["rarity"] in tiers and n in dex and n in bodies and sid is not None and sid not in seen, n)
        seen.add(sid)
        ow = find(r"\bOVERWORLD\(\s*(\w+),\s*(\w+),\s*(\w+),\s*(\w+),\s*(\w+),\s*(\w+),\s*(\w+)\s*\)", bodies[n], n)
        pic, size, shadow, track, anim, normal, shiny = ow.groups()
        require(size == "SIZE_32x32" and anim in ("sAnimTable_Following", "sAnimTable_Following_Asym"), n)
        frames = 8 if anim.endswith("_Asym") else 6
        table = find(r"\b"+re.escape(pic)+r"\[\]\s*=\s*\{\s*overworld_ascending_frames\((\w+),\s*4,\s*4\)", pictures, n)
        image_path = ROOT/find(r"\b"+re.escape(table[1])+r'\[\]\s*=\s*INCGFX_COMP\("([^"]+)",\s*"\.4bpp",\s*"-mwidth 4 -mheight 4"\)', graphics, n)[1]
        def palpath(symbol):
            return ROOT/find(r"\b"+re.escape(symbol)+r'\[\]\s*=\s*INCGFX_U16\("([^"]+)",\s*"\.gbapal"\)', graphics, n)[1]
        normals, shinies = palette(palpath(normal)), palette(palpath(shiny))
        with Image.open(image_path) as im:
            require(im.mode == "P" and im.size == (32*frames, 32), n)
            pixels = im.tobytes()
            require(max(pixels) < 16 and set(pixels)-{0}, n)
            require(all(any(im.crop((32*i, 0, 32*i+32, 32)).tobytes()) for i in range(frames)), n)
            embedded = im.getpalette()
            used = set(pixels)-{0}
            require(embedded is not None and len(embedded) >= 3*(max(used)+1), n)
            def matches(colors):
                return all(tuple(embedded[i*3:i*3+3]) == colors[i] for i in used)
            match = "normal" if matches(normals) else "shiny" if matches(shinies) else "unmatched"
            require(match != "unmatched", n)
        results.append(dict(row, species_id=int(sid), picture_table=pic, width=32,
                            animation=anim, frames=frames, embedded_palette=match,
                            image_path=str(image_path.relative_to(ROOT)), normal_palette=normal))
    return results

def later_catalogs(path):
    # A prospective catalog may be checked while the other authored parts are
    # still being reviewed. Published combined production generators require
    # all three files, and validate all numeric species IDs independently.
    return tuple(p for p in ADDITIONS_500 if p.resolve() != path and p.exists())


def audit_catalog(path):
    """Validate additions against the complete preceding milestone.

    The exact legacy catalog paths retain their historical audit contexts.
    The 400 milestone is additive to 324; later candidate files are
    additive to the full active roster.
    """
    path = Path(path).resolve()
    prior_catalogs = ()
    if path != LEGACY_CATALOG.resolve():
        prior_catalogs += (LEGACY_CATALOG,)
    if path not in (LEGACY_CATALOG.resolve(), LAND_300_CATALOG.resolve()):
        prior_catalogs += (LAND_300_CATALOG, AQUATIC_CATALOG)
        if path != LAND_400_CATALOG.resolve():
            prior_catalogs += (LAND_400_CATALOG,) + later_catalogs(path)
    prior = []
    for catalog in prior_catalogs:
        with catalog.open() as f:
            prior.extend(r["species"] for r in csv.DictReader(f))
    with path.open() as f:
        rows = list(csv.DictReader(f))
    for row in rows:
        if "mask" in row:
            mask, favorite = int(row["mask"]), int(row["favorite"])
            require(1 <= mask <= 7 and mask & 1 and favorite in (1, 2, 4) and mask & favorite, row["species"]+" invalid environmental diet")
    results = audit(rows, prior)
    require(results, "empty candidate catalog")
    return results


def audit_aquatic_catalog(path=None):
    """Qualify new swimmers against the preceding roster, preserving old audits."""
    path = Path(path or AQUATIC_CATALOG).resolve()
    prior = []
    catalogs = (LEGACY_CATALOG, LAND_300_CATALOG)
    if path != AQUATIC_CATALOG.resolve():
        catalogs += (LAND_400_CATALOG, AQUATIC_CATALOG) + later_catalogs(path)
    for catalog in catalogs:
        with catalog.open() as f:
            prior.extend(r["species"] for r in csv.DictReader(f))
    with path.open() as f:
        rows = list(csv.DictReader(f))
    for row in rows:
        mask, favorite = int(row["mask"]), int(row["favorite"])
        require(0 < mask <= 7 and favorite in (1, 2, 4) and (favorite & mask), row["species"]+" invalid environmental diet")
        require(row["habitat"] != "DEEP_SEA" or (mask & 6), row["species"]+" no deep-water resource")
        if path == AQUATIC_500_CATALOG.resolve():
            expected = "UNDERWATER" if row["habitat"] == "DEEP_SEA" else "BOTH"
            require(row["habitat"] != "COLD_LAKE" and row.get("layer", expected) == expected,
                    row["species"]+" invalid active aquatic habitat/layer")
    results = audit(rows, prior, aquatic=True)
    require(results, "empty aquatic candidate catalog")
    return results

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--catalog", type=Path)
    parser.add_argument("--aquatic", action="store_true")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()
    results = audit_aquatic_catalog(args.catalog) if args.aquatic else audit_catalog(args.catalog or LEGACY_CATALOG)
    if args.json:
        print(json.dumps(results, indent=2))
    else:
        print(f"PASS static graphics chain: {len(results)} candidates (runtime admission not verified)")
