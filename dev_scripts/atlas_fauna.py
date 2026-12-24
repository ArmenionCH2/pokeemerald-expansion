"""Audit base species and sample real generation 34 encounter candidates."""
import argparse
from collections import Counter, defaultdict
from itertools import combinations
import csv
import re
import atlas_habitats
import atlas_habitat_supplements
import atlas_land_calibration
import atlas_water_habitats
import subprocess
import tempfile
from pathlib import Path

from atlas_preview import ROOT, compile_sampler
from atlas_survey import NAMES


WATER = ("DRY", "SEA", "RIVER", "LAKE")
TIERS = ("COMMON", "UNCOMMON", "RARE", "VERY_RARE")

# Independent replay of the authored specialist policy, not a call into
# the selector. Columns are original tier, slope tickets, crater tickets.
VOLCANIC_SPECIALISTS = (
    ("NUMEL", "UNCOMMON", 4, 2),
    ("TORKOAL", "UNCOMMON", 2, 1),
    ("CAMERUPT", "RARE", 0, 4),
    ("GOLEM", "RARE", 0, 2),
    ("TURTONATOR", "VERY_RARE", 1, 1),
)


def volcanic_zone(row):
    """Birth context from independently exposed real cone radius/distance."""
    radius = int(row.get("volcano_radius", row.get("radius", 0)))
    distance = int(row.get("volcano_distance", row.get("distance", 0)))
    if (not radius or not 0 <= distance < radius or int(row["water"])
            or int(row.get("layer", 0)) or int(row["temperature"]) < 45
            or not 1 <= int(row["biome"]) <= 8 or int(row["biome"]) == 7
            or int(row["landform"]) > 12
            or int(row.get("generation", 34)) < 13):
        return None
    return "VOLCANIC_CRATER" if distance < radius // 4 else "VOLCANIC_SLOPE"


def volcanic_expected(row, seed, masks, land_rules):
    zone = volcanic_zone(row)
    if not zone:
        return None, 0, 0
    x, y = int(row["x"]) % 40075000, int(row["y"])
    h = mix(seed ^ x * 0x9E3779B1 ^ y * 0x85EBCA77)
    if (mix(h ^ 0xB7493A21) & 3) >= (3 if zone == "VOLCANIC_CRATER" else 1):
        return None, 0, 0
    tier = candidate_rarity(row, seed)
    band = x * 12 // 40075000
    column = 3 if zone == "VOLCANIC_CRATER" else 2
    members = [(r[0], r[column]) for r in VOLCANIC_SPECIALISTS
               if r[1] == tier and r[column] and masks[r[0]] & (1 << band)
               and (r[0] not in land_rules or land_rule_allows(land_rules[r[0]], row))]
    total = sum(weight for _, weight in members)
    if not total:
        return None, 0, 0
    # Expanded-ticket oracle independently verifies weighted ordering.
    tickets = [name for name, weight in members for _ in range(weight)]
    return tickets[mix(h ^ 0x39B4D168) % len(tickets)], len(members), total



def aquatic_rows(*, baseline=False, legacy=False):
    for row in atlas_water_habitats.rows(baseline=baseline, legacy=legacy):
        yield row["species"], row


def actual_water_pool(water, temperature, basin_height, layer=0, legacy=False):
    if water == "SEA":
        drop = 121 - basin_height  # ATLAS_PLAN_SEA
        if legacy or layer == 1:
            if drop >= 32:
                return "DEEP_SEA"
        if not legacy and temperature < 135:
            return "COLD_SEA"
        return "OFFSHORE_SEA" if drop >= 10 else "SEA"
    if legacy and water == "LAKE" and temperature < 135:
        return "COLD_LAKE"
    return water


def mix(value):
    value &= 0xffffffff
    value = ((value ^ (value >> 16)) * 0x7FEB352D) & 0xffffffff
    value = ((value ^ (value >> 15)) * 0x846CA68B) & 0xffffffff
    return value ^ (value >> 16)


def candidate_rarity(row, seed):
    x, y = int(row["x"]) % 40075000, int(row["y"])
    draw = mix(seed ^ (x * 0x9E3779B1) ^ (y * 0x85EBCA77))
    if int(row.get("layer", 0)):
        draw = mix(draw ^ 0xD1B54A35)
    roll = mix(draw ^ 0xC8013EA4) % 1000
    return "COMMON" if roll < 700 else "UNCOMMON" if roll < 920 else "RARE" if roll < 990 else "VERY_RARE"


def actual_land_pool(row, seed):
    """Independently replay the birth-pool classification from terrain + seed.

    The coordinate hash matters because coast and upland override the local
    biome for three of four draws, while extreme cold always wins.
    """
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


def species_ids():
    source = (ROOT / "include/constants/species.h").read_text()
    ids = {name: int(i) for name, i in re.findall(r"^\s*SPECIES_(\w+) = (\d+),", source, re.M)}
    for name, target in re.findall(r"^\s*SPECIES_(\w+) = SPECIES_(\w+),", source, re.M):
        if target in ids:
            ids[name] = ids[target]
    return ids


def family_range(seed, family):
    value = (seed ^ family * 0x9E3779B1 ^ 0x7A264829) & 0xffffffff
    value = ((value ^ (value >> 16)) * 0x7FEB352D) & 0xffffffff
    value = ((value ^ (value >> 15)) * 0x846CA68B) & 0xffffffff
    value ^= value >> 16
    start, span = ((value & 0xffff) * 12) >> 16, 5 + ((value >> 16) & 3)
    arc = ((1 << span) - 1) << start
    return (arc | (arc >> 12)) & 0xfff


def terrain_classes(row):
    biome, elevation, temperature, landform, water, basin = (int(row[x]) for x in
        ("biome", "elevation", "temperature", "landform", "water", "basin_height"))
    if water == 0:
        result = ["dry", NAMES[biome].lower()]
        zone = volcanic_zone(row)
        if zone:
            result.append(zone.lower())
        if landform in (3, 7) and temperature < 85:
            result.append("cold_shore")
        if landform == 2 and temperature < 45 and elevation > 185:
            result.append("cold_mountain")
        if landform == 3 and 121 <= elevation <= 127 and biome not in (7, 8):
            result.append("sandy_coast")
            if row.get("material") == "1":
                result.append("verified_sand_material")
        if landform == 7:
            result.append("rock_coast")
        if elevation > 195:
            result.append("upland")
        if land_rule_allows("WOODLAND", row):
            result.append("woodland")
        if land_rule_allows("PEAT_WETLAND", row):
            result.append("peat_wetland_proxy")
        if "valley" in row and land_rule_allows("RIVER_MARGIN", row):
            result.append("river_margin_proxy")
        if land_rule_allows("COOL_FOREST_OR_CRAG", row):
            result.append("cool_woodland_or_crag")
        return result
    if water == 1:
        result = ["marine"]
        if temperature < 135:
            result.append("cold_sea")
        drop = 121 - basin
        result.append("deep_basin" if drop >= 32 else "offshore" if drop >= 10 else "shallow_sea")
        return result
    return ["freshwater", "river" if water == 2 else "lake"] + (["cold_freshwater"] if temperature < 135 else [])


def land_rule_allows(rule, row):
    biome, elevation, temperature, landform = (int(row[x]) for x in ("biome", "elevation", "temperature", "landform"))
    crag = landform in (6, 7, 9) or (landform == 2 and elevation > 185)
    woodland = biome in (2, 6) and elevation < 186 and landform not in (3, 7, 8, 9, 10, 11)
    peat = landform not in (3, 7) and (landform == 10 or (int(row["moisture"]) > 160 and (biome == 8 or (biome == 6 and elevation < 132))))
    if rule == "SANDY_SHORE":
        return landform == 3 and 121 <= elevation < 128 and biome not in (7, 8)
    if rule == "COOL_SHORE":
        return temperature < 85 and landform in (3, 7)
    if rule == "CRAG":
        return crag
    if rule == "SNOWY_HIGHLAND":
        return biome == 7 and temperature < 45 and landform == 2 and elevation > 185
    if rule == "COOL_FOREST_OR_CRAG":
        return (temperature < 125 and woodland) or (temperature < 85 and crag)
    if rule == "WOODLAND":
        return woodland
    if rule == "PEAT_WETLAND":
        return peat
    if rule == "RIVER_MARGIN":
        return landform not in (3, 7) and (landform in (10, 11) or (int(row["valley"]) != 255 and int(row["moisture"]) > 160))
    raise ValueError(f"unknown land rule {rule}")


def write_ranges(out, by_class, by_species, species_in_band, roster, seed, family_ids, names, sites, sites_by_layer, legacy):
    with (out / "range_class_distribution.csv").open("w", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["terrain_class", "layer", "longitude_band", "candidate_coordinates", "selected_candidates", "tile_rejected"])
        for (cls, layer, band), counts in sorted(by_class.items()):
            writer.writerow([cls, layer, band, counts["tested"], counts["selected"], counts["tile_rejected"]])
    ids = {name: species for species, name in names.items()}
    with (out / "species_ranges.csv").open("w", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["species", "potential_range_mask", "observed_bands", "layers", "windows", "min_temp", "max_temp", "min_elevation", "max_elevation", "terrain_classes"])
        for name in sorted(roster):
            b = by_species[name]
            temp, elev = b["temperature"], b["elevation"]
            mask = "" if legacy else f"{family_range(seed, family_ids.get(name, ids[name])):03x}"
            writer.writerow([name, mask, " ".join(map(str, sorted(b["bands"]))),
                " ".join(map(str, sorted(b["layers"]))), len(b["sites"]),
                min(temp) if temp else "", max(temp) if temp else "", min(elev) if elev else "",
                max(elev) if elev else "", " ".join(sorted(b["classes"]))])
    with (out / "window_richness.csv").open("w", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["biome", "sector", "center_x", "center_y", "layer", "candidate_samples", "distinct_species", "selected_candidates"])
        for (site, layer), counts in sorted(sites_by_layer.items()):
            births = sum(count for name, count in counts.items() if name != "-")
            writer.writerow([*site, layer, sum(counts.values()), sum(name != "-" for name in counts), births])
    if not legacy:
        groups = defaultdict(list)
        for name in roster:
            groups[family_ids.get(name, ids[name])].append(name)
        with (out / "family_ranges.csv").open("w", newline="") as stream:
            writer = csv.writer(stream)
            writer.writerow(["family_root_id", "potential_range_mask", "members", "observed_members", "observed_bands_union", "observed_pairs_sharing_band", "observed_pairs"])
            for family, members in sorted(groups.items()):
                present = [name for name in members if by_species[name]["bands"]]
                pairs = list(combinations(present, 2))
                common = sum(bool(by_species[a]["bands"] & by_species[b]["bands"]) for a, b in pairs)
                union = set().union(*(by_species[n]["bands"] for n in present))
                writer.writerow([family, f"{family_range(seed, family):03x}", " ".join(sorted(members)), len(present), " ".join(map(str,sorted(union))), common, len(pairs)])
    print("Distinct sampled species by longitude band (not area-weighted abundance):",
          ", ".join(f"{i}:{len(species_in_band[i])}" for i in range(12)))
    print("Largest sampled 96×96 window richness:", max(map(len, sites.values()), default=0))
    print("Species missing:", ", ".join(sorted(name for name in roster if not by_species[name]["bands"])) or "none")


def expected_candidate(row, seed, pools, weights, masks, land_rules):
    """Replay active membership/weight choice independently on observed geography.

    Primary and supplemental catalog order is meaningful. Uniform eligible
    weights retain old rank semantics (rather than changing seeded identities).
    Selection prior to the final native tile check is compared separately.
    """
    x, y = int(row["x"]) % 40075000, int(row["y"])
    band = x * 12 // 40075000
    layer = int(row.get("layer", 0))
    hash_value = mix(seed ^ x * 0x9E3779B1 ^ y * 0x85EBCA77)
    if layer:
        hash_value = mix(hash_value ^ 0xD1B54A35)
    if mix(hash_value ^ 0xA341316C) % 1000 >= 10:
        raise ValueError(f"unexpected non-candidate sample {x},{y},layer{layer}")
    tier = candidate_rarity(row, seed)
    water = WATER[int(row["water"])]
    if int(row["landform"]) > 12 or (water == "DRY" and (layer or int(row["biome"]) == 0)):
        return None, 0, 0
    if water == "DRY":
        specialist = volcanic_expected(row, seed, masks, land_rules)
        if specialist[0]:
            return specialist
        pool = actual_land_pool(row, seed)
        draw = mix(hash_value ^ 0xDE97B31D)
        pick = draw >> 4
        if tier in ("COMMON", "UNCOMMON") and draw & 12:
            pool_id = atlas_habitats.HABITATS.index(pool)
            pick = mix(seed ^ (x >> 16) * 0x9E3779B1
                       ^ ((y + 10001500) >> 16) * 0x85EBCA77
                       ^ pool_id * 0xC2B2AE35 ^ TIERS.index(tier))
    else:
        pool = actual_water_pool(water, int(row["temperature"]), int(row["basin_height"]), layer)
        pick = mix(hash_value ^ 0x6A09E667)
    eligible = []
    for name in pools[(pool, tier)]:
        weight = weights[(pool, name)]
        if not weight or not masks[name] & (1 << band):
            continue
        if water == "DRY" and name in land_rules and not land_rule_allows(land_rules[name], row):
            continue
        eligible.append((name, weight))
    total = sum(weight for _, weight in eligible)
    if not eligible:
        return None, 0, 0
    if len({weight for _, weight in eligible}) == 1:
        return eligible[pick % len(eligible)][0], len(eligible), total
    rank = pick % total
    for name, weight in eligible:
        if rank < weight:
            return name, len(eligible), total
        rank -= weight
    raise AssertionError("weighted rank escaped eligible members")


def report_missing_opportunities(out, roster, examples, seed, family_ids, names, land_rules):
    missing = roster.keys() - examples.keys()
    ids = {name: species for species, name in names.items()}
    opportunities = {name: Counter() for name in missing}
    masks = {name: family_range(seed, family_ids.get(name, ids[name])) for name in missing}
    if missing:
        pool_missing = defaultdict(list)
        for name in missing:
            for pool in roster[name]["habitats"]:
                pool_missing[pool].append(name)
        with (out / "locations.csv").open() as source:
            for row in csv.DictReader(source):
                water = WATER[int(row["water"])]
                layer = int(row.get("layer", 0))
                pool = actual_land_pool(row, seed) if water == "DRY" else actual_water_pool(water, int(row["temperature"]), int(row["basin_height"]), layer)
                band = (int(row["x"]) % 40075000) * 12 // 40075000
                eligible_missing = set(pool_missing[pool])
                zone = volcanic_zone(row)
                if zone:
                    column = 3 if zone == "VOLCANIC_CRATER" else 2
                    eligible_missing.update(r[0] for r in VOLCANIC_SPECIALISTS
                                            if r[0] in missing and r[column])
                for name in eligible_missing:
                    if roster[name].get("layer") == "UNDERWATER" and not layer:
                        continue
                    if name in land_rules and not land_rule_allows(land_rules[name], row):
                        continue
                    opportunities[name]["suitable_pool"] += 1
                    if not masks[name] & (1 << band):
                        continue
                    opportunities[name]["in_range"] += 1
                    if roster[name]["rarity"] == candidate_rarity(row, seed):
                        opportunities[name]["matching_rarity"] += 1
    with (out / "missing_opportunities.csv").open("w", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["species", "sampled_suitable_pool", "sampled_within_range", "sampled_matching_rarity"])
        for name, counts in sorted(opportunities.items()):
            writer.writerow([name, counts["suitable_pool"], counts["in_range"], counts["matching_rarity"]])
            print(f"Missing {name}: {counts['suitable_pool']} suitable candidates, {counts['in_range']} in range, {counts['matching_rarity']} correct tier")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seed", type=int, default=3833228140)
    parser.add_argument("--species-source", type=Path, help="preprocessed src/pokemon.c for graphics audit")
    parser.add_argument("--sites", type=int, default=1, help="windows per biome per longitude cell (1–64; third by default, twelfth with --bands)")
    parser.add_argument("--require-all", action="store_true", help="fail if any pool member was missed")
    parser.add_argument("--include-candidates", action="store_true", help="legacy alias: survey the active roster")
    baseline = parser.add_mutually_exclusive_group()
    baseline.add_argument("--baseline88", action="store_true", help="survey the original 88-species roster in an isolated fixture")
    baseline.add_argument("--baseline150", action="store_true", help="survey the original 150-species roster in an isolated fixture")
    baseline.add_argument("--baseline300", action="store_true", help="survey the original 300-species roster (24 water species) in an isolated fixture")
    baseline.add_argument("--baseline400", action="store_true", help="replay the entire historical 400-species selector before range calibration")
    baseline.add_argument("--baseline324", action="store_true", help="survey the historical 324-species roster (48 water species) in an isolated fixture")
    baseline.add_argument("--milestone", choices=(200,250), type=int, help="survey an intermediate land rollout in an isolated fixture")
    parser.add_argument("--strict", action="store_true", help="surface-only passable candidate survey, separate cold-lake sampling and seam equivalence (use --ranges for both layers)")
    parser.add_argument("--ranges", action="store_true", help="survey separate surface and underwater layers on strict passable terrain, reporting twelve geographic bands")
    parser.add_argument("--bands", action="store_true", help="with --ranges, sample windows in each of twelve longitude bands rather than three thirds")
    parser.add_argument("--bank-sites", action="store_true", help="include dry eligible river-margin tiles around the natural river-center survey windows")
    args = parser.parse_args()
    if args.bank_sites and not args.ranges:
        parser.error("--bank-sites requires --ranges")
    if args.bands and not args.ranges:
        parser.error("--bands requires --ranges")
    if not 1 <= args.sites <= 64:
        parser.error("sites must be 1–64")
    seed = args.seed
    if not 0 <= seed < 2**32:
        parser.error("seed must fit u32")
    if (args.baseline88 or args.baseline150 or args.baseline300 or args.baseline324 or args.baseline400 or args.milestone) and args.include_candidates:
        parser.error("choose baseline or active roster")
    sources = (atlas_habitats.BASELINE88_SOURCES if args.baseline88 else
               atlas_habitats.BASELINE150_SOURCES if args.baseline150 else
               atlas_habitats.BASELINE324_SOURCES if args.baseline300 or args.baseline324 or args.milestone else
               atlas_habitats.BASELINE400_SOURCES if args.baseline400 else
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
                roster[row["species"]] = dict(row, habitats={row["habitat"]})
    expected_count = 88 if args.baseline88 else 150 if args.baseline150 else 300 if args.baseline300 else 324 if args.baseline324 else 400 if args.baseline400 else args.milestone
    if not expected_count and args.require_all and not args.ranges:
        parser.error("active require-all needs --ranges because deep-sea species are submerged-only")
    for name, row in aquatic_rows(baseline=bool(expected_count and expected_count < 324), legacy=bool(expected_count and expected_count >= 324)):
        if name in roster:
            raise ValueError(f"duplicate aquatic species {name}")
        roster[name] = dict(row, habitats={row["habitat"]})
    calibration = []
    explicit_memberships = []
    if not expected_count:
        explicit_memberships = atlas_habitat_supplements.rows()
        for row in explicit_memberships:
            entry = roster[row["species"]]
            if entry["rarity"] != row["rarity"]:
                raise ValueError("supplemental rarity disagrees with primary roster")
            entry["habitats"].add(row["habitat"])
        calibration = atlas_land_calibration.rows()
        for row in calibration:
            entry = roster[row["species"]]
            if entry["rarity"] != row["rarity"]:
                raise ValueError("calibrated rarity disagrees with primary roster")
            if row["weight"]:
                entry["habitats"].add(row["habitat"])
            else:
                entry["habitats"].remove(row["habitat"])
    if expected_count and len(roster) != expected_count:
        raise ValueError("unexpected isolated roster size")
    out = ROOT / "build/fauna" / str(seed)
    prefix = "milestone" if args.milestone else "baseline" if expected_count else "active"
    out = out / f"{prefix}{len(roster)}"
    if args.sites > 1:
        out = out / f"sites-{args.sites}"
    if args.ranges:
        out = out / (("range-bands" if args.bands else "ranges") + ("-bank-sites" if args.bank_sites else ""))
    elif args.strict:
        out = out / "strict"
    if (ROOT / "src/data/atlas_habitats.h").read_text() != atlas_habitats.render():
        raise ValueError("production habitat header is stale")
    if (ROOT / "src/data/atlas_habitat_supplements.h").read_text() != atlas_habitat_supplements.render():
        raise ValueError("production habitat supplements are stale")
    if atlas_land_calibration.TARGET.read_text() != atlas_land_calibration.render():
        raise ValueError("production land calibration is stale")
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
            (work / "data/atlas_water_habitats.h").write_text(atlas_water_habitats.render(baseline=expected_count < 324, legacy=expected_count >= 324))
            per_habitat = (args.milestone - 150) // 10 if args.milestone else None
            (work / "data/atlas_habitats.h").write_text(
                atlas_habitats.render(sources, expansion_300_per_habitat=per_habitat))
            (work / "atlas_pokemon.c").write_text("#define ATLAS_HABITAT_LEGACY\n" + (ROOT / "src/atlas_pokemon.c").read_text())
            overrides["pokemon"] = work / "atlas_pokemon.c"
        compile_sampler(exe, "fauna.c", ("pokemon", "range"), overrides)
        with (out / "locations.csv").open("w") as f:
            subprocess.run([exe, str(seed), str(args.sites)] + (["range-bands-banks" if args.bank_sites else "range-bands"] if args.bands else ["range-banks" if args.bank_sites else "ranges"] if args.ranges else ["strict-active" if args.strict else "active"] if not expected_count else ["strict"] if args.strict else []), stdout=f, check=True)
    examples = {}
    by_class = defaultdict(Counter)
    by_species = defaultdict(lambda: {"bands": set(), "layers": set(), "sites": set(), "temperature": [], "elevation": [], "classes": set()})
    species_in_band = defaultdict(set)
    family_ids = {}
    land_rules = {}
    if not expected_count:
        ids = species_ids()
        for member, family in re.findall(r"ATLAS_RANGE_FAMILY\(\s*(\w+)\s*,\s*(\w+)\s*\)", (ROOT / "include/atlas_range_families.def").read_text()):
            family_ids[member] = ids[family]
        land_rules = dict(re.findall(r"ATLAS_LAND_RULE\(\s*(\w+)\s*,\s*(\w+)\s*\)", (ROOT / "include/atlas_land_suitability.def").read_text()))
    masks = {name: family_range(seed, family_ids.get(name, ids[name])) for name in roster} if not expected_count else {}
    pools = defaultdict(list)
    weights = defaultdict(lambda: 2)
    if not expected_count and args.ranges:
        for name, entry in roster.items():
            pools[(entry["habitat"], entry["rarity"])].append(name)
        for row in explicit_memberships:
            pools[(row["habitat"], row["rarity"])].append(row["species"])
        for row in sorted(calibration, key=lambda r: ids[r["species"]]):
            name, habitat = row["species"], row["habitat"]
            weights[(habitat, name)] = row["weight"]
            if row["extra"]:
                pools[(habitat, row["rarity"])].append(name)
        weighted_counts = defaultdict(Counter)
    sites = defaultdict(Counter)
    sites_by_layer = defaultdict(Counter)
    pool_counts = defaultdict(Counter)
    with (out / "locations.csv").open() as f:
        for row in csv.DictReader(f):
            water = WATER[int(row["water"])]
            label = NAMES[int(row["biome"])] if water == "DRY" else water.title()
            site = (label, row["sector"], row["center_x"], row["center_y"])
            species = int(row["species_id"])
            name = names[species] if species else "-"
            layer = int(row.get("layer", 0))
            band = (int(row["x"]) % 40075000) * 12 // 40075000
            classes = terrain_classes(row)
            specialist = volcanic_expected(row, seed, masks, land_rules)[0] if not expected_count else None
            if specialist and int(row["raw_species_id"]) != ids[specialist]:
                raise ValueError(f"volcanic selector mismatch for {specialist} at {row['x']},{row['y']}")
            if row.get("bank_stratum") == "1":
                classes.append("targeted_bank_stratum")
            if args.ranges and not expected_count:
                expected_species, eligibility, weight_sum = expected_candidate(row, seed, pools, weights, masks, land_rules)
                raw_species = int(row["raw_species_id"])
                expected_id = ids[expected_species] if expected_species else 0
                if raw_species != expected_id:
                    raise ValueError(f"Weighted selector mismatch at {row['x']},{row['y']}: expected {expected_species}, got {names.get(raw_species, raw_species)}")
                pool = actual_land_pool(row, seed) if water == "DRY" else actual_water_pool(water, int(row["temperature"]), int(row["basin_height"]), layer)
                tier = candidate_rarity(row, seed)
                summary = weighted_counts[(volcanic_zone(row) if specialist else pool, tier, layer, band)]
                summary["tested"] += 1
                summary["eligible_members"] += eligibility
                summary["total_weight"] += weight_sum
                summary["selected"] += bool(raw_species)
                summary["tile_rejected"] += int(row["tile_rejected"])
            if args.ranges:
                for cls in classes:
                    by_class[(cls, layer, band)]["tested"] += 1
                    by_class[(cls, layer, band)]["tile_rejected"] += int(row.get("tile_rejected", 0))
            sites[site][name] += 1
            if args.ranges:
                sites_by_layer[(site,layer)][name] += 1
            if species:
                if name not in roster:
                    raise ValueError(f"unregistered selected species {name}")
                entry = roster[name]
                expected = entry["habitats"]
                actual = actual_land_pool(row, seed) if water == "DRY" else actual_water_pool(water, int(row["temperature"]), int(row["basin_height"]), layer, bool(expected_count))
                if specialist == name:
                    actual = volcanic_zone(row)
                elif actual not in expected:
                    raise ValueError(f"{name}: expected {expected}, selected in {actual}")
                if not expected_count:
                    if name in land_rules and not land_rule_allows(land_rules[name], row):
                        raise ValueError(f"{name}: selected outside reviewed land rule {land_rules[name]}")
                    if entry.get("layer") == "UNDERWATER" and layer != 1:
                        raise ValueError(f"{name}: submerged-only species selected on surface")
                    mask = family_range(seed, family_ids.get(name, species))
                    if not mask & (1 << band):
                        raise ValueError(f"{name}: band {band} outside authored family range {mask:03x}")
                if args.ranges:
                    for cls in classes:
                        by_class[(cls, layer, band)]["selected"] += 1
                    b = by_species[name]
                    b["bands"].add(band); b["layers"].add(layer); b["sites"].add(site)
                    b["temperature"].append(int(row["temperature"]))
                    b["elevation"].append(int(row["elevation"]))
                    b["classes"].update(classes)
                    species_in_band[band].add(name)
                tier = TIERS[int(row["rarity"])]
                if entry["rarity"] != tier or candidate_rarity(row, seed) != tier:
                    raise ValueError(f"Wrong tier for {name}")
                pool_counts[(actual, tier, row["sector"])][name] += 1
                examples.setdefault(name, [name, species, seed, row["x"], row["y"],
                                           site[0], actual, tier])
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
    if args.ranges:
        write_ranges(out, by_class, by_species, species_in_band, roster, seed, family_ids, names, sites, sites_by_layer, bool(expected_count))
        if not expected_count:
            with (out / "weighted_density.csv").open("w", newline="") as stream:
                writer = csv.writer(stream)
                writer.writerow(["pool", "rarity", "layer", "longitude_band", "candidate_samples", "eligible_member_sum", "eligible_weight_sum", "selected_births", "native_tile_rejections"])
                for key, counts in sorted(weighted_counts.items()):
                    writer.writerow([*key, counts["tested"], counts["eligible_members"], counts["total_weight"], counts["selected"], counts["tile_rejected"]])
            report_missing_opportunities(out, roster, examples, seed, family_ids, names, land_rules)
    if args.require_all and roster.keys() - examples.keys():
        raise SystemExit("Missing species: " + ", ".join(sorted(roster.keys() - examples.keys())))


if __name__ == "__main__":
    main()
