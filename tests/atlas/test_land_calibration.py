"""Check the weighted overlay independently of runtime selector tests."""
import csv
from pathlib import Path
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "dev_scripts"))

import atlas_land_calibration as calibration
import atlas_habitats as land
import atlas_habitat_supplements as supplements
from atlas_range_families import species_ids

records = calibration.rows()
ids = species_ids()
primary, existing = calibration.originals()
active = dict.fromkeys(existing, 2)
for row in records:
    key = row["species"], row["habitat"]
    assert row["extra"] == (key not in existing)
    assert row["rarity"] == primary[ids[row["species"]]]["rarity"]
    active[key] = row["weight"]
assert len(primary)==428
assert {name for (name,habitat),weight in active.items() if weight} == {r["species"] for r in primary.values()}
assert len(active) <= 32*len(land.TIERS)*len(land.HABITATS)
assert calibration.TARGET.read_text() == calibration.render()
overrides, weights, starts, extra, extra_starts = calibration.tables()
for i, habitat in enumerate(land.HABITATS):
    expected = {row["species"]: row["weight"] for row in records if row["habitat"]==habitat and row["weight"]!=2}
    assert dict(zip(overrides[starts[i]:starts[i+1]],weights[starts[i]:starts[i+1]]))==expected
    numbers = [ids[n] for n in overrides[starts[i]:starts[i+1]]]
    assert numbers == sorted(set(numbers))
    for j, tier in enumerate(land.TIERS):
        a,b = extra_starts[i][j:j+2]
        expected = sorted((r["species"] for r in records if r["extra"] and r["habitat"]==habitat and r["rarity"]==tier),key=ids.get)
        assert extra[a:b]==expected

# Isolated synthetic overlay exercises explicit replacement/removal, addition,
# default weight and existing supplemental row changes. No production CSV writes.
def row(species,habitat,weight,reason="test rationale",source="test evidence"):
    return dict(species=species,habitat=habitat,weight=weight,reason=reason,source=source)

def parse(*batches):
    with tempfile.TemporaryDirectory() as d:
        paths=[]
        for i,batch in enumerate(batches):
            path=Path(d)/f"{i}.csv";paths.append(path)
            with path.open("w",newline="") as f:
                writer=csv.DictWriter(f,fieldnames=calibration.FIELDS)
                writer.writeheader();writer.writerows(batch)
        return calibration.rows(paths)

def reject(*batches):
    try:
        parse(*batches)
    except ValueError:
        return
    raise AssertionError(f"invalid calibration accepted: {batches}")

move = [row("PACHIRISU","TUNDRA",0),row("PACHIRISU","FOREST",4),row("PACHIRISU","TAIGA",2)]
adjust = [row("PIPLUP","COAST",1)]
valid = parse(move,adjust)
assert [(r["weight"],r["extra"]) for r in valid]==[(0,False),(4,True),(2,True),(1,False)]
reject([move[0]])  # removing the last membership
reject(move,[move[1]])  # cross-file duplicate
reject([row("PACHIRISU","JUNGLE",0)])  # absent membership
reject([row("PACHIRISU","FOREST",3)])  # weight vocabulary
reject([row("PACHIRISU","WATER",2)])  # non-land pool
reject([row("MARILL","COAST",2)])  # water roster
reject([row("DEERLING_SPRING","FOREST",2)])  # alias
reject([row("NONE","FOREST",2)])
reject([row("PACHIRISU","FOREST",2,reason="")])
reject([row("PACHIRISU","FOREST",2,source="")])
# The physical scan count includes removed rows as well as active candidates.
# Add more than 32 same-tier memberships in one pool and reject the input.
too_many = [row(r["species"], "FOREST", 2) for r in primary.values()
            if r["rarity"]=="COMMON" and (r["species"],"FOREST") not in existing][:33]
assert len(too_many)==33
reject(too_many)
print(f"PASS {len(records)} calibrated land rows; {sum(w>0 for w in active.values())} live memberships / {len(primary)} unique roster species; bad overlay rejection")
