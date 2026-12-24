"""Compile aquatic habitat spans, active swimmer membership and expansion diets."""
import argparse
import csv
from pathlib import Path
import re

import atlas_habitats

ROOT = atlas_habitats.ROOT
LEGACY_SOURCE = ROOT / "include/atlas_water_species.def"
EXPANSION_SOURCE = ROOT / "data/atlas/water_expansion.csv"
EXPANSION_500_SOURCE = ROOT / "data/atlas/water_expansion_500.csv"
CALIBRATION_SOURCE = ROOT / "data/atlas/water_calibration.csv"
TARGET = ROOT / "src/data/atlas_water_habitats.h"
MEMBERSHIP_TARGET = ROOT / "include/atlas_water_species_active.def"
DIET_TARGET = ROOT / "include/atlas_water_diet_expansion.def"
HABITATS = ("SEA", "RIVER", "LAKE", "OFFSHORE_SEA", "DEEP_SEA", "COLD_LAKE")
ACTIVE_HABITATS = HABITATS[:-1] + ("COLD_SEA",)
TIERS = atlas_habitats.TIERS


def legacy_rows():
    rows = []
    for line in LEGACY_SOURCE.read_text().splitlines():
        if line.startswith("ATLAS_FISH("):
            habitat, *names = line[11:-1].split(", ")
            rows.extend(dict(habitat=habitat, rarity=tier, species=name)
                        for name, tier in zip(names, TIERS, strict=True))
    if len(rows) != 24 or {r["habitat"] for r in rows} != set(HABITATS):
        raise ValueError("Invalid historical 24-species water catalogue")
    return rows


def expansion_rows(*, legacy=False):
    paths = (EXPANSION_SOURCE,) if legacy else (EXPANSION_SOURCE, EXPANSION_500_SOURCE)
    result = []
    for path in paths:
        with path.open() as f:
            for row in csv.DictReader(f):
                if path == EXPANSION_500_SOURCE:
                    # Depth/layer is deterministic and cannot be overridden independently.
                    expected = "UNDERWATER" if row["habitat"] == "DEEP_SEA" else "BOTH"
                    if (row["habitat"] not in ACTIVE_HABITATS or
                        row.get("layer", expected) != expected or not row["reason"].strip()):
                        raise ValueError(f"Invalid aquatic addition: {row}")
                    row["layer"] = expected
                result.append(row)
    return result


def rows(*, baseline=False, legacy=False):
    source = legacy_rows() + ([] if baseline else expansion_rows(legacy=legacy))
    if baseline or legacy:
        return source
    # Preserve historical roster and diet provenance. Active birth placement
    # is an explicit policy overlay; order within existing tiers is preserved.
    with CALIBRATION_SOURCE.open() as f:
        overrides = {}
        names = {r["species"] for r in source}
        for row in csv.DictReader(f):
            name = row["species"]
            if name not in names or name in overrides or not row["reason"]:
                raise ValueError(f"Invalid water calibration row: {row}")
            overrides[name] = row
    out = [dict(row, layer=row.get("layer", "BOTH")) for row in source]
    for row in out:
        patch = overrides.get(row["species"])
        if patch:
            row.update(patch)
        if (row["habitat"] not in ACTIVE_HABITATS
            or row["rarity"] not in TIERS
            or row["layer"] != ("UNDERWATER" if row["habitat"] == "DEEP_SEA" else "BOTH")):
            raise ValueError(f"Invalid active water habitat/layer: {row}")
    return out


def spans(*, baseline=False, legacy=False):
    habitats = HABITATS if (baseline or legacy) else ACTIVE_HABITATS
    pools = {h: {t: [] for t in TIERS} for h in habitats}
    constants = (ROOT / "include/constants/species.h").read_text()
    ids = dict(re.findall(r"^\s*SPECIES_(\w+)\s*=\s*(\d+)\s*,", constants, re.M))
    for name, target in re.findall(r"^\s*SPECIES_(\w+)\s*=\s*SPECIES_(\w+)\s*,", constants, re.M):
        if target in ids:
            ids[name] = ids[target]
    seen = set()
    land = set()
    for path in (atlas_habitats.BASELINE400_SOURCES if baseline or legacy else atlas_habitats.ACTIVE_SOURCES):
        with path.open() as f:
            land.update(ids[r["species"]] for r in csv.DictReader(f))
    for row in rows(baseline=baseline, legacy=legacy):
        habitat, tier, species = row["habitat"], row["rarity"], row["species"]
        if (species not in ids or ids[species] in seen or ids[species] in land
            or habitat not in pools or tier not in TIERS):
            raise ValueError(row)
        seen.add(ids[species])
        pools[habitat][tier].append(species)
    if len(seen) > 65535:
        raise ValueError("Water pool indices exceed u16 capacity")
    names = []
    starts = [[0] * 5]  # ATLAS_DRY is not a water habitat.
    for habitat, tiers in pools.items():
        offsets = [len(names)]
        for tier in TIERS:
            if not tiers[tier]:
                raise ValueError(f"Empty {habitat}/{tier}")
            names.extend(tiers[tier])
            offsets.append(len(names))
        starts.append(offsets)
    return names, starts


def _render_layout(*, baseline=False, legacy=False):
    names, starts = spans(baseline=baseline, legacy=legacy)
    habitats = HABITATS if (baseline or legacy) else ACTIVE_HABITATS
    source = "// Generated by dev_scripts/atlas_water_habitats.py from include/atlas_water_species.def"
    if not baseline:
        source += " and data/atlas/water_expansion.csv"
    if not (baseline or legacy):
        source += " and data/atlas/water_expansion_500.csv with data/atlas/water_calibration.csv"
    lines = [source + ".", "static const u16 sWaterPools[] =", "{"]
    for h in range(1, len(starts)):
        for begin, end in zip(starts[h], starts[h][1:]):
            lines.append("    " + ", ".join("SPECIES_" + n for n in names[begin:end]) + ",")
    lines.extend(["};", "static const u16 sWaterPoolStarts[][5] =", "{",
                  "    [ATLAS_DRY] = { 0, 0, 0, 0, 0 },"])
    for habitat, bounds in zip(habitats, starts[1:], strict=True):
        lines.append("    [ATLAS_" + habitat + "] = { " + ", ".join(map(str, bounds)) + " },")
    return "\n".join(lines + ["};", ""])


def render(*, baseline=False, legacy=False):
    if baseline or legacy:
        # The isolated historical source builds choose an exact old layout.
        return _render_layout(baseline=baseline, legacy=legacy)
    return ("#ifdef ATLAS_HABITAT_LEGACY\n" + _render_layout(legacy=True)
            + "#else\n" + _render_layout() + "#endif\n")


def render_membership():
    names, _ = spans(legacy=True) # Original identity membership order is invariant.
    active, _ = spans()
    names.extend(n for n in active if n not in names)
    return "\n".join(["// Generated by dev_scripts/atlas_water_habitats.py.",
                     *("ATLAS_AQUATIC_SPECIES(" + n + ")" for n in names), ""])


def render_diets():
    lines = ["// Generated by dev_scripts/atlas_water_habitats.py; local water food masks."]
    for row in expansion_rows():
        mask, favorite = int(row["mask"]), int(row["favorite"])
        if not 1 <= mask <= 7 or favorite not in (1, 2, 4) or not (mask & favorite) or (row["habitat"]=="DEEP_SEA" and not mask & 6):
            raise ValueError(row)
        lines.append(f'ATLAS_WATER_DIET({row["species"]}, {mask}, {favorite})')
    return "\n".join(lines + [""])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    check = parser.parse_args().check
    for path, content in ((TARGET, render()), (MEMBERSHIP_TARGET, render_membership()),
                          (DIET_TARGET, render_diets())):
        if check:
            if path.read_text() != content:
                raise SystemExit(f"Stale {path.name}. Run python3 dev_scripts/atlas_water_habitats.py")
        else:
            path.write_text(content)
