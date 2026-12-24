# Wildlife habitat accuracy and calibration

> Historical broad-pool audit. The subsequent [ecological range calibration](ECOLOGICAL_RANGES.md)
> implements several reviewed recommendations below. Keep these original observations
> as baseline evidence; the remaining gaps are tracked in that newer guide.

**Status:** Broad habitat placement is implemented; per-species ecological
accuracy is not yet certified. This audit examines the land/water selector,
the 324-species baseline (commit `8595a1fb`), current terrain rules and authored
catalog notes. The 400-species expansion does not silently enable the
experimental habitat restrictions described below. Do not treat the rows as
canonical Pokédex facts or the sampling as worldwide observation.

## Actual placement system

[atlas_pokemon.c](../../src/atlas_pokemon.c) deterministically rolls a 1% birth
candidate per tile and layer from seed and canonical position. The rarity
distribution is global: common 70%, uncommon 22%, rare 7%, very rare 1%.
Ten land and six aquatic habitat pools provide the current specialization.

- **Land:** temperature below 45 (the internal climate scale, not Celsius) or
  tundra selects the tundra pool. Otherwise elevation above 195 or coast/rock
  coast selects specialists on three quarters of draws; remaining draws use
  the biome. Common/uncommon picks favor one species per 65,536-tile region
  on three quarters of draws. The biome already incorporates temperature,
  moisture, elevation and some river/lake bank effects through
  [atlas_terrain.c](../../src/atlas_terrain.c).
- **Water:** river/lake/sea are distinct. Lake temperature below 135 selects
  the cold-lake pool. Sea basin depth of 10–31 or 32+ internal plan units
  selects offshore/deep-sea pools. The surface/underwater identity hash is
  separate, but both layers currently choose from the same basin-based pool.
- **Runtime:** native admission, occupancy, medium and live movement checks
  establish walkable/swimmable placement, not species-specific habitat
  requirements. Birth habitat is not a continuously enforced residence range.
  Food, behavior and relationships have their own existing policy.

This is not a uniform global distribution, nor does it encode per-species
climate and altitude intervals, plant cover, exact salinity, day/night
preferences or local resource requirements. The world is procedurally
Earth-inspired; it does not implement geography keyed to canonical Pokémon
regions. Rarity is a roll weight, not measured population scarcity.

## Concrete cases to review

These examples arise from actual current catalog rows and their authored
notes, not new claims of official species ecology. Before a corrected row is
enabled, confirm its habitat in a primary Pokémon source and state where the
game intentionally approximates it.

| Species | Present assignment | Recommended calibration |
|---|---|---|
| Piplup, Prinplup, Empoleon | Tundra, including inland snow | Prefer cold shores; require eligible coast/rock coast or a separately verified lake-shore interpretation. Preserve land-only roles until amphibious movement is supported. |
| Pachirisu | Tundra, even treeless interiors | Review taiga/treeline placement. Tree-hole nesting is mentioned in the authored notes; current `AtlasCell` cannot prove a tree-hole site. Do not impose a tree requirement on the existing tundra-only row. |
| Ursaluna | Taiga | Review cold wetlands/backswamps or peat-like ground, with the authored swamp affinity clearly distinguished from generic bear habitat. |
| Klawf | Both flat sandy and rocky coast | Review cliff/rock associated coast and rocky inland habitat; use real rocky landform evidence rather than hard-coding a coordinate. |
| Sandygast, Palossand | Normal or rocky coast | Prefer actual sandy shore; normal coast alone is insufficient in wetland/tundra where terrain art is different. |
| Pichu/Pikachu/Raichu; Rattata/Raticate; Poochyena/Mightyena | Families split into exclusive forest/grassland or grassland/taiga pools | Audit family range continuity and stage-specific exceptions. Avoid forcing every evolution into the same habitat if verified ecology differs. |
| Corphish/Crawdaunt, Ducklett/Swanna | Generic coast land role | Review freshwater/river-bank affinity and shore mobility; verify actual playable medium before expanding their ranges. |
| Spheal, Sealeo, Walrein; Seel, Dewgong; Shellder, Cloyster | Cold freshwater lake pool | Review migration to a distinct cold marine habitat. The water CSV explicitly labels Shellder's current lake choice as an adaptation despite saltwater lore. |
| Floatzel | Cold lake | Keep freshwater association, review the authored cold-only restriction; lakes and rivers may be more appropriate. |
| Huntail, Relicanth, other authored deep-sea residents | Deep basin, including births at the surface | Evaluate species-specific vertical layer restrictions. Do not force all deep-basin fish underwater without source evidence; migratory or surface-capable species may be legitimate exceptions. |

For water, retain the marine versus freshwater distinction as a birth-site
property and explicitly decide whether locomotion later crosses a river mouth.
A correct birth does not yet establish species-aware salinity tolerance.
Depth and temperature thresholds use the existing planner values and require
real terrain samples; avoid treating displayed map elevation as actual seabed
depth. Migrate the marine candidates into a true cold-sea class only after
sampling its natural reachability on diverse seeds, preserving every intended
species and each tier's reasonable occupancy. Separate deep-basin surface
draws from submerged draws where a verified species restriction requires it.

## Additional 400-roster review

The [400-species expansion catalog](../../data/atlas/habitat_expansion_400.csv)
adds 76 dry-land roles. Its descriptions corroborate these further calibration
candidates. The references below are the actual Expansion species records;
they establish the stated lore cues, not the implementation of new abilities.

| Species | Evidence in repository | Calibration still needed |
|---|---|---|
| Wiglett | [Species entry, Gen 9](../../src/data/pokemon/species_info/gen_9_families.h#L3913-L3941): hides in sand. | COAST currently includes rocky coast. Restrict sandy substrate after a real beach route is qualified; no native sand burrowing added. |
| Sneasler | [Species entry, Gen 2 families](../../src/data/pokemon/species_info/gen_2_families.h#L5836-L5866): frozen highland specialist, solitary. | Generic TUNDRA includes flat polar lowlands. Require suitable highland/crag conditions, verify the species is reachable there. Solitary preference and actual climbing are independent future behavior changes. |
| Crabominable | [Species entry, Gen 7](../../src/data/pokemon/species_info/gen_7_families.h#L1434-L1464): evolved after cold exposure on a snowy mountain. | Review cold elevation/mountain preference, rather than all tundra. The entry is origin evidence, not proof that the species can never inhabit a lower elevation. |
| Frigibax | [Species entry, Gen 9](../../src/data/pokemon/species_info/gen_9_families.h#L6401-L6430): forest and crag habitat, cooled nest. | TUNDRA alone is a coarse projection; review cold woods/crags and its evolutionary family. A plain polar cell is not evidence of either habitat. |
| Popplio, Brionne, Primarina | [Popplio](../../src/data/pokemon/species_info/gen_7_families.h#L487-L516), [Brionne](../../src/data/pokemon/species_info/gen_7_families.h#L555-L584), [Primarina](../../src/data/pokemon/species_info/gen_7_families.h#L624-L653): water-related abilities; the family catalog explicitly describes dry-bank roles. | Current COAST actors are terrestrial approximations, not an amphibious or underwater capability. Qualify species-aware water/land transitions before enabling those roles; the descriptions do not prove a specific salinity preference or exact geographic range. |

Other 400 rows are authored broad habitats. These spot checks are not a
complete official habitat audit. Existing ability and diet mappings remain
independent of these habitat suggestions.

## Staged calibration priorities

1. **Resolve medium and vertical mismatches.** Move explicitly marine
   cold-lake residents into qualified cold-marine classes; keep freshwater
   roles such as Floatzel independent. Split vertical eligibility only for
   reviewed species, preserving valid surface migrators and deterministic
   layer identities. Verify all 48 intended aquatic species remain reachable
   and test actual natural cold-sea, deep-sea and freshwater routes.
2. **Resolve high-confidence landform mismatches.** Sample cold shore,
   sandy beach, coastal cliff and cold mountain cells to prove the substrate
   semantics. Apply narrowly reviewed constraints for the penguin family,
   Wiglett and sandcastle species, and evaluate Klawf/cold-highland specialists.
   Do not enforce restrictions which make the species unreachable; first
   adjust pool membership if necessary. Re-run baseline-versus-new tier
   density, wrap and native placement tests.
3. **Calibrate broader biome and family ranges.** Review Pachirisu's
   woodland/treeline, Ursaluna's wetland affinity, Frigibax's wooded/craggy
   range, and explicitly divergent evolutionary stage habitats. Introduce
   multiple weighted habitat memberships as appropriate without counting the
   same default species twice. Include habitat-specific rarity rather than
   merely adding an ever-larger tier of species.
4. **Extend ecological dimensions.** When the engine provides reliable
   signals, add vegetation/cover, season, day/night and local resource
   preferences. For amphibious species, separate eligible births from
   compatible locomotion and validate native admission, movement, rendering,
   collision and return on both sides of transitions. Keep diet and rivalry
   independent of habitat and never implement Pokémon consumption.
5. **Qualify and publish in reviewed batches.** Hold each behavior change
   behind reproducible host and real-terrain tests until native natural
   sightings and memory/frame measurements support it. Preserve old
   encounter fixtures and terrain/save compatibility; record unmatched
   species and fallback/density effects rather than claiming global accuracy.

## Implementation approach (proposed, not released)

1. First create a primary-source-reviewed table of habitat and life-stage
   evidence per species. Label authored approximations. Audit family splits and
   single-habitat exclusivity. Keep baseline catalogs and fingerprints
   reproducible for older milestone evidence.
2. Add ROM-only profile constraints over existing broad pools rather than
   per-resident RAM or per-tile whole-Dex scans. Initial fields can be masks
   (permitted landforms/biomes/layers/water types) plus optional inclusive
   temperature, moisture and elevation ranges. A missing rule preserves the
   old broad-pool choice. Narrow constraints must match actual `AtlasCell`
   semantics and keep the species reachable; move or extend the pool first if
   its current habitat can never satisfy the restriction.
3. Preserve the original deterministic choice when it passes. On refusal,
   choose only from eligible members of the same pool and rarity (e.g. bounded
   cyclic scan from the preferred index). If none qualify, explicitly return
   no candidate or use a documented compatible pool fallback; never ignore
   the restriction. Record the resulting density and probability changes,
   because the fallback can favor adjacent entries and an empty tier can lower
   realized birth density. An initial six-species land prototype passed
   ASan/UBSan tests for allowed/rejected ground, temperature boundaries,
   deterministic fallback, invalid input and unrestricted species. It remains
   an experiment, not part of the compiled release. Multi-habitat weighted
   profiles are a future extension; first prove selector parity and reachability.
4. Keep seed, map-generation version and saved positions unchanged. Any changed
   transient birth table can change future encounters; do not describe that as
   changing the world terrain or preserving historical encounter sequences.
   Evaluate whether persistent wild identities will require a separate
   encounter-version contract before such identities are saved.
5. Separate species habitat suitability from diet and hostility. The owner
   explicitly forbids Pokémon consuming Pokémon. Environmental foods only;
   territoriality, intimidation and nonlethal natural rivalries are separate.

## Evidence and release gates

The [324 rollout receipts](REGIONAL_SPECIES.md) report the real planner and
selector survey: seed 3833228140 selected all 324 species in 82,906 selections,
while seed 42 selected 316 in 79,627 (eight cold-lake candidates absent because
sampled geography lacked qualifying sites). The survey selects habitat-stratified
windows, not a statistically representative global sample. A reported candidate
can still be blocked by collision, occupancy or native object admission.
The 48 native aquatic presentation receipts use controlled pool substitutions:
they establish real graphics, palette, animation and same-life layer
presentation, not natural sightings of every species in its expected habitat.

The 400 candidate roster (352 land + 48 aquatic) was also independently
surveyed with the real strict selector:

| Seed | Sites per class | Selected candidates | Distinct species |
|---|---:|---:|---:|
| 3833228140 | 32 | 82,906 | 400/400 |
| 42 | 32 | 79,627 | 391/400 |
| 42 | 64 | 153,098 | 392/400 |

Seed 42 initially lacked Conkeldurr and all eight cold-lake species. The wider
64-site pass found Conkeldurr, bringing the land count to 352/352; the eight
remaining aquatic omissions are Cloyster, Dewgong, Floatzel, Sealeo, Seel,
Shellder, Spheal and Walrein (no qualifying cold-lake sample). For seed
3833228140, 335 species were selected in all three longitude thirds, 51 in two
and 14 in one. This is affirmative regional candidate evidence, **not**
area-weighted global abundance or certification of species-specific habitats.
The isolated historical 324 fixture still selected 324/324 across 82,906
candidates on seed 3833228140.

Reproduce with:

```sh
python3 dev_scripts/atlas_fauna.py --seed 3833228140 --sites 32 --strict --baseline400 --require-all
python3 dev_scripts/atlas_fauna.py --seed 42 --sites 32 --strict --baseline400
python3 dev_scripts/atlas_fauna.py --seed 42 --sites 64 --strict --baseline400
python3 dev_scripts/atlas_fauna.py --seed 3833228140 --sites 32 --strict --baseline324 --require-all
```

For each future habitat change:

- Verify static table uniqueness, correct default forms, explicit habitat
  evidence, bounds and no empty intended rarity span. Keep historical tests
  isolated; add active policy boundary, determinism, longitude-wrap and
  old-choice preservation tests. Assert each restricted species rejects
  synthetic invalid habitats while admitting its intended class.
- Run the real planner/terrain/native selector across varied seeds with strict
  checks. Add targeted cold coast, rocky coast, sand, cold sea, freshwater and
  depth/layer samples, and distinguish expected geographic absence from
  a globally unreachable species. Record actual candidate coordinates and
  baseline vs corrected per-habitat/tier density with area-weighted sampling,
  not just union-of-species counts.
- Build the ARM ROM; check linked EWRAM/IWRAM/ROM and bounded frame work.
  Reuse actual mGBA presentation tests as graphics evidence. Separately visit
  candidate sites through native traversal, with no production pool
  substitutions, and verify live species, medium, terrain, individual identity
  and movement. If a proposed habitat has no observed natural route, label it
  unqualified rather than claiming correctness solely from a fixture.
- Test surfacing, re-diving, connected river mouths, save/Continue and
  deterministic terrain reconstruction where affected. Log failed and
  unobserved cases separately from passing candidates. Physical GBA timing
  remains a distinct qualification.

Actual natural 400-ROM example: seed 1571784640 (RTC 1744718435000) produced Wiglett at (22114243,-5532751) on dry coastal grass (not sand). See [native verification](REGIONAL_SPECIES.md#linked-and-native-verification). This confirms the coarse-pool mismatch in gameplay, not just a forecast.
