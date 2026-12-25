"""Independent authored-data guard tests for transport profile compilation."""
import csv
from pathlib import Path
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "dev_scripts"))
import atlas_transport_profiles as profiles

with profiles.SOURCE.open() as f:
    authored = {r["species"]: r for r in csv.DictReader(f)}
generated = profiles.rows()
assert len(authored) == len(generated) == 44
ids = [r[0] for r in generated]
assert ids == sorted(set(ids))
assert {r[1]: r[-1] for r in generated if r[-1]} == {"FLOATZEL":12, "LAPRAS":80, "MANTINE":60}
assert {r[1]: (r[6],r[12]) for r in generated if r[8] & profiles.MODES["SKY"]} == {
    "BRAVIARY": (1100,3), "YANMEGA": (1000,3), "CORVIKNIGHT": (1100,3),
}
assert profiles.TARGET.read_text() == profiles.render()
assert profiles.dimension(".height = 16,", "height", "fixture") == 16
for body in ("", ".height = -1,", ".height = 65536,", ".height = (X ? 16 : 12),",
             ".height = 16, .height = 17,"):
    try:
        profiles.dimension(body, "height", "fixture")
    except ValueError:
        pass
    else:
        raise AssertionError(f"Invalid source passed: {body}")


def reject(records):
    with tempfile.TemporaryDirectory() as d:
        path = Path(d) / "invalid.csv"
        with path.open("w", newline="") as f:
            w = csv.DictWriter(f, fieldnames=profiles.FIELDS)
            w.writeheader()
            w.writerows(records)
        try:
            profiles.rows(path)
        except ValueError:
            return
        raise AssertionError(f"Malformed transport input passed: {records}")


cyclizar = authored["CYCLIZAR"]
floatzel = authored["FLOATZEL"]
magikarp = authored["MAGIKARP"]
braviary = authored["BRAVIARY"]
for changes in (
    {"species": "SLUGMA"}, # source exists but not in current Atlas roster
    {"species": "NONEXISTENT"},
    {"width_dm": "0"},
    {"length_dm": "-1"},
    {"carry_hg": "65536"},
    {"abilities": "GROUND|GROUND"},
    {"abilities": "FLYING"},
    {"carry_modes": "WATER"},
    {"carry_modes": "NONE"},
    {"carry_hg": "0"},
    {"ground_pace": "6"},
    {"ground_pace": "0"},
    {"water_pace": "1"},
    {"min_water_depth_m": "1"},
    {"traction": "9"},
    {"reason": ""},
    {"abilities": "GROUND|SPATIAL"},
):
    reject([dict(cyclizar, **changes)])
reject([dict(cyclizar, max_dive_depth_m="12")])
reject([dict(floatzel, max_dive_depth_m="-1")])
reject([dict(floatzel, max_dive_depth_m="2")])
reject([dict(floatzel, max_dive_depth_m="256")])
reject([dict(floatzel, min_water_depth_m="13")])
reject([dict(braviary, abilities="GROUND", sky_pace="0")]) # carrier needs self ability
reject([dict(braviary, sky_pace="0")])
reject([dict(braviary, carry_hg="0")])
reject([dict(braviary, min_water_depth_m="1")])
reject([dict(braviary, max_dive_depth_m="12")])
reject([cyclizar, cyclizar])
reject([dict(floatzel, min_water_depth_m="0")])
reject([dict(floatzel, min_water_depth_m="256")])
reject([dict(magikarp, carry_modes="GROUND")])
reject([dict(magikarp, carry_hg="10")])
reject([dict(floatzel, abilities="WATER", ground_pace="0")]) # traction without ground
reject([])

print("PASS 44 reviewed profile rows, exact source dimensions and generated ordering; malformed input rejected")
