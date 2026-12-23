"""Require exact membership in the currently active land roster."""
import csv
import re
from pathlib import Path

root = Path(__file__).resolve().parents[2]
species = set()
for filename in ("habitats.csv", "habitat_expansion_150.csv"):
    with (root / "data/atlas" / filename).open() as f:
        for record in csv.DictReader(f):
            assert record["species"] not in species
            species.add(record["species"])
rows = re.findall(r"^ATLAS_LAND_DIET\(([A-Z0-9_]+), (\d+), (\d+)\)$",
                  (root / "include/atlas_land_diet.def").read_text(), re.M)
assert len(rows) == len(species) == 126
assert {name for name, _, _ in rows} == species
for name, m, f in rows:
    m, f = int(m), int(f)
    assert 1 <= m <= 7 and m & 1 and f in (1, 2, 4) and m & f
print("PASS exactly 126 active terrestrial diet profiles, all preserve berry fallback")
