"""Replay real terrain/selector receipts (host proof, not native actor admissions)."""
import argparse
from collections import defaultdict
import csv
import io
from pathlib import Path
import subprocess
import tempfile

from atlas_fauna import actual_land_pool, actual_water_pool, candidate_rarity, species_ids, WATER, TIERS
from atlas_preview import ROOT, compile_sampler

BIOMES = ("OCEAN", "JUNGLE", "FOREST", "GRASSLAND", "SAVANNA", "DESERT", "TAIGA", "TUNDRA", "WETLAND")
LANDFORMS = ("PLAIN", "HILL", "MOUNTAIN", "COAST", "DUNE", "DUNE_CREST", "MESA",
             "ROCK_COAST", "SINKHOLE", "CANYON", "BACKSWAMP", "LEVEE", "KNOLL",
             "FALL_LIP", "FALL_FACE", "FALL_FOAM", "RAPID")


DEFAULT_RECEIPTS = ROOT / "docs/atlas/ROSTER_500_GEOGRAPHIC_RECEIPTS.csv"


def expected_500_keys(ids):
    cats = ("habitat_expansion_500_warm.csv", "habitat_expansion_500_cool.csv", "water_expansion_500.csv")
    names = set()
    keys = set()
    for cat in cats:
        with (ROOT / "data/atlas" / cat).open() as stream:
            for row in csv.DictReader(stream):
                species = ids[row["species"]]
                if species in names:
                    raise ValueError(f"duplicate new default-species ID {species}")
                names.add(species)
                layers = (0, 1) if row.get("layer") == "BOTH" else (1,) if row.get("layer") == "UNDERWATER" else (0,)
                for seed in (3833228140, 42, 1704718496):
                    keys.update((seed, species, layer) for layer in layers)
    if len(names) != 100 or len(keys) != 366:
        raise ValueError("unexpected roster500 base species/layer count")
    return keys


def verify(path, exe):
    ids = species_ids()
    groups = defaultdict(list)
    seen = set()
    with path.open() as stream:
        for i, row in enumerate(csv.DictReader(stream)):
            if ids[row["species"]] != int(row["species_id"]):
                raise ValueError(f"species identity mismatch: {row}")
            key = (int(row["seed"]), int(row["species_id"]), int(row["layer"]))
            if key in seen:
                raise ValueError(f"duplicate seed, species, layer: {key}")
            seen.add(key)
            groups[key[0]].append((i, row))
    if not groups:
        raise ValueError("no geographic receipts")
    if path.resolve() == DEFAULT_RECEIPTS and seen != expected_500_keys(ids):
        raise ValueError("roster500 receipt does not cover every new species/allowed layer on each seed")
    for seed, records in sorted(groups.items()):
        query = "".join(f"{i} {row['x']} {row['y']} 0 {row['layer']}\n" for i, row in records)
        output = subprocess.check_output([exe, str(seed)], input=query, text=True)
        replay = {int(row["group"]): row for row in csv.DictReader(io.StringIO(output))}
        if replay.keys() != {i for i, _ in records}:
            raise ValueError(f"missing/extra accepted birth candidates on seed {seed}")
        for i, expected in records:
            row = replay[i]
            for field in ("x", "y", "layer", "species_id", "temperature", "moisture",
                          "elevation", "tile_entry", "basin_height"):
                if expected[field] != row[field]:
                    raise ValueError(f"seed {seed} {expected['species']} changed {field}: {expected[field]} -> {row[field]}")
            water = int(row["water"])
            pool = actual_land_pool(row, seed) if not water else actual_water_pool(
                WATER[water], int(row["temperature"]), int(row["basin_height"]), int(row["layer"]))
            if TIERS[int(row["rarity"])] != expected["rarity"]:
                raise ValueError(f"seed {seed} {expected['species']} native selector tier differs")
            values = {"waterform": str(water), "biome": BIOMES[int(row["biome"])],
                      "landform": LANDFORMS[int(row["landform"])], "selector_pool": pool,
                      "rarity": candidate_rarity(row, seed)}
            for key, value in values.items():
                if expected[key] != value:
                    raise ValueError(f"seed {seed} {expected['species']} changed {key}: {expected[key]} -> {value}")
        print(f"PASS seed {seed}: {len(records)} exact passable real-terrain birth receipts")
    print(f"PASS {len(seen)} geographic receipts; native actor admission is not implied.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("receipts", type=Path, nargs="?", default=DEFAULT_RECEIPTS)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "witness"
        compile_sampler(exe, "witness.c", ("pokemon", "range"))
        verify(args.receipts, exe)


if __name__ == "__main__":
    main()
