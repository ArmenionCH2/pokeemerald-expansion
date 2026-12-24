# Weighted individual habitat refinement

This batch builds on the [ecological ranges](ECOLOGICAL_RANGES.md) introduced
at b87f72a6. It preserves the 400-species roster and the existing family range
arcs. The goal is not to put every species into every biome: retain regional
variation while correcting unsupported life-stage exclusions and adding
source-supported habitat preferences.

## Architecture and active data

The existing primary and four supplemental entries remain immutable for
historical replay. Three reviewed overlay CSVs are the only new membership
inputs:

- [Seven evolutionary families](../../data/atlas/land_calibration_families.csv)
- [Chilled crags, woodland and wetland specialists](../../data/atlas/land_calibration_specialists.csv)
- [Terrestrial freshwater-margin preferences](../../data/atlas/land_calibration_banks.csv)

They contain 46 source-reviewed rows across 26 species: 34 additional land
memberships, 31 non-default sparse weights (including one zero-weight
exclusion), and 15 explicit default-weight rows. The final active weighted union
is 388 land memberships plus 49 aquatic memberships, 437 memberships covering
exactly the existing 352 terrestrial and 48 aquatic default forms. No roster
species or rarity tier has changed. The [family audit](ECOLOGICAL_FAMILIES.md)
contains individual rationale, references and future calibration targets.

The generated ROM-only overlay uses sparse per-pool weight lookups and appended
same-tier spans. Default weight is 2; 1 is less preferred and 4 more preferred.
Zero excludes an existing membership without altering the legacy roster.
Apply the family geographic range and actual land suitability gate before
building the eligible mask. Weighted selection takes a deterministic rank over
only the positive eligible weights. Homogeneous eligible spans use the original
uniform rank to preserve exact previous choices. The 1% candidate hash, original
rarity distribution, region favorite hash, water selection and all terrain/save
versions are unchanged. Generated combined spans are capped at 32 (actual
maximum 18); no new per-resident storage or whole-roster scan.

## Habitat improvements

- Pachirisu's old treeless tundra membership is removed. Temperate forest
  and cool woodland are now preferred; the rule concerns appropriate dry
  woodland ground, not proof that every candidate has a nearby tree hole.
- Ursaluna prefers moist inland wetlands/backswamps and can occur in saturated
  cool taiga lowland. This is a peat habitat proxy, not a new peat soil tile.
- Frigibax family gains cool forests, taiga and upland crag memberships while
  retaining existing cold primary habitat. Woodland temperature gate is
  separate from its stricter cold crag gate, because ordinary native forest
  does not exist at the former <85 climate threshold.
- Klawf can use actual rocky inland crags as well as coastal cliffs.
- Pichu/Pikachu/Raichu, Rattata/Raticate, Poochyena/Mightyena, Sentret/Furret,
  Skwovet/Greedent, Patrat/Watchog and Pineco/Forretress now share at least one
  positive habitat. Weighted forest/open-country overlap is separate from
  the seed/family geographic mask; stage-specific preferences still differ.
- Corphish, Crawdaunt and Ducklett gain higher inland wetland weights than
  coast weights. Swanna retains its coastal role and gains wetland affinity.
- Bibarel and Lombre use a conservative dry river-margin proxy: noncoastal
  backswamp/levee or humid river-associated valley. It is not exact adjacent
  freshwater, salinity, or proof of a stream within a fixed distance. No
  amphibious movement, flight, swimming, diet, relationship or other
  behavior change is introduced. Pokémon never consume other Pokémon.

## Evidence

Pure weighted mask helper: 1,771,793 exact independent ticket selections,
including high bit 31, omitted zero weights, malformed mask rejection, and
uniform-coordinate parity. The independent active synthetic acceptance oracle
covers 42 condition cases, 2 seeds, 12 bands: 663,996 accepted out of 762,898
candidates, all 400 species. Aquatic selections remain exactly 218,902.
195,990 uniform land picks replay the old rank, 216,663 use mixed weights,
42,663 produce supplemental births; the removed-primary range was exercised
18,708 times. The sixteen sparse hard land rules and the historical 400
fingerprints (5421074e / edb79960) passed.

These are synthetic acceptance cases, not an estimate of actual world
density. For real terrain use the independent exact selection oracle in
`dev_scripts/atlas_fauna.py`, which reconstructs candidate hash, rarity tier,
habitat choice, family mask, land rule and ordered weighted member rank,
including raw refusals and late native-tile filtering. Existing broad
habitat-stratified samples may miss narrow dry banks; targeted terrain
witnesses supplement those samples instead of relaxing gates.

Final linked ROM SHA-256:
`0411b8d9a6443f0f87954b994037de6c2b3b5e74ced647052a00708dc3d146fb`
and ELF SHA-256:
`3b63b7d56da2136694c9e59ce5bf24e3a3fcef1317d8a18bfff4f2f16f5d4876`.
The linked verifier independently checked 400 distinct species and all sparse
weight/extra ID/span arrays against the authored files.

| Region | Previous | Weighted refinement |
|---|---:|---:|
| EWRAM | 257,904 B | 257,904 B |
| IWRAM | 28,752 B | 28,752 B |
| ROM | 26,996,696 B | 26,997,680 B (+984 B) |

Native regression on the linked production image (no substitutions):
aquatic movement (506 moving observations), underwater same-life/redive
identity and ascent, natural river Marill, natural beach Sandygast, map
fog/pins/native save/Continue, and 50 tracked residents all passed. The
population tour reached 50 at frame 5,882 with 600/600 stationary scheduler
advances and up to three native sprites, matching the prior linked population
milestone. These are emulator display frames, not timing certification on a
physical GBA.

### Real terrain and family overlap

The three actual generation-34 surveys with additional dry bank strata
independently replay every accepted and rejected raw weighted selection:

| Seed | Sites/class | Selected candidate births | Distinct species |
|---:|---:|---:|---:|
| 3833228140 | 32 | 92,514 | 400 |
| 42 | 64 | 166,923 | 400 |
| 1704718496 | 64 | 159,222 | 398 |

The last two missed species were found in explicitly targeted real terrain on
seed 1704718496: Greninja (15497747, -1614904) and Lombre
(16071724, -1929573), rather than widening their geographic ranges or
discarding the hard margin rule. Across survey plus targeted witnesses all
400 have eligible passable birth locations on each tested seed. This is
not an exhaustive guarantee for every possible seed or native admission of
every candidate. Expanded real terrain witnesses are reproducible:
`--case habitat_witnesses` verifies the new locations, retains all 11 old
targeted species/classes (updates coordinates if the approved weighting
changes the deterministic pick), and checks independent allowed habitat
and tier. The historic broad 400 selector remains byte-identical.

A separate matched real terrain audit found **0/21 → 21/21** shared
selector-habitat and 65,536-tile region combinations for the seven recalibrated
families on three seeds (20 in broad windows and one targeted grassland
window for Pichu/Pikachu/Raichu on seed 3833228140).
`--case family_habitat_witnesses` replays 45 actual passable birth locations.
This is potential ecological overlap, not simultaneous native encounters
or a guarantee of instant familial relationships. Across 308,966 surveyed
land candidates, independently replayed rarity and the fixed species rarity
matched for every candidate. The six bank-associated species were also
qualified on four seeds in targeted passable dry-margin sampling. Broad
wetland does not require every point to touch freshwater; only the two
reviewed stream-associated species have the hard dry river-margin gate.

Reproduction:

```sh
python3 dev_scripts/atlas_fauna.py --seed 3833228140 --sites 32 --ranges --bank-sites --require-all
python3 dev_scripts/atlas_fauna.py --seed 42 --sites 64 --ranges --bank-sites --require-all
python3 dev_scripts/atlas_fauna.py --seed 1704718496 --sites 64 --ranges --bank-sites
python3 dev_scripts/test_atlas.py --case habitat_witnesses --case family_habitat_witnesses --case habitat_weight --case habitat_ranges
python3 dev_scripts/verify_atlas_roster.py
```

Across the three selected surveys, the old broad pool sampled 2,874
Pachirisu in tundra; the new weighted samples find none in tundra,
1,605 in forest and 1,128 in taiga. Ursaluna changed from 52 generic
taiga selections to 40 qualifying wetland selections. Klawf now has both
coast and upland crag candidates. The four coast-oriented bank relatives
(Corphish, Crawdaunt, Ducklett, Swanna) have wetland selections as intended.
Bibarel and Lombre have 51 and 42 qualifying dry river-margin selections
in the expanded stratum. These sample counts (different strata sizes)
must not be interpreted as population abundances. The rare optional Baxcalibur forest and Ursaluna saturated taiga
memberships were missed in the broad sample. A separate targeted actual
terrain search qualified Baxcalibur in cool forest on seed 3833228140 at
(18159002, 6604058), elevation 138, temperature 106, tile 888. Ursaluna
TAIGA remains unobserved in targeted sampling; its species is reachable
through verified qualifying wetland habitat.

The matched previous range-only windows have identical accepted birth counts
despite weighted species reassignment (surface/submerged respectively:
77,521/13,257, 146,130/19,111 and 139,861/18,715 for the three seeds).
Median distinct surface species per 96x96 sample changes 11→12, 12→12,
12→13, so overlapping family habitats did not globally homogenize
communities. These matched windows omit the added narrow bank stratum.

### Final native habitat witnesses

- `--tour habitat-woodland`, seed 1704718496, GEO Taiga: Pachirisu generation 3
  observed at exact predicted dry woodland birth (19620052, 6171036), tile 888;
  three natural Pachirisu admitted, with verified sprite bindings and visible
  hardware OAM among actual conifers. The prior tundra assignment is disabled.
- `--tour habitat-penguin`, seed 2928217779, third GEO Ice Shore destination:
  weighting changed the previous exact birth, so the witness now uses a
  surveyed replacement. Piplup generation 6 had immutable birth
  (1815349, 9150269), settled occupied position (1815348, 9150269), tile 892,
  visible OAM and matching previous/current native coordinates at frame 7767.
  The strict native movement assertion is retained.
- `--tour habitat-sand` retained exact Sandygast witness and passed again
  together with both updated land tours. CI includes the new woodland tour
  alongside existing strict movement and marine tests.

Production ROM remains unmodified during these tests; only ordinary GEO menu
travel and direction keys are used. The previous broad terrain-smoke issue
remains tracked in the earlier range report; this batch used the focused
native tours and relevant host contracts, not a claimed full broad CI pass.

Future work: qualify the remaining unobserved optional Ursaluna membership or narrow it
if actual habitat evidence disagrees. Extend species-profile review as roster
expansion continues; vegetation-level suitability needs reliable native
nearby-cover evidence, not arbitrary hard filtering of every tree-dependent
species. Physical hardware remains untested.
