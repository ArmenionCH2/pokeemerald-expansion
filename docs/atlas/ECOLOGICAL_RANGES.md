# Ecological ranges: 400-species calibration

> The later [weighted habitat refinement](HABITAT_REFINEMENT.md) supersedes
> the unweighted active land-pool choices below; the baseline observations
> and linked-ROM receipts here remain historical evidence.

This batch follows the owner's ecological-range choice: exploration of distant
regions should reveal distinct communities, without assigning fictional Pokémon
to arbitrary real countries or uniformly scattering the entire roster. Species
must fit their habitat first; geography narrows the potential range further.
The source [family audit](ECOLOGICAL_FAMILIES.md) and
[earlier habitat audit](HABITAT_ACCURACY.md) document the distinction between
Pokédex evidence, authored ecology and tested gameplay.

## Actual selection

- The deterministic, independent surface/underwater 1%-candidate hashes and
  70/22/7/1 rarity roll remain unchanged. Rare candidates are not promoted to
  common to fill a gap. A candidate whose rarity span has no compatible
  species is rejected; raw candidate probability is not realized density.
- Twelve cyclic longitude bands cover the world. A reproducible family/seed
  hash chooses a contiguous 5–8-band arc. Latitude and local habitat remain
  governed by the existing geography/climate rules. This is a coarse initial
  potential range, not a promise that every band contains suitable terrain.
  The full source family guard, not an active member's position in a list,
  supplies the stable family key. All 400 roster IDs belong to 211 such keys.
- Selection enumerates only the local habitat and rolled rarity span,
  including explicitly reviewed supplementary memberships. Hard habitat and
  range gates apply before selecting uniformly among eligible members.
  Existing local common/uncommon dominant-species bias remains; its winner
  is now selected from the eligible subset. No whole-Dex scan, heap, new
  resident record, save field, real-time clock dependency, or terrain version
  change is required.
- Birth suitability and current movement are separate. Existing Pokémon
  can move within their native terrain/medium, and returning individuals
  preserve identity; this change does not invent swimming, burrowing, or
  climbing abilities, relationships, or Pokémon consumption.

## Reviewed habitat corrections

The twelve dry-land restrictions in
[atlas_land_suitability.def](../../include/atlas_land_suitability.def)
narrow actual birth sites: Wiglett, Sandygast and Palossand prefer sandy
coastal ground and must pass an additional native loaded sand-tile check on
fresh admission and detached survey (not when returning); the nongraphical
cell proxy excludes high, snowy, rocky and wetland coasts. Piplup, Prinplup
and Empoleon require chilly coastal/rock-coastal land and also have
supplemental COAST membership, so they are not arbitrarily confined to
extreme tundra temperatures. Klawf uses rocky/crag-associated forms.
Sneasler and Crabominable require snowy highland conditions; the Frigibax
family uses chilly wooded/crag-associated habitat within its existing pool.
The internal temperature thresholds are climate indices, not Celsius; these
conditions are conservative game interpretations, not literal canonical ranges.

The [water calibration](../../data/atlas/water_calibration.csv) removes the
marine members of the historical cold freshwater lake pool and assigns the
seven cold-sea specialists to actual sea water. Cold freshwater uses the ordinary
lake pool. Floatzel moves to the freshwater river pool alongside Buizel.
Marill may occur in both freshwater rivers and lakes at its original uncommon
tier, without changing the family arc or permitting marine births. The
eight authored deep-sea members are selected only below the surface in deep
basins; this does not assert they cannot ever swim toward the surface.
Basin height is a planner proxy, not the creature's physical depth.

The supplementary pool records leave the 352 land + 48 aquatic primary
roster IDs unique. The linked verifier checks the supplemental data separately.
The base roster, graphics, diets, combat policy and existing save layout remain
unchanged.

## Validation policy

The actual production selector is the default. The explicit compile-time
`ATLAS_HABITAT_LEGACY` contract is only used for historical host pool and
fingerprint fixtures. Older native controlled presentation/relationship
fixtures may explicitly patch a verified one-byte, zero-valued ROM policy marker and the
pool tables **in a disposable test copy only**. They remain controlled
presentation or relationship evidence, not natural encounters; no player
option or live RAM switch selects this policy. Natural native tests use the
unmodified linked ROM.

Reproduce the active surveys with:

```sh
python3 dev_scripts/atlas_fauna.py --seed 3833228140 --sites 32 --ranges --require-all
python3 dev_scripts/atlas_fauna.py --seed 42 --sites 64 --ranges --require-all
python3 dev_scripts/atlas_fauna.py --seed 1704718496 --sites 64 --ranges --require-all
python3 dev_scripts/atlas_fauna.py --seed 1704718496 --sites 16 --ranges --bands
python3 dev_scripts/atlas_fauna.py --seed 3833228140 --sites 32 --strict --baseline400 --require-all
python3 dev_scripts/test_atlas.py --case range --case habitat_ranges --case land_suitability --case water_suitability --case atlas_pokemon --case atlas_pokemon_boundaries --case habitat_fingerprint
make -j2
python3 dev_scripts/verify_atlas_roster.py
python3 dev_scripts/test_atlas_emulator.py --tour habitat-sand
python3 dev_scripts/test_atlas_emulator.py --tour habitat-penguin
python3 dev_scripts/test_atlas_emulator.py --tour river-marill
```

Strict sampling uses real generation-34 planner/terrain and selector, checks
passability and medium, runs independent eligibility/range assertions and reports
candidate refusals. A surface sample and underwater sample have different
identity hashes; the underwater survey checks a conservative ordinary-water
neighborhood proxy. A host candidate does not guarantee occupancy, graphics
capacity, native admission or player access. The sampled windows are
habitat-stratified, not an unbiased global population census.

## Real terrain survey results

All 400 unique species were selected on each of three tested generated worlds
with the **final active** policy. Surface and underwater candidates were checked
independently, including ordinary-water neighborhoods and native sand-tile rules.

| Seed | Sites per sampled class | Accepted candidates | Unique species |
|---:|---:|---:|---:|
| 3833228140 | 32 | 90,778 | 400/400 |
| 42 | 64 | 165,241 | 400/400 |
| 1704718496 | 64 | 158,576 | 400/400 |

On matched 32-site surface windows, the same terrain had the following
before/after values. Median window richness refers to distinct selected
species per sampled 96×96 surface window, not simultaneous on-screen actors.

| Seed | Baseline births | Calibrated births | Median window richness before → after | Maximum calibrated window richness |
|---:|---:|---:|---:|---:|
| 3833228140 | 82,906 | 77,521 | 17 → 11 | 26 |
| 42 | 79,627 | 75,615 | 17 → 12 | 26 |
| 1704718496 | 77,531 | 74,657 | 17 → 12 | 25 |

Median observed species breadth dropped from 8–9 to 5 longitude bands.
All sampled range masks remained within 5–8 bands. On each 32-site survey all
48 aquatic species were selected underwater; none of the eight deep-sea
species appeared on the surface. All twelve reviewed land species appeared
on all three seeds. Family pairs observed in at least one common geographic
band numbered 239/239, 237/239 and 233/233 among observed families; this is
not proof of individual co-occurrence.

A targeted seed 3833228140 survey found no flagged lake nodes within
Marill's family range, motivating its river membership instead of a
global geographic exception. The actual final selector finds river Marill
underwater at (29217187, -4681601), and in other surveyed river sites on both
layers. Seed 1704718496 targeted Piplup family candidates were found inside
their unmodified arc at (16436995, -9949464), (16437059, -9949470) and
(16437035, -9949450). Targeted upland witnesses and the wider surveys resolved
the initially missed rare/upland species without weakening restrictions.

The isolated historical 400-species surface CSV matched the pre-change strict
survey byte for byte (82,906 selected on seed 3833228140), and all seven
historical 88/150/200/250/300/324/400 roster fingerprints were retained.
No claim of exhaustive coverage for every possible seed is made.

## Linked hardware budget and native evidence

Final linked ROM SHA-256:
`bed300173c4e166911b3f4dfa9dfc025d4bd7365d8a813e0f5bfd75051533c3b`.
ELF SHA-256:
`2b51c3e9d8daba786b3a198a9ca2733011ae4e2d461068d79c3e1d4810038d19`.
The linked verifier confirms 400 distinct default species and 404 ordered
habitat memberships, including the readonly default-zero fixture marker.

| Memory region | Map revamp baseline | Ecological ranges | Change |
|---|---:|---:|---:|
| EWRAM | 257,904 B | 257,904 B | 0 |
| IWRAM | 28,752 B | 28,752 B | 0 |
| ROM | 26,988,144 B | 26,996,696 B | +8,552 B |

Focused sanitized host cases passed the legacy selector, range policy,
four supplementary memberships, land/water gates, actor admission/runtime,
encounters, roaming, swim and save codec. The integrated synthetic acceptance
selected 505,874 of 604,652 candidate draws, all 400 species; it asserts
each family-range mask, allowed pool and tier, and actual tile checks.
The separate `--case habitat_witnesses` reconstructs generation 34 and
replays 11 exact targeted coordinates for the initially missed species.

Native mGBA natural encounter observations on the exact linked production ROM,
using in-game GEO menu travel and direction keys (no actor or pool substitution):

- Seed 1704718496, Sand Edge: Sandygast generation 3 admitted at predicted
  (13352439, 1915156) on sand tile 894; bound native sprite and hardware OAM
  verified. The observer saw the creature at its actual birthplace.
- Seed 1704718496, cold Coast: Piplup generation 5 admitted at predicted
  (19479130, 8724657), walked one tile west onto sand tile 892; native
  sprite and hardware OAM verified. This is a cool coastal supplemental
  habitat (temperature index 64), not an inland tundra fixture.

- Seed 1571784640, river: natural Marill generation 4 admitted underwater
  at predicted (22114211, -5532741), then observed on-screen at offset
  (-5,-3) from the player. The stock aquatic tour also saw a swimming
  Marill within one tile (1,732 swimming frames, 2,077 aquatic observations,
  489 moving observations). The underwater tour passed independent births,
  same-life movement, re-dive identity and safe ascent.
- The population tour reaches 50 native tracked residents at display frame
  5,882 (same frame as the map-revamp baseline), at most three native sprites,
  with 600/600 stationary scheduler advances. These are emulator display
  frames, not a physical-hardware FPS measurement.
- The focused map-revamp tour still passes held traversal (21/21 actual
  completed positions), layer fog and pin behavior, native save/reset and
  Continue (21.464 emulated seconds).
- A deliberately isolated controlled Wiglett graphics fixture also passed
  1,474 admission observations, 78 visible OAM observations, animation,
  normal palette and map-return restoration after updating the **test-only**
  input wait to let the map finish initializing. It is not evidence of
  natural Wiglett on grass.

## Inspection regression discovered during native smoke

The broad randomized native smoke initially failed the existing sand-edge
GEO inspection on seed 1311718544 after ordinary gameplay, map and native
Save/Continue had passed. Independent real-terrain-only reproduction (no
Pokémon code linked) established that the second inspector result
(23920257, 3617540) had **zero rendered sand-border tiles** despite an abstract
shore/savanna biome boundary: the receiving savanna ground also rendered as
sand. The first valid site (38574795, 1915160) had nine visible borders.

The inspector now requires at least one actual sand-border tile inside its
13×9 visible scene, evaluating one prepared tile per update with a bounded
117-tile maximum. If absent it tries the next ray/node. No generated terrain,
biome, movement or wildlife rule was changed by this fix. The targeted
`sand_edge_scene` host regression preserves the first valid result, rejects
the false second site, and finds another genuine border at
(13358333, 4894325). The original geo and shore sanitized contracts pass.
This fix also preserves the seed-1704718496 Sandygast observation destination.
After relinking, the three natural habitat witnesses, aquatic, underwater,
population and map-revamp tours all passed again on the exact final ROM.

The broad smoke also exposed stale incremental-map input timing at a
floodplain inspection and a movement assumption at random stationary
starting positions. The harness now waits for the player chart before
switching to the developer chart, asserts the requested chart zoom/layer,
and still requires complete rendering and an untouched journal. A focused
native floodplain tour passed. The broad smoke reports initial movement as
unobserved when no original actor wanders, rather than assuming every
natural viewport has an actor guaranteed to move. Movement is **required**
in separate CI native habitat-penguin (actual position differs from its
immutable birthplace while visible) and aquatic tours. These tests passed
on the final ROM; the broad smoke retains ownership, terrain, map and save
assertions. The optional `--smoke-rtc` flag permits exact broad-route replay.
The full broad native terrain sweep remains incomplete: on the fixed RTC
1744718435000, it passed ordinary field, ownership, map and save checks,
including a native river-area Continue, before the old geographic-menu
cursor assertion failed after the return. The independent focused
floodplain, beach, cold shore, river, underwater, population and map/save
tours all passed. Do not present the broad randomized suite or physical
GBA timing as certified. The broad CI smoke remains enabled.

## Remaining work

- Verify naturally admitted species in more climates and on physical GBA.
  Candidate reachability from several seeds is evidence, not proof for all
  possible seeds. Rare habitat geography needs targeted surveys.
- Further refine species profiles, e.g. Pachirisu woodland/treeline and Ursaluna
  wetland/swamp. Shared family arc does not eliminate unjustified divergent
  primary habitats. Use source-reviewed multi-habitat memberships and
  eventually habitat-specific weights; don't force every family stage to match.
- Geography is still coarse longitude plus local climate; future availability-
  aware range anchors and connected geographic/ecological boundaries can avoid
  rare-habitat gaps while maintaining meaningful regional differences.
- Exact vegetation, salinity during movement, wildlife time/season, additional
  movement capabilities, region history and migration remain later systems.
  Continue toward 500 and beyond only with source- and native-tested occupancy.
