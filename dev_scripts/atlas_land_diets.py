"""Update the generated land-diet suffix from reviewed 500-species catalog parts.

Existing diet rows are historical authored records, not regenerated or reordered.
The appended suffix is checked against the same data driving spawn selection.
"""
import argparse
import csv
import re

import atlas_habitats as land

TARGET = land.ROOT / "include/atlas_land_diet.def"
MARKER = "// Generated 400 -> 500 terrestrial additions by dev_scripts/atlas_land_diets.py.\n"
NEW_SOURCES = (land.EXPANSION_500_WARM_SOURCE, land.EXPANSION_500_COOL_SOURCE)


def render():
    old = TARGET.read_text().split(MARKER, 1)[0]
    if not old.endswith("\n"):
        raise ValueError("unexpected historical terrestrial diet file ending")
    seen = set(re.findall(r"^ATLAS_LAND_DIET\((\w+),", old, re.M))
    names = set()
    for path in land.BASELINE400_SOURCES:
        with path.open() as f:
            names.update(row["species"] for row in csv.DictReader(f))
    if seen != names:
        raise ValueError("historical terrestrial diet and roster disagree")
    lines = []
    for path in NEW_SOURCES:
        with path.open() as f:
            for row in csv.DictReader(f):
                name = row["species"]
                mask, favorite = int(row["mask"]), int(row["favorite"])
                if (name in seen or not 1 <= mask <= 7 or not mask & 1
                        or favorite not in (1, 2, 4) or not mask & favorite):
                    raise ValueError(f"invalid terrestrial diet row: {row}")
                seen.add(name)
                lines.append(f"ATLAS_LAND_DIET({name}, {mask}, {favorite})\n")
    return old + MARKER + "".join(lines)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    content = render()
    if args.check:
        if TARGET.read_text() != content:
            raise SystemExit("Stale land diet additions. Run python3 dev_scripts/atlas_land_diets.py")
    else:
        TARGET.write_text(content)
