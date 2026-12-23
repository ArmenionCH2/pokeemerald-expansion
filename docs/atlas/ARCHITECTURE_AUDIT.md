# Architecture and hardware audit

This guide describes the implementation boundaries and repeatable acceptance
checks. Start with DEVELOPMENT.md, FULL_PLAN.md and REGIONAL_SPECIES.md;
the latest handoff sets milestone order. The game remains a real GBA program,
not an emulator-RAM expansion. This audit is based on master b044cd8e and
the subsequent candidate changes; it is not a second implementation queue.

## Budgets and ownership

| Resource | Baseline measured on ARM | Candidate |
| --- | ---: | --- |
| EWRAM | 259,372 / 262,144 B | 257,644 B (4,500 B free) |
| IWRAM | 28,648 / 32,768 B | 28,648 B |
| ROM | 26,944,840 / 33,554,432 B | 26,945,384 B |
| Scene-owned native heap | 115,968 B | unchanged |
| Reserved macro plan | 55,296 B (4,608 × 12) | unchanged |
| Resident wildlife | 50 × 24 B plus 12 B metadata | unchanged |
| Native wildlife bindings | 3 | unchanged |
| SaveBlock3 | 1,460 B / 1,624 B capacity | unchanged |

The recovered 88-species implementation linked at 257,644 B EWRAM,
28,648 B IWRAM, 26,945,264 B ROM. The final 150-species ROM has exactly the
same static memory usage and only 120 additional ROM bytes. The planner uses
4,608 B less peak temporary allocation. These savings are separate; do not
add scratch capacity to linked EWRAM.

The macro flood graph needs only 13 bits per parent. Store lake links in the
remaining three bits of the same 16-bit field. Maintain the 12-byte node with
a layout assertion and distinct transient sentinel values. During erosion the
flood level is no longer used; reuse that temporary array for original
heights. Rebuild fills every level before the final pass; lake labels take
ownership only after all final water planes are read. A regression fingerprints
all old generations 3–34 on two seeds against original b044cd8e (64 comparisons).
Tests also prove all 4,608 parent IDs survive lake-link writes. No geography
version, serialized save format or permanent terrain changed.

The 49×49 terrain ring occupies 10,205 bytes before alignment; 2,401 cold
samples and up to eight new samples per warm tick. Never shrink it purely
from byte estimates; validate visible margins, seam/prewarm, slope/shore
stencils, caves and diving. The original metatile role catalogue is full
(512/512); new roles need reuse or bank planning. Tile count, role count and
OBJ graphics budgets are distinct.

A second static candidate is the map-backup array (20,480 B). All 786 authored
layouts including both game families fit 9,400 padded metatiles; the largest
is FRLG DiglettsCave. Audit covered 940 map headers, 256 cardinal connections,
and generated Atlas (1,190), Pyramid (2,162) and Trainer Hill (1,085) layouts.
A 9,408-u16 buffer rounded to the 32-byte BIOS fill boundary would recover
1,664 B. This is a source-derived estimate, not an implemented saving.
Prefer generating the maximum from the layout compiler, assert dynamic
dimensions and verify all fill/copy paths before ARM linking and native tests.
Do not hard-code a smaller buffer that future authored maps could overrun.

## Wildlife scalability and presentation

Three native actors have staggered 12-tick decisions (phases 0/4/8), one
detached track per unlocked tick, movement attempts at roughly 180 ticks.
Fifty resident records are not fifty visible creatures. Return scans examine
up to eight tracks, at most one fresh habitat sample per tick. Six wound
records and 16 detached directed relationship memories are separate limits.
The orchard avoids the seed hash if a resident's hunger is already cached.

GBA capacity: 16 object events, 64 sprites, 16 OBJ palettes and 1024 OBJ
tiles. Native admission preserves two object-event slots and four sprites
for other systems. New sheets require valid contiguous free tiles, palettes
and tags. Shared sheets can avoid additional allocations. Field restoration
after menu return does not repeat precisely the initial admission check;
qualify both routes before expanding visible actors.

All 62 additions are now native-qualified and active in the 150-species
ROM. The individual admission, animation and field restoration receipts and
strict terrain surveys are summarized in REGIONAL_SPECIES.md. Never enable
a roster just because the files and IDs exist.

## Independent underwater population candidate

The implementation uses one shared 50-resident / three-native budget.
The packed actor spawn key (16 B), resident (24 B), pool (1212 B)
and admission slot (28 B) retain their original sizes. Layer zero is
surface, layer one underwater; underwater encounter selection has a
separate deterministic hash and only verified diveable ordinary water
admits aquatic species. Detached records retain identity and history
while their native objects and sprites are retired on layer changes.
Both layers can hold residents; at saturation the layer being visited
can seed at least ten records by recycling detached records, then
recycles preferentially within its own layer. Live records are not
evicted. No save-format change.

Layer-aware position, resource, vision, social, wound and combat
checks avoid treating creatures on opposite layers as neighbors.
Native culling reports confirmed retirement to the resident pool;
dive transitions archive memories and cancel transient intents and
overlays. Forced ascent cannot be blocked by failed actor retirement.

Validation: ARM link 257,648 B EWRAM / 28,648 B IWRAM /
26,949,936 B ROM; host identity, admission, roaming, original surface
fingerprint, layer-specific bond and crop tests passed. The original
native river dive, ascent and shallow-water checks passed in the
initial candidate. The enhanced exact-ROM layer census passed at world seed 1571784640:
a surface census of six with two native actors, a three-tile westward
submerged route to naturally generated species 129 (Magikarp), native
movement, return of an original surface resident, and return of the
same underwater birth key with a new native binding after re-dive.
Air expiry, shallow rejection and bed redraw also passed. All settled
samples had exact resident/actor ownership; 59 mid-transaction samples
resolved by the next frame. Cold Continue while submerged remains
a separate qualification check. The final ROM also passed the original
dive, aquatic movement, population, wildlife and swim tours, including
a surface-water save and cold Continue (22.251 emulated seconds). All
14 selected host groups passed, and linked roster verification confirms
126 land + 24 aquatic, unchanged ordering. ROM SHA-256:
`5a8893d1fc063c53b59f661b65a51f4dbb3cf9304716b7eb66351b29de7781f5`.
That milestone did not include underwater food or spontaneous underwater combat.

## Renewable aquatic food and diet milestone

One bounded aquatic depletion pool is now active (104 B). Its eight
entries share exact geographic identities between native and detached
wildlife and reserve two entries for native consumers. No persistent
memory changes are required for 45 authored ROM profiles. All 24
aquatic choices use species masks; the 21 land profiles and pure
historical predator/prey decision helper were experimental, not live restrictions.
The later no-consumption policy supersedes those hostile diet roles.
See the [ecology guide](WILDLIFE_PLAN.md) and [land trait draft](LAND_DIET_DESIGN.md).

Measured ARM link: 257,752 / 262,144 B EWRAM (4,392 B free), 28,648 /
32,768 B IWRAM, 26,955,432 / 33,554,432 B ROM. The first native meal
and renewal tour passed with ordinary gameplay inputs. Host tests prove
exact shared stock, species refusal, inaccessible depth/layer, capacity
and regrowth. Existing 88/150 selector fingerprints are unchanged.
Canonical-longitude hash and scan counter optimizations preserve all
boundary results; CPU cycle improvement has not yet been measured.
The ROM was rebuilt byte-for-byte (SHA-256
`c972e5e629318c623ff6b91d31ce29d4a2683ef1b60f99802eed24851914f83e`).
Native underwater, dive, aquatic, population and wildlife regressions
passed. Host land forage, ten-actor meeting and up-to-64-slot population
contracts passed. The old fixed-clock native land-forage route did not
produce the expected crop: stage mask 0, tended 0. Rebuilding the exact
published parent ROM (SHA-256 `5a8893d1fc063c53b59f661b65a51f4dbb3cf9304716b7eb66351b29de7781f5`)
and running the identical tour reproduced the same assertion. This is
a pre-existing route qualification gap, not a verified new regression;
keep the original test strict and requalify the land route separately.

The next graphics hardening review modeled the existing first-fit heap
allocator across 1,403,713 output plus scratch layout cases, with zero
mismatches for its proposed read-only capacity preflight. This is
model evidence, not native testing. A future patch should use the same
checked acquisition for initial spawn and menu restore, validate the
exact tile tag/range/palette binding, preserve borrowed shared resources,
clear newly acquired unused resources on refusal, and handle valid tile
zero during retirement. Native fault-injection and natural presentation
tests must qualify that patch before raising the actor cap.

## Next development investigations

Six independent reviews identified the following priorities. The
[150-to-300 candidate audit](ROSTER_300_CANDIDATE_REVIEW.md) also identified
150 distinct newcomers for three separately qualified increments. These
are evidence-backed proposals, not integrated gameplay features:

- **Simulation scheduling:** native decisions rotate every 12 unlocked
  ticks, detached polling is one of 50 slots per tick, and admission
  checks at most eight returning records and one new habitat sample.
  At full population the prior mGBA route advanced 600/600 stationary
  and 200/380 traveling frames. This is cadence, not CPU utilization.
  Canonical-longitude fast paths avoid existing ARM software remainder;
  far detached residents with no recorded trail can avoid impossible
  movement probes without changing timers, and hardware cycle counters
  can distinguish measured improvements from estimates.
- **Presentation capacity:** 143/150 default species use 112 OBJ tiles
  per distinct compressed sheet; seven asymmetric species require 144.
  All 24 aquatic species use 112. Identical species already share sheets
  and palettes. The engine limits sprites/OAM and requires contiguous
  tile allocations, so greater visible capacity must qualify worst-case
  distinct sheets, palettes, decompression scratch and menu restoration.
  The largest measured simultaneous compressed loader heap payload is
  5,192 bytes before allocator headers. Candidate alternatives include
  checked native allocation, direct-to-owned-VRAM decoding, and
  frame-streamed raw art (ROM-for-VRAM tradeoff). Keep the three-actor
  cap until native stress tests justify a change.
- **Environmental resources and species relationships:** use bounded,
  shared diet profiles for berries, plants, algae, plankton and ambient
  non-Pokémon benthic/land invertebrates. No Pokémon is eligible food.
  Species rivalry and territorial movement are independent of hunger and
  select observable, reachable, same-layer fresh candidates, not omniscient
  targets. Aquatic renewable resources
  can use eight depletion entries (104 B), six shared with detached
  simulation and two reserved for native actors. Resource identity
  derives from seed/version/coordinate and real verified depth, never
  camera-only seabed decorations. Each successful harvest is unique
  until regrowth; actual feeding requires a separate integrated test.
- **Communication:** current host meeting replay verifies ten unfamiliar
  creatures, ten greetings, four distinct listeners and a silent control;
  the 50-actor stress has 15,000 decisions and 5,279 deliveries.
  The current transport has generation, audience, kind and remaining
  lifetime, not confidence, event location, subject, explicit urgency
  categories or cross-LOD routing. Add semantic metadata only with
  real perception-limited source and expiry contracts. A 10-actor
  host scenario is not ten simultaneous native sprites.

## Ecology and communication

The new food cue uses the existing one-current-voice transport. The cue
expires after 48 ticks and only turns a hungry familiar listener toward
the speaker. It cannot disclose unseen resource coordinates or override
urgent calls. Host test confirms sight, audience, urgency, one-shot delivery,
expiry and no implicit claim. Native behavior coverage required before release.

The user's latest direction supersedes the historical predation handoff:
Pokémon never eat one another. Use ROM-only environmental diet profiles
and separate, lore-informed species relationship data. Foraging and hostile
movement use bounded intents, perception and reachable resource checks
without assuming omniscience. Keep hunger out of hostile target selection.
Start with
nonlethal contests/withdrawal consistent with the existing health and
recovery model; permanent population loss rules need explicit design and
persistence. Keep identity and full simulation for visible actors; nearby
tracks only coarse decisions, distant regions statistical populations.
Test food compatibility, resource depletion, group coordination, knowledge
limits and ten-stranger replay separately from native GBA capacity.

## Regression and release gates

Earlier native population, large sprite, aquatic, dive, swim/Continue and
opening tours passed. Three prior failures also reproduced on original
b044cd8e: large-duel (seed 1902609726, combined combat sequence), large-forage
(seed 1704718496, crop mask/tending), and default smoke seed 1783850192
(no initial-slot movement). These are not proven engine faults or fixed.

Default smoke uses unfixed RTC and only tests the initial actor generation;
new bindings may move but not satisfy it. Track continuous same-life motion
and report seed, bindings, movement and eligibility. A replacement alone
must never count as movement. Fixed RTC alone does not guarantee identical
game seed because RNG and VBlank count participate. Requalify known seeds
and routes using an isolated test-only seed input before accepting combat
or berry outcomes. Compare ordinary and Wailord test-roster duels at the
same seed; preserve damage, timing, dodge, interruption, recovery and crop
assertions. Do not weaken them solely to obtain green CI.

The earlier wildlife route at seed 1571784640 missed the third slot on both
recovered 88 and expanded 150 builds (identical masks 3/3/3/7/1/3). The
new deterministic wildlife test RTC 1744718405000, seed 2928217779 on the
150 ROM, passes unchanged masks 7/7/7/7/5/7 in two runs; another clock
1744718479000 also passed. The old route remains reproducible with
`--tour wildlife --wildlife-rtc 1744718435000`. Six other native tours passed:
population, aquatic, opening, dive, swim/cold Continue, large sheet pressure.
The ten-stranger host test produced ten greetings and four listeners; 64-slot
call/spatial tests passed. These do not raise native actor capacity.

Every significant change needs host sanitizer tests, actual ARM linker
totals and relevant mGBA tests. Capture exact ROM/ELF/commit identifiers
and preserve test evidence. A source audit, host simulation, native render,
and real hardware performance are distinct claims.

Remaining design phases after the above: geography/tile refinement (preserve
legacy seeds); durable player/creature relationships; species-assisted
transport; compact deterministic persistence within SRAM; civilization
and progression only after core ecology is stable.

## Terrestrial diet and renewable food milestone

The 126 active land species have a separate compressed runtime food
profile. All retain berries as a fallback; leaf/seed and ambient
invertebrates are additional options. The implementation adds a six-record
80-byte depletion pool separate from the orchard and water pool.
Vegetation eligibility reads exact current READY stream entries and
native attributes, not regenerated terrain or visual decoration.
Native searches are bounded to 13 cells per scheduled turn; detached
searches are bounded to five. Host tests verify all profile membership,
terrain classification, exact regrowth and actual visible/detached
adapter transactions, including species refusal, wrong layer and
existing berry-claim priority.

The isolated graphics-guard header and host regression model now
exercise compressed resource planning, heap-fit checks, exact sheet
and palette state, and ownership-aware cache release. This is
preparatory only: the native loader and admission cap are unchanged.


Measured native ARM link: 257,832 / 262,144 B EWRAM (4,312 B free),
28,648 / 32,768 B IWRAM, 26,959,872 / 33,554,432 B unpadded ROM.
ROM SHA-256 `ff8b254a4484e3c9638d2f68c94acf21678e83177ff987d30b362f8a8daa05a1`.
Linked production roster still contains 150 species. Eleven host
groups, the separate land ecology test, seven additional named host regression groups,
and the ten-actor meeting replay passed.

Native land-food tour (seed 2928217779) observed a naturally admitted
Psyduck, generation 2, on verified vegetation, consuming ambient
invertebrates: encoded hunger 1193 to 1, depletion 900 ticks. The
separate key-driven berry tour (seed 1704718496, GEO bloom clearing
choice 36) observed Pidgey and Buneary eat real berry sites with their
same native life, hunger 1069/1170 to 1 and depletion 600 ticks. This
requalifies native berry consumption, not the old specific
warning/contested timing, tended crop cycle or all three crop sprites;
the previous failing strict tour is preserved. Water feeding and
regrowth, independent underwater identity, 50-track population, and native wildlife perception/movement
regressions passed. Details and actual screenshots are captured by
the native test harness under the ignored build area.


## Historical native predator/prey movement pilot (superseded design)

The original ROM and tests below remain evidence of the movement adapter.
Their pair and appetite logic do not establish the current non-consumption
species relationship implementation.

Five explicit direction pairs, evaluated from current visible native
lifetimes only. One transient 12-byte receipt per slot, with existing
two-byte intent source bits and revalidation at native movement
consumption. Three visible actors and 50 resident records remain
unchanged. No additional save fields, damage, consumption or combat.

Measured ARM link: 257,868 / 262,144 B EWRAM (4,276 B free), 28,648 /
32,768 B IWRAM, 26,963,784 / 33,554,432 B ROM. Source ROM SHA-256
`a02476f1e942bbfb0a4cbcfbe7643298585ce6a90d9c30a4f4b12531ab7d19b66`.
Host integration tests verify land and fish stalking/escape, one-step
spacing, valid native generations, sight, ecology and existing priority
gates. A natural native route at seed 1704718496 via bloom clearing and
ordinary keypad travel observed three Pidgey escape movements from
Poochyena (2→3, 2→3, 3→4 Manhattan tiles). All had both exact live
generation receipts and a pre-action snapshot. The hunter was also
observed satisfying hunger through alternative food. No native stalk
movement was observed; strict combined qualification remains open.
The standalone escape native criterion is deliberately distinct.

An incremental build defect was discovered: scaninc did not track
the new diet and pair .def includes, so editing those could leave
the prior compiled table in ROM. Explicit Makefile dependencies now
force recompilation (including aquatic table readers). The corrected
ROM changed SHA, and the native escape trace was observed after the
actual new table was linked. Preserve this dependency for future
species expansion.


### Local group movement and historical stalking qualification

Linked ROM: 257,904 / 262,144 B EWRAM (4,240 B free), 28,648 /
32,768 B IWRAM, 26,967,520 / 33,554,432 B ROM; +36 B EWRAM and
+3,736 B ROM from the predator pilot. Native roster 150 species
(126 land, 24 aquatic), three actors and 50 resident records unchanged.
ROM SHA-256
`5b5925c92a60088991a7def75a8adfba3aacdcb9c8ab3dc05bdf809de3160ad6`.

Seven reviewed same-species cohorts use two local peer observations in
the native 3-slot roster, bounded directional sight and legal one-step
native movement. See WILDLIFE_PLAN for the authored style and exact
eligibility. One-shot group receipts consume 12 B per native slot and
reuse the existing intent source bits. No save changes or additional
graphics allocation.

Host verification: 13 sanitizer-backed contract groups (including
97,200 group spacing cases and three representative native-adapter
styles, existing ecology, predation, encounters, scheduler and bonds).
The actual candidate linked ROM passed natural Houndour cohesion on
seed 2928217779 (distances 4→3→2), strict natural predation on seed
1704718496 (three stalking steps and eight escapes), escape-only
(three), land-food, water-food, independent underwater and 50-track
population checks. Three exploratory group routes did not meet the
movement criterion; targeted source-derived natural birth forecasts
made the Houndour pair observable. The group native test requires actual
accepted displacement from matching live generations; host results
do not certify native herd/school or alignment. Physical hardware timing
remains unmeasured. No increase in live actor capacity.

## Lore-based species relationship replacement (2026-12-23)

The owner forbids Pokémon consumption. The original movement adapter was
retained, but its diet-role table and hunger gate were replaced by seven
explicit directed lore-inspired relationships. Both old creature-food
IDs always refuse; actual environmental food masks, existing nonlethal
duels, the 3-slot actor cap and 50-record resident cap remain unchanged.
See [live wildlife rules](WILDLIFE_PLAN.md#implemented-species-relationship-pilot).

ARM build: 257,904 / 262,144 B EWRAM (4,240 B free), 28,648 / 32,768 B
IWRAM, 26,967,208 / 33,554,432 B linked ROM (312 B less than the previous
group build). No save structure or generation change. Exact linked
ROM SHA-256 `bb3be38909955e29172ec799f905099b08273402ed8cb052ed9148e5e287d2c1`;
roster verifier confirmed all 150 species and ordered spans.

Fifteen host sanitizer groups passed (group, diet, water_food, land_food,
behavior, encounters, bonds, orchard, water_ecology, land_ecology,
predation [legacy name], group_native, roam, intent, schedule). Native
key-driven tours passed: rivalry, escape-only, group (two Houndour
cohesion steps), land-food, water-food (renewal, 887 frames), underwater
(independent layer and safe ascent), population (50 tracks).
The experimental coastal qualification failed its movement criterion
on two attempts, including three naturally forecast destinations on
the second; Crawdaunt was actually admitted but no approved pair movement
was observed. This remains a qualification gap, not a failing ROM build
or evidence of completed territory ownership. The native host fixture
passed both Crawdaunt→Krabby and Crawdaunt→Dwebble cases.
Next: source-backed cross-species social ties (Mantine–Remoraid,
Pyroar–Litleo, Politoed–Poliwhirl), natural coastal/water rivalry evidence,
and herd/school qualification; do not broaden hostility by diet.

## Directed species cooperation (2026-12-23)

Two optional mixed-species guide roles complement ordinary same-species
movement. The ROM-only pair table and two flag bits reuse the existing
peer view, individual relation and receipt layouts. Both directions of
calm familiarity must reach ten before mixed guidance; no new allocation,
save fields, world-generation change or automatic friendship. Existing
same-species rank conditions and native ownership remain intact.

ARM build: 257,904 / 262,144 B EWRAM (4,240 B free), 28,648 / 32,768 B
IWRAM, 26,967,848 / 33,554,432 B linked ROM (+640 B over rivalry).
ROM SHA-256 `ddf623f919576bb890f80d13640fa2369e609ad172af39919ff2d5d282e3248e`;
linked roster 150 (126 land, 24 aquatic), ordered spans verified.

Fifteen sanitizer host groups passed: group, group_native, diet, calls,
relations, behavior, encounters, bonds, orchard, water_ecology, land_ecology,
predation (rivalry legacy name), roam, intent, schedule. The pure policy
checks all 2,477,476 species combinations; actual Think/Action tests
cover the land and surface/underwater guide pairs, real mutual calm
acquisition, stale identity refusal, non-reversal and safety constraints.
Native production-ROM natural Litleo/Pyroar: three separation and two
cohesion actions at 10/10 familiarity. Regressions passed same-species
group, rivalry, land-food, water-food, underwater and population.
The separate controlled habitat fixture verified two underwater
Remoraid/Mantine cohesion movements, also after 10/10 calm, with actual
native rendering and original behavior; natural marine births remain
unqualified. Two earlier fixture routes failed to encounter eligible
pairs and were not counted as passes. Physical hardware frame timing is
still not measured.

Next: protect familiar allies and extend semantic communication using
lore-backed relationships (e.g. Politoed gathering Poliwhirl), while
keeping independent perception/decision/action and earned individual
familiarity. Qualify natural marine groups and other group styles before
claiming general ecosystems.

## Protective instincts and rival warnings (2026-12-24)

An already eligible Pyroar helper can prefer guarding a mutually familiar
Litleo over attacking when it sees an opponent wind up a hit directed at
Litleo. This is a specific decision-time bias, not a new combat feature,
kinship or mandatory alliance. Generic helper selection remains unchanged.
Native actor ownership, directional sight, existing injury/cooldown and
collision checks still govern support. No extra save or world-generation data.

The sixth semantic call, RIVAL, uses the existing 24-byte native voice table.
Only a revalidated rivalry escape or cornered facing action can emit it.
Current mutual calm, absence of wary memory, exact ownership, local range,
habitat and layer govern delivery; aquatic callers additionally need a
continuous water ray. It can turn a listener toward the caller but does not
transmit enemy coordinates, trigger an attack, or generate a second warning.
The 36-tick message cannot refresh itself or displace urgent combat calls.

Host qualification: 17 selected sanitizer suites passed (calls, protection,
signal_native, behavior, group, group_native, diet, relations, encounters,
bonds, orchard, water_ecology, land_ecology, predation, roam, intent,
schedule). The controlled combat host setup earns familiarity
through the actual observation functions before testing the guard: a
4-point Rock Throw becomes 2 damage to Litleo, both other actors remain at
12 HP, and guard enters its normal 96-tick recovery. Stranger, asymmetric,
wary, wrong-facing, target-support, invalid-layer and stale-owner cases
refuse the specialized preference. The warning fixture tests both land and
underwater actual Think/Action paths, valid cornered face, direct danger
priority, no rebroadcast, and range, expiry, health and generation refusals.
These are host fixtures, not emulator receipts. The separate ten-stranger
experiment originally failed to link after the group integration due to a
missing group module; the restored source dependency now passes its ten
greetings, four distinct listeners and matched silent control.

Final candidate ARM link: 257,904/262,144 B EWRAM (4,240 B free),
28,648/32,768 B IWRAM, 26,969,344/33,554,432 B linked ROM (+1,496 B).
ROM SHA-256 `b6defb6d1411ea4b0f629d648eb4e6c3f30e2790870158166d97c99a8da7e8c9`;
150-species roster and ordered spans verified. No static RAM growth.
Seven production native regressions passed: same-species group, mixed
cooperation, rivalry, land-food, water-food, underwater and population.
The historical `duel` route failed its progression assertion. Rebuilding
exact previous f6511d1 produced the documented prior ROM hash
`ddf623f919576bb890f80d13640fa2369e609ad172af39919ff2d5d282e3248e`
and the same failed assertion on seed 1902609726. This is a pre-existing
route/qualification issue, not counted as a pass or as a newly introduced
combat regression.

New native qualification searches are deliberately strict. On the production
ROM `--tour rival-warning` saw 19 approaches, 26 escapes and one addressed
RIVAL broadcast from Pidgey (species 16, life generation 34, remaining 35,
audience mask 2). The initial observer did not establish recipient attention,
so the tour returned 3 rather than claim end-to-end success. The natural
`--tour pride-guard` produced mixed cooperation at reciprocal 10/10 calm but
no duel/support/guard. The habitat-only `pride-guard-fixture` targeted three
birth cells near Gold Blooms on seed 2928217779, obtained mutual familiarity
and real movement but zero duels; `rival-warning-fixture`, seed 1704718496,
obtained no warning. Both return nonzero; none is a passing native end-to-end
qualification. The copies change only test habitat tables, not actor state,
relationship state, player saves, production habitat tables or terrain.
A bounded replay independently reproduced the pending warning: caller
Pidgey slot 0/life 34, receiver Pidgey slot 1/life 18, distance 2, both
calm values 10, neither wary, surface layer. This proves a real accepted
rival action reached the familiar peer's native voice audience, not yet
an observed response. Prioritize an end-to-end native guard and warning
response witness (and repair the existing brittle duel route) before
expanding the cooperation policy to additional species.

## Controlled native qualification of protection and warnings

The preceding rare-event search could establish a native warning emission
but not the receiver's action or a Pyroar guard. For deterministic diagnosis,
keep the historical unrestricted real-key tours separate and add explicit
controlled qualification entry points. The production ROM's behavior code
and ordinary encounter generation remain untouched. These fixtures choose
scenario inputs, never set a successful response, guard, relationship or
wound as an expected-result shortcut. They run in disposable emulator
copies and cannot consume an existing player save.

The observer now uses the shared `DUEL_GUARD` enum instead of the incorrect
numeric 7 (`DUEL_BLOCK`). The old searches had zero duel frames regardless;
this observer fix improves future qualification without changing gameplay.
An optional compile-only check in `tests/atlas/emulator_abi.c` validates the
actual APCS GNU ARM offsets for the linked actor, object, sprite, brain,
relation, call and combat structures. Use the compiler, not host `sizeof`,
for native memory offsets. The Python wrapper checks this contract when
`arm-none-eabi-gcc` is available; the original emulator lock still refuses
concurrent mapped-file mutations before any copied save/ROM change.

Six focused host contracts passed on the original production source:
calls, protection, signal_native, behavior, encounters, group_native.

Rebuilt ROM is byte-identical to a4015338's SHA-256
`b6defb6d1411ea4b0f629d648eb4e6c3f30e2790870158166d97c99a8da7e8c9`.
EWRAM 257,904 B, IWRAM 28,648 B, linked ROM 26,969,344 B, roster 150.
Five normal production gameplay regressions passed: group, cooperation,
rivalry, underwater, and population.

`--tour rival-warning-response` uses the exact production ROM and prior
natural route (seed 1704718496), demanding the original accepted Pidgey
escape and addressed warning, reciprocal calm 10/10, non-wary live
generation 34 speaker and 18 listener. The existing unmodified-facing
branch did not demonstrate the response; from the same disposable mGBA
checkpoint a single idle-facing input (south→north, 1→2) was prepared.
No caller/listener position, intent, relationship, HP, message or threat
state was changed. At remaining 32 ticks the actual ARM HearSignal path
acknowledged the audience and issued nonwalking INTENT_ALERT east (4)
without altering stored threat coordinates. The native callback actually
turned the stationary listener north→east with matching paused directional
sprite animation. This qualifies the native response under controlled
visibility, not a natural unassisted response rate. Real response art stays
in the ignored emulator build directory.

`--tour pride-controlled` uses the prior habitat-only copy near Gold Blooms
(seed 2928217779), with real Litleo, Pyroar and Geodude bindings. Litleo and
Pyroar earned reciprocal 10/10 through ordinary field observations before
any debugger setup; naturally bold temperament 2 was retained, and the
final fixture requires both naturally earned familiarity and original bold
temperament; no teaching or temperament override fallback is retained.
The first placement attempt failed native withdrawal legality: the actor's
five-tile movement range is measured from its original coordinates, not
from its relocated position. The second attempt chose combat and safe
withdrawal cells within each actual actor's unchanged range. It uses native
placement/elevation/turn functions, a real loaded flower anchor and a
controlled 12-tick ordinary Rock Throw stimulus, with Litleo recovering.
Any stale pre-scene helper movement request is cancelled before starting.
It does not preassign support, guard, emote or wound values. Ordinary native
frames selected the guard at healthy HP12, generation-checked heart sprite
(metadata verified; art clipped above the screenshot), and actual cooldown.
The attack then applied Litleo 12→10; both other actors remained at HP12.
Restoring the same disposable checkpoint and placing Pyroar outside support
range but within its own legal movement range gave Litleo 12→8, without
guard. No HP, relationships, actor generations or effect results injected.
Both branches and exact damage reduction passed using actual GBA execution.
This qualifies the conditional protective effect, not natural duel frequency.

`--tour duel-controlled` substitutes only the disposable land habitat pools
with Geodude. On seed 2928217779 the real Gold Blooms flower position is
(15445488,2766424), both genuine actors are generation 10 in slots 0 and 1.
Initial terrain-only placement was outside a native actor's movement range;
range-aware selection fixed it without altering origins or width. The test
sets up the real patch descriptor, positions each actor using the existing
native object functions inside its own original bounds, invokes the native
combat-begin function once, then observes ordinary field frames with no
further debugger writes. No phase, HP, temperament, familiarity or combat
results were assigned. Warning timers 60/84, four actual Rock Throw windups
48/40/40/48, two misses, two quick counters, one stagger, generation-bound
bars for both actors, aiming ring and flight were seen. Native damage
changed Geodude slot 1 HP12→8. Its actual steady temperament then yielded
against a 12-HP rival: 60-tick withdrawal, 180-tick patch avoidance, duel
ended frame 253, same life moved (15,12)→(15,13), recovery HP8→9. No helper
was involved. This is a passing voluntary surrender/control scenario;
injury-triggered retreat at HP≤6 and the full original fixed dodge/counter
sequence remain distinct, not newly qualified here. The old strict `duel`
route is retained unchanged, with its established pre-existing failure.

## Politoed rally and voluntary Poliwhirl guidance

The third explicit mixed-species role is inspired by the official
[Politoed Pokédex](https://www.pokemon.com/it/pokedex/politoed) gathering-call
behavior and [Poliwhirl's amphibious habitat](https://www.pokemon.com/us/pokedex/poliwhirl).
It uses the existing two-tile spacing group policy (PACK geometry only),
with Poliwhirl as potential follower and Politoed as guide. Species role
is not individual trust, parentage, dependence or obedience. The 150
roster has Poliwag in an aquatic pool while Poliwhirl and Politoed occupy
land wetland pools; no new Poliwag, underwater, or cross-medium role.
An eligible follower must still earn 10/10 reciprocal calm with the living
individual. The leader never pursues that follower through group guidance.

RALLY is the seventh message in the existing bounded voice transport,
36 active ticks and minimum cadence eight eligible scheduled caller
turns. It is emitted only from the low-priority group decision lane by
an actual Politoed personally seeing a mutually familiar, eligible
Poliwhirl at Manhattan distance 3–5. Both endpoints must be live,
healthy, habitable, safe, stationary, non-wary and on the same surface
layer. Nearby player, retreat, active contest, food or danger can prevent
it. RALLY cannot replace or refresh any active message; all previous
kinds can replace it. Receive checks current eligibility before clearing
the audience bit. A temporary invalid state can leave the bit pending
until expiration. An already-facing listener acknowledges without
spending an extra movement decision; otherwise only nonwalking attention
is offered. No opponent coordinates, trust grant, walking command or
rebroadcast. Real group movement independently revalidates the visible
current guide, legal native step, spacing, mutual recognition and ownership.
No new persisted state or runtime struct fields.

Final host tests: 18 sanitizer suites passed, including calls, rally_native,
group, group_native, signal_native, protection, behavior, encounters, diet,
relations, bonds, orchard, water_ecology, land_ecology, predation, roam,
intent and schedule. All 2,477,476 ordered species-ID pairs now have exactly
six directed role/style species records, alongside 97,200 spacing cases.
The native-adapter tests prove earned calm, directed movement, heading
revocation, blocked/invalid intent gates and real acknowledgment with no
new trust, threat coordinates or forced walking. Existing voice transport
also passed its 10- and 50-slot host configurations (80 B and 800 B).
Script, graphics provenance, and emulator lock checks pass. These host
fixtures are not claims of hardware or natural encounter frequency.

Final ARM link: EWRAM 257,904/262,144 B (4,240 free), IWRAM
28,648/32,768 B, linked ROM 26,970,312/33,554,432 B (+968 B).
SHA-256 `920a2963b115461bbd2c49a1fb3df0972984c0b66055f2eb328bfe81dace00eb`;
150 roster (126 land, 24 aquatic) and ordered spans verified. No static
RAM growth. Eight native regressions passed: group, cooperation,
rivalry, land-food, water-food, underwater, population, and the controlled
rival-warning response from the previous batch.

The exact production `--tour rally` on seed 1704718496 takes the real
GEO wetland route and seam-crossing local keys to the source-derived
pair forecast. Naturally admitted Politoed slot0/gen11 and Poliwhirl
slot2/gen5 began 0/0 and reached 6/10 calm over ordinary observation;
no call, response or group movement was qualified on this route.
The strict tour returned 3; this is real natural co-admission and partial
recognition evidence, not a full natural rally pass.

The separate `--tour rally-fixture` on seed 2928217779 substitutes only
three wetland habitat entries (92=Politoed, 94 and 95=Poliwhirl) in the
disposable ROM copy; other land and water entries disabled. The ordinary
native admission mechanism and terrain remain intact. One genuine pair
(slot0/gen3 and slot1/gen3) begins 0/0. Sixteen observation-only native
position/facing preparations within exact original movement bounds allow
ordinary scheduled observations to reach reciprocal 10/10, without any
relationship, decision-clock, HP, message, intent or result injection.
One four-tile preparation when the caller is due leads to actual RALLY
lifetime36, then instruction trace proves the real HearSignal path consumes
the exact audience and generates nonwalking INTENT_ALERT with unchanged
coordinates or hidden threat memory. Poliwhirl's native stationary rendered
facing changes 2→1. One separate legal four-tile following opportunity
produces an actual independent accepted group cohesion receipt and real
displacement 4→3 (direction 4), preserving same-life identities and spacing.
Controlled tour status0: one emission, one attention, one voluntary cohesion,
18 total prepared inputs. No movement result or call was injected. The
natural full interaction frequency remains to be observed in play.
