"""Require exact membership in the currently active land roster."""
import csv
import re
import sys
from pathlib import Path

root = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root / "dev_scripts"))
import atlas_habitats
species = set()
reviewed = {}
for filename in atlas_habitats.ACTIVE_SOURCES:
    with filename.open() as f:
        for record in csv.DictReader(f):
            assert record["species"] not in species
            species.add(record["species"])
            if "mask" in record:
                reviewed[record["species"]]=(int(record["mask"]),int(record["favorite"]))
rows = re.findall(r"^ATLAS_LAND_DIET\(([A-Z0-9_]+), (\d+), (\d+)\)$",
                  (root / "include/atlas_land_diet.def").read_text(), re.M)
assert len(rows) == len(species)
assert {name for name, _, _ in rows} == species
for name, m, f in rows:
    m, f = int(m), int(f)
    assert 1 <= m <= 7 and m & 1 and f in (1, 2, 4) and m & f
    if name in reviewed:assert (m,f)==reviewed[name], name
print(f"PASS exactly {len(species)} active terrestrial diet profiles, all preserve berry fallback")
