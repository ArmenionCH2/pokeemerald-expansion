"""Replay actual dormant volcano birth locations against an independent policy.

Default mode checks committed exact receipts. --survey samples bounded windows
of real cones and outside controls, not area-weighted world populations.
--write-receipts deliberately updates the documented witness set.
"""
import argparse
from collections import Counter, defaultdict
import csv
import io
from pathlib import Path
import re
import subprocess
import tempfile

from atlas_fauna import (VOLCANIC_SPECIALISTS, candidate_rarity, family_range,
                         mix, species_ids, TIERS, volcanic_expected, volcanic_zone)
from atlas_preview import ROOT, compile_sampler

SEEDS = (3833228140, 42, 1704718496, 2928217779)
CASES = tuple((seed, 34) for seed in SEEDS) + ((42, 13),)
DEFAULT_RECEIPTS = ROOT / "docs/atlas/VOLCANIC_HABITAT_RECEIPTS.csv"
FIELDS = ("proof", "selected_specialist", "seed", "generation", "x", "y", "layer",
          "zone", "volcano_x", "volcano_y", "radius", "distance", "uplift", "water",
          "biome", "landform", "temperature", "moisture", "elevation", "valley",
          "tile_entry", "dry_pass", "accepted", "baseline_species_id", "species_id",
          "baseline_rarity", "rarity")


def policy_data():
    ids = species_ids()
    families = {a: ids[b] for a, b in re.findall(
        r"ATLAS_RANGE_FAMILY\(\s*(\w+)\s*,\s*(\w+)\s*\)",
        (ROOT / "include/atlas_range_families.def").read_text())}
    rules = dict(re.findall(r"ATLAS_LAND_RULE\(\s*(\w+)\s*,\s*(\w+)\s*\)",
                            (ROOT / "include/atlas_land_suitability.def").read_text()))
    return ids, families, rules


def rows(exe, seed, generation, mode, query=None):
    proc = subprocess.run([str(exe), str(seed), str(generation), mode],
                          input=query, text=True, capture_output=True, check=True)
    if proc.stderr:
        print(proc.stderr.strip())
    return list(csv.DictReader(io.StringIO(proc.stdout)))


def check(row, data):
    ids, families, rules = data
    seed = int(row["seed"])
    masks = {name: family_range(seed, families.get(name, ids[name]))
             for name, *_ in VOLCANIC_SPECIALISTS}
    species, _, _ = volcanic_expected(row, seed, masks, rules)
    baseline, actual = int(row["baseline_species_id"]), int(row["species_id"])
    if actual != (ids[species] if species else baseline):
        raise ValueError(f"independent overlay/baseline mismatch: {row}, {species=}")
    for key, id_ in (("rarity", actual), ("baseline_rarity", baseline)):
        if id_ and TIERS[int(row[key])] != candidate_rarity(row, seed):
            raise ValueError(f"rarity violation: {row}")
    radius, distance = int(row["radius"]), int(row["distance"])
    if int(row["zone"]) != (2 if radius and distance < radius // 4 else
                            1 if radius and distance < radius else 0):
        raise ValueError(f"actual geometry zone disagreement: {row}")
    if int(row["accepted"]) and (not actual or not int(row["dry_pass"])
                                 or int(row["water"]) or int(row["layer"])):
        raise ValueError(f"native tile eligibility contradiction: {row}")
    return species or ""


def proof_valid(proof, row, specialist):
    changed = row["species_id"] != row["baseline_species_id"]
    accepted = row["accepted"] == "1"
    zone = volcanic_zone(row)
    if proof == "changed":
        return bool(specialist and changed and accepted and zone)
    if proof == "outside":
        return row["zone"] == "0" and not changed and not specialist and accepted
    if proof == "cold":
        return bool(row["zone"] != "0" and not changed and not specialist and accepted
                    and (int(row["temperature"]) < 45 or int(row["biome"]) == 7))
    if proof == "ordinary":
        return bool(zone and not changed and not specialist and accepted)
    if proof == "blocked":
        return bool(zone and specialist and changed and not accepted and row["dry_pass"] == "0")
    if proof == "legacy":
        return row["generation"] == "12" and row["zone"] == "0" and not changed and not specialist
    if proof == "underwater_dry":
        return (row["layer"] == "1" and row["water"] == "0" and row["zone"] != "0"
                and row["species_id"] == row["baseline_species_id"] == "0" and not specialist)
    raise ValueError(f"unknown receipt proof {proof}")


def underwater_candidate(row):
    seed, x, y = (int(row[k]) for k in ("seed", "x", "y"))
    return mix(mix(mix(seed ^ x * 0x9E3779B1 ^ y * 0x85EBCA77) ^ 0xD1B54A35)
               ^ 0xA341316C) % 1000 < 10


def survey(exe, data):
    result = []
    gen13_changed = []

    def append(proof, row, specialist=""):
        if not proof_valid(proof, row, specialist):
            raise ValueError(f"invalid {proof} witness: {row}")
        result.append(dict(proof=proof, selected_specialist=specialist,
                           **{field: row[field] for field in FIELDS[2:]}))

    for seed, generation in CASES:
        sample = rows(exe, seed, generation, "survey")
        positive, controls = {}, {}
        counts, diversity = Counter(), Counter()
        for row in sample:
            specialist = check(row, data)
            zone = volcanic_zone(row)
            counts["candidates"] += 1
            counts["passable"] += int(row["dry_pass"])
            counts["births"] += int(row["accepted"])
            counts["cone_context_passable"] += bool(zone and int(row["dry_pass"]))
            counts["inactive_cone_geometry"] += bool(row["zone"] != "0" and not zone)
            if specialist and row["accepted"] == "1":
                counts["overlay_choices_passable"] += 1
                diversity[(specialist, zone)] += 1
                if row["species_id"] != row["baseline_species_id"]:
                    counts["changed_passable"] += 1
                    positive.setdefault((specialist, zone), row)
                    if underwater_candidate(row):
                        controls.setdefault("underwater_dry", row)
            for kind in ("outside", "cold", "ordinary", "blocked"):
                if proof_valid(kind, row, specialist):
                    controls.setdefault(kind, (row, specialist))
        required = {(name, "VOLCANIC_SLOPE" if i == 2 else "VOLCANIC_CRATER")
                    for name, tier, slope, crater in VOLCANIC_SPECIALISTS
                    for i, weight in ((2, slope), (3, crater)) if weight}
        if positive.keys() != required:
            raise ValueError(f"missing specialist witness for {seed} generation {generation}: {required - positive.keys()}")
        if not {"outside", "ordinary", "blocked", "underwater_dry"} <= controls.keys():
            raise ValueError(f"missing controls for {seed} generation {generation}")
        for (name, zone), row in sorted(positive.items()):
            append("changed", row, name)
            if generation == 13:
                gen13_changed.append(row)
        for proof, value in sorted(controls.items()):
            if proof == "underwater_dry":
                query = f"0 {value['x']} {value['y']} 1\n"
                row, = rows(exe, seed, generation, "query", query)
                append(proof, row, check(row, data))
            else:
                append(proof, *value)
        print(f"PASS seed {seed} generation {generation}: {dict(counts)}")
        print("  passable overlay species-zone counts:", dict(sorted(diversity.items())))

    # Actual old terrain for the exact coordinates selected in the first
    # volcano generation. Generation12 has no cone feature; ordinary pool
    # selection remains unchanged even at those candidate coordinates.
    query = "".join(f"{i} {r['x']} {r['y']} 0\n" for i, r in enumerate(gen13_changed))
    for row in rows(exe, 42, 12, "query", query):
        append("legacy", row, check(row, data))
    return result


def replay(exe, records, data):
    grouped = defaultdict(list)
    seen = set()
    coverage = defaultdict(set)
    control_coverage = defaultdict(set)
    legacy, first_generation = set(), set()
    for i, row in enumerate(records):
        key = tuple(row[field] for field in ("seed", "generation", "x", "y", "layer"))
        if key in seen:
            raise ValueError(f"duplicate geographic witness coordinate/layer: {key}")
        seen.add(key)
        context = (int(row["seed"]), int(row["generation"]))
        grouped[context].append((i, row))
        if row["proof"] == "changed":
            coverage[context].add((row["selected_specialist"], volcanic_zone(row)))
            if context == (42, 13):
                first_generation.add((row["x"], row["y"]))
        elif row["proof"] == "legacy":
            if context != (42, 12):
                raise ValueError("legacy control must replay seed42 generation12")
            legacy.add((row["x"], row["y"]))
        else:
            control_coverage[context].add(row["proof"])
    required = {(name, zone) for name, _, slope, crater in VOLCANIC_SPECIALISTS
                for zone, weight in (("VOLCANIC_SLOPE", slope), ("VOLCANIC_CRATER", crater)) if weight}
    if set(coverage) != set(CASES) or any(coverage[key] != required for key in CASES):
        raise ValueError("receipts must retain every authored specialist zone on all surveyed worlds")
    if set(grouped) != set(CASES) | {(42, 12)} or not first_generation or legacy != first_generation:
        raise ValueError("receipts must replay all first-generation selected sites in generation12")
    for context in CASES:
        if not {"outside", "ordinary", "blocked", "underwater_dry"} <= control_coverage[context]:
            raise ValueError(f"receipts missing negative controls for {context}")
        if context != (3833228140, 34) and "cold" not in control_coverage[context]:
            raise ValueError(f"receipts missing observed cold-cone control for {context}")
    for (seed, gen), group in sorted(grouped.items()):
        query = "".join(f"{i} {r['x']} {r['y']} {r['layer']}\n" for i, r in group)
        actual = {int(r["group"]): r for r in rows(exe, seed, gen, "query", query)}
        if set(actual) != {i for i, _ in group}:
            raise ValueError(f"missing or unexpected exact coordinates: {seed=} {gen=}")
        for i, row in group:
            observed = actual[i]
            specialist = check(observed, data)
            if specialist != row["selected_specialist"] or not proof_valid(row["proof"], observed, specialist):
                raise ValueError(f"invalid replayed proof: {row}")
            for field in FIELDS[2:]:
                if str(row[field]) != observed[field]:
                    raise ValueError(f"changed {field}: {row} -> {observed[field]}")
        print(f"PASS {seed=} {gen=}: {len(group)} exact geographic receipts")
    print(f"PASS {len(records)} real geographic receipts (not native actor admissions)")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--survey", action="store_true")
    parser.add_argument("--write-receipts", action="store_true")
    parser.add_argument("--receipts", type=Path, default=DEFAULT_RECEIPTS)
    args = parser.parse_args()
    if args.write_receipts and not args.survey:
        parser.error("--write-receipts requires --survey")
    data = policy_data()
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "volcano_witness"
        compile_sampler(exe, "volcano_witness.c", ("pokemon", "range"))
        if args.survey:
            records = survey(exe, data)
            if args.write_receipts:
                replay(exe, records, data)
                with args.receipts.open("w", newline="") as stream:
                    writer = csv.DictWriter(stream, fieldnames=FIELDS, lineterminator="\n")
                    writer.writeheader()
                    writer.writerows(records)
        else:
            with args.receipts.open() as stream:
                records = list(csv.DictReader(stream))
            replay(exe, records, data)


if __name__ == "__main__":
    main()
