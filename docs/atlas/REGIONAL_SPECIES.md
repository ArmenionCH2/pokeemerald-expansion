# Regional wildlife rollout

[Full plan, lines 85–99](FULL_PLAN.md#L85-L99) calls for ecologically appropriate habitats and a broad roster. This proposal counts one default form per National Dex number. The target is 1,025 discoverable species across the world. Alternate forms are additional. Keep 50 resident records and three simultaneous native actors for this rollout.

## Original land pilot (64 species, historical baseline)

The [habitat catalog](../../data/atlas/habitats.csv) contains 64 species in ten pools. All use 32-pixel overworld references. Run `python3 dev_scripts/atlas_habitats.py` after editing the catalog and commit the generated header. The host selector test checks for stale output.

The candidate hash remains at 10 per thousand and the four rarity tiers retain 70/22/7/1 weights. The active pilot still has two or three common species, two uncommon, one rare and one very rare per pool. Contiguous ROM-only rarity spans let future pools grow without adding per-resident RAM. For common and uncommon encounters, three draws in four use the regional favorite. The other draws sample the entire tier, including the favorite. A region spans 65,536 tiles per axis, clipped at world limits. Longitude is normalized before indexing.

Terrain already assigns climate-dependent biomes. Tundra and temperatures below 45 take priority. Elsewhere, elevations above 195 and then coastal tiles draw specialists three times in four. The remaining draws retain the local biome. Movement and temperament still use the shared land wildlife rules. No water spawns or species-specific behavior profiles were added. Existing saves keep their terrain version and coordinates. Fresh transient encounters on those saves use the new roster. No persistent species IDs or flash layout changed.

The original 27 sites on seed 3833228140 yielded 2,105 candidates from 61 species. Across 432 windows per seed, the selector reached all 64 on each seed (34,548 candidates on 3833228140 and 34,135 on 42). The first run repeated identically. The mGBA wildlife tour on seed 2429869691 captured Goomy, Azurill and Wooper together. The population tour reached 50 records with three native slots. ARM EWRAM stayed at 259,360 bytes. These checks leave full graphics certification to the presentation gate.

## Native graphics capacity

A native object can be live even when its graphics sheet failed to load. The original stress route observed a sheet start of 65535 for Kingambit. Wildlife now checks palette space, free sheet tags and contiguous OBJ tiles before reserving an actor. Compressed sheets include the native animation prefix. A resident can reuse an existing sheet when a new sheet would no longer fit. Admission remains open on later ticks. There is no fixed two-species limit.

Run each command separately after building the ARM ROM. The large tours replace only the habitat table in the emulator’s temporary ROM copy. They never add these species to the production land pools.

- `python3 dev_scripts/test_atlas_emulator.py --tour large` exercises Steelix, Kingambit and Hydrapple on a 6,800-frame route. The route rendered up to three actors sharing two distinct sheets. All three species appeared over time and 19 slot replacements completed. The harness checks valid sheet starts and palette ownership alongside the existing object and generation checks.
- `python3 dev_scripts/test_atlas_emulator.py --tour large-duel` uses one shared Wailord sheet to exercise health bars, aiming, projectile sprites, interruption and retreat.
- `python3 dev_scripts/test_atlas_emulator.py --tour large-forage` uses the same test species for warning bubbles, meals and all three crop stages. Land-based Wailord is a test fixture only.

The ARM build used 259,360 EWRAM bytes, unchanged from the land pilot. These are mGBA observations on four large species. Physical frame timing, all 25 large graphics and aquatic navigation remain unverified. Size-aware spacing is still needed when large silhouettes overlap on neighboring tiles.

## Aquatic pilot

The [water catalog](../../include/atlas_water_species.def) contains 24 species. The selector uses the same candidate hash and rarity weights as land. Dry shores keep their regional land pools.

| Birthplace | Common | Uncommon | Rare | Very rare |
|---|---|---|---|---|
| Coastal sea | Tentacool | Finneon | Horsea | Lapras |
| Offshore sea | Remoraid | Wailmer | Mantine | Sharpedo |
| Deep sea | Chinchou | Clamperl | Lanturn | Relicanth |
| River | Magikarp | Goldeen | Barboach | Feebas |
| Warmer lake | Poliwag | Marill | Lotad | Dratini |
| Cooler lake | Spheal | Seel | Dewgong | Cloyster |

Both the visible scan and background survey use the basin height from the world plan. The terrain cell alone records the waterline. A drop below sea level of 10–31 plan units selects offshore species and 32 or more selects deep species. Lakes below 135 on the internal temperature scale use the cooler pool. These are birth conditions. The independent population candidate uses separate deterministic surface and underwater birth identities and retains detached records within one bounded pool, rather than rerolling surface residents on descent. The depth display also accounts for local banks.

Each swimmer must be on ordinary water in a loaded, current stream tile. Native steps also check the live roster binding, occupancy and elevation. Connected water allows movement across river mouths. Ice, cascades and dry banks remain unavailable. Aquatic residents skip land berry patches. The pilot assigns water combat tactics to all 24 swimmers. Submerged creatures use species-specific diet masks for renewable algae, plankton and benthic resources in verified loaded water. Individual move sets, underwater cover, separate salinity limits and visible food art are future work.

The 16-site survey includes grid samples and river centerlines because the grid alone misses narrow channels. It checks the generated water tile before reporting a candidate. Dry land still requires collision and occupancy validation in game. Seed 3833228140 reached all 88 species across 512 windows (44,941 selections) with the original land catalogue. Reproduce using `--baseline88 --sites 16 --require-all`. Counts reflect available centers in each longitude third.

Run `python3 dev_scripts/test_atlas_emulator.py --tour aquatic` for a fixed-clock new game with the production roster. The route checks the medium under every loaded actor and captures a nearby swimmer in `build/atlas-emulator/aquatic.ppm`. In mGBA, Magikarp came within one tile of the swimming player. The scripted greeting and large-sprite fixtures disable the water pools in the harness copy to preserve their specific land actors. The other routes retain the mixed roster. Run `python3 dev_scripts/test_atlas.py --case encounters --case atlas_pokemon` for the controlled fish duel, stale ownership, blocked water, rarity and longitude checks.

## Baseline

Generation 34 at commit 5bbaf4f2 has 20 species named by the land selector. The preprocessed Expansion catalog resolves 1,025 distinct base IDs and picture tables, with palette references. Widths are 32 pixels for 1,000 and 64 for 25. This checks references only. It cannot certify animation, palette correctness or available OBJ space.

The host survey uses the real planner, terrain sampler, candidate hash and selector. Each longitude third gets the first matching center per biome on a deterministic permuted 384 × 192 grid. Land centers must be dry. Within each 96 × 96 window only candidates matching the center biome count. This deliberately samples different habitats, so totals cannot estimate global abundance. Native collision, occupancy and admission can still prevent sightings.

| Seed | Windows | Selected candidates | Distinct species |
|---|---:|---:|---:|
| 3833228140 | 27 | 2,054 | 19 |
| 42 | 27 | 2,079 | 15 |

Pikachu was the only current option absent from the first run. All six forest and jungle windows on that seed shared Zigzagoon, Skitty and Kecleon. Seed 42 also had forest sites dominated by Azurill or Wingull. Moisture and coast overrides can erase local identity. All six ocean sites across the two seeds were empty.

## Ordered implementation queue

1. **Land pilot, 64 total species (delivered above).** Author reviewed rows in `data/atlas/habitats.csv`. Include default species symbol, habitat, range, climate bounds, rarity, movement and behavior profile. Generate ROM-only indexed pools for `src/atlas_pokemon.c`. Preserve the candidate hash and 70/22/7/1 rarity roll. Select a local pool by stable region and habitat, then use the tile hash for a weighted draw. Keep coast and upland specialists alongside biome residents. No per-tile Dex scans or extra resident arrays. Start with distinct forest and jungle families, then taiga, tundra and savanna. Require a valid sampled coordinate for each added species, distinct common species between forest and jungle, wrap equality, pole rejection and repeatable results. Retain existing save identities and review encounter versioning before release.
2. **Native presentation gate (representative mGBA tests delivered above).** Exercise 32 and 64 pixel species through the actual graphics loader, palette allocation, movement, battle bars and culling. Test three large actors alongside the player and crop overlays in mGBA. Check failed allocation and slot reuse. Reduce simultaneous large bindings if needed. Record linked memory, scheduler advances and frame timing before widening eligibility.
3. **Water and shore pilot (implemented above).** Split freshwater, open sea and shoreline pools. Add a shared movement permission used by admission, roaming, returning actors and combat. Exercise river, lake and ocean candidates with swimming players. Reject fish on dry land and terrestrial actors in deep water. Continue native coverage for lake and ocean routes.
4. **Expand in reviewed batches to 150 (delivered), 300, 500, 750 and 1,025.** Use family ranges, evolution stage, diet and social profiles. Treat type as a review aid only. Give exceptional species explicit rare locations or events with reproducible prerequisites. Track unresolved rows separately. Require a reachable coordinate or event replay per species, plus a native binding test per graphics class. Check distribution across multiple seeds and longitude wrap after every batch. Count verified sightings separately from catalog entries.

### Active 150-species milestone

The original 64 land rows remain in `data/atlas/habitats.csv`;
`data/atlas/habitat_expansion_150.csv` contains the qualified 62 additions.
The compiler reads both; the unchanged 24 aquatic species make **150 active
species**. This deliberately changes future transient wildlife encounters on
existing worlds. Terrain generation, world identity, saved positions and flash
layout have not changed.

Static audit: all 62 exact normal/shiny palette and 32×32 picture chains
passed. 59 use six-frame sheets, three use eight-frame asymmetric sheets.
Scyther, Bergmite and Slowbro embed shiny reference colors, while native
normal palettes are separately declared. Glalie has identical art in each
directional walking pair, so its actual animation tile changes are required
even though the source artwork does not alternate.

```sh
python3 dev_scripts/atlas_candidate_audit.py
python3 tests/atlas/test_habitat_candidates.py
python3 dev_scripts/atlas_fauna.py --strict --sites 32 --seed 3833228140 --require-all
python3 dev_scripts/atlas_fauna.py --strict --sites 32 --seed 42
make -j2
python3 dev_scripts/verify_atlas_roster.py
python3 dev_scripts/test_atlas_presentation.py --jobs 3 --retry-unobserved
python3 dev_scripts/test_atlas_emulator.py --tour population
```

The original and expanded selectors are also compiled independently with the
actual C implementation. Three million synthetic land queries selected 30,190
candidates in both; original land fingerprint `a8572938`, expanded
`b32b6316`. With six aquatic habitats, 48,304 selections each; full original
`35c35f26`, expanded `f8238830`. All 126 land species and all 24 aquatic
species are reachable; the original fingerprint remains a separate regression.

Actual geographic coverage uses generation 34, passable dry ground,
ordinary swimmable water, independent warm/cold lake quotas, and seam checks:

| Seed | Unique sampled selections | Distinct species |
|---|---:|---:|
| 3833228140 | 82,906 | 150 |
| 42 | 79,627 | 146 |

Both seeds selected all 126 land species. Seed 42 did not sample any cold
lake eligible for Spheal, Seel, Dewgong or Cloyster. This is geographic
sampling coverage, not proof those species are absent from the entire seed.
Seed 3833228140 repeated byte-identically. The production 150 sampler
matched its earlier prospective output byte-for-byte.

The native qualification test uses isolated copies of the built ROM with
candidate-only encounter pools. It reconstructs and verifies the exact
ROM/ELF pairing, checks real graphics and palette symbols, live native object
ownership, allocation bitmap, contiguous tiles and distinct-sheet safety,
hardware OAM (including subsprites), normal and weather-adjusted palettes,
and frame hashes from the independently compiled source artwork. It requires
walking animation in a continuous life, actual World Map entry and return
with the same generation, and another visible hardware sample. The production
ROM is never patched. Unobserved fixture coverage retries as a singleton;
allocation, identity or graphics assertions are hard failures.

All 62 passed on the previous 88-species ROM (21 forced groups) and all
62 passed on the final 150-species ROM (21 groups plus 15 individual retries;
zero hard failures). The final ROM SHA-256 is
`a41a76f85f55ecd20d9a85735452c7a26c598d4442b3dd99b122daca0267485c`.
The linked verifier confirms all 126 land entries, ordered rarity spans and
24 water entries; it rejects a valid but stale prior ROM. The incremental
Makefile now explicitly tracks both roster headers because scaninc does not
track the water .def include.

Production population travel with the normal 150 roster reached 50 residents,
maximum three native actors. 13 distinct species had native bindings during
the route, including new Politoed, Slowpoke and Palossand. The separately
qualified perception route at seed 2928217779 displayed Psyduck and satisfied
all strict hearing, sight, fear, decision, expiry and escape checks. This is
not a natural-route sighting of all 150. Physical hardware timing is still
unmeasured. Preserve the independent large-sheet and combat/forage fixtures.

## Reproduce

From the repo root with the ARM toolchain, standard headers and generated includes available, run

```sh
mkdir -p build/fauna
arm-none-eabi-gcc -E -P -Iinclude -DMODERN=1 -DEMERALD -D__GBA__ src/pokemon.c > build/fauna/species.i
python3 dev_scripts/atlas_fauna.py --species-source build/fauna/species.i
python3 dev_scripts/atlas_fauna.py --strict --sites 32 --require-all --species-source build/fauna/species.i
python3 dev_scripts/atlas_fauna.py --seed 42 --strict --sites 32
python3 dev_scripts/test_atlas.py --case atlas_pokemon --case atlas_pokemon_boundaries
```

Find `locations.csv` and `coverage.csv` under `build/fauna/<seed>/active150/` (or `baseline88/` for an isolated historical roster). Without the optional preprocessed file the graphics columns are unchecked. Location species ID zero indicates rejection. The selector_reference column now records generated pool membership. Expanded runs write to the sites-N subdirectory. species_sites.csv lists the first selected coordinate per species.

## Historical field log before the land pilot

Each row gives the biome, longitude third, center, rejected candidates and selected species counts.

```text
Ocean 0 (52180, -9949409) | 84 rejected | none
Ocean 1 (24994694, -7865764) | 82 rejected | none
Ocean 2 (29482259, 2865013) | 107 rejected | none
Jungle 0 (12679980, -573003) | 1 rejected | Zigzagoon 69, Skitty 25, Kecleon 3
Jungle 1 (13827962, -1093915) | 0 rejected | Zigzagoon 51, Skitty 13, Kecleon 3
Jungle 2 (30943326, -989732) | 0 rejected | Zigzagoon 64, Skitty 19, Kecleon 9
Forest 0 (9131673, -1302279) | 0 rejected | Zigzagoon 74, Skitty 17, Kecleon 2
Forest 1 (22803092, 364638) | 0 rejected | Zigzagoon 57, Skitty 17, Kecleon 11
Forest 2 (37622493, 1510643) | 3 rejected | Zigzagoon 71, Skitty 30, Kecleon 8
Grassland 0 (1513248, 6198846) | 0 rejected | Zigzagoon 61, Poochyena 22, Skitty 7
Grassland 1 (14349772, 5052841) | 11 rejected | Wingull 65, Azurill 20
Grassland 2 (33969824, -6407211) | 0 rejected | Sandshrew 51, Trapinch 13, Cacnea 8, Baltoy 1
Savanna 0 (6522623, 3073377) | 0 rejected | Poochyena 58, Zigzagoon 17, Skitty 5
Savanna 1 (21655110, 885549) | 3 rejected | Poochyena 71, Zigzagoon 19
Savanna 2 (38353027, 2031554) | 0 rejected | Poochyena 67, Zigzagoon 17, Skitty 6
Desert 0 (678352, 3385924) | 0 rejected | Sandshrew 44, Trapinch 16, Cacnea 3
Desert 1 (17793717, 3490106) | 22 rejected | Wingull 58
Desert 2 (34804720, -3594290) | 0 rejected | Sandshrew 74, Trapinch 14, Cacnea 9
Taiga 0 (4539746, 781367) | 0 rejected | Geodude 71, Aron 22, Machop 7, Skarmory 1
Taiga 1 (22490006, 3698471) | 0 rejected | Swinub 55, Snorunt 20, Delibird 5
Taiga 2 (39292285, 7136486) | 0 rejected | Swinub 62, Snorunt 11, Delibird 5
Tundra 0 (365266, 6719757) | 0 rejected | Swinub 73, Snorunt 23, Delibird 5, Sneasel 1
Tundra 1 (24785970, 2656648) | 0 rejected | Swinub 55, Snorunt 25, Sneasel 4
Tundra 2 (35117805, -6928123) | 0 rejected | Swinub 55, Snorunt 17, Delibird 7, Sneasel 1
Wetland 0 (2139420, -468821) | 7 rejected | Wingull 63, Azurill 14
Wetland 1 (19254785, -364639) | 0 rejected | Azurill 63, Azumarill 15, Kecleon 6
Wetland 2 (38666113, -1302279) | 4 rejected | Wingull 72, Azurill 27
```
