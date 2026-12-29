# Specialized wildlife habitats

## Freshwater wildlife below waterfalls

A waterfall is a barrier, but the water just below it is habitat. In
generation 54 the first ordinary receiving row below a compact waterfall
and its downstream basin can now host **normal surface river draws**.
Previously, a generic rejection of newer landform IDs removed all births
on that water, even though the player and an existing swimmer could enter
it. The falling lip, curtain, rapids, other hydraulic obstacles and unknown
roles remain ineligible. This does not change the terrain, the 1% candidate
rate, rarity, eligible family geography, aquatic diets, movement, or any
save structure. It does not grant guaranteed encounters at tourist sites.
Older terrain generations, underwater selection, and legacy roster fixtures
retain their former birth behaviour.

**Evidence.** In six seeded, physically swimmable generation-54 receiving
pools the host selector matched the ordinary same-coordinate freshwater
result on all 385 cells. Three freshwater candidate births, across
three seeds, qualified: Goldeen, Carvanha, and Dewpider. The other three
pools had zero qualifying births. All 72 checked waterfall hazard cells
remained closed. Unknown, dry, stale-world and submerged controls are
separate from the natural sample. No individual was added to the roster.

| Playtest world | Natural immutable birthplace | Result |
|---|---|---|
| 2928217779 | 27546587, −124454 | Surface Goldeen appeared below the fall. |
| 1571784640 | 4183146, 1128346 | Surface Carvanha appeared in the receiving pool. |
| 4220706268 | 27966773, −222568 | Dewpider was a host candidate only; no native sighting asserted. |

The first two are **GEO-assisted** silent mGBA expeditions. The standard
geographic menu took the player to each natural waterfall; ordinary
controller navigation approached its bank/pool. The observer verified the
native actor's immutable birthplace, river role, binding and visible
sprite near the player. The parent build did not show that individual
on either matched search. Other wild visitors may still enter a pool by
walking or swimming there. These are not random-start discovery rates,
a player enjoyment measure, or physical GBA testing.

Against `a66cf9c3`, the isolated soundless ARM build linked at 261,232 bytes
EWRAM, 28,840 bytes IWRAM (no change to either), and 15,900,332 bytes ROM
(+160). These are QA-build figures, not the size of a music-bearing release.

Replay on a locally prepared build:

```sh
python3 dev_scripts/test_atlas.py --case receiving_water_habitat
ATLAS_POOL_ENCOUNTER=after ATLAS_ELEVATED_WATERFALL_RTC=1744718405000 python3 dev_scripts/test_atlas_emulator.py --tour elevated-waterfall-visual
ATLAS_POOL_ENCOUNTER=after ATLAS_ELEVATED_WATERFALL_RTC=1744718435000 python3 dev_scripts/test_atlas_emulator.py --tour elevated-waterfall-visual
```

To compare, use the same observer with `ATLAS_POOL_ENCOUNTER=before` and the
parent's explicit `--rom` and `--elf`. Outside the opt-in observer, the
normal waterfall route still checks physical swimming, cliff contact,
climbing and cold Continue. If more wetlands feel empty, measure ordinary
travel and habitat eligibility before increasing spawn density or importing
species into every region.

## Slowpoke on inland freshwater banks

Generation 54+ uses a small optional freshwater-bank affinity for existing
**Slowpoke**; the coastal pool and all existing wetland members retain their
normal eligibility. This follows the [Generation I habitat description](../../src/data/pokemon/species_info/gen_1_families.h#L10533-L10537) of
Slowpoke lingering at river edges, without implementing eating Pokémon,
swimming, or player-centric behavior. Quaxly remains a proposal: the
independent held-out samples did not demonstrate an additional inland
bank birth for it under the conservative rules.

Exactly one verified ready native cardinal neighbor of ordinary swimmable
river or lake water is necessary. A warm, noncoastal, dry walkable candidate
below the upland threshold can use the same common rarity and existing
family range. An independent quarter-rate draw may replace an already
successful ordinary terrestrial birth, **never fill an empty birth**. The
existing generated common wetland primary, supplemental and calibration
spans are protected, not a species-name exception list. Unknown negative
neighbor evidence defers admission until the map is ready. Both offscreen
survey and visible admission use the same guard. Legacy fixtures and
terrain generations below 54 are unchanged. No save structure or terrain
generation is modified; a reconstructed nonpersistent wild individual can
have a new species at a qualified birthplace in an existing Gen54 save.

Eight equal 513×513 windows around actual deterministic New Game starts
(four prior route seeds and four predeclared held-outs) contained 57 common
true freshwater-bank births, already including five coastal Quaxly. The
initial broad two-species affinity displaced appropriate existing wetland
species in small local samples and was rejected. The conservative rule
retains all five Quaxly and the other reviewed wetland residents, and adds
one Slowpoke by replacing a nonwetland Exeggcute in seed 1704718496.
Total sampled surface births remain **20,910**, before and after; that
region's bank richness increases from 4 to 5 species and window richness
from 59 to 60. Exeggcute retains 516 other births in that window, including
three other bank candidates. In three additional predeclared worlds,
actual tributary/lake/headwater GEO landing windows provided 14 further
host Slowpoke candidates. These are independent geographic samples, not
the probability of finding them during an uncontrolled expedition.

The exact combined silent QA build on parent `f0735ac` uses 261,292 bytes
EWRAM and 28,840 bytes IWRAM (both unchanged); ROM is 15,905,844 bytes
(+1,008). These are soundless local QA figures, not the full release footprint.
The native eligibility path adds no terrain query or persistent allocation.
The host comparison includes 21,175 explicit bank/density decisions, of which
six were rejected ordinary draws; all six stay rejected.

A matched native journey from New Game in seed **1704718496** crosses the
river using ordinary footsteps and surface swimming, reaching a natural
bank after 130 accepted moves. At frame 6581, immutable birth
(17099824, −2127919) is a visibly rendered Exeggcute on the parent and
Slowpoke on the candidate, with the same binding generation and screen
offset. The target was predeclared from host observations; no geographic
locator, actor insertion, guest field write or forced species was used.
This is a directed natural route, not a naive random exploration rate.
An earlier 400-step dry-only attempt was stopped at the opposite bank.

Replay in a prepared QA ROM using:

```sh
python3 dev_scripts/test_atlas.py --case freshwater_bank
ATLAS_BANK_PROOF=after ATLAS_OUTING_STEPS=260 ATLAS_ELEVATED_WATERFALL_RTC=1744718479000 python3 dev_scripts/test_atlas_emulator.py --tour elevated-waterfall-visual
ATLAS_BANK_PROOF=retained ATLAS_OUTING_STEPS=220 ATLAS_ELEVATED_WATERFALL_RTC=1744718405000 python3 dev_scripts/test_atlas_emulator.py --tour elevated-waterfall-visual
ATLAS_BANK_PROOF=retained ATLAS_OUTING_STEPS=220 ATLAS_ELEVATED_WATERFALL_RTC=1798594501000 python3 dev_scripts/test_atlas_emulator.py --tour elevated-waterfall-visual
```

The special observer branches before GEO; the two `retained` routes
reconfirm appropriate Sobble and Azurill bank residents. The matching
`before` mode takes the parent ROM/ELF on the first route. The separate
`ATLAS_RIVER_OUTING=1` mode is a bounded local frontier/bank-directed
New Game walk (no predeclared actor) and reports visible individuals and
river views. Actual physical GBA timing and long-distance random-route
discovery remain unverified. No density increase is implied.

## Volcanic affinity: five existing species

The 500-species roster already contains five land species suitable for a
volcanic encounter preference. This is a birth-site refinement, not a new
species rollout, and it does not alter diets, movement abilities, individual
relationships, or evolutionary family geography.

| Species | Existing primary / rarity | Slope / crater weight | Evidence and strength |
|---|---|---:|---|
| Numel | Desert / uncommon | 4 / 2 | [Generation III Dex](../../src/data/pokemon/species_info/gen_3_families.h#L6790-L6794) describes internal magma, not compulsory residence in a crater. Original [Fiery Path](../../src/data/wild_encounters.json#L2531) and [Jagged Pass](../../src/data/wild_encounters.json#L2754) encounters support volcanic slopes; [Route 112](../../src/data/wild_encounters.json#L1038) supports adjacent ordinary terrain. |
| Camerupt | Desert / rare | 0 / 4 | [Generation III Dex](../../src/data/pokemon/species_info/gen_3_families.h#L6879-L6883) explicitly describes residence in volcanic craters. Crater preference is directly supported; the desert pool remains a coarse fallback. |
| Golem | Upland / rare | 0 / 2 | [Generation I Dex](../../src/data/pokemon/species_info/gen_1_families.h#L9967-L9971) associates this species with mountain-peak volcanic craters. Crater preference preserves ordinary rocky uplands, consistent with the Geodude family's broader terrain range. |
| Torkoal | Desert / uncommon | 2 / 1 | The [original Fiery Path encounters](../../src/data/wild_encounters.json#L2531) and [Magma Hideout encounters](../../src/data/wild_encounters.json#L9771) support warm rocky surroundings. The [Generation III Dex](../../src/data/pokemon/species_info/gen_3_families.h#L7047-L7051) describes coal-derived energy, not an exclusive volcanic habitat. Cone preference is an ecological adaptation; environmental-food fallback is unchanged. |
| Turtonator | Desert / very rare | 1 / 1 | The [Generation VII Dex](../../src/data/pokemon/species_info/gen_7_families.h#L4935-L4939) describes fire and its unstable shell, not an exclusive volcanic residence. Volcanic preference is an Atlas-authored proxy for warm rocky habitat, not a claim of a direct habitat statement in this source. |

### Selection and fallback policy

Atlas's actual cone sampler, AtlasVolcano_Sample, is a bounded landform
predicate ([implementation](../../src/atlas_terrain.c#L60-L120)).
It models dormant topography and crater/rim/slopes, not flowing lava,
volcanic gas, ambient heat, eruption schedules or mineral nutrition.
The radius-relative crater is the inner quarter (distance < radius/4);
the remaining cone is the slope zone. The existing elevation and collision
rules still govern passable land. Births must not be admitted on blocked
native tiles or underwater just because a coordinate overlaps a cone.

Use the specialization only on an already eligible dry surface candidate
at temperature >=45 (the existing internal climate scale), with a
ready plan, matching active world seed and generation >=13.
A separate deterministic quarter-rate slope / three-quarter-rate crater
gate offers the specialist draw without modifying the original candidate
density or rarity tier. Choose among positive weights in that tier whose
existing range and land-suitability checks pass. Common births have no
volcanic specialist table. Zero-weight rows are not eligible for the
specialist draw in that zone. These are relative weights among eligible
specialists, not probabilities for all encounters.

When the gate declines specialization or no specialist qualifies, retain
the original weighted biome selector. All ordinary worldless/synthetic
selector calls and historical controlled fixtures retain the old policy.
No species is restricted to volcanic sites globally, and no persistent
RAM is needed for these tables.

The volcano primitive is gated at terrain generation 13, and appropriate
sites are sparse: a deterministic site filter includes final macro
height, water/runoff and hash. Hard-restricting the existing primary pools
would strand species in legacy worlds or worlds with no eligible cone
within their family ranges. The earlier [500-species survey](ROSTER_500.md)
also observed real cones outside the coarse desert biome. Hence use
volcanic preference rather than a permanent exclusion of existing
desert/upland fallback. This refinement does not imply that all fire-type
species belong near volcanoes.

**Future roster candidates:** Slugma and Magcargo have much stronger direct
volcanic evidence in their [Generation II descriptions](../../src/data/pokemon/species_info/gen_2_families.h#L6222-L6226)
and [Magcargo description](../../src/data/pokemon/species_info/gen_2_families.h#L6300-L6304).
Neither is in the active 500. Their eventual admission requires the normal
species asset, geographic-coverage and native presentation gates; do not
count them as enabled by this habitat change.

## Further reviewed microhabitats (proposals)

These are not implemented by the volcanic batch. Keep the present rarity
and family geography for all follow-up work. Prefer a measured secondary
affinity over a hard exclusion unless exact geographic and native coverage
demonstrate that the narrower rule is viable.

| Species | Current primary / rarity | Proposed refinement and source |
|---|---|---|
| Krabby | Coast / common | Prefer actual sandy shore and passable sand-edge art; the [Dex](../../src/data/pokemon/species_info/gen_1_families.h#L13039-L13043) describes beach burrows. Territoriality is a separate behavior, not a habitat gate. |
| Wingull | Coast / common | Prefer passable coastal-crag margins, not inland cliffs; [Dex](../../src/data/pokemon/species_info/gen_3_families.h#L2544-L2548) describes coastal cliff nesting. No flight capability added. |
| Quaxly | Coast / common | Consider dry freshwater bank overlap based on [river association](../../src/data/pokemon/species_info/gen_9_families.h#L420-L424); this would not itself add swimming to the existing land actor. |
| Fraxure | Upland / rare | Prefer wet rocky river margins as a supplementary niche; [Dex](../../src/data/pokemon/species_info/gen_5_families.h#L10414-L10418) describes sharpening tusks on river rocks, not permanent river residence. |
| Abomasnow | Taiga / very rare | Prefer passable snowy highlands, supported by [Dex](../../src/data/pokemon/species_info/gen_4_families.h#L5726-L5730); preserve taiga fallback pending coverage. |
| Bergmite | Tundra / common | Prefer snowy mountain terrain, supported by [Dex](../../src/data/pokemon/species_info/gen_6_families.h#L6224-L6228); do not change herd or movement logic. |
| Diglett | Desert / common | Review grassland or field overlap, since [Dex](../../src/data/pokemon/species_info/gen_1_families.h#L6940-L6944) describes tilled farm soil. This suggests dry farmable ground, not a strict crop requirement. |
| Makuhita | Upland / common | Candidate for cave-specific wildlife after cave ecology and native admission are implemented. [Dex](../../src/data/pokemon/species_info/gen_3_families.h#L4151-L4155) describes cave training. Does not justify spawning on blocked cave walls or conflating underground and surface populations. |

Already-specialized members (including Lombre/Bibarel river margins,
Klawf rocky landforms, cold mountain Sneasler/Crabominable, the Frigibax
family, Piplup-family cold shores, sandy Wiglett/Sandygast/Palossand,
woodland Pachirisu and peat-wetland Ursaluna) keep their existing suitability
rules. Reuse the shared [atlas_land_suitability.def](../../include/atlas_land_suitability.def)
and exact tile admission logic where appropriate rather than adding
species-specific one-off spawn systems.

## Verified evidence

Four generation-34 worlds (seeds 3833228140, 42, 1704718496, 2928217779)
contained 49 actual volcanic cones in the bounded survey. An independent
hash, rarity and weighted-ticket oracle agreed with the production selector
at 43,726 candidate coordinates, including outside-cone controls. All eight
positive species/zone combinations occurred in each sampled world; 2,137
passable volcanic priority choices were observed, of which 2,134 differ
from the original broad selector. Cold or otherwise ineligible volcanic
terrain retains its original result. Generation 13 on seed 42 also
produced all eight positive combinations (16,791 candidate checks,
873 passable priority choices); generation 12 replays of the same candidate
coordinates have no volcanic overlay.

[72 exact volcanic receipts](VOLCANIC_HABITAT_RECEIPTS.csv) cover forty
changed positive species/zone/seed/generation witnesses, outside and ordinary
controls, blocked tiles, cold terrain, underwater-dry rejection and matching
legacy generation-12 coordinates. The old 366 exact 500-roster geographic
receipts all replay unchanged. The three broad production survey counts
remain identical to the preceding milestone. These are sampled candidate
births, not actual on-screen sightings of every species.

```sh
python3 dev_scripts/test_atlas.py --case volcanic_habitat --case volcanic_habitat_legacy
python3 dev_scripts/atlas_volcano_receipts.py
python3 dev_scripts/atlas_volcano_receipts.py --survey
python3 dev_scripts/atlas_geographic_receipts.py
make -j2
python3 dev_scripts/verify_atlas_roster.py
python3 dev_scripts/test_atlas_emulator.py --tour habitat-volcano
```

The focused host contracts passed 31,888 weighted-selection/fallback/seam
comparisons and 8,000 invalid-context comparisons; the isolated legacy
contract preserved 490 candidate outcomes without querying cone geometry.
Historical 400 fingerprints and active 500 synthetic selection totals are
unchanged. All 58 earlier exact habitat witnesses and 24 family groups pass.

The final exact linked ROM contains 500 distinct roster species and all
five read-only overlay rows, with **257,904 EWRAM bytes**, **28,752 IWRAM
bytes**, and **26,995,880 ROM bytes** (+496 ROM bytes and zero additional
linked RAM versus the 500 milestone). ROM SHA-256:
`0ac79e991ef79d7d183aa91786807034d2e217e90896f34a13f024e3a0590e19`;
ELF SHA-256:
`279e8830b2dc49eb2a6a4ee02d614ff62d323736cb07e4b8f0c679b91eb95cf5`.

Native gameplay confirmed a naturally spawned Torkoal at immutable birth
(6261721,1918073), seed 1571784640, first stock Volcano GEO destination.
It replaced the previous Minun result there, was admitted at frame 3277
(surface, binding generation 5), and was visibly rendered with native
hardware OAM on rocky tile 431 at frame 3419. Ordinary movement keys only;
no actor injection or production habitat-fixture byte change. Nine other
focused mGBA tours passed on the final exact ROM (Sandygast, moving
Piplup, Pachirisu, underwater Marill, Dewpider, aquatic, underwater,
population and map revamp). Physical GBA hardware is not tested.

The first incremental link had new selector code but an older
`atlas_wildlife.o` still using the old basin-only inline call. Native
evidence caught that mismatch at the exact birth before publication.
The corrected rebuild uses both the world morphology query and the
new habitat selection API. Explicit Makefile header dependencies and
the linked roster verifier now check the native caller path and specialist
table so future incremental ROMs cannot silently omit this policy.

The previously unresolved coast-label smoke assertion was reproduced on the
fixed-RTC world. The real GEO Coast destination was rocky terrain with
nearby sea, so the native location classifier correctly reported Sea cliffs
(kind 24) instead of generic Coast (kind 3). The observer now accepts this
specific alternate only when the current location sample also reports
Sea cliffs and there is blocked native cliff art plus an ocean tile within
three cardinal steps. On the final ROM the exact formerly failing point
passed with nine blocked cliff tiles and one nearby sea tile. The broad
smoke remains enabled; the change is test-only.

## Next roster milestone preparation

Of the 525 default National Dex species not active in the current 500,
422 passed the existing strict 32×32 native-graphics static audit. An
additional 44 asset chains passed when default-form aliases were resolved
to their defined species bodies, but that spelling is not yet accepted by
the strict audit. The remaining 59 failed current graphics constraints.
These are eligibility findings, not playable species counts. Slugma and
Magcargo both pass the existing strict graphics audit, so no new sprite
art is necessary for these two prospective volcanic species. The next
roster batch should prioritize source-reviewed ordinary evolutionary
families and avoid overfilling any bounded rarity span. Native admission
and animation checks remain necessary before claiming new species.
