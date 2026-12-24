"""Verify the explicit secondary-membership overlay independently of C selector tests."""
import csv
from pathlib import Path
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "dev_scripts"))

import atlas_habitat_supplements as supplements
import atlas_habitats as land
import atlas_water_habitats as water

rows = supplements.rows()
assert {(r["medium"], r["habitat"], r["rarity"], r["species"]) for r in rows} == {
    ("LAND", "COAST", "COMMON", "PIPLUP"),
    ("LAND", "COAST", "UNCOMMON", "PRINPLUP"),
    ("LAND", "COAST", "RARE", "EMPOLEON"),
    ("WATER", "RIVER", "UNCOMMON", "MARILL"),
    ("WATER", "COLD_SEA", "COMMON", "TENTACOOL"),
    ("WATER", "SEA", "RARE", "TENTACRUEL"),
    ("WATER", "SEA", "COMMON", "STARYU"),
}
assert len(rows) == 7
assert {r["species"] for r in rows if r.get("temperature_policy")=="BOTH_SEA_TEMPERATURES"} == {"TENTACOOL","TENTACRUEL","STARYU"}
names, starts = supplements.spans("LAND")
assert names == ["PIPLUP", "PRINPLUP", "EMPOLEON"]
assert starts[land.HABITATS.index("COAST")] == [0, 1, 2, 3, 3]
assert starts[-1][-1] == 3
names, starts = supplements.spans("WATER")
assert names == ["STARYU", "TENTACRUEL", "MARILL", "TENTACOOL"]
assert starts[water.ACTIVE_HABITATS.index("SEA") + 1] == [0, 1, 1, 2, 2]
assert starts[water.ACTIVE_HABITATS.index("RIVER") + 1] == [2, 2, 3, 3, 3]
assert starts[water.ACTIVE_HABITATS.index("COLD_SEA") + 1] == [3, 4, 4, 4, 4]
assert starts[-1][-1] == 4
assert supplements.TARGET.read_text() == supplements.render()


def reject(records):
    with tempfile.TemporaryDirectory() as d:
        path = Path(d) / "invalid.csv"
        with path.open("w", newline="") as f:
            writer = csv.DictWriter(f, fieldnames=list(rows[0]))
            writer.writeheader()
            writer.writerows(records)
        try:
            supplements.rows(path)
        except ValueError:
            return
        raise AssertionError(f"invalid supplement accepted: {records}")


penguin, marill = rows[0], next(r for r in rows if r["species"]=="MARILL")
reject(rows + [penguin])  # same extra membership
reject([dict(penguin, habitat="TUNDRA")])  # same primary membership
reject([dict(penguin, rarity="VERY_RARE")])  # accidental tier promotion/demotion
reject([dict(penguin, medium="WATER", habitat="RIVER")])  # crosses medium
reject([dict(penguin, species="NONE")])  # not active
reject([dict(marill, habitat="LAKE")])  # duplicate primary
reject([dict(marill, habitat="SEA")])  # freshwater-to-marine bypass
reject([dict(marill, species="CHINCHOU", rarity="COMMON", habitat="OFFSHORE_SEA")])  # deep-only bypass
reject([dict(penguin, species="DEERLING_SPRING")])  # canonical roster alias must not be duplicated
reject([dict(marill, species="SEEL", habitat="SEA")])  # cold-marine bypass
reject([dict(marill, source="")])  # missing evidence
cold = next(r for r in rows if r["species"]=="TENTACOOL")
reject([dict(cold, temperature_policy="")])  # cross-temperature requires explicit reviewed policy
reject([dict(cold, temperature_policy="unknown")])
reject([dict(cold, habitat="RIVER")])  # explicit temperature policy never bypasses salinity
reject([dict(cold, habitat="DEEP_SEA")])  # or layer
print("PASS 7 explicit same-tier secondary memberships, ROM span generation and invalid overlay rejection")
