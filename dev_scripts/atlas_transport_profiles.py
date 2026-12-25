#!/usr/bin/env python3
"""Compile reviewed Atlas physical transport profiles into a ROM-only lookup.

The Pokemon species-info height and weight literals are authoritative source
values. Width, length, payload, traction and pace are authored gameplay
estimates, never inferred automatically from sprite pixels, type or size.
Missing profiles are intentionally unavailable, not guessed.
"""
import argparse
import csv
from pathlib import Path
import re

from atlas_range_families import catalogue, species_ids

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "data/atlas/transport_profiles.csv"
TARGET = ROOT / "src/data/atlas_transport_profiles.h"
MODES = {"GROUND": 1, "WATER": 2, "SKY": 4, "SPATIAL": 8}
FIELDS = ("species", "width_dm", "length_dm", "carry_hg", "abilities",
          "carry_modes", "traction", "ground_pace", "water_pace",
          "sky_pace", "min_water_depth_m", "max_dive_depth_m", "reason")


def source_bodies():
    bodies = {}
    for path in sorted((ROOT / "src/data/pokemon/species_info").glob("gen_*_families.h")):
        parts = re.split(r"^\s*\[SPECIES_(\w+)\]\s*=", path.read_text(), flags=re.M)
        for species, body in zip(parts[1::2], parts[2::2]):
            if species in bodies:
                raise ValueError(f"Duplicate source species body: {species}")
            bodies[species] = body
    return bodies


def teleport_learnsets():
    # Source evidence for the reviewed current Gen9 level-up move. A psychic
    # type, sprite size or unrelated species do not establish teleportation.
    # This is an additional guard, not automatic passenger entitlement.
    text = (ROOT / "src/data/pokemon/level_up_learnsets/gen_9.h").read_text()
    sets = re.findall(r"static const struct LevelUpMove (\w+)\[\]\s*=\s*\{(.*?)\};", text, re.S)
    return {name for name, body in sets if re.search(r"LEVEL_UP_MOVE\(\s*\d+\s*,\s*MOVE_TELEPORT\s*\)", body)}


def dimension(body, field, species):
    # Conditional, nonliteral or duplicate source dimensions require human
    # review before extending the generator; never silently choose a branch.
    values = re.findall(rf"\.\b{field}\s*=\s*([^,]+),", body)
    if len(values) != 1 or not values[0].strip().isdigit():
        raise ValueError(f"{species}: ambiguous source {field}")
    return bounded(values[0].strip(), 1, 65535, field, species)


def bounded(value, low, high, field, species):
    if not value.isdigit():
        raise ValueError(f"{species}: non-integer {field}")
    number = int(value)
    if not low <= number <= high:
        raise ValueError(f"{species}: {field} out of bounds")
    return number


def mode_mask(text, species):
    if text == "NONE":
        return 0
    names = text.split("|")
    if len(names) != len(set(names)) or any(n not in MODES for n in names):
        raise ValueError(f"{species}: invalid/duplicate mobility modes {text}")
    return sum(MODES[n] for n in names)


def rows(path=SOURCE):
    ids = species_ids()
    land, aquatic = catalogue()
    active = {ids[r["species"]] for r in land + aquatic}
    bodies = source_bodies()
    teleport = teleport_learnsets()
    result = []
    seen = set()
    with path.open(newline="") as f:
        reader = csv.DictReader(f)
        if tuple(reader.fieldnames or ()) != FIELDS:
            raise ValueError("Unexpected transport catalog schema")
        for source in reader:
            species = source["species"]
            if (None in source or any(v is None for v in source.values())
                or species not in bodies or species not in ids
                or ids[species] not in active or ids[species] in seen or not source["reason"].strip()):
                raise ValueError(f"Invalid, duplicate, inactive or undocumented profile: {species}")
            seen.add(ids[species])
            body = bodies[species]
            height = dimension(body, "height", species)
            mass = dimension(body, "weight", species)
            width = bounded(source["width_dm"], 1, 65535, "width_dm", species)
            length = bounded(source["length_dm"], 1, 65535, "length_dm", species)
            capacity = bounded(source["carry_hg"], 0, 65535, "carry_hg", species)
            abilities = mode_mask(source["abilities"], species)
            carrying = mode_mask(source["carry_modes"], species)
            traction = bounded(source["traction"], 0, 8, "traction", species)
            paces = [bounded(source[n], 0, 5, n, species)
                     for n in ("ground_pace", "water_pace", "sky_pace")]
            draft = bounded(source["min_water_depth_m"], 0, 255, "min_water_depth_m", species)
            dive = bounded(source["max_dive_depth_m"], 0, 255, "max_dive_depth_m", species)
            if abilities & MODES["SPATIAL"]:
                learnsets = re.findall(r"\.levelUpLearnset\s*=\s*(\w+)", body)
                if len(learnsets) != 1 or learnsets[0] not in teleport:
                    raise ValueError(f"{species}: missing reviewed level-up Teleport source")
            if (not abilities or carrying & ~abilities
                or bool(carrying) != bool(capacity)
                or bool(draft) != bool(abilities & MODES["WATER"])
                or (dive and (not carrying & MODES["WATER"] or dive < max(3, draft)))
                or (traction and not abilities & MODES["GROUND"])
                or any(bool(pace) != bool(abilities & MODES[mode])
                       for mode, pace in zip(("GROUND", "WATER", "SKY"), paces))):
                raise ValueError(f"{species}: inconsistent capability, capacity, pace, traction or depth")
            result.append((ids[species], species, height, width, length, mass,
                           capacity, abilities, carrying, traction, *paces, draft, dive))
    if not result:
        raise ValueError("Empty transport profile catalog")
    return sorted(result)


def render():
    lines = [
        "// Generated by dev_scripts/atlas_transport_profiles.py; do not edit.",
        "// Profile properties are reviewed estimates except source height/mass.",
        "// Sorted unique species IDs permit a bounded ROM-only binary lookup.",
    ]
    for _, species, *v in rows():
        lines.append("    { SPECIES_" + species + ", { " + ", ".join(map(str, v)) + " } },")
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    expected = render()
    if args.check:
        if not TARGET.exists() or TARGET.read_text() != expected:
            raise SystemExit("Stale generated transport profiles")
    else:
        TARGET.write_text(expected)
    print(f"PASS reviewed transport profiles: {len(rows())} active species, source dimensions and mass")


if __name__ == "__main__":
    main()
