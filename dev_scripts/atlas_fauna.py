"""Audit base species and sample real generation 34 encounter candidates."""
import argparse
from collections import Counter, defaultdict
import csv
import re
import shutil
import atlas_habitats
import atlas_water_habitats
import subprocess
import tempfile
from pathlib import Path

from atlas_preview import ROOT, compile_sampler
from atlas_survey import NAMES


WATER = ("DRY", "SEA", "RIVER", "LAKE")
TIERS = ("COMMON", "UNCOMMON", "RARE", "VERY_RARE")


def aquatic_rows(*, baseline=False):
    for row in atlas_water_habitats.rows(baseline=baseline):
        yield row["species"], row


def actual_water_pool(water, temperature, basin_height):
    if water == "SEA":
        drop = 121 - basin_height  # ATLAS_PLAN_SEA
        return "DEEP_SEA" if drop >= 32 else "OFFSHORE_SEA" if drop >= 10 else "SEA"
    if water == "LAKE" and temperature < 135:
        return "COLD_LAKE"
    return water


def actual_land_pool(row, seed):
    """Independently replay the birth-pool classification from terrain + seed.

    The coordinate hash matters because coast and upland override the local
    biome for three of four draws, while extreme cold always wins.
    """
    def mix(value):
        value &= 0xffffffff
        value = ((value ^ (value >> 16)) * 0x7FEB352D) & 0xffffffff
        value = ((value ^ (value >> 15)) * 0x846CA68B) & 0xffffffff
        return value ^ (value >> 16)
    biome = NAMES[int(row["biome"])].upper()
    if int(row["temperature"]) < 45 or biome == "TUNDRA":
        return "TUNDRA"
    x = int(row["x"]) % 40075000  # ATLAS_WORLD_WIDTH
    y = int(row["y"])
    draw = mix(mix(seed ^ (x * 0x9E3779B1) ^ (y * 0x85EBCA77)) ^ 0xDE97B31D)
    if draw & 3:
        if int(row["elevation"]) > 195:
            return "UPLAND"
        if int(row["landform"]) in (3, 7):  # ATLAS_COAST / ATLAS_ROCK_COAST
            return "COAST"
    return biome if biome != "OCEAN" else "GRASSLAND"


def audit(out, source, selector):
    constants = ROOT / "include/constants"
    dex = (constants / "pokedex.h").read_text().split("enum NationalDexOrder")[1].split("};")[0]
    names = re.findall(r"^\s*NATIONAL_DEX_(\w+),", dex, re.M)[1:]
    ids = {name: int(i) for name, i in re.findall(
        r"^\s*SPECIES_(\w+) = (\d+),", (constants / "species.h").read_text(), re.M)}
    aliases = dict(re.findall(r"^\s*SPECIES_(\w+) = SPECIES_(\w+),", (constants / "species.h").read_text(), re.M))
    for name, target in aliases.items():
        if target in ids:
            ids[name] = ids[target]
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
    parser.add_argument("--include-candidates", action="store_true", help="legacy alias: survey the active roster")
    baseline = parser.add_mutually_exclusive_group()
    baseline.add_argument("--baseline88", action="store_true", help="survey the original 88-species roster in an isolated fixture")
    baseline.add_argument("--baseline150", action="store_true", help="survey the original 150-species roster in an isolated fixture")
    baseline.add_argument("--baseline300", action="store_true", help="survey the original 300-species roster (24 water species) in an isolated fixture")
    baseline.add_argument("--baseline324", action="store_true", help="survey the historical 324-species roster (48 water species) in an isolated fixture")
    baseline.add_argument("--milestone", choices=(200,250), type=int, help="survey an intermediate land rollout in an isolated fixture")
    parser.add_argument("--strict", action="store_true", help="passable dry tiles, separate cold-lake sampling and seam equivalence")
    args = parser.parse_args()
    if not 1 <= args.sites <= 64:
        parser.error("sites must be 1–64")
    seed = args.seed
    if not 0 <= seed < 2**32:
        parser.error("seed must fit u32")
    if (args.baseline88 or args.baseline150 or args.baseline300 or args.baseline324 or args.milestone) and args.include_candidates:
        parser.error("choose baseline or active roster")
    sources = (atlas_habitats.BASELINE88_SOURCES if args.baseline88 else
               atlas_habitats.BASELINE150_SOURCES if args.baseline150 else
               atlas_habitats.BASELINE324_SOURCES if args.baseline300 or args.baseline324 or args.milestone else
               atlas_habitats.ACTIVE_SOURCES)
    roster = {}
    for source in sources:
        with source.open() as f:
            for row in csv.DictReader(f):
                if (args.milestone and source == atlas_habitats.EXPANSION_300_SOURCE
                    and int(row["milestone"]) > args.milestone):
                    continue
                if row["species"] in roster:
                    raise ValueError(f"duplicate {row['species']}")
                roster[row["species"]] = row
    expected_count = 88 if args.baseline88 else 150 if args.baseline150 else 300 if args.baseline300 else 324 if args.baseline324 else args.milestone
    for name, row in aquatic_rows(baseline=bool(expected_count and expected_count < 324)):
        if name in roster:
            raise ValueError(f"duplicate aquatic species {name}")
        roster[name] = row
    if expected_count and len(roster) != expected_count:
        raise ValueError("unexpected isolated roster size")
    out = ROOT / "build/fauna" / str(seed)
    prefix = "milestone" if args.milestone else "baseline" if expected_count else "active"
    out = out / f"{prefix}{len(roster)}"
    if args.sites > 1:
        out = out / f"sites-{args.sites}"
    if args.strict:
        out = out / "strict"
    if (ROOT / "src/data/atlas_habitats.h").read_text() != atlas_habitats.render():
        raise ValueError("production habitat header is stale")
    if atlas_water_habitats.TARGET.read_text() != atlas_water_habitats.render():
        raise ValueError("production aquatic habitat header is stale")
    out.mkdir(parents=True, exist_ok=True)
    names = audit(out, args.species_source, set(roster))
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "fauna"
        overrides = {}
        if expected_count:
            work = Path(tmp)
            (work / "data").mkdir()
            (work / "data/atlas_water_habitats.h").write_text(atlas_water_habitats.render(baseline=expected_count < 324))
            per_habitat = (args.milestone - 150) // 10 if args.milestone else None
            (work / "data/atlas_habitats.h").write_text(
                atlas_habitats.render(sources, expansion_300_per_habitat=per_habitat))
            shutil.copyfile(ROOT / "src/atlas_pokemon.c", work / "atlas_pokemon.c")
            overrides["pokemon"] = work / "atlas_pokemon.c"
        compile_sampler(exe, "fauna.c", ("pokemon",), overrides)
        with (out / "locations.csv").open("w") as f:
            subprocess.run([exe, str(seed), str(args.sites)] + (["strict"] if args.strict else []), stdout=f, check=True)
    examples = {}
    sites = defaultdict(Counter)
    pool_counts = defaultdict(Counter)
    with (out / "locations.csv").open() as f:
        for row in csv.DictReader(f):
            water = WATER[int(row["water"])]
            label = NAMES[int(row["biome"])] if water == "DRY" else water.title()
            site = (label, row["sector"], row["center_x"], row["center_y"])
            species = int(row["species_id"])
            name = names[species] if species else "-"
            sites[site][name] += 1
            if species:
                if name not in roster:
                    raise ValueError(f"unregistered selected species {name}")
                entry = roster[name]
                expected = entry["habitat"]
                actual = actual_land_pool(row, seed) if water == "DRY" else actual_water_pool(water, int(row["temperature"]), int(row["basin_height"]))
                if expected != actual:
                    raise ValueError(f"{name}: expected {expected}, selected in {actual}")
                tier = TIERS[int(row["rarity"])]
                if entry["rarity"] != tier:
                    raise ValueError(f"Wrong tier for {name}")
                pool_counts[(actual, tier, row["sector"])][name] += 1
                examples.setdefault(name, [name, species, seed, row["x"], row["y"],
                                           site[0], entry["habitat"], tier])
    with (out / "species_sites.csv").open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["species", "id", "seed", "x", "y", "biome", "pool", "rarity"])
        writer.writerows(examples[name] for name in sorted(examples))
    # These counts describe the deliberately habitat-stratified survey,
    # not global occurrence frequency or native gameplay admissions.
    with (out / "pool_distribution.csv").open("w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["pool", "rarity", "longitude_sector", "species", "selected_candidates"])
        for (habitat, tier, sector), counts in sorted(pool_counts.items()):
            for name, count in sorted(counts.items()):
                writer.writerow([habitat, tier, sector, name, count])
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
