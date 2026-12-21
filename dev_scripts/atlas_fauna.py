"""Audit base species and sample real generation 34 encounter candidates."""
import argparse
from collections import Counter, defaultdict
import csv
import re
import subprocess
import tempfile
from pathlib import Path

from atlas_preview import ROOT, compile_sampler
from atlas_survey import NAMES


WATER = ("DRY", "SEA", "RIVER", "LAKE")
TIERS = ("COMMON", "UNCOMMON", "RARE", "VERY_RARE")


def aquatic_rows():
    for line in (ROOT / "include/atlas_water_species.def").read_text().splitlines():
        if line.startswith("ATLAS_FISH("):
            habitat, *names = line[11:-1].split(", ")
            habitat = habitat.split("_")[-1]
            for name, tier in zip(names, TIERS, strict=True):
                yield name, {"habitat": habitat, "rarity": tier}


def audit(out, source):
    constants = ROOT / "include/constants"
    dex = (constants / "pokedex.h").read_text().split("enum NationalDexOrder")[1].split("};")[0]
    names = re.findall(r"^\s*NATIONAL_DEX_(\w+),", dex, re.M)[1:]
    ids = {name: int(i) for name, i in re.findall(
        r"^\s*SPECIES_(\w+) = (\d+),", (constants / "species.h").read_text(), re.M)}
    aliases = dict(re.findall(r"^\s*SPECIES_(\w+) = SPECIES_(\w+),", (constants / "species.h").read_text(), re.M))
    for name, target in aliases.items():
        if target in ids:
            ids[name] = ids[target]
    selector = set(re.findall(r"SPECIES_(\w+)", (ROOT / "src/data/atlas_habitats.h").read_text()))
    selector.update(dict(aquatic_rows()))
    graphics = {}
    if source:
        # Expand family macros first. A source-only grep misses e.g. Unown.
        table = source.read_text().split("const struct SpeciesInfo gSpeciesInfo[] =")[1].split("\n};", 1)[0]
        parts = re.split(r"^\s*\[SPECIES_(\w+)\]\s*=", table, flags=re.M)
        for name, body in zip(parts[1::2], parts[2::2]):
            ow = re.search(r"\.overworldData\s*=\s*\{([^}]+)\}", body)
            if not ow:
                continue
            pic = re.search(r"\.images = (\w+)", ow[1])
            size = re.search(r"\.width = \((\d+) == (\d+) \? 32 : 64\)", ow[1])
            palette = re.search(r"\.overworldPalette = (\w+)", body)
            types = re.search(r"\.types = \{([^}]+)\}", body)
            if pic and palette and size and types:
                graphics[name] = (pic[1], palette[1], 32 if size[1] == size[2] else 64,
                                  types[1].replace("TYPE_", "").strip())
        for name, target in aliases.items():
            if target in graphics:
                graphics[name] = graphics[target]
    with (out / "coverage.csv").open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["dex", "species", "id", "picture_table", "palette", "width", "types", "selector_reference"])
        for i, name in enumerate(names, 1):
            writer.writerow([i, name, ids.get(name), *graphics.get(name, ("",) * 4), int(name in selector)])
    print(f"{len(names)} dex entries, {len(set(names) & ids.keys())} resolved IDs, " +
          (f"{len(set(names) & graphics.keys())} overworld references, " if source else "graphics unchecked, ") +
          f"{len(set(names) & selector)} pool members")
    return {i: name for name, i in ids.items() if name in names}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seed", type=int, default=3833228140)
    parser.add_argument("--species-source", type=Path, help="preprocessed src/pokemon.c for graphics audit")
    parser.add_argument("--sites", type=int, default=1, help="windows per biome per longitude third (1–64)")
    parser.add_argument("--require-all", action="store_true", help="fail if any pool member was missed")
    args = parser.parse_args()
    if not 1 <= args.sites <= 64:
        parser.error("sites must be 1–64")
    seed = args.seed
    if not 0 <= seed < 2**32:
        parser.error("seed must fit u32")
    out = ROOT / "build/fauna" / str(seed)
    if args.sites > 1:
        out = out / f"sites-{args.sites}"
    out.mkdir(parents=True, exist_ok=True)
    names = audit(out, args.species_source)
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "fauna"
        compile_sampler(exe, "fauna.c", ("pokemon",))
        with (out / "locations.csv").open("w") as f:
            subprocess.run([exe, str(seed), str(args.sites)], stdout=f, check=True)
    examples = {}
    with (ROOT / "data/atlas/habitats.csv").open() as f:
        roster = {row["species"]: row for row in csv.DictReader(f)}
    roster.update(aquatic_rows())
    sites = defaultdict(Counter)
    with (out / "locations.csv").open() as f:
        for row in csv.DictReader(f):
            water = WATER[int(row["water"])]
            label = NAMES[int(row["biome"])] if water == "DRY" else water.title()
            site = (label, row["sector"], row["center_x"], row["center_y"])
            species = int(row["species_id"])
            name = names[species] if species else "-"
            sites[site][name] += 1
            if species:
                entry = roster[name]
                expected = entry["habitat"] if entry["habitat"] in WATER else "DRY"
                if expected != water:
                    raise ValueError(f"{name} on {water}")
                tier = TIERS[int(row["rarity"])]
                if entry["rarity"] != tier:
                    raise ValueError(f"Wrong tier for {name}")
                examples.setdefault(name, [name, species, seed, row["x"], row["y"],
                                           site[0], entry["habitat"], tier])
    with (out / "species_sites.csv").open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["species", "id", "seed", "x", "y", "biome", "pool", "rarity"])
        writer.writerows(examples[name] for name in sorted(examples))
    total = Counter()
    print(f"Seed {seed}, generation 34, {len(sites)} windows of 96 x 96 tiles")
    for (biome, sector, x, y), counts in sorted(sites.items()):
        rejected = counts.pop("-", 0)
        total.update(counts)
        hits = ", ".join(f"{k.title()} {v}" for k, v in counts.most_common())
        print(f"{biome} {sector} ({x}, {y}) | {rejected} rejected | {hits or 'none'}")
    print(f"{sum(total.values())} selected candidates across {len(total)} species")
    if args.require_all and roster.keys() - examples.keys():
        raise SystemExit("Missing species: " + ", ".join(sorted(roster.keys() - examples.keys())))


if __name__ == "__main__":
    main()
