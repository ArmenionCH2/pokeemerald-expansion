# 500-species roster expansion

This batch extends the 400-species ecological roster without increasing the
number of resident records or simultaneous native actors. The original 400
rows, weighted land calibration and family geography remain the foundation.

## Reviewed catalog

| Addition | Count | Source |
|---|---:|---|
| Warm terrestrial | 40 | [catalog](../../data/atlas/habitat_expansion_500_warm.csv) |
| Cool and upland terrestrial | 36 | [catalog](../../data/atlas/habitat_expansion_500_cool.csv) |
| Aquatic | 24 | [catalog](../../data/atlas/water_expansion_500.csv) |
| Total | 100 | 428 terrestrial + 72 aquatic = 500 default-form IDs |

The terrestrial additions use the existing land actor capabilities and
environmental diet masks. The aquatic additions use the existing swimmer role;
Kingdra and Gorebyss are deep-water births, not surface encounters. The revised
marine supplements retain Tentacool/Tentacruel and Staryu/Starmie shared marine
habitats without granting freshwater or deep-water eligibility. Species family
ranges remain deterministic and stable; a family range is a geographic
possibility, not a guaranteed sighting in every world.

Every added species has an individual rationale in its catalog. Repository
Pokédex and encounter evidence inform design; environmental and terrestrial
proxies are labeled as such. Habitat gates are coarse approximations where the
engine does not represent nectar, salt, anchoring, flight, mineral nutrition,
or a specific vegetation species. Pokémon are never food for other Pokémon.
No newly enabled flight, climbing, swimming on dry land, or automatic social
dependency is inferred merely from Pokédex biology.

## Reproduction

```sh
python3 dev_scripts/atlas_habitats.py
python3 dev_scripts/atlas_water_habitats.py
python3 dev_scripts/atlas_habitat_supplements.py
python3 dev_scripts/atlas_land_calibration.py
python3 dev_scripts/atlas_land_diets.py
python3 dev_scripts/atlas_range_families.py
python3 dev_scripts/test_atlas.py
python3 dev_scripts/atlas_geographic_receipts.py
make -j2
python3 dev_scripts/verify_atlas_roster.py
python3 dev_scripts/test_atlas_roster500_presentation.py --jobs 6
```

The original 400 broad-pool fingerprint is a compile-only historical
contract. The active production tables contain one roster, not a duplicate
runtime baseline. The 32-member land tier bound, deterministic candidate hash,
rarity tiers, layer isolation, terrain and save generation remain intact.

Controlled native presentation checks sprite, palette, animation, movement and
actor identity on disposable ROM fixtures. Real terrain survey witnesses
check the production selector and passable geography. These are distinct proof
levels; neither alone proves every species has been naturally seen in play.

## Microhabitat follow-up

The warm arid pool is only a coarse analogue for Numel/Camerupt and
Turtonator. A real terrain probe sampled 49 volcanic cones over four seeds,
finding 31,090 passable dry non-cold candidate tiles (17,893 in craters).
None were classified as desert; imposing a volcano-only predicate on the
current desert pool would eliminate sightings in that sample. A future
coordinate-aware volcanic habitat overlay must use the bounded
`AtlasVolcano_Sample` primitive across native biomes, respect family ranges
and rarity, and handle old terrain generations without cones. Do not claim
crater-accurate placement merely from the current desert assignment.

## Production selector evidence

The weighted candidate oracle and active host contracts selected all 500
default forms across 42 synthetic terrain cases, two seeds and twelve
longitude bands: 715,022 of 762,898 candidate draws were accepted; 269,760
were aquatic. These are stratified test draws, not world population rates.
The original 400 family keys are unchanged; the expanded set contains
251 families (216 terrestrial), and the maximum physical land tier has 22
members. Positive land memberships total 464. The environmental diet contract
covers all 428 land profiles and all 72 aquatic profiles.

Strict generation-34 terrain surveys with passability and layer checks:

| Seed | Windows per target class | Accepted candidate births | Distinct species before targeted follow-up |
|---|---:|---:|---:|
| 3833228140 | 32 | 97,547 | 498 |
| 42 | 64 | 172,369 | 500 |
| 1704718496 | 64 | 162,199 | 495 |

Targeted passable terrain checks recovered Kommo-o and Skarmory in the first
world and Drampa, Greninja, Kommo-o, Lombre and Lucario in the third.
Together the broad and targeted samples cover 500/500 in each of these
three worlds. All 40 new warm candidates occurred in their assigned primary
habitat in each world. An independent aquatic sampler on seed 3833228140
covered all 52 required new/extended species-layer combinations (156 exact
passable witnesses): deep-water Kingdra and Gorebyss only under water.
There is no claim of equal abundance, one-place availability, or universal
coverage of every possible seed.

[Geographic receipts](ROSTER_500_GEOGRAPHIC_RECEIPTS.csv) preserve 366 exact
production-selector, layer and passability checks for the 100 additions
across three seeds. The verifier replays the coordinates against current
actual terrain. All 41 multi-species families with a new member and a shared
primary pool had observed shared selector regions, aquatic layer or surface,
and appropriate pool in every sampled world after targeted follow-up. Nine
cross-pool families are not subject to this identical-pool guarantee; their
shared geographic family range remains stable.

## Native QA regression notes

On the final 500-species ROM, the established Sandygast, moving Piplup,
woodland Pachirisu, aquatic movement and independent underwater layer
tours all passed. The old Marill birth was no longer selected because the
river tier expanded. A host terrain check found the new submerged
birth (22114201,-5532764), seed 1571784640, native water tile 558, and a
diveable path. The key-only west/north route observed that exact resident
at native generation 8, frame 3943, and within two tiles of the player.
The natural Dewpider tour independently observed the new species' surface
birth (24420930,635935), seed 2928217779, in a genuine river at hardware
OAM-visible frame 4823. Neither tour substitutes pools or writes actor
or saved state.

A warm-cohort presentation attempt (species 753/754/736) initially sampled
the engine during an in-progress native camera cull. At display frame 8946
the camera-update flag was set, the object and sprite were already inactive
and the roster still held the removal receipt; instruction-level observation
confirmed the native call returned and retirement completed after 23,746 CPU
instructions. Terrestrial presentation now uses the same maximum-five-frame
synchronous-transaction observer as aquatic presentation. A partial frame
is not presentation evidence; every settled actor identity, allocation,
palette, OAM, animation and map-round-trip assertion is retained. The
production ROM and cleanup behavior are unchanged.

The historical full terrain smoke on fixed RTC 1744718435000 previously
failed to navigate the GEO menu after a river-area Continue. The test now
waits for real stationary field input, START-menu task and callback readiness,
and confirms the actual GEO action before cursor navigation. A replay on the
final ROM passed the old cursor failure and native lake/river save and
Continue. It then reached a different assertion on the coast place-tracker
label (GEO type 4); this broader terrain test remains unresolved and must not
be described as a complete native smoke pass. No terrain, place-label or
save logic was modified by this roster batch.

## Linked and native qualification

The final ARM link used **257,904 / 262,144 EWRAM bytes**, **28,752 /
32,768 IWRAM bytes**, and **26,995,384 / 33,554,432 ROM bytes**. Linked
pool checks independently verified 428 land, 72 aquatic, 464 positive
land memberships and 76 aquatic memberships. No additional linked RAM
was used. The padded ROM SHA-256 is
`2526155f57b951da81dec54b35adc9893f40f0e8bffb08db4d25384cee6d0963`
and the ELF SHA-256 is
`6129184a9bca88a4ecf8c2a609b88dff7616e899bf46d71efd98d109cdb89bc5`.

[Native receipts](ROSTER_500_NATIVE_RECEIPTS.csv) record all **124/124
controlled presentations** on that exact ROM: 40 warm, 36 cool, and 24
aquatic in each of surface and underwater fixtures. Each positive receipt
observed the native object, correct palette, hardware OAM art, walking
animation, and return of that same life after the real map transition.
The warm Fomantis/Lurantis/Grubbin batch initially hit a mid-destructor
observer assertion (see above); replaying with the bounded transaction
guard and an ordinary single-species retry for Lurantis qualified all
three, with no hard failure. Prior successful warm receipts remain
separately hash-identified and were not replaced by inferred passes.
Ten initially unobserved water-surface and three underwater species
qualified on the alternate ordinary key route. Deep-only species in
surface fixtures certify presentation only, never natural surface births.

Actual unmodified-world mGBA sightings also passed for Sandygast,
moving Piplup, woodland Pachirisu, relocated underwater Marill, and new
Dewpider (seed 2928217779; immutable birth 24420930,635935; surface
layer; admitted generation 6 at frame 3862, visible at frame 4823).
The aquatic and independent underwater regression tours passed.
The broad fixed-RTC smoke advanced beyond the earlier menu cursor
failure and still encountered an unrelated coast place-tracker assertion.
The broad check remains enabled; full CI and physical GBA hardware
qualification are not claimed.
