# Regional wildlife rollout

**Current 500-species ecology:** See [500-species expansion](ROSTER_500.md) and [ecological range calibration](ECOLOGICAL_RANGES.md).
The earlier broad-pool selection and cold-lake marine assignments below document
historical milestones, not the current geographic or vertical birth policy.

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
4. **Expand in reviewed batches to 150 and 300 (delivered), 500, 750 and 1,025.** Use family ranges, evolution stage, diet and social profiles. Treat type as a review aid only. Give exceptional species explicit rare locations or events with reproducible prerequisites. Track unresolved rows separately. Require a reachable coordinate or event replay per species, plus a native binding test per graphics class. Check distribution across multiple seeds and longitude wrap after every batch. Count verified sightings separately from catalog entries.

### Historical 150-species milestone

The original 64 land rows remain in `data/atlas/habitats.csv`;
`data/atlas/habitat_expansion_150.csv` contains the qualified 62 additions.
At that milestone the compiler read both; the unchanged 24 aquatic species
made **150 active species**. This deliberately changes future transient wildlife encounters on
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
python3 dev_scripts/atlas_fauna.py --strict --sites 32 --seed 3833228140 --baseline150 --require-all
python3 dev_scripts/atlas_fauna.py --strict --sites 32 --seed 42 --baseline150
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
python3 dev_scripts/atlas_fauna.py --baseline324 --species-source build/fauna/species.i
python3 dev_scripts/atlas_fauna.py --strict --sites 32 --baseline324 --require-all --species-source build/fauna/species.i
python3 dev_scripts/atlas_fauna.py --seed 42 --strict --sites 32 --baseline324
python3 dev_scripts/test_atlas.py --case atlas_pokemon --case atlas_pokemon_boundaries
```

Find `locations.csv` and `coverage.csv` under `build/fauna/<seed>/baseline324/` (or `baseline88/`, `baseline150/`, `baseline300/` for isolated historical rosters). Without the optional preprocessed file the graphics columns are unchecked. Location species ID zero indicates rejection. The selector_reference column now records generated pool membership. Expanded runs write to the sites-N subdirectory. species_sites.csv lists the first selected coordinate per species.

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

## 150 → 300 terrestrial biodiversity expansion

The reviewed [300-species proposal](ROSTER_300_CANDIDATE_REVIEW.md) supplies
150 distinct default-form land candidates, in three 50-member milestones.
The source is [habitat_expansion_300.csv](../../data/atlas/habitat_expansion_300.csv),
with explicit habitat, rarity, milestone, environmental resource mask,
preferred resource and rationale. Each of the ten regional land pools
receives 15 species (six common, three uncommon, three rare, three very
rare). The original 64 and 62 land catalogs and six four-species aquatic
pools are unchanged. This stage expands land biodiversity; the separate
24-species underwater/surface water population is not expanded. Amphibious
species assigned to land have only the current land movement capability;
no new water movement is implied by taxonomy alone.

All 150 new default-form 32×32 graphics chains passed static palette,
source art and native animation-table reference checks. Actual native
presentation is a separate per-individual qualification. The additional
runtime land food masks comprise 30 berry-only, 50 berry+leaf/seed,
40 berry+ambient invertebrate and 30 all-three resource profiles. They
preserve berry fallback, refuse Pokémon as food, and do not claim to
simulate canonical mineral, nectar, coal or other unavailable resources.
The prior 126 land masks remain intact. Habitat/rank assignments are
authored gameplay interpretations, not universal species climate limits.
Existing movement, rarity and regional selection rules, actor cap, life
identities, map generation and save formats are unchanged. Future transient
encounter selection on an existing world uses the newly active roster.

### Selector and terrain qualification

Compiled the actual selector for all five stage catalogues with distinct
immutable old fingerprints. Three million land samples on the fixed
seed yield 30,190 selections; the combined land/water count is 48,304.
Two-seed synthetic coverage includes every land member at each stage.

| Roster | Land entries | Land fingerprint | Combined fingerprint |
| --- | ---: | --- | --- |
| 88 | 64 | a8572938 | 35c35f26 |
| 150 | 126 | b32b6316 | f8238830 |
| 200 | 176 | 0a600713 | d52ec06d |
| 250 | 226 | 8272ec66 | ce38b7a0 |
| 300 | 276 | 68c2faad | 35909efb |

Strict generation-34 terrain surveys at 32 sites per biome/longitude
class on seed 3833228140 produced 82,906 selected candidates per milestone,
with all 200, 250 and 300 distinct members respectively. Seed 42 selects
296/300; the four missed species (Spheal, Seel, Dewgong, Cloyster) use the
cold-lake pool not sampled on this route. The union covers all 300; these
are selector/terrain reachability receipts, not 300 natural gameplay
sightings. Repeat the stage surveys with `atlas_fauna.py --milestone 200`
or `--milestone 250`, and the historical roster with `--baseline150`.
The 300 path was the default at this milestone (`--baseline300` now
replays it). Existing 88/150 fingerprint tests are
separate isolated source-reconstruction contracts, not changed expectations.

The linked candidate ROM `02c6b2335076e37561db9b2665916eb3b28947e6df5d00165f98aee8e82e4e4e`
contains 276 land and 24 water IDs in exact generated rarity spans.
EWRAM 257,904 B (4,240 B free), IWRAM 28,648 B; linked ROM 26,970,336 B
(+24 B versus 150-species previous ROM). The resource masks and selection
arrays are read-only linked data; no additional live actor or resident
memory. On the new production population route, 50 residents and at most
three native actors were observed under travel, with 600/600 scheduler
advances while stationary at full population. Native aquatic and water
rules retain the existing 24 species and are exercised separately.

### Native regression receipts

The original land-food route (RTC 1744718405000, seed 2928217779)
observed no alternative meals on the expanded roster in its bounded walk;
this was an unobserved test, not a pass. The unmodified 300-species ROM
on RTC 1744718479000 (seed 1704718496) produced one native and two detached
meals: Seedot native hunger 1072→1, Seedot detached 804→1, Petilil detached
1089→1, using renewable environmental stock. Native actor identity was
unchanged. Replay with `--tour land-food --land-food-rtc 1744718479000`
(the new production default). The previous RTC remains selectable.
Historical group, cooperation and rivalry warning response routes replay
with `--legacy150`, which restores the original selector spans only in a
disposable new-game ROM copy. They are regression coverage of existing
behaviors, not evidence of natural encounters with the expanded roster.

### 300-species presentation gate

All **150/150 additional species** passed native mGBA admission, visible
OAM pixels, compiled animation/art frame change, normal palette binding,
same-life menu restoration, and resumed movement checks. The original 50
three-species controlled pool fixtures qualified 100; the other 50 were
unobserved, not failures or passes. All 50 then passed isolated retries;
zero hard failures or unobserved species remain. Native results are
recorded per species in [ROSTER_300_NATIVE_RECEIPTS.csv](ROSTER_300_NATIVE_RECEIPTS.csv).
The 150 restoration screenshots were written under `build/atlas-presentation/`.
This qualifies the exact linked ROM listed above; it does not claim natural
sightings or hardware testing for every species. The fixtures replace
only disposable species pools and keep actual native actor/presentation
allocation, movement, and menu transitions.

Reproduce the static and native gates with:

```sh
python3 dev_scripts/atlas_candidate_audit.py --catalog data/atlas/habitat_expansion_300.csv
python3 dev_scripts/test_atlas_presentation.py --catalog data/atlas/habitat_expansion_300.csv --jobs 6 --retry-unobserved
```

Qualification catalog SHA256 `5c8d02f868ff7fd9d99737305c4f8769cf608040dd076c45cefb411a8a7305f2`;
per-species CSV SHA256 `6421bff6828fd35a7a98e9435cca29300edfdbc0e59123854cdde3112b704c9f`.
The exact qualification ELF SHA256 was `81993697cb80a4a56ce1a4ab01fb56f3f4e030b3a942924493bb56f168c4f264`.
The presentation harness used SHA256 `bf9a957a95402c93447ba58153bb33e35a61d414160c71ea6844299eb0ebaf2f` before the unrelated natural land-food RTC CLI addition.

The selected host sanitizer tests passed selector, world-coordinate
bounds, immutable fingerprints, land food/diet, behavior, group, rally,
land ecology and water ecology. Production population, aquatic, underwater
and water-food tours passed, as did the alternate natural land-food route.
Existing group, cooperation and warning-response routes passed using the
explicit historical 150 selector replay; controlled pride and rally
fixtures also passed. No changes to the actor cap, resident cap,
generation version, save schema, or combat/relationship policies.
Next priority: assess additional aquatic species with independent habitat
and movement eligibility, exact native presentation, and underwater
food/behavior regression coverage; then continue to the 500-species gate.

## 300 → 324 aquatic biodiversity expansion

The independent surface/underwater resident system shares the existing
50-record cache and three native actors. This expansion doubles the water
roster from 24 to 48 (276 land + 48 aquatic = 324). It does not allocate
additional records, palettes, sprites, or save fields. The original four
species per habitat remain in `include/atlas_water_species.def`; the new
source is [water_expansion.csv](../../data/atlas/water_expansion.csv).
The generator creates flat ROM-only water spans and compile-time aquatic
membership/diet definitions. Each habitat/rank span can now contain more
than one species, preserving the 70/22/7/1 rarity roll and the 10-per-1000
birth gate. A separate deterministic hash chooses the member. A one-entry
span returns the historical member exactly. No change to the land selector,
world generation version, depth/temperature thresholds or layer identity.

| Birth habitat | New common | New uncommon | New rare | New very rare |
| --- | --- | --- | --- | --- |
| Coastal sea | Luvdisc | Clauncher | Seadra | Starmie |
| River | Buizel | Carvanha | Seaking | Whiscash |
| Warmer lake | Tympole | Palpitoad | Seismitoad | Milotic |
| Offshore sea | Mantyke | Finizen | Clawitzer | Alomomola |
| Deep sea | Frillish | Lumineon | Huntail | Jellicent |
| Cooler lake | Shellder | Sealeo | Floatzel | Walrein |

The six pools use the existing geographic classifier, not a new climate
simulation. The cold-lake pool includes adapted marine species consistent
with its historic roster; this is an Atlas habitat design decision, not a
claim of canon freshwater ecology. Amphibious species selected here have
the existing aquatic movement role only. New masks contain only algae,
plankton and ambient benthic resources; no Pokémon can be consumed. Deep
sea entries accept plankton or benthos, including when algae is unavailable.
Favorites are metadata; the native resource search retains the original
first-compatible-resource ordering. All 24 original diet profiles remain
unchanged. Surface fish still do not use the underwater resource circuit.
No automatic cross-species friendship, kinship, prey targeting or special
healing capabilities were introduced.

Static audit passed all 24 default-form 32×32 graphics chains, animation
references, each nonempty indexed frame and 16-entry normal/shiny palettes.
Clauncher and Clawitzer use eight-frame asymmetric sheets; Frillish and
Jellicent have shiny-embedded source art with separately declared normal
palettes. The remaining 22 have normal embedded art. Actual native
presentation is a separate gate for both surface and underwater layers.

The compiled selector preserves the 300 land fingerprint `68c2faad`;
active combined fingerprint `d1369cc3` (30,190 land; 48,304 total selections).
A strict actual terrain survey with seed 3833228140, 32 windows per class,
reached 324/324 using 82,906 selections and exact depth/temperature pool
checks. Seed 42 reached 316/324 using 79,627 selections, missing only the
entire eight-member cooler lake pool; both seeds together cover 324/324.
These are terrain/selector receipts rather than natural visible sightings.

Rebuild or audit the table with:

```sh
python3 dev_scripts/atlas_water_habitats.py --check
python3 dev_scripts/atlas_candidate_audit.py --aquatic
python3 tests/atlas/test_aquatic_catalog.py
python3 dev_scripts/test_atlas.py --case atlas_pokemon --case atlas_pokemon_boundaries --case habitat_fingerprint --case diet --case water_ecology --case encounters
python3 dev_scripts/atlas_fauna.py --seed 3833228140 --sites 32 --strict --baseline324 --require-all
```

The exact linked candidate ROM SHA256 is
`101135ed10d08edd64ba2e0e3208153150190b7126aa79e5c379bcc462fb725b`.
The linked verifier reads all four land/water data and span symbols from
the ARM ELF/ROM: 276 land, 48 water, 324 unique default species. EWRAM
257,904 B (4,240 B free), IWRAM 28,648 B (4,120 B free), ROM 26,974,104 B
(+3,768 B versus the 300-species link; all added data/code in ROM).

Nine focused ASan/UBSan ecology/behavior suites passed: diet, water_food,
land_food, encounters, water_ecology, rivalry, group_native, signal_native
and rally_native. The native water ecology host adapters test every new
species's compatible resource use, visible/detached stock depletion and
exact renewal. Historical 88/150/200/250/300 isolated fingerprints and the
previous strict 300 survey remain unchanged. The production 324-ROM
population tour reached 50 resident records, at most three native actors,
and 600/600 stationary full-pool scheduler advances.

Natural mGBA routes on RTC 1744718435000 / seed 1571784640, without habitat
substitutions, passed surface swim, dive, re-dive and renewable underwater
resource use. Visible Buizel (418) moved underwater and its resident identity
survived resurfacing and re-diving. Two detached Buizel ate verified ambient
water resources (hunger 1085→1 and 1201→1); native Goldeen (118) ate one,
with the resource surviving ascent and regenerating 887 display frames
later. The layer attachment observer found zero unresolved frames. The
prior land cooperation and controlled Remoraid/Mantine water fixture also
passed using their historical selector spans; neither result establishes a
new innate relationship.

### Two-layer native presentation qualification

All 24 additions qualified in both surface and underwater mode: **48/48
species/layer receipts**, zero hard failures. The initial fixed river route
qualified 20 surface and 23 underwater entries. Four surface cases
(Seadra, Starmie, Seaking, Shellder) had visible correct sprites but did not
show a walking animation in the bounded initial route. Clawitzer showed
underwater animation but missed the same-life map restoration window.
All five passed alternate key-driven routes; none were counted before
observed. The disposable fixtures replace only species pool values, not
actor state or terrain. The actual native water habitat check, sprite
allocation, expected source frame hashes, OAM and normal palette bindings,
verified movement animation, same-generation map restoration and post-menu
visibility are required. For an observed walk pair with identical source
pixels (e.g. Luvdisc facing north), an actual tile-frame transition with
exact matching source pair is accepted and recorded separately from art
changes; this does not certify all directions. The land gate is unchanged.

Reproduce initial and retry tests (candidate ROM/ELF must match):

```sh
python3 dev_scripts/test_atlas_presentation.py --aquatic --layer surface --batch-size 1 --jobs 6
python3 dev_scripts/test_atlas_presentation.py --aquatic --layer underwater --batch-size 1 --jobs 6
python3 dev_scripts/test_atlas_presentation.py --aquatic --layer surface --alternate-route --batch-size 1 --jobs 4 SEADRA STARMIE SEAKING SHELLDER
python3 dev_scripts/test_atlas_presentation.py --aquatic --layer underwater --alternate-route --batch-size 1 CLAWITZER
```

The native results qualify real swimmer presentation/identity and controlled
water placement, not natural sightings across all six geographic habitats.
Next: increase land and aquatic biodiversity toward 500 with these reusable
spans, or separately qualify offshore/deep/cold-lake natural traversal and
introduce more species-specific ecology without fabricating relationships.

The [per-species/two-layer native receipts](ROSTER_324_NATIVE_RECEIPTS.csv)
record exactly 48 passing cases, route and all evidence counters, plus ROM,
ELF, catalog and observer-source hashes per run. Receipt CSV SHA256
`0e5b9a74f34ff19bc2161bfe595da05529b2f7fbf78ebccdb6c49720a221c5e2`;
catalog SHA256 `a3a19c056e93ebb12a5424cf7c55a9d096df0d56d0ff2ba613d62faf9886a596`.
All surface receipts include movement animation (one Luvdisc identical-art
case); all underwater receipts include differing source art movement. Native
reflections below underwater sprites are preexisting presentation polish,
not evidence of a failed actor or palette binding.

Native save/reset/Continue smoke preserved seed, map position and discovery;
ready-to-walk timing 24.846 s New Game and 22.552 s Continue at full GBA speed.
The random opening in that smoke had no eligible visible wildlife, so its
movement check was not exercised; separate population and aquatic routes
provide the native movement evidence. Physical GBA hardware remains untested.

## 400-species terrestrial rollout

The new [400 milestone catalog](../../data/atlas/habitat_expansion_400.csv)
adds 76 land species, bringing the candidate roster to 352 terrestrial and
48 aquatic default species. Each row records a broad habitat, rarity,
environmental resource compatibility, favorite and the rationale with
authored approximations labeled. Previous 88/150/200/250/300/324 source
catalogs remain unchanged. No direct species-specific movement capability,
innate friendship, or new rivalry is implied by this rollout. In particular,
Zangoose and Seviper share the savanna pool but this is not a new hostility
implementation; amphibious coastal species admitted on land do not thereby
acquire swimming or diving.

The 76 additions were independently reviewed across the ten land pools.
All 76 passed the static default-form graphics, source animation, indexed
pixels, normal/shiny palette and numeric species identity checks against
the preceding 324; all have explicit environmental diet profiles and berry
fallback. The runtime remains a bounded three native actors / 50 residents.
No Pokémon may be consumed as food.

### Geographic rules audit

The strict survey now checks every selected candidate against an independent
replay of the actual land pool classifier (cold, coastal/upland override,
biome and seeded regional selection), as well as water pool, rarity,
passable terrain and longitude wrap. Historical baselines are reproducible,
including the 324 roster's original 48 water species. Results:

| Fixed seed | Windows per class | Strict eligible selections | Unique species |
|---|---:|---:|---:|
| 3833228140 | 32 | 82,906 | 400/400 |
| 42 | 32 | 79,627 | 391/400 |
| 42 | 64 | 153,098 | 392/400 |

The broader seed-42 sample reached all 352 land species. Eight cold-lake
species were absent in eligible sampled terrain, not removed from the
roster. All 400 were seen across the two seeds. These results establish
selector consistency at sampled coordinates, not uniform global abundance,
natural onscreen encounter frequency, or species-level canon fidelity.
The [habitat accuracy audit](HABITAT_ACCURACY.md) documents existing broad
habitat approximations and proposed corrections before further bulk rollout.

The active selector fingerprint is `5421074e/edb79960` for land/full,
with the original fixed count 30,190/48,304. All seven historical/current
88/150/200/250/300/324/400 isolated host fixtures passed; 352 prospective
land species were reached. The 352 diet profiles, existing 48 swimmers,
encounter handling, land/water food, group movement, warning/communication
and rally checks passed in focused host ASan/UBSan runs.

Reproduce the static/selector and distribution audits:

```sh
python3 dev_scripts/atlas_habitats.py --check
python3 dev_scripts/atlas_candidate_audit.py --catalog data/atlas/habitat_expansion_400.csv
python3 tests/atlas/test_habitat_candidates.py
python3 tests/atlas/test_land_diet_catalog.py
python3 dev_scripts/atlas_fauna.py --seed 3833228140 --sites 32 --strict --baseline400 --require-all
python3 dev_scripts/atlas_fauna.py --seed 42 --sites 64 --strict --baseline400
```

### Linked and native verification

The exact ARM candidate ROM SHA256 is
`941493026d3c213a28b240e7b6ae13f1dad30951a40196393bca97c9c581229f`;
ELF SHA256 `01f929edf050d1a29fa48745f404862e540dedc045bef5bc427cbd9017ae6ee3`.
The linked verifier checked the ordered land/water species and span tables
against the source catalog: 352+48=400 distinct nonzero default IDs.
EWRAM remains 257,904 B / 262,144 (4,240 B available); IWRAM 28,648 B /
32,768 (4,120 B available). Linked ROM 26,974,264 B (+160 B versus 324).
No save layout, terrain version, native actor cap or resident pool changes.

All 76 newcomers passed controlled native mGBA presentation: 67 initial
three-species passes and nine singleton retries, zero hard failures. Each
requires actual actor admission, OAM visibility, expected normal palette
and source frame hashes, walking animation and same-life map restoration.
Swadloon has identical source art across all three directional walk pairs:
two native animation transitions, no differing art, and the remaining
checks passed. All other 75 newcomers had observed differing walking art.
These are controlled fixtures, not natural geographic observations.

[Per-species native receipts](ROSTER_400_NATIVE_RECEIPTS.csv), SHA256
`8a7b94590e4880674a0e43dbfe2f18098f806d20d4d9332b2f2c922fe4b90662`.
Catalog SHA256 `2b9dd44eb88b897175a95f6002924c3c10320405e885a3b9a9b552d776bf1fd6`.

```sh
python3 dev_scripts/verify_atlas_roster.py
python3 dev_scripts/test_atlas_presentation.py --catalog data/atlas/habitat_expansion_400.csv --batch-size 3 --jobs 6 --retry-unobserved
python3 dev_scripts/test_atlas_emulator.py --tour population
python3 dev_scripts/test_atlas_emulator.py --tour underwater
python3 dev_scripts/test_atlas_emulator.py --tour water-food
```

All three focused stock tours passed: 50 native resident records with at
most three sprite bindings and 600/600 stationary scheduler advances;
independent underwater birth/movement, identity retained across re-dive,
zero unresolved layer transition frames; two detached meals, one native
meal and resource retention/renewal after 887 display frames.

A natural coast forecast and separate read-only mGBA observer on the exact
unmodified production ROM confirmed Wiglett (species 1348) in the Isundel
Continent: RTC 1744718435000, seed 1571784640, birth
(22114243,-5532751), generation 2; observed at frame 39 (screen 40,72),
walked from (10,16) to (11,16) in native map coordinates at frame 85,
31 OAM-visible frames. Stock actor/sprite ownership and palette checks
passed. This was a geographically coastal **grass** floor, not sandy
beach, confirming a microhabitat gap. The observer used no pool or actor
substitutions. The stock broader wildlife tour on the same RTC reached
two live actors rather than its required three, so its all-three sensory
assertion failed; it is not counted as passed. Its 25 native returns and
32 independent offscreen steps are separate observations. Save format
unchanged; no new full save/load smoke or physical GBA test claimed here.

Next: prioritize the reviewed habitat calibrations in
[HABITAT_ACCURACY.md](HABITAT_ACCURACY.md) before further bulk expansion.
