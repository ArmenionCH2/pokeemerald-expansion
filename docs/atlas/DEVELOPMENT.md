# Development

[Independent implementation queue](INSTANT_QUEUE.md) covers isolated rules, file ownership and review gates.
[Architecture and hardware audit](ARCHITECTURE_AUDIT.md) covers the runtime budgets, independent underwater population candidate, presentation gates and regression evidence.

[Field behavior context checks](FIELD_CONTEXT_QA.md): confirmed sensory, injury,
social and recovery fixes; repeatable native and host cases; known nonqualifying routes.

## Current ecology direction (owner decision, 2026-12-23)

Pokémon are never food for other Pokémon. Hunger drives environmental
foraging and resource competition (berries, vegetation, algae, plankton
and ambient non-Pokémon invertebrates), not attacks on other Pokémon.
Hostility follows Pokémon-authentic species rivalries, natural enemies,
territoriality, temperament, individual relationships and self-defense.
Prefer official Pokédex characterization, with design adaptations clearly
labeled; conflicts lead to warnings, avoidance, nonlethal combat,
retreat, fainting and recovery, never Pokémon consumption. This explicit
decision clarifies the immutable historical FULL_PLAN.md; do not rewrite
its recovery-provenance bytes. See [the live relationship policy](WILDLIFE_PLAN.md#species-hostility-and-ecological-relationships).

Species compatibility and individual familiarity are separate. An innate
association can make cooperation possible, not create instant friendship,
kinship, obedience, dependence, or shared food needs. Earned mutual calm
and current safety govern optional role-based following; do not fabricate
relationships to populate a scene. See [mixed-species cooperation](WILDLIFE_PLAN.md#directed-mixed-species-cooperation).



## Next wildlife playtest

[Local danger and how to reproduce it](LOCAL_DANGER.md) records the real
Psyduck wetland incident, the quiet control, and how to distinguish a direct
witness from a listener. Next: observe another habitat and check whether the
player can read a watch, a retreat, and a return to foraging without debug text.
Do not increase aggression merely to generate more alerts.

[Learned overworld attacks and their six native tests](WILDLIFE_PLAN.md#learned-moves-in-field-encounters)
are implemented for 62 of the active 500 residents. Next, follow eligible
residents in unmodified habitats and record what actually triggers a fight
or lets it end peacefully. Do not tune aggression from staged encounter counts.

## Ecological ranges

The active selector now combines stable evolutionary family geography,
existing biome/rarity pools, sparse species-specific habitat checks and
reviewed secondary pool membership. See [ecological range calibration](ECOLOGICAL_RANGES.md)
for implementation, coverage and limitations. Read [family audit](ECOLOGICAL_FAMILIES.md)
before changing primary/secondary memberships or family keys. The active [weighted land overlay](HABITAT_REFINEMENT.md)
contains the next reviewed calibration batch; update its input CSVs and regenerate
with `python3 dev_scripts/atlas_land_calibration.py`, then validate with the exact
weighted survey oracle. Historical roster
fingerprints are isolated with the compile-only legacy habitat policy.

The [500-species rollout](ROSTER_500.md) adds reviewed terrestrial and aquatic
profiles. Preserve the exact historical 400-pool contract; use the combined
roster presentation runner for new species and the actual-terrain survey for
production birth geography. The [specialized habitat guide](SPECIALIZED_HABITATS.md)
documents the five-species volcanic overlay and its deterministic fallback.
Use the actual-world selector for geographic proofs, not the worldless basin API.

## Transportation: native mounted climbing

The Gen54 transport increment adds real reciprocal native ramp movement
to voluntary ground riding, without changing geographic or save versions.
See [implementation and native acceptance](TRANSPORTATION.md#mounted-native-ramps-gen54-transport-increment)
and the [next surface-water integration audit](TRANSPORT_TRANSITIONS.md#surface-water-integration-audit-gen54).
The exact current native Stantler ramp, solid-cliff refusal, same-identity
release and cold Continue passed; physical GBA hardware remains untested.
No extra runtime RAM.

## Transportation: surface-water riding

The next Gen54 transport increment shares existing mounted ownership,
consent and movement with safe surface-water traversal. The [surface-water
implementation and native acceptance](TRANSPORTATION.md#surface-water-carrying-gen54-transport-increment)
qualifies natural Floatzel boarding, depth-aware movement, native trainer
art, bank refusal, same-identity release and ordinary diving afterward.
No new runtime RAM or saved fields, and hardware remains untested.

## Transportation: underwater riding

The Gen54 submerged increment uses explicit authored dive depth envelopes,
separate exact layer trust, clear-lane quiet greetings, native collision
and existing breath time. See [submerged carrying and actual native
acceptance](TRANSPORTATION.md#submerged-carrying-gen54-transport-increment).
Natural Floatzel boarding, shallow refusal, same-layer release, manual
emergency ascent and automatic breath-expiry ascent passed. No new
persistent state or runtime RAM; physical hardware remains untested.

## Transportation: local sky riding

The Gen54 outdoor sky increment integrates reviewed passenger flight with
native projected movement, safe dry landing, quiet carrier greetings and
ordinary script/menu/terrain-contact guards. See [native flight and
acceptance](TRANSPORTATION.md#local-sky-carrying-gen54-transport-increment).
Natural Corviknight solid-tree and Yanmega river overflights, unsafe
landing refusals, exact identity release and save/Continue passed.
No additional linked runtime RAM or saved fields. Braviary and outdoor
airspace policy are host/source qualified; physical hardware untested.

## Transportation: individual remembered spatial travel

The Gen54 local spatial adapter adds bounded exact individual visited-place
memory with gradual decay and genuine repeat reinforcement, plus the
trusted Xatu in-field selector. See [remembered spatial carrying and
acceptance](TRANSPORTATION.md#local-remembered-spatial-carrying-gen54-transport-increment).
Natural Xatu memory from native walking, player-only exclusion, consent,
real safe arrival preserving the exact Xatu, cancellation, and cold
Continue passed on the hardened ARM ROM. No saved fields or global map
reveal. Long-distance travel, permanent companion memory, autonomous self
teleport and portals are separate future work.

## Transportation: fading personal memory map

The Gen54 spatial selector now shows each trusted Xatu's own observed
terrain footprint with fade stages and safe pins, reusing player atlas
terrain colors but never the permanent player discovery journal. See
[personal map implementation and native evidence](TRANSPORTATION.md#fading-individual-memory-map-gen54-transport-increment).
Exact native raster/framebuffer, three zooms, player-only black area,
cancel/arrival and genuine memory reinforcement passed. No save schema
changes. EWRAM headroom is now 1600 bytes; long-distance persistent
memory expansion must respect this measured limit.

## Checking premade tile groups

Before assigning an Atlas terrain role, inspect a premade map at gameplay
scale and check its layout data. Compare the metatile layers, palette, behavior
and neighboring IDs. The same secondary ID can mean different things in two
tilesets. Use the repository layouts for IDs and public route maps for visual
context, for example [Route 119](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_119)
and [Route 104](https://bulbapedia.bulbagarden.net/wiki/Hoenn_Route_104).
Select the Emerald map in the layout gallery.

```sh
python3 dev_scripts/atlas_tile_neighbors.py 0x015 0x1EC 0x00D
python3 dev_scripts/atlas_tile_neighbors.py --tileset Fortree 0x208
python3 dev_scripts/atlas_tile_neighbors.py --group-width 2 0x1ce 0x1cf 0x1d4 0x1d5 0x1e4 0x1e5
python3 dev_scripts/atlas_tile_neighbors.py --group-width 2 0x1ce 0x1cf 0x1d6 0x1d7 0x1e6 0x1e7
python3 dev_scripts/atlas_tile_neighbors.py --group-width 1 0xe 0x16
```

The survey counts cardinal neighbors by tileset and reports map boundaries
separately. With `--group-width`, it searches for a complete rectangle in
row order within one tileset and reports the first matching coordinates per
layout. Compare these with [Rustboro City](https://bulbapedia.bulbagarden.net/wiki/Rustboro_City)
in Emerald. Check diagonal relationships and the complete footprint in the
layout before inferring a placement rule. Verify the result in the compiled
game as well as through point, row and scrolling tests.

## Atlas tile rules

Use `include/atlas_tile_rules.h` with final Atlas entries (10-bit metatile
ID plus collision and elevation). Never feed it a different tileset's IDs.
Run the focused contract and export the live catalogue from the repo root.

```sh
python3 dev_scripts/test_atlas.py --case tile_rules
build/atlas-tests/tile_rules --csv > build/atlas-rules.csv
```

- `AtlasRules_Placement` distinguishes complete single stamps from pieces
  and contextual tiles. Single means no companion art is needed. Habitat,
  terrain and clearance still apply. Cave interiors have their own generator.
  Unassigned means excluded from Atlas placement even if graphics exist.
- `AtlasRules_Inspect` reads both graphics planes and native attributes.
  Behavior numbers index `include/constants/metatile_behaviors.h`. Layers
  0, 1 and 2 use middle/top, bottom/middle and bottom/top respectively.
  Upper quadrants are a bitmask in NW, NE, SW, SE order for nonzero graphic
  references on the top plane. Transparency still depends on pixel data.
  Standing cover reports the Atlas reed subsprite adjustment after entry,
  not every possible sprite overlap. Graphics animation means a reference
  into a scheduled VRAM strip, separate from field effects and palette changes.
  Update these ranges alongside `TilesetAnim_AtlasGeneral` and General callbacks.
- `AtlasRules_Border` selects dry edges through generation 30. All six dry
  pairs have artwork. Sand owns green contacts, snow owns green and sand,
  rock owns green, sand and snow. Water owns its banks. Cardinal contacts
  take priority over isolated diagonals. One overlay cannot express every
  three-material junction. A deterministic choice can still need art review.
- From generation 31, `AtlasGround_Border` selects the eligible material
  touching the most sides. Ties favor green, then sand, then snow. A
  diagonal can cut a notch only between two dry sides matching the center.
  `AtlasShore_Material` counts dry sides first. A dry diagonal between two
  wet sides can break a tie or supply a corner when no dry side is present.
- `AtlasRules_CheckWindow` checks the center of a row-major 5×5 final outdoor
  window. Supply a real two-cell halo across chunk edges. Scan every center
  to check the entire region. It detects misplaced domains, flags, mixed or
  incomplete crowns, broken reed runs, shoreline shapes and exposed ice or
  cascade pieces. `AtlasRules_CheckWorld` additionally compares against direct
  terrain at the center's world coordinates with the same seed and generation.
  Use it for stream audits only. It resamples and cannot catch a design error
  shared by the direct and streaming renderers. Neither scan runs per frame.

Reproduction examples from the layout survey above include 320 Fortree
0x208 roots, all with General 0x015 north, and 124 General 0x00E/016 pairs.
The Atlas compiler fits each shrub pair into one stamp. The two Rustboro
tree variants become distinct 3×3 crowns. Validate their compiled footprints
instead of copying the source dimensions. Recheck premade examples, the
asset compiler, the rule classification and negative fixtures when adding art.

### Comparing surface generation

From generation 31, tall grass uses a finer cover field within each regional
patch. Ordinary tall grass may stand alone. Wetland reeds still need their
root pieces. Groves shift together within each five-row band to keep 3×3
crowns apart across the longitude seam. New river starts require three river
cells in a column six tiles west of the player and five in the next column
west, both centered on the player row. Rejected candidates leave the river intact.

Run these from the repository root with a host C compiler and Pillow installed.
The preview takes a seed and top-left world coordinates. It checks row output
against direct tile samples and writes static PNG panels under
`build/atlas-preview/` in generation order. Use the emulator to check actors,
lighting, animation and field effects.

```sh
python3 dev_scripts/atlas_preview.py 913709608 4163154 2127953 --width 15 --height 10 --generations 30 31
python3 dev_scripts/atlas_preview.py 0 -12 4469003
python3 dev_scripts/test_atlas.py --case visible_banks --case ground_junctions --case grove_spacing --case grove_seam --case stream31 --case landing31 --case tall_cover
python3 dev_scripts/test_atlas_emulator.py --tour forests
python3 dev_scripts/test_atlas_emulator.py --tour material-corners
```

### Walkable slopes

Generation 32 adds a 20-tile noise field to unmodified inland lowlands.
`RollingGround` moves eligible ground up or down by at most four ordinal
units, tapering where knolls begin. The result stays within 128–155. The
river fitter and final cell sampler apply the same rule before carving.
Saved generations through 31 bypass the adjustment.

For every surface generation, `AtlasStream_Slope` reads a sampled 3×3
neighborhood without starting new work. `AtlasSlope_Select` uses four
overlapping 2×2 patches. Each patch spans the centers of four metatiles.
Its four bits mark the higher samples in NW, NE, SW, SE order. Within a
terrace the bands are four height units apart. Across tiers the selector
accepts southern lowland ramps and pass connections. Mixed materials and
water skip the patch. Only plain grass, sand, stone and snow floors draw
the resulting quarters. Cover and cliff graphics take precedence.

The native compiler packs 168 extra 8×8 graphics into the existing secondary
tile allocation (470/512 before conifers). The surface camera uses the middle layer
under the actor. The art preserves map IDs, collision and save fields. The slope preview holds the
terrain fixed and toggles only this art. Use the generations option to
compare the actual geography with shading enabled on both sides.

```sh
python3 dev_scripts/atlas_preview.py 2 17115380 -1064041 --compare-slopes
python3 dev_scripts/atlas_preview.py 0 32978383 2340747 --generations 31 32
python3 dev_scripts/test_atlas.py --case slopes --case low_hills --case foliage
python3 dev_scripts/test_atlas_emulator.py --tour hills
```

### Automatic slope traversal

After the ordinary collision check, on-foot movement consults
`AtlasStream_Grade` for a single cardinal step. Both map entries must match
the ready ring. Plain matching materials qualify at a four-unit band
crossing, a southern lowland ramp or a pass tier change. Cliff collision,
water, cover, stale cells, caves and mixed materials never trigger this
action. The slope step takes priority over dashing. Deliberate creeping,
bikes and surf keep their native movement.

The player stair action stores the signed grade in sprite data[7] for one
step. Ascent uses 27 movement updates per 16-pixel tile and a four-pixel
lift. `AtlasClimb_Advance` spaces the holds so the first and last updates
move and no two holds are consecutive. Descent uses 16 movement updates
and a three-pixel landing dip. Ordinary stairs keep their native cadence. Both
Atlas directions
apply changes to y2 relative to the previous pixel of travel. Finishing
or clearing the held action removes the displacement. Map coordinates,
camera tracking and movement permission stay under engine control.

Run `python3 dev_scripts/test_atlas_emulator.py --tour climb` for a real-key
round trip. The test searches the prepared lowland area for a reachable
height band, terrace ramp or pass across matching floors. It checks the
ascent timer at touchdown, both displacement curves and the return
position. A seed without such a crossing in the prepared area
cannot satisfy this fixture. The host `slopes` case also covers ramps,
blocked and stale entries, grade reversal and the four floor materials.

### Swimming

The Atlas surface permits an on-foot player to cross ordinary water.
The movement exception applies only to the grid collision check on a
matching ready stream tile. Native actor, map, elevation and camera
checks still apply. Water remains blocked for dry spawn and navigation
queries. Continue recognizes valid ordinary water separately from
dry landing repair. No swim flag is serialized.

A full water tile takes 20 movement updates or 12 with B held and the
running flag enabled. Pace is selected at the start of each tile, so
pressing or releasing B mid-stroke takes effect on the next tile. The
normal and fast schedules both travel 16 pixels and advance the stroke
animation at rates of three and five ticks per movement update.
A shoreline step takes 16 updates at either pace. At the midpoint
the pose switches between walking and swimming. After sprite animation,
the field tick queues one 256-byte OBJ frame for VBlank. Its facing
frame supplies the head, with four phases of hand and foam art and
a slower stroke when stationary. Keep the frame layout in sync with
the normal 16×32 avatar and the normal step timer in NpcTakeStep.

```sh
python3 dev_scripts/test_atlas.py --case swim --case landing_repair --case opening
python3 dev_scripts/test_atlas_emulator.py --tour swim
```

The tour checks both swim timers and needs a clear western river approach with room to paddle
nine tiles west of spawn. It records frames in build/atlas-emulator,
returns to shore, then repeats the swim with a save and cold Continue.
A wandering actor may temporarily block this approach.

### Free diving

Swim onto darker open water and press A to dive. Press A again to rise.
Surface interactions such as helping a nearby resident have priority on
entry. Start → GEO TP shows the depth under the player. Rivers, lakes
and seas all use a three-meter minimum. Fords, ice, rapids, falls and
unverified tiles are excluded. The darker beds use existing animated
water tiles and preserve the original collision IDs and upper overlays.

Depth is a gameplay estimate. The ready ring supplies square distances
to the nearest bank or obstruction through five tiles. Beyond that,
rivers reach six meters, lakes add three meters per plan level beneath
the lake surface and ocean basins add half the squared sea-level drop.
Surface shading checks the first two rings. Underwater, the camera reads
up to four rings from the existing tile window to shade shelves and banks.
The camera uses the deterministic world coordinates, prepared geographic
samples and ready stream, not a separate mutable underwater map. Historical
pre-40 underwater decorations are visual only. Since generation 40,
solid raised reef/rock cores use the same physical predicate in movement
and drawing; sediment, low shelves and vegetation remain passable.
Neither the seabed formations nor their art change surface membership
or depth. Coral is restricted to the sea; photosynthetic marine vegetation
is excluded from deep basins. The camera redraws on descent and ascent.
The population candidate
uses separate surface and underwater identities in a shared 50-record
resident pool and three native actor slots. Surface and underwater
residents retain their own identity and history while detached. Crop
icons are surface-only. The dive still uses the same terrain map.
See the architecture audit for native verification status.

Air lasts 600 unlocked field updates. The gauge turns red for the last
100. Shallows, land and empty air automatically surface the player.
No breath state is saved. Cross-layer perception and interaction are
excluded; transient alarms and movement intents are canceled when
switching layers. Detached relationships and hunger remain bounded. The diver and air gauge share the swimmer's OBJ frame.

Run `python3 dev_scripts/test_atlas_emulator.py --tour underwater` for
independent native wildlife admission, movement, return and re-dive.
Run `python3 dev_scripts/test_atlas_emulator.py --tour dive` to verify
bed tile coverage and cleanup, manual ascent, breath expiry, return to shallows, rejected
shallow entry and opening the inspector. The fixed route uses a river.
Run `python3 dev_scripts/test_atlas.py --case swim --case ford --case behavior`
for all three water types, stream validity, crossings and concealment.

### Generation 46 underwater landforms and presentation

The owner asked for original Emerald-looking underwater maps rather than
scattered generic objects. The authored Underwater Route124/126 maps have
coherent aquatic grass and dark open passages between large bright rock
plateaux; Route127/128 show long directional cliff/abyss relief. Source
layouts are visual references, not layouts to copy into the procedural
world. In particular 0x216 and 0x2A9 are clean open violet floor roles,
0x213 is normally solid bright plateau and 0x215/0x217 are blocked side
faces. Deep 0x256 has a dark native palette. Inspect collision, layer
words and actual source neighbors before adopting a graphic. Keep
genuine connected swim corridors, shallow escape routes, distinct
freshwater and marine ecology, and historical generation-specific
rendering. Compare native gameplay in several natural water bodies,
not just a source-derived montage.


Gen46 uses a twenty-cell formation lattice with overlapping, tapered
cross-sections along asymmetric bent submerged ridges. Real solid
cores remain at least two cells inside their parcel; adjacent cores
leave a four-cell-wide swimming corridor. A one-cell passable apron
follows the actual solid outline. Coherent bilinear sediment fields
provide continuous vegetation across parcel boundaries rather than
independent tiny decorations. Warm sunlit reef, cool kelp and
freshwater rock/grass select from their appropriate domains;
deep marine basins use denser rock and no photosynthetic plants.
The movement path checks exactly the same core function as drawing,
without evaluating passable vegetation or sediment hashes. No new
saved data or runtime geometry buffer is needed. Older worlds retain
the original Gen40 physical and art contracts through Gen45.


The native-art strip retains exactly 36 already-resident graphics slots
914–949 and selects the generation-specific table at the existing
map-load transfer. Source 0x216/0x2A9 flat open sediment, 0x256 abyss,
0x278/0x279/0x282 open shelf, and the directional 0x220/0x21B/
0x210/0x211/0x208/0x209/0x218/0x219 cliff roles preserve the authored
lighting direction rather than randomly turning a wall texture.
Bright solid core uses 0x213 and actual wall ownership. Opaque native
0x201/0x281 seaweed uses palette8/6; the existing warm coral remains
an Atlas ecological adaptation, not a stock Emerald map feature.

The first linked native candidate proved four real dive sites but
showed three visual issues: complete repetitive weeds across the
river, near-black avatar, and surface rain persisting underwater.
The final plant variant uses another byte of the same four
sediment hashes for a smoothly joined winding clearance field, no
extra hashes or mutable storage. The exact natural river viewport
now has 64 clear cells and 53 eelgrass cells, instead of 117 vegetation
cells, with an overlapping open corridor at least five cells wide.
All 117 are physically passable. Solid geometry is unchanged.
The diver preserves its actual native 16x32 avatar frame, palette,
breath-gauge rows and existing OBJ allocation; Gen46 copies the
source-facing rows 9–25 to 13–29, uses two kicking poses, and moves
the breathing cues clear of the head. An exhaustive source-render
ASan/UBSan probe compares 104,448 legacy/current frames across both
genders, native facing/clock/phase, and sampled breath values,
including exact historical Gen45 output.

The twelve original source underwater maps all use the native
underwater bubble weather and underwater map type. Gen46 now
requests that native presentation while submerged without changing
the underlying Atlas route type or saved regional weather. The native
weather finish/start callbacks retire surface particles and own
fog/bubble graphics; resource checks preserve eight free sprite
slots, release even short-dive unused tags, and decrement expired
bubbles. Native time/season/weather simulation continues. While
submerged the presentation bypasses the surface sunlight/gamma
tint; actual field and OBJ palettes are reapplied through normal
fade-safe ownership on dive/ascent. Map/cave/Continue resets clear
transient presentation state. The saved regional state remains
surface weather, not underwater weather.

**Host evidence:** Independently frozen historical Gen40–45
15,200 underwater cells, with actual art words, physical collision
and descriptors, match immutable source; 18 surface sites are
unchanged, and the 137,600 historical physical and macro-plan
fingerprints through Gen45 pass. 2,304,000 pure classification cells
and 48,521,280 fast-vs-full solid checks pass, 2,449 connected
solid groups, maximum connected core grows 28→204. Final larger
connected plant components reach 355 eelgrass and 370 kelp cells,
208 coral; no photosynthetic marine vegetation in sampled deep
water. At actual 18 sites there are 825 solids, 5,025 open
diveable cells, 801 shallows and 549 dry/hazard cells; all six
features appear, including 167 tropical coral cells. Twelve
wholly diveable inspected parcels retain connected open corridors.
120 warm camera strides across six seams and 3,075 cold replay
entries pass, no frontier waits. The source asset and 64 directional
wall mask/quadrant tests verify 36 resident slots, original native
palette roles and byte-exact historical/isolated regeneration.
Selected host sanitizer tests passed. Actual deep abyss art is
host-qualified, not necessarily accessible through a short
native coast tour.

**Final actual-native results:** Exact production ROM SHA256
`b9f68abd6feb9c2ac87612f2a6ff40e908c30532d7c261b07d5f1869b0a68129`;
ELF `19bcc7f65f43d360047469b4f301b5f75b94ae3021e2eeabb30a7001b9afc56e`.
Using seed1571784640, five matched comparison scenes reached solely
by normal GEO, directional controller input and A dive, not RAM
terrain/coordinate injection:
- River (22114231,-5532747): 64 bare/53 eelgrass, all117 open.
- Warm marine (31899716,1915169): 10 coral, 26 reef-role cells,
  genuine connected solid core17.
- Warm sea (32714670,1915157): 39 eelgrass, 34 reef-role cells,
  solid core22.
- Cold sea (3339597,9065772): 59 kelp, 23 rocky-role cells,
  actual solid core17, independent Staryu movement.
- Freshwater lake (24908273,-6171138): 25 eelgrass, 37 rocky-role
  cells, solid core27.
Exact linked 36 native VRAM glyphs, 468 visible BG floor words per
scene and overlay/physical ownership passed. Actual controller
movement included 16 submerged strides, blocked solid contact
and dive refusal, traversable vegetation, automatic shallow and
breath expiry ascent, two moving same-life independent residents.
Saved regional rain was preserved: at the rainy warm sea site
weather3 with24 live rain sprites transitioned within142 frames to
weather14, saved3 unchanged, zero rain/snow callbacks and live native
bubble. Ascending restored weather3 and24 rain callbacks within52
frames. Other scenes settled in native underwater weather, with
actual visible bubble OAM observed across the test. An initial
observer required an onscreen bubble within each 220-frame window;
the stock coordinate sequence intentionally spawns some offscreen,
so the corrected observer requires live owned native bubbles and
zero rain/snow per scene, plus actual visible hardware OAM across
the suite. Surface palette and avatar pose restored; native cold
surface Continue20.594s retained exact journal/seed/position and
returned to surface, then actual redive passed.

Actual photos show three sunlit marine sites and two freshwater
sites. Full abyss geometry/art is host-qualified (no false claim
of native deep-ocean gameplay). Actual snowfall removal was
not separately witnessed; the rainy site and sunny/cold sites
were witnessed. Gen46 linked EWRAM 258,584/262,144 B, IWRAM
28,760/32,768 B, ROM 27,088,448/33,554,432 B. No extra linked
RAM relative to Gen45; ROM +5,808 bytes. Real GBA hardware
remains untested. Final exact ROM passed all 276 native smoke
receipts, 29 save completions and 29 cold Continues, plus separate
native dive, aquatic movement, independent underwater wildlife,
map-revamp, cave-landform and elevated waterfall tours. Historical
Gen45 five-site native replay on the same final pair passed with
the verified disposable marker only. ARM observer ABI and linked
500-species roster passed. CI runs both historical and current
five-site diving tours.

### Generation 47 deep-ocean inspection and relief

Original Route127 and Route128 layouts use connected bright solid
rock, traversable middle-palette directional faces, dark lower
shoulders and flat abyss. For example native west/east sequences
210→23A→255→252→256 and 211→23F→257→254→256, and the south
sequence 21E→243→25B→25B→256, demonstrate actual stepped rather
than abrupt dark transitions. These are source metatile references,
not imported authored layouts. The Seafloor Cavern source has a
bright enclosed basin, so not every underwater area should be black.

Generation47 retains the Gen46 physical terrain and all shallower
art. A deep marine open shelf changes its directional art only at
true low-relief support adjacent to solid rock, using existing
36 resident glyph slots and native palette bank10 on inward
quadrants and bank9 directional faces on the outward quadrants.
Dark textured sediment follows support two cells away, then flat
bank9 abyss. The center has already proved a ready-wet radius four,
so supported neighbors use the same authoritative physical core
predicate without redundant depth-ring scans.
No new terrain capacity, save fields or graphical slots.

The appended developer GEO destination 55 is generation47-only.
It selects existing genuine macro-ocean floor deeper than 32 height
units below the sea datum, not a fabricated trench. Up to 24 macro
node probes or four local pure physical probes per step identify a
ridge-flanked 13×9 viewport with eight or more solid cells on each
side and a continuous three-cell-wide central channel. Finally the
actual 13×11 ordinary seawater region is checked one prepared
location per call, retaining the 4,096-step search bound. Arrival
uses the existing ordinary surface swimming/Continue pathway, then
A dives. The inspector retains its existing return mechanism.
There is no special coordinate-specific world-generation rule or
new global tectonic trench generator.

The first actual native arrival found a stock-avatar issue: the
ordinary native ocean metatile initialized the Surf avatar (flags
40), which fails Atlas’s own on-foot swim policy. Gen47 now uses
the existing 16×32 walking avatar for an active non-cave verified
ready/swimmable Atlas landing, leaving native dry, hazardous,
non-Atlas and historical transitions intact. The normal swim
update owns tread/swim and A to dive. Isolated exact-source
sanitizer testing covered 9,600 transition cases, including 152
qualifying changes; other outputs matched immutable source.

Host qualification found 18/18 real destinations (three visits
per seed, six seeds), 190–440 yielding calls, 618–6,618 m. The
seed1571784640 first two destinations are (26716660,212790),
5310 m, and (27134120,212790), 5624 m, with 51 and 58 solid
viewport cells respectively. Gen46 rejects destination55. Existing
32 typed geographic destinations, 140,800 historical physical samples
and macro checksums for generations through47 passed. Hardware
performance and native field acceptance must be distinguished from
host tests.

The independent deep-ocean host contract froze 14,000 Gen46
cells across 35 parcels with surface, bed and physical words;
8,837 nonabyss cells and solid collision/art remain unchanged.
5,163 actual abyss cells included 2,724 open diveable and 1,797
solid cells, plus low shallow exceptions; 534 passable rims.
978 changed open-art cells across twelve sites contributed
1,125 medium, 795 dark directional shoulder, 1,014 supported
sediment quadrants, and retained 7,014 flat abyss quadrants.
Ten fully diveable parcels retain connected free corridors.
80 warm steps across four seams and 2,050 exact cold replays
plus 160 apron checks passed. Twelve genuine returned GEO sites
(two per seed across six worlds) and 44,024 optimized vs original
wall probes passed; native asset provenance and 1,024 art mask
cases passed. No additional VRAM slots. A noisy isolated host
O2 drawing benchmark measured approximately +6.4% aggregate
time over four deep windows; it does not measure native frame
time or physical GBA performance.

The real submerged save/Continue test also exposed a pre-existing
native persistence bug: an actual active local100 Frillish
(0x4250) was stored in the ordinary object snapshot with sprite
marker127. Cold Continue rebuilt its sprite without the transient
Atlas ownership roster or resident track. This is not merely a
frame-observer race. The normal flash SaveBlock1 copy now leaves
exact session-only wildlife inactive without modifying the live
object, sprite, or roster; restore deactivates such historical
active records after graphics-byte decoding and before spawn.
The filter requires a valid Atlas save, exact Atlas world map
identity, reserved synthetic local ID, nonplayer, native NONE
movement and exact species graphic flag. Normal game events and
followers are unchanged. No change to saved schema or valid
permanent data. The independent 66,573-case ASan/UBSan predicate
contract covers all 16-bit graphics IDs and all local/map/movement
byte values, player and non-Atlas identities. The original
actual failing save is kept as an ignored local regression input.

**Final linked native evidence:** ROM SHA256
`24c10c05169202ac10fb99fa4c69b1c5c371cf1180291536dc5baff973c76118`,
ELF `06fda4032fc99f4e9fb818b8cc164e8b70b8c89476bf665eaf90675593e5c1b1`.
Both genuine inspected deep-ocean sites at seed1571784640
landed with native on-foot flag plus actual free-swimming state,
then dived by A. Every one of 117 visible cells in both
views was actual deep marine (no plants), all 36 resident VRAM
glyphs and 468 visible BG3 words/overlay matched linked source
roles. There were four actual submerged strides, two passable
low-shoulder traversals, two real solid collision/descent refusals,
one independently moving same-life aquatic resident encounter
(species592), manual and breath-expiry ascent, dry GEO Return and
Coast escape after cold boot. Native weather/palettes/visible
bubble and readable own avatar passed. GEO Return bookmarks are
session-only and return to the immediately previous visit.

An actual save while submerged with one live wild actor completed
with positive breath; its saved native snapshot retained the
player but no active synthetic wildlife. Cold Continue took
20.527 emulated GBA seconds, restored the same surface coordinate
and exact journal (permanent surface history3, underwater2);
redive and auto-ascent worked. Independently replayed the genuine
previously failing flash save with active local100, verified its
1440 journal bytes unchanged, strict settled native ownership
without the orphan, actual redive and ascent. The earlier input
file remained byte-identical. These tests do not make individual
wildlife persistent across cold boot.

Final linked EWRAM 258,588/262,144 bytes (+4 vs Gen46), IWRAM
28,760/32,768 unchanged, ROM 27,091,088/33,554,432 (+2,640 bytes);
no extra VRAM slots or flash layout changes. The exact linked
500-species roster and ARM observer ABI pass. Real GBA hardware
remains untested. Historical Gen46 marker-only replay on the same
final linked ROM passed all five natural prior sites, sixteen
submerged strides, rock/plant contacts, two moving residents,
weather, exact native art and cold Continue/redive. The exact final
ROM also passed 276 native smoke receipts (29 saves and 29 cold
Continues), plus separate dive, aquatic, underwater wildlife,
map-revamp, elevated-waterfall and cave-landform tours. CI includes
the existing Gen45/46 historical tours and the new Gen47 deep
tour; the actual earlier failing save is a local reproduction
not checked into the repository.

### Generation 48 mountain massifs and native contours

Original Emerald Mt. Pyre has broad native crown rows (070–071–072),
connected front and lower terminals (078–079–07A), and genuine deeper
faces (07C–0A9–091). Mt. Chimney and Jagged Pass have coherent warm rocky
shelves; Route112/114 mix real mountain sides with forest and grass
terraces. These are source reference forms, not imported map layouts.
The old Atlas relief was a local mountain field with high-amplitude short
scree, producing repeated thin contours on nearly uniform gray ground.
Actual source-derived Gen47 mountain windows illustrate the issue.

Generation48 changes only ordinary dry highland profiles. The existing
slow ridge and saddle fields supply the broad bending envelope; the
64-tile ridge carrier supplies connected crests and shoulders instead of
scree-driven height oscillation. The original physical macro and
pre-water field remain unchanged. The new local walking profile anchors
at 179 and progressively rises into the full highland field. Actual
178→179 boundary witnesses have unit height differences. Rock/snow
thresholds remain based on physical local height and climate, and
protected volcano, mesa, karst, canyon, cave, river/waterfall rules are
retained. New-world cave candidate coordinates can legitimately change
with natural surrounding slopes; older worlds preserve their geometry.

Existing narrow pass reservations and continuous winding three-tile
trail channels across ordinary highlands permit real climbing without
a new movement exception. Shared boundary anchors connect across cells
and longitude, no height override. Passage estimates use real tier and
signed semantic grades, not arbitrary open faces. A local crop doesn't
have to contain all four elevation tiers or a complete route to every
summit; longer connected ridges may require finding the next approach.

At terrain sampling time the new ordinary-profile owner reuses the
existing two-bit context tag on genuine raised dry semantics (tiers
1–3, including actual pass cells). Flat biome accent contexts never
overlap these tags. The renderer validates ready current physical
entries; it checks center and cardinal neighbors, and up to three
further contiguous south cells for actual lower termination, selecting
stock directionally lit General crown/side/front/foot art only on a
physically solid cliff. Pass cells cannot become cliffs through art.
The actual open rock/snow high tier2/3 crown uses native 071 only
where at least two same-or-higher plateau neighbors support it. This
includes valid open pass paths without changing their signed grade
overlay. No new tile slots, VRAM, persistent map storage or per-draw
terrain queries. Transparent lower surfaces use the neighboring
material; existing palettes and native composition stay authoritative.

The inspector's Gen48 foothill candidate admits macro heights172–196
and actual e168–194, checks genuine first tier, compact 16×16
probe windows (256 per node), and retains actual cliff, lower ground
and 3×3 walkable landing requirements. This avoids wasting the whole
bounded search on the new gradual activation foot; historical search
order remains exact. ASan/UBSan actual GEO found 30/30 destinations
(Mountain, Ridge, Pass, Cave, Foothills twice across three seeds);
all six foothills e176–188, 114–1,636 yielding steps.

**Host evidence:** Exact immutable Gen47 and older Gen35/42/45
25,600 terrain/physical/art cells, 144,000 historical physical
receipts through Gen47, and unchanged macro planner through Gen48.
Final independent 37 local sampled sites changed 13,120 ordinary
profiles and 4,937 physical native tiles; 7,537 protected profiles
(including 3,097 hydraulic) and 1,873 water cells remained intact.
23,422 eligible actual open pairs had maximum semantic height delta3,
137 graded tier passages and zero sign/zero-grade problems. Nine
actual activation boundaries had 68 open adjacent grade pairs,
max delta1. Two real preserved elevated-waterfall sites retain twelve
blocked falling-water cells and 61 swimmable pool cells.

Five independent 80×80 real mountain windows (32,000 frozen cells)
improve aggregate largest connected highland 14,383→21,433, crest
3,765→10,209 (four of five improved), largest connected walk
15,069→29,177; connected cliff component maximum sum 1,738→317
with fewer small isolated groups. Three additional 160×160 actual
windows (76,800 frozen cells) have largest grade-connected walk
sum26,972→70,042, two all-tier sites. Actual 256×256 windows across
all five sites contain connected tier0–3 paths; some smaller crops
need a longer approach rather than crossing all tiers in-view.
In one 65,536-cell wide window two same-tier3 ordinary open snow
edge deltas5 (233→238 at seed0,32978395,3617289 east and234→239
at 32978395,3617291 east) still produce reciprocal native +1/−1
grades; four other large windows max≤4. This is not a universal
height-delta≤4 guarantee. The 15,197,184 canonical/wrapped three-wide
lane probes and 26,112 shared smooth cardinal joins passed under
ASan/UBSan (64 seeds, including short final longitude parcel).

46,400 actual ownership/context checks, 8,819 true raised-class
tags,193 native wall selections and7,248 actual open crowns.
80 warm movement samples across four seams,2,050 cold replay and
160 apron exact art/tag/grade checks passed, zero waits. Pure
semantic tests cover all65,536 words and2,359,296 contextual
owner/biome/generation decisions, exact native face and floor
word composition. No flat foliage context overlap. Pass-inclusive
polish checked 473→1,184 real owned crowns in six current windows
(708 actual high pass-floor crowns) with unchanged physical data.

**Final linked native evidence:** ROM SHA256
`f31618299c15c1b9e37c97f693d9f071dafd877965b4ff3f60ff3236db74a28b`,
ELF `9e27c3cc60dc64501b03baacd32cdee0e6822bcead347fc2dc4b090d48508c81`.
Fixed seed2928217779 ordinary native Mountain inspection visited
two genuine mountains, actual uphill/downhill across two different
tier transitions, two solid cliff contacts (48 held controller
frames without displacement), sixteen reciprocal controller strides
(six real signed animations) through the natural mountain crossing
and exact return, native save and cold Continue25.265 emulated
GBA seconds. 30 exact stock face cells and291 open crowns; 47
linked source glyph checks and twelve authentic south/front
roles in a genuine fourth-visit lower approach (15862900,1489315).
Actual second lower-front view also reached through normal travel.

Verified historical Gen47 replay against same final build, two
genuine mountain sites, two up/down tier-crossings, two blocked
cliffs, sixteen crossing strides, four signed animations and
cold Continue24.612s. Exact same-coordinate comparison: both
worlds' tenth genuine Mountain GEO visit landed (13775533,2340499),
both walked five west controller strides to (13775528,2340499).
Gen47 semantic height186–209, 27 cliffs with largest connected10;
Gen48 height212–228, all eleven cliff cells connected, eight
exact native south-face roles and106 verified open native crowns.
This is actual emulator play, not coordinate injection or a
static preview. The other numbered comparisons use separately
qualified actual views in the same macro regions.

A new cave geometry on final Gen48 revealed a pre-existing
observer cadence problem: after actual cave entry, inside Save,
cold Continue and exit, the first A press on selected outside
Save was missed by the native Start-menu input scheduling.
The save callback remained zero and save counter did not advance;
actual timeout picture showed unchanged selected menu. Bounded
observer-only retry while the real Start input handler still owns
the selected Save action fixed it (second A accepted); original
strict save confirm/overwrite counters remained. Actual cave
outside Cold Continue25.784s and all400 restored surface entries
passed. No gameplay/save change was necessary.

Linked EWRAM 258,592/262,144 B (+4 relative to Gen47), IWRAM
28,760/32,768 unchanged, ROM27,095,544/33,554,432 (+4,456 B).
Exact final ROM also passed 276 native smoke receipts, 29 saves
and29 cold Continues, plus dive, aquatic movement, independent
underwater wildlife, map-revamp, elevated-waterfall and cave
landform tours (strict corrected menu observer). Historical Gen47
deep-ocean tour passed on the same final native ROM with the
verified disposable New Game marker only, including actual
submerged save/cold Continue and wildlife ownership. Linked
500-species roster and ARM observer ABI passed. CI now includes
Gen47 and current mountain/crossing and exact coordinate tours.
Physical GBA hardware untested.

### Generation 49 mountain biome transitions and terrace vegetation

The visual goal is an Emerald-style mountain that reads as raised terrain,
not a uniform brown field. Stock outdoor route art (including vegetated
terraces) is the visual reference; Shoal Cave is indoor ice, not a model for
outdoor alpine climate. Atlas retains its original deterministic geography
and uses its own climate to place snow.

* Ordinary dry mountain profiles use local slope height relative to the
  macro datum, moisture, temperature and coherent scree variation to select
  green/rock/snow/sheltered desert sand. Existing macro lapse is not counted
  twice. Dry cold mountains stay rocky; sufficiently moist cold raised
  terrain can accumulate snow. Dedicated hydrologic and special landforms
  retain their own rules. No elevation, route, biome, habitat or save-format
  changes.
* Green forest, jungle and taiga terraces reuse native tree and understory
  proposals with climate/density selection. A complete 3x3 native tree must
  fit one grade band, with a safe 5x5 halo; no crown fragments on cliffs,
  grades or cave mouths. Rejected proposals resolve back through the native
  physical cliff/cave stencil rather than flattening a real wall.
  The Gen49 climb classifier admits actual passable raised understory on
  existing signed grades. Older generation rules are unchanged.
* Native 071 rock/snow crown art replaces only compatible pure lower
  material quadrants; mixed edge/upper quadrants remain exact stock art.
  Transparent sides/heels use actual adjacent supported crown composition,
  with existing stream floor-material storage. No new graphics slots,
  palette banks or linked RAM.

A discovered direct/streamed cave-face mismatch at seed42
(36735418,-638414) was fixed by resolving rejected tree proposals in the
raw-face path too. Direct, row, wrapped and streamed READY now agree.
Optional rock-only cave caps may change when an ordinary rock terrace
becomes grass; the actual verified mouths, jambs and approaches persist.
This is not a change to cliff heights or a removed cave entrance.

Evidence: nine paired 48x48 material survey windows (64,800 parity
receipts); independent full paired audit froze 18,800 Gen48 cells against
immutable baseline and another 51,200 historical cells. In the audited
current cells 7,318 changed material, 1,657 protected water cells stayed
exact, nine previously tree-hidden physical cliff faces were corrected,
and two optional caps changed above retained portals. Actual cold ridge
80x80 has 1,331 green, 3,764 rock, 1,305 snow, 536 material contacts,
and exactly the same 565 native cliff cells. Tested 120 warmed steps,
six seams, 3,075 cold replay matches and 240 boundary-role replays.
Official ASan/UBSan coverage includes 12,800 exact climate selections,
90 complete raised-tree parts (ten full native tree anchors), 330
protected older tree parts, connected open perimeter routes and genuine
blocked cliff edges; 181 mixed crown interiors and 36 true transparent
cliff lower-crown roles. Independent pure art contract: 1,024 IDs x two materials, 472 compatible
lower quadrant replacements, 1,032 retained mixed/upper quadrants,
1,338 mixed reciprocal grade pairs, 56 transparent join compositions.
Historical cave45 (including native entry guards) and waterfall44
sanitizer checks passed.

Exact ARM ROM SHA256
`45220d5ae33b7c2affac9711ec5857b0a8f9e12ba5db1397c6befe422b35621f`,
ELF `02cf2e0caae2031cbe200bddfc83506958becd821a42596b868de69daff8dfc2`.
EWRAM 258,592/262,144 B; IWRAM 28,760/32,768 B; both unchanged.
ROM 27,100,352/33,554,432 B (+4,808). Linked roster verified: 428
land and 72 aquatic species.

Actual native mGBA controller routes and verified historical Gen48
replays, not injected coordinates:

* seed2928217779 at (17115124,1063714): warm Mountain view changes
  117 rock to 82 green/35 rock with same 19 physical cliffs; real
  green-rock crossing and reciprocal signed grade, solid cliff blocks.
  Genuine Ridge2 followed by three native WWS strides to
  (15027891,1914905): 117 rock becomes 85 rock/32 snow with four
  identical cliffs, native material crossing, save and cold Continue.
* seed1571784640: first Mountain plus 35 native strides to
  (40074776,638130) gives 117 green instead of 117 rock, same 20
  connected cliffs, complete nine-cell native tree, actual tree and
  separate cliff collision. The same exact controller route ran on
  historical Gen48.
* seed1704718496 at (35482832,212524): existing genuine snowy summit,
  117 snow in both generations, 16 connected physical cliffs and 101
  exact stock crowns in Gen49. Reciprocal climbing and solid cliff
  contact passed. Snow itself is not new; a climate-driven mixed snowline is.

Actual native screenshot comparisons were captured on the exact linked
ROM, with historical replay at the same coordinates. The aquatic, dive,
underwater, map-revamp, elevated-waterfall and cave-landform tours passed.
The cave tour returned all 400 original surface entries exactly.
A native snow-corner Continue revealed an observer error, not save loss:
the actual persisted 1,456-byte SaveBlock3 journal restored exactly at
creation stage3. Subsequent field discovery legitimately gained one
local tile and demoted only the oldest detail record (967 to 948 bytes);
permanent histories and pins remained identical. The regression now
reconstructs the flash slot from all fourteen signed sectors by logical
ID/counter and compares the entire saved journal before field startup,
then checks valid local growth (Manhattan radius), unchanged retained bits,
oldest-first pressure and unchanged pins/permanent history preservation.
The retained-bit check is intentionally strict for these fixed inspection
routes; a future route involving eviction and rediscovery of the same
local record would require replaying individual discovery transactions.
Full final native smoke passed 276 receipts, 29 native save completions
and 29 cold Continues with exact flash checks; the only observed local
growth was the snow-corner receipt. The final tighter Manhattan check
also passed independent exact-flash snow-corner replay after normal
settle and 600 neutral frames. No production save logic was changed.
The selected ten supporting host sanitizer contracts and native asset
and emulator-lock checks also passed. Exact final cave and historical
Gen47 deep-ocean replay also passed the
corrected physical flash observer, including submerged save/Continue.
CI configuration adds current and historical mountain-biome tours for
three fixed RTC seeds. Physical GBA remains untested.

### Generation 50 native water and coastal transitions

Visual source audit used the repository's actual Emerald Route119 river,
Route109 beach, Route118 sand/grass/rock coast, Route126 deep shelf and
Route133/134 tidal-current maps. The native southward Pacifidlog current
is metatile 0x28C with animated glyphs 1010/1011 (A B / B A).
The native source has coherent ribbons interleaved with quieter blue
water, not a separate grey rectangular river strip. Actual deep/dark
ocean motifs 0x14E/0x14F occupy localized sea patches, not every broad
water surface; a future bathymetry-linked dark region remains separate
from this bounded transition pass.

* Rapidity remains a true descending hydraulic feature. Reuse the same
  four rapid VRAM slots with the actual native southward pair reindexed
  to palette4 water shades and two feathered inlet/outlet glyphs. Only
  genuine READY north/south neighboring river cells with correct
  one-unit height sequence authorize respective transition quarters;
  otherwise keep normal current body. The entire physical rapid stays
  blocked, native bank upper words remain exact, and the regular
  timer%8==5 animation uses the same 16-slot transfer. Initial native
  tileset load queues the four current tiles (128 bytes) after the
  existing secondary transfer, preserving animation before timer5.
  Gen37–49 arrays and the first twelve flow slots remain unchanged.
* The ordinary bank selector still owns the actual metatile and collision.
  On Gen50 only, the ready 3x3 neighborhood can choose existing upper
  glyphs of identical canonical shape from the actual adjoining material
  (sand/grass/rock/snow), resolving mixed corners deterministically.
  Exact supported ordinary marine sand stencils (eight straight and
  isolated diagonal roles) use original General palette5 animated edge
  words: 0x12C/123/196/125/12B/12D/195/197, slots464–473. All affected upper
  quadrant occupancy and lower water words remain intact. Complex masks,
  hydraulics, fords and unsupported shapes keep prior treatment.
* Lake/sea depth transitions use native palette4 shallow/open/broad
  words already resident in the General water animation slots448–457.
  Simple connected edges and rounded shallow/open corners use exact
  stock roles; opposing/isolated/complex edge masks keep the prior
  feather and lower-band topology. No new palette, cache, VRAM slots,
  physical bathymetry, movement permission or persistent state.
  Rivers, waterfalls, dedicated beds, foregrounds and historical
  generations retain the existing depth rules.

Host evidence: 38 independently immutable Gen49 natural 20x20 sites,
15,200 paired cells. Gen50 preserved all ground/climate, physical
entries, collision, depth, dive/ford/swim and underwater bed fields:
5,712 wet (2,069 marine), 9,063 dry, 414 hazards, 1,072 depth contacts
and 207 marine land edges. Actual Gen50 visual replacements: 430
depth, 128 rapid (42 inlets/41 outlets), 61 shoreline (60 exact
stock animated sand, one mixed material). 120 live stream steps
across six seams, 1,107 cold ready-art replays and no frontier waits.
The mixed natural bank at seed2928217779 (15042095,3404740) has
foreground 72e4/0000/72ea/72ef -> 72e4/0000/830a/830f; all four
water words and occupancy unchanged. Genuine native sandy coasts
seed2928217779 (21524786,1915160), (11408747,2340755), and
seed1571784640 (32714660,1915160) were independently frozen and
compared. Host exact Coast visit4/5 routes preserve seven native
terrain step depth sequence 0,0,0,0,1,2,3 in both generations.

Official sanitizer tests: rapid role/terminal/pending fixtures (666
combinations), shore compositor 1,171,875 wet/material assignments
(97 native animated sand fixtures, 995,112 mixed material cases,
all eight exact stock roles, 2,008,390 exact upper substitutions),
depth 768 masks (68 exact native/700 legacy), 275,520 historical
ring comparisons and 2,000 actual paired physical cell receipts.
Asset regeneration, exact stock palette/source references and guarded
initial animation transfers passed. Frozen historical physical
witness now includes generation49: 47 generations, 150,400 cells.
Macro planner remains unchanged through generation50.

Final ARM ROM SHA256
`40cc28c1b6335570ed70e4c2d60388037bc2467df6b9945472d9fa166838bdcf`,
ELF `a6ccfcf70a0932fb6d7940b59d26dc0ac13d2b014aadc1d00f75df31cb4fe4a0`.
EWRAM 258,592/262,144 B and IWRAM 28,760/32,768 B unchanged.
ROM 27,105,592/33,554,432 B (+5,240). Linked 500-species roster
verified. Exact current native dive, aquatic movement, independent
underwater wildlife, map-revamp, elevated-waterfall and cave-landform
tours passed. The cave tour restored all 400 surface entries. No physical
GBA hardware test performed.

Actual native mGBA Gen49/Gen50 marker-only paired replays on the
same final ROM verified:

* seed1571784640, genuine Rapids GEO landing (39655636,4255935):
  four D-pad strides W3/N1 reach ordinary swimmable water
  (39655633,4255934), two swimming strides. Holding north 60 frames
  toward the actual packed blocked rapid at (39655633,4255933)
  entry3688/semantic7f42 leaves position and swimming unchanged.
  Reverse exact route returns dry. Both current and historical runs
  have the same physical/semantic hashes; current actual BG words
  verified 132 rapid quarters and 22 true terminal quarters, all
  four linked animation VRAM frames. The old gray current appears
  only in historical replay.
* seed2928217779, genuine Coast3 (21524786,1915160) and Coast4
  (11408747,2340755): all seven native west strides reach real
  depth3 at (11408740,2340755); shallow A refused, dive/automatic
  ascent, redive/manual ascent, exact physical flash save and cold
  Continue while swimming, redive, exact seven-stride dry return.
  Gen50 288 stock native General depth words, 126 exact stock palette5
  sand upper words. All seven paired gameplay scenes have identical
  physical and semantic hashes with changed art hashes.

Full native broad smoke passed 278 receipts, 29 save completions and
29 cold Continues, including the strict snow-corner adaptive journal
test. All eight root supporting sanitizer contracts, four new water
contracts, historical hydraulic/rock frames/fall tests, native asset
provenance and emulator lock/ARM ABI checks passed. CI registers both
paired water modes (coast, rapid) and preserves historical mountain
biome tours. The shoreline geography itself remains unchanged;
further irregular headlands, coves and natural sand transitions
would be a separate physical terrain generation change.

### Generation 51 natural coastal morphology

The original coast is quantized macro elevation plus a very broad local
height field. Its sea threshold often crosses an entire visible 33x33
window as a perfectly straight north/south or east/west boundary.
Gen50 improved the surface art but deliberately did not change that
geometry. Actual native Emerald Route104 (vegetated beach), Route115
(rocky headland), Route118 (river mouth), Route109 (sandy peninsula),
Mossdeep and Route105 source maps provide a reference: their principal
shorelines have frequent coherent bends and variable sand widths rather
than single screen-wide straight runs. They are reference grammar, not
hand-authored maps imported into Atlas.

Gen51 changes the final sampled ordinary low marine margin, after
pre-water ground profile and fitted water ownership. Seeded bounded
two-axis integer shears with 50-tile eased intervals and +/-16-tile
amplitudes deform the actual continuous sea/land datum, not individual
random tile stamps. X wraps exactly at the world circumference; signed
latitude and near-pole guards prevent invalid coordinates. Source
and shaped target must be ordinary unprotected coastal ground within
height119..125, with real macro sea context. The final sea membership,
surface height, dry coastal landform and local habitat are recomputed
together; the unwarped macro climate sample is retained. Both
AtlasTerrain_GroundHeight and AtlasTerrain_PreWaterProfile retain their
historical ground result for hydrological fitting. Ready current local
river ownership, valleys, wetness, lake, canyon, flood, special mountain,
karst, raised exposed coast, dune, gorge and hydraulic guards prevent
sculpting protected features. The local atlas already samples final
terrain for land/water; macro outlines and shelf-depth color thresholds
remain appropriate because the sculpt is confined to the shallow coast.
No per-world or persistent RAM allocation is introduced. The
existing 80-tile ready channel guard remains exact. A separate
read-only single capsule scan computes minimum clearance out to 128
and uses a quantized smoothstep weight from zero to full sculpt;
this keeps the existing exact receiver while avoiding a hard-edged
coast displacement. In 18 actual 65x65 mouth flank sites (76,050
cells per generation), the first hard guard had 107 strictly new
guard-adjacent edges (longest artificial frontage 19 cells). The
taper retained 570 actual displaced coast cells but eliminated all
guard-adjacent new edges and isolated land/water components. Existing
RiverNear behavior is unchanged.

For greenery, ordinary eligible coastal material uses actual climate
and height with the existing coherent 96/20-tile cover fields.
Deserts, tundra, wetlands, channels and special rock coasts retain their
existing material policy. Dry land and wet land are not just colored
differently: native rounded border composition, swimmable water and
depth derive from the actual final terrain. Gen50 animated banks and
water depth art remain in use. Upper beach test covers 315,392
monotone climate/elevation combinations, 65,536 synthetic floor
receipts (20,059 green, zero isolated patches) and 1,536 historical
and protected floors; actual upper coast seed2928217779
(21707291,1295947) 48x48 view has 98 sand, 1,102 green, 43 rounded
borders and 75 tall-grass cells. The lowest e121–122 beach remains
sand. A more aggressive low-plateau grass experiment passed actual
host clearance/adjacency but cost 1.9x cold streaming on host and
failed the real native strict 600-frame map-load guard at both
coastal seeds. Diagnostic native stage0 alone lasted 728 frames,
831 total. It was **removed** before release, not weakened or counted
as shipped. Efficient local beach-width distance computation can
be a distinct future system.

Independent acceptance: 21 frozen natural 81x81 windows (137,781
Gen50 geography samples), 8,400 detailed READY art/physical samples,
4,894 actual land/sea flips in eight improved windows, no new enclosed
components or isolated singleton cells. Three formerly 81-tile straight
runs shortened to about ten; all eleven protected rocky, river,
lake, waterfall, rapid and polar windows remained exact, including
macro/habitat/prewater. Actual marine world seam seed2928217779
x0/y104782: 637 flips, longest run81→9, exact wrapped direct/row/READY
check. 160 warm steps across eight seams, 1,476 cold exact entry/depth/
grade/art replays with no waits. Additional hydrology suite 5,619
preground/macro/receiver records, 5,479 exact protected records
including 1,200 actual named lake cells, and 4,800 paired wet/depth/
dive/bed collision receipts. Six worst actual mouth flanks (25,350
cells) add a bounded strict taper regression. Pure warp contract:
1,572,864 seeded samples verify exact inverse of full shears, adjacent
offset delta at most one, bounded signs, all weight endpoints, and
longitude periodicity. Host time measurements are not GBA benchmarks.
Final ARM ROM SHA256
`101a0b935b48b8e2f3abfa4052b8f88596d2438faf077d88308fbb7c76cef737`,
ELF `62146b469cfcba5d2a5b0b52a8b3e7a8b8cf1b51b2d015b8cba550651e4e7458`.
EWRAM 258,592/262,144 B, IWRAM 28,760/32,768 B unchanged;
ROM 27,108,120/33,554,432 B (+2,528). Linked 500-species roster
verified. Physical hardware testing remains outstanding.

Actual final native mGBA two-seed paired controller replays, with
verified disposable historical Gen50 marker and exact same world
camera positions:

* Seed2928217779 Coast4 (11408747,2340755): 99 dry/18 sea and
  nine straight bank contacts in Gen50; 68 dry/49 sea and 14
  contacts in Gen51, visible shore span seven. Actual natural
  standing site reached from the new landing three X tiles east.
  Further actual dry controller route to (11408745,2340745):
  81 dry/36 sea and 9 straight contacts become 70 dry/47 sea and
  18 contacts, span ten with one actual lateral reversal. This
  is a genuine bend, not a shifted straight line or fake sprite.
* Seed1571784640 Coast6 (11107468,2340757): 63 dry/54 sea and
  nine straight edges become 77 dry/40 sea, 16 contacts, span
  seven with seven successive coastline changes. Same exact
  coordinates reached from each naturally different GEO landing.
* Both native current routes and historical counterparts include
  walking to the sea, shallow A refusal, genuine depth-three dive,
  auto ascent, redive, save/cold Continue while swimming and exact
  dry return via reverse D-pad strides. Strict 600-frame ordinary
  loading guard and 30-second cold Continue budget preserved:
  Gen51 23.724s/23.875s, Gen50 21.046s/21.113s. This qualifies the
  release without the rejected low-beach grass probe. The actual
  upper-coast vegetation figures above are host evidence only.
  Native screenshot comparisons focus on the real changed contour,
  not a claim that every sandy plateau now has green inland detail.
  The CI wrapper registers both actual paired RTC routes.

Exact final current aquatic movement, dive, independent underwater
wildlife, map-revamp, elevated-waterfall and cave-landform tours also
passed. Cave return restored all 400 original surface entries.
Final full native smoke: 277 runtime PASS receipts, 29 saves and
29 cold Continues. The official wrapper independently passed both
primary paired routes, including linked ARM observer ABI. The
historical physical fingerprint now freezes 48 generations (153,600
physical terrain records); all relevant host and native asset
regressions passed. No physical GBA hardware claim.

### Generation 52 efficient beach-to-inland cover

Gen51's rejected lower-beach experiment was visually successful but
repeated expensive raw terrain and full shear probes for every candidate
coastal tile. Native CB2_LoadMap2 stayed in state0 for 728–742 frames
and total settle reached 823–831 (>600); it was correctly omitted from
Gen51. Gen52 makes the same conservative bounded clearance policy
cheap, rather than weakening actual native timing guards or adding a
new per-cell distance field.

* Only ordinary moist dry coastal cells eligible for Gen51 cover,
  elevation121–122 and moisture>=105, use a 3–6 tile radius
  selected by the existing coherent 96/20-tile noise fields. The
  original center must be dry and have real macro sea context.
  Each of four square corners must have both original raw and
  full-shear raw dry datum; a possibly wet protected or shaped
  margin remains sand. Cold, desert, wetland, lake, river-owned
  and special rock coast exclusions retain their previous policy.
  This is a conservative material clearance, not a replacement
  for the physical terrain or native water-depth query.
* The existing Plan integer sample owns an exact half-open coordinate
  rectangle. Intersect that rectangle with the true Noise3 raw
  fractional bins (integer ceiling boundaries, including shortened
  last longitude cell and signed latitude). Eight small cached
  rectangles store only the exact raw dry and sea-context booleans.
  Rectangle lookup order changes cost, not output. A plateau covering
  the entire halo plus +/-16 shear proves clearance from a single
  exact dry rectangle; otherwise check the four original/warped
  corners. Two direct mapped packed axis caches (64 X, 16 Y) reuse
  the exact existing coast shears. The invalid sentinel cannot match
  the signed y=-1 coordinate because the packed shift is validated.
  Plan sample revision, seed and generation invalidate the transient
  caches, including repeated same-seed plan rebuilding. No river
  bucket state, underlying geographic asset, save format or
  streamer ownership is cached or changed.
* Green eligible moist low e121–124 receives existing native
  TallCover with an elevation/moisture-sensitive threshold that
  is slightly sparser on the lower meadow. No new solid objects,
  partial tree placement, graphics slots or movement restrictions.
  Existing upper-beach rules and historical ground/material
  behavior remain exact. Native sand/grass border stencil and
  existing foreground rules derive from the resulting green floor.

Independent raw oracle ASan/UBSan: 22,464 exact uncached direct
queries, 112,320 exact cached rectangle edges/corners/centers,
48,582 clearance comparisons, 12,291 signed/seam axis checks over
three plan builds including same-seed reentry and invalidation.
Native asset/provenance, object script and emulator lock passed.
Host cold ready-ring Coast3/4 ~0.63/0.62ms vs Gen51 ~0.50ms;
the rejected probe variant was ~0.94–0.98ms. These are host CPU
measurements, not native frame timings.

Immutable Gen51 acceptance baseline: 26 actual 81x81 coast and
protected geography windows (170,586 geographic cells), 10,400
detailed native terrain/art receipts. Gen52 terrain/hydrology
geometry stays exact; four moist coast sites gained 9,175 connected
green cells and 3,410 native meadow parts, zero new green directly
touches water in surveyed windows. One isolated candidate out of
9,175; no new solid tree/obstacle. Actual seed2928217779 Coast3
3,461 old sand -> 548 sand + 2,913 green; Coast4 4,362 sand ->
1,221 sand + 3,141 green. Seed1571784640 Coast5/6 actual windows
848 and 2,273 new green respectively. Arid/frozen/polar and
protected rocky, lake, waterfall, rapid, river and mouth-flank
windows remain exact. 160 warm steps/eight seams, 1,476 cold
ready replays, no frontier waits. Actual cardinal sea-to-new-meadow
transects: 381 total, 301 have at most 12 sand tiles, measured
widths range 2–31; wider natural beaches remain rather than enforcing
one constant narrow band. Comparable sanitizer host cold-ring means
3.543ms Gen51 and 3.847ms Gen52 (+8.6%).

Final ARM ROM SHA256
`c8e5e28199fdafabfa55de32cbc1e274e3f7d000c81546313e5b5e2f3502bea2`,
ELF `4d4dd0658092aa89b5e2f31c82c53ab9a0a02c2ef1c8f6a69c7276d73ba55ca9`.
EWRAM 259,092/262,144 B (+500, 3,052 free); IWRAM
28,760/32,768 B unchanged. ROM 27,109,800/33,554,432 B (+1,680).
Linked roster remains 500 species. No physical GBA hardware claim.

An independent native diagnostic of the exact release measured
CB2_LoadMap2 state0 coast visits1–4 at 317, 219, 355, 339
emulated frames. Actual Gen51 Coast3/4 baseline 325/304 vs
Gen52 355/339 (+30/+35 frames) instead of rejected 742/728.
All strict native settle limits passed; the full GEO search time is
separate from the map load. Both actual paired Gen51/52 controller
tours passed normal dive, shallow rejection, auto ascent, save/
Continue and exact dry return; Gen52 cold Continue 24.243s each,
Gen51 23.741/23.875s, all within 30s budget. Actual natural beach
material and geometry proof is paired at same world coordinates.
No new physical land/water/collision geometry was introduced.
Exact same-coordinate native visual receipts:
* Seed2928217779 Coast4 actual natural landing (11408750,2340755):
  old 95 sand -> 69 sand/26 green (24 tall). Six actual east
  strides from the shared dry viewpoint to (11408753,2340755)
  show 113 sand -> 60 sand/53 green (43 tall).
* Seed1571784640 Coast6 (11107467,2340755): 99 sand -> 71 sand/
  28 green (23 tall). Three real west strides inland to
  (11107465,2340757) show 101 sand -> 64 sand/37 green (35 tall).
  On all paired scenes native geometry hashes are equal. The
  actual sea contacts remain sand; observed nearest new green
  distance is five or six. Both added inland walks return to the
  exact dry origin, with no new collision.

Exact native current aquatic movement, independent underwater
wildlife, dive, map-revamp, elevated-waterfall and cave-landform
regressions passed. The cave route restores all 400 original surface
entries. Historical Gen51/50 coast and Gen50/49 water tours stay in
CI, alongside both new paired RTC beach tours.
Full native smoke 278 PASS receipts including ARM observer ABI,
29 saves and 29 cold Continues. Historical physical fingerprint
now freezes 49 generations (156,800 physical terrain records).
No physical hardware claim.

### Generation 53 coherent groves and forest-floor detail

Actual source reference maps (Petalburg Woods, Route119 rainforest,
Route120 marsh, Fortree edge, Route104 wooded coast, and Safari Zone
scrub) show coherent forest stands, irregular clearings, connected
stand edges and different densities by habitat. Native forest brim
tiles distinguish collision-blocking trunks/crowns from passable
fringes. Petalburg has roughly 65% tree-role cells, but Atlas does not
copy a hand-authored forest wall that could seal a procedural route.
The existing complete 3x3 Atlas native trees retain their 5-cell
staggered owner lattice, preserving a walkable network and one-cell
local bypass. This deliberately favors safe physical tree clusters and
walkable understory rather than a universally solid canopy.

* Gen53 ordinary plain woodland uses a deterministic interpolated
  8x8 owner field (40 world tiles between seed-derived knots) to vary
  grove density coherently from glades to dense stands. Every piece of
  a proposed crown shares the same owner choice; standing density
  remains capped at the preexisting 75% maximum used for meadow boulder
  exclusion. This preserves the exact old GroveClearance rule. Existing
  complete-crown validator, row staggering, collision bits, and flat
  lanes are unchanged. No state or extra per-cell geography sampling.
* Gen53 green low inland coast e121–122, temperature>=70 and
  moisture>=116 may propose sparse native trees (35% cap). Only
  already green ordinary coastal cover and exact existing cached
  BeachClear52(radius8) can propose. Direct, row and stream resolve
  the same complete native 3x3 crown with a real ordinarily dry green
  flat 5x5 halo (height121+, height range <=2); missing, mixed,
  water, raised or invalid stencils cannot own a new coastal tree.
  The complete physical crown is solid with clear perimeter. Failed
  proposals return through the proper physical floor renderer, never
  expose tree fragments. Historical coastal cover remains tree-free
  at the paired locations. Native material metadata is green, not
  an invented new terrain class.
* Forest-floor accents use an interpolated signed, longitude-wrapped
  8-tile field and actual neighboring complete ready crowns; sheltered
  patches support varied complete native green shrubs and serialized
  leaf/mushroom motifs. Clearings stay walkable, ordinary open meadow
  density unchanged. Overlay never changes physical collision/grade,
  requires ordinary dry ground, and reads ready entries matching actual
  map ownership. No additional graphics slots or persistent state.

The first density prototype exposed 66 real non-tree physical
mismatches around low raised woods (e.g. seed2928217779
(22959602,1489462), native cliff37c5 -> grass3378 when the old
rejected knoll tree proposal bypassed the true render path). The
new stand policy was restricted to ordinary plains and separately
validated coast only; raised hills, knolls, rock and protected
mountain/cave paths retain their released tree decision policy.
A subsequent conservative clearance union suppressed an old
grass boulder; the new stand maximum was returned to the existing
75% raw clearance bound so the released physical boulder rule stays
exact. These were rejected prototypes, not accepted gameplay changes.

Final independent ASan/UBSan audit passed 24 immutable Gen52 natural
81x81 geography/material windows (157,464 cells) and 9,600 detailed
paired art/physical receipts; 10,276 current crown parts, 2,816 changed
tree tiles, 597 new coastal crown parts, 101 exact local bypasses,
all 93 wholly-flat 20x20 patches with a connected four-sided path
network. Four changed woods sites have empty glades adjacent to dense
20x20 areas; seven density witnesses. Six actual 40-step warm routes
(12 chunk seams), 2,214 cold exact art/physics replays, zero waits.
No unintended non-tree collision, water/height/grade or protected
water-art changes. Jungle host seed2928217779 (15654296,-1875282):
all 6,561 cells jungle, old 1,805 to 1,350 crown parts with 455 tree
changes; 16 actual flat patches range zero to129 crown parts, all
four-sided connected. This is host evidence, not native jungle play.

Separate grove_stands53 sanitizer 2,304 20x20 proposal windows
(three seeds x three biomes) proved complete lattice footprints,
old exact clearance, seam, and varied density: forest 55–69
clear and 62–85 dense windows; jungle 36–49 clear /76–101 dense;
taiga 73–94 clear /52–77 dense. Exact two prior non-tree regression
coordinates now retain old knoll37c5 and grass boulder351f.
Coastal host test: 21 complete crowns over two actual worlds
(192 observed crown parts), all new crown cells previously green
and walkable, 4,727 low coastal cell point/row/ring comparisons,
exact dry 5x5 perimeter and transactional repair. Understory test:
221/347 eligible ground accents, 156 complete paired shrubs and
22 paired native quarter motifs; historical Gen31/32 exact, signed
equator/wrap, map ownership, open meadow, water and collision guards.
Native asset provenance/isolated regeneration, script and emulator
lock contracts passed.

Final ARM ROM SHA256
`5cff32dedf6d0890e80d6ff14bcbcc5000aa0301bc56fa132385aace71f897c0`,
ELF `e83414b0486076712827cb5501090d2ec03508a9dc761f4a0ddea14944c3e06e`.
EWRAM 259,088/262,144 B (-4 linked alignment bytes from Gen52),
IWRAM 28,760/32,768 B unchanged; ROM 27,111,752/33,554,432 B
(+1,952). Linked 500-species roster verified. Physical GBA hardware
not tested.

All six final actual native Gen52/53 controller replays on verified
historical disposable marker and exact production ROM passed.
Forest seed1571784640 GEO17 true landing (5844206,1489501):
same actual walk to dense view (5844199,1489494), old27 to new45
visible crown tiles; same true glade (5844187,1489508), old30 to new0
visible crown tiles. Taiga seed2928217779 at (3339534,6596639)
preserves 30 visible crown tiles with clustered ground-cover changes
(11 to17 actual shrub pairs). Coastal seed2928217779 at
(11408765,2340758) old0 to new9 complete crown tiles. The held
native input into each actual solid nine-piece crown blocked
movement, full 16-step D-pad bypass and exact standing-point
return passed. Coastal native shallow swimming at
(11408745,2340755) and actual dry return passed, identical local
shallow semantic/physics checksums. No native jungle route was
qualified in the bounded attempts.

Native ready frames forest310, taiga502, coast maximum449 (<600),
current cold Continues23.038/25.901/25.432s (<30s). Gen52 respective
cold23.038/25.867/24.645s. Actual paired screenshots use same exact
world standing coordinates and original native rendering, not
host mockups. CI registers all three fixed historical/current
paired routes. Exact current aquatic, independent underwater wildlife,
dive, map-revamp, elevated-waterfall and cave-landform tours also
passed; cave walk-out restores all 400 original surface entries.
The broad smoke observer previously required the GEO callback
immediately after its fixed 32-frame A pulse delay. An exact native
diagnostic reproduced the prior failing repeated biome12 selection:
the real GEO callback appeared after one additional neutral frame,
with no missed START retry. The test now verifies the actual menu
handler and waits a bounded 120 neutral frames for real GEO
readiness. Every existing biome, terrain, weather and save
assertion remains; no gameplay implementation was changed.
The repaired full native smoke passed on the exact release ROM: 283 PASS
receipts, 42 geographic landings, 30 actual save completions and 29 feature
cold Continues (maximum 26.236s), plus initial cold Continue (22.268s).
The ARM observer ABI passed independently; physical GBA hardware has not
been tested.

### Generation 54 final coordinated terrain refinement

The final terrain pass builds on the prior height, hydrology, cave,
underwater, coastal and woodland work rather than starting a new
generator. Changes are gated to newly generated version 54 worlds.

* Ordinary dry woodland at suitable height uses independent deterministic
  eight-tile stand owners. Complete 3x3 native crowns can adjoin in pairs,
  L-shaped groups or a 6x6 four-tree stand. Each block leaves its first and
  last row/column open. Existing physical crown validation still rejects
  incomplete or unsuitable terrain; older coastal/raised tree policies and
  the meadow boulder nomination halo remain protected.
* A continuous moisture/temperature threshold varies native tall grass
  and understory on eligible ordinary low plains. It does not alter the
  ecological classification, coast/wetland materials, highlands, water,
  slopes, or existing dry-meadow boulder eligibility. Savanna sand still
  has priority over green cover. The independent audit found a real
  preexisting decorative-floor grade mismatch: at seed3833228140
  (7931452,1489514), a shrub-to-grass change revealed a one-band eastward
  downhill edge even though both physical heights were identical across
  versions. Gen54 recognizes exact passable native lowland tallgrass,
  shrubs and flowers as ordinary tier-zero green floor at heights121–155,
  so their geographic grades are reciprocal and independent of the plant
  decoration. The packed collision, height and historic grade policy
  remain intact; plant-covered slope artwork is not independently redrawn.
* Two source-proven animated native convex north sand shore corners
  (General 0x145/0x146) are used when the exact wet/dry geometry, all dry
  materials, quarter occupancy and resident palette agree. Other unsupported
  shapes and mixed materials retain the prior compositor. Only art changes.
* Genuine ordinary NW/NE cliff faces already use native 0x068/0x06A
  foregrounds. The outer transparent background uses the actual lower
  side and, when ready and passable, diagonal neighbor, rather than
  extending the north material across the whole face. No new physical
  cliff, palette, graphics slot or geography sample. Existing cave and
  waterfall special ownership remains higher priority. No additional
  speculative changes to the existing cave arch or underwater renderer.

Independent final ASan/UBSan audit passed 42 frozen Gen53 natural
windows (70,602 geographic cells, 16,800 paired ready physical/art
receipts), including 17,173 wet geography cells and exact old/new
interiors at 12 actual cave anchors. Counts include 2,911 complete crown
parts, 1,798 tree-tile deltas, 377 passable floor changes, 42 shared crown
edges, 24 dense canopy blocks, and 32 clear full block perimeters.
Ten grade differences involved changed tree endpoints; fifteen previously
decor-dependent height-band grades and one established reciprocal
south-ramp grade were corrected, with no other grade changes. Actual
shore and mixed-material cliff composition changed as intended, while
protected cave, bed and flow geometry remained exact. Nine 40-step
warm stream traversals crossed 18 seams; 3,321 cold replay cells matched
exactly with zero frontier waits. Separate strict host tests verify
20,736 canopy blocks, 605 adjacent climate boundary pairs, 338 reciprocal
cover-grade pairs, 768 water mask combinations and 12,288 material veto
cases, and 512 native mountain-corner composition combinations.
The generation-53 physical fingerprint is independently frozen:
0xc809af89, and all 51 historical versions passed 163,200 sampled
physical tiles. Host tests, native replay and physical hardware
testing remain distinct.

The integrated ARM image is SHA256
`edc92f1accd2ae5a3bd4ca94375ee6db43ae4f1024365c4b94172304c1e9ce67`
(ELF `97e0bd41da5c28e221392f7c7e4c76a553e672c092056d1e1b9eec6db9d08a9f`).
EWRAM 259,088 / 262,144 B and IWRAM 28,760 / 32,768 B are unchanged;
ROM 27,116,048 / 33,554,432 B (+4,296 versus Gen53). Linked roster
verified, 500 species intact. No additional resident runtime memory.
The complete native smoke passed 283 receipts, 42 geographic landings,
30 actual save completions, 29 feature cold Continues (max 26.236s)
and initial Continue 22.285s. All four paired actual mGBA woods/
vegetation/shore/mountain tours (eight executions) passed: complete
blocked crowns and 28-step dry perimeter, native tallgrass and shrub
walking with exact return, the edited rounded shore's real shallow
swim/dry return, and the true mixed-material mountain corner.
For the latter, stock cave GEO48 visit11 followed by 71 ordinary dry
steps reached (38405157,4043091) at seed2928217779 in both versions.
The actual NE0x06A corner at (38405159,4043089) retained entry359a and
semantic cc28, exact native foreground and all visible physical geometry.
Live hardware BG3 lower words changed from 2002 2003 2003 2002 to
2002 2003 2003 8228; native held input at a nearby solid cliff blocked
all displacement. An earlier same-material ridge witness had a stale
bright-crown expectation and was rejected rather than relaxing its
assertion. The shared test-only GEO observer now retries missed menu
input only while the correct real field/start-menu handler owns it;
the actual GEO callback and every placement assertion remain required.
All eight tests saved and cold loaded successfully.
The current cave restored all 400 surface entries after actual entry/
exit/cold Continue; elevated waterfall retained native art, swimming,
climbing and cold Continue (27.023s); independent underwater wildlife
birth, movement, redive and safe ascent passed. The official wrapper
independently passed the linked ARM observer ABI plus current vegetation
route. Physical GBA hardware has not been tested.

### River crossing inspector

GEO TP targets 50 (west) and 51 (north) sample up to three points per
eligible drainage link. Each scans up to 96 tiles each way, one location
per update. Both 3×3 dry patches must be walkable and their centers
at least 40 steps apart. Every intervening water tile must have river
semantics and swimmable final art. The search ignores moving actors,
keeps the standard 4096-step limit and leaves the generated map intact.

```sh
python3 dev_scripts/test_atlas.py --case crossing --case swim --case geo
python3 dev_scripts/test_atlas_emulator.py --tour crossing
python3 dev_scripts/test_atlas_emulator.py --tour crossing-ns
```

The player map projects the current position onto the last verified
crossing. Distances count steps to the two clearing centers. Longitude
wraps at the seam. Only the on-route player sees the guide, which is
independent of the discovery journal and absent from the admin view.

### Stepping stones

Generation 32 selects a seeded row in each twelve-tile band. The entire
east-west span must fit within seven ordinary river tiles between walkable
banks. Each stone also needs river water immediately north and south.
The direct sampler and ready stream share the same checks. The camera
uses BG1 over the animated river and shoreline. The player draws above
the stones for entry, traversal and exit. The eight new graphics bring
the secondary allocation to 506/512. Native water collision stays intact
for actors and dry spawn searches.

GEO TP target 52 additionally checks both 3×3 landings. The emulator
walks across and back, with a swim north and a return to the middle stone.
The preview shows the same terrain before and after the overlay.

```sh
python3 dev_scripts/test_atlas.py --case ford --case swim --case crossing
python3 dev_scripts/test_atlas_emulator.py --tour ford
python3 dev_scripts/atlas_preview.py 0 22116899 4044960 --compare-fords
```

### Wetlands and sandy coasts

Cattails and irises use the fourth value in the two-bit biome cache.
They fill flat grass in wetlands after slope, bank flower and grove selection.
Full sea tiles within two to four tiles of flat sand can show kelp in mild
water and coral in warm water. The overlays leave swimming, shoreline
geometry, animated water and the reed cover mask intact.

The asset compiler reflects slope height masks into the northwest quadrant
and encodes horizontal and vertical flips in bits 10 and 11. The dither
reflects with the slope. All four orientations share graphics. After the
four new plants, 402 of 512 secondary graphics are assigned. The separate
512-entry secondary metatile catalogue remains full. Check the generated
manifest and run the native asset tests after adding art.

```sh
python3 dev_scripts/atlas_preview.py 0 24185876 703222 --generations 32
python3 dev_scripts/atlas_preview.py 1 21079946 638367 --generations 32
python3 dev_scripts/test_atlas.py --case biome_art --case lilies --case slopes
```

### Water lilies

Generation 32 draws pads on full freshwater tiles near warm grassy banks.
A seeded 4×4 patch mask and per-cell variation select bare pads or flowers.
The camera reads cached terrain only. Partial shores and possible crossing
rows stay clear. BG2 holds the static pad above animated water. Four new
8×8 graphics share leaf halves and two existing bloom palettes. Movement and saves are unchanged.

```sh
python3 dev_scripts/atlas_preview.py 0 22116899 4044960 --compare-lilies
python3 dev_scripts/test_atlas.py --case lilies --case swim --case ford
python3 tests/atlas/test_native_assets.py
```

### Riverbank flowers

Generation 32 uses the existing animated flower foreground on eligible
lowland grass touching a river along a cardinal edge. Slope shading
takes priority. The camera reads the prepared terrain stencil, leaving
the original grass ID, behavior and collision unchanged. The host preview
compares the same coordinates without and with the foreground.

```sh
python3 dev_scripts/test_atlas.py --case bank_flowers --case slopes
python3 dev_scripts/atlas_preview.py 3576916120 4592093 -5958367 --compare-bank-flowers --width 22 --height 23
```

### Opening routes

Generation 32 New Game checks at most three suitable riverbanks within
the existing 24 candidate reaches. The extra check uses final collision
through step 40 east and a 3×3 destination. The first safe bank remains
the fallback. Terrain, saved positions and landing repair are unchanged.

```sh
python3 dev_scripts/test_atlas.py --case opening --case landing31 --case river_spawn
python3 dev_scripts/test_atlas_emulator.py --tour opening
```

The host case replays straight routes and uses a cardinal breadth-first
search on three fallback fixtures to reach the edge of an 81×81 area.
It checks the return against streamed tiles with no extra cache misses
or waits. The emulator tour requires a seed with a straight east exit.
It walks 40 steps out and back with the D-pad. A shorter fallback can
fail this specific tour even when another direction is open.

### Position-based foliage shades

The surface camera selects the original green or a warmer yellow-green for
tree crowns, undergrowth, grass and tall grass. All generations use this
display rule. World seed and coordinates drive the four-tile interpolated
field. Lower latitudes favor warmer greens. Each crown samples its center. The stream binding supplies coordinates
including the apron, so camera scrolling and rebasing leave the pattern fixed.

The Atlas primary tileset reserves bank 0 for a variation on bank 2. Both
share the background turf color. The native compiler checks that no nonblank
source graphic needs bank 0. Keep the tile indices and flip bits unchanged
when applying the alternate palette. Reeds, flowers, water, borders and
sprite palettes retain their normal colors.

Compare the same terrain with original colors on the left and shading on
the right. The host preview uses the C sampler and static palettes.

```sh
python3 dev_scripts/atlas_preview.py 1324312490 9601242 1489493 --compare-foliage
python3 dev_scripts/test_atlas.py --case foliage --case grove_seam
```

### Taiga conifers

The surface camera reads the latitude and elevation of the crown center
from the stream. At habitat temperatures 45 through 84, all nine parts
use the pine foreground. The alternate tree mirrors the entire crown.
Zero foreground words clear the old leaves. Both variants keep the usual
position-based shading, ground, collision and metatile IDs. Existing
worlds with groves use this art without a generation or save change.

The pine adds 28 graphics, bringing the secondary tileset to 498/512 before stepping stones.
Compare broadleaf and pine art at the same coordinates and check GEO TP
with the following commands.

```sh
python3 dev_scripts/atlas_preview.py 4138067915 2087179 6171038 --compare-taiga
python3 dev_scripts/test_atlas.py --case taiga
python3 dev_scripts/test_atlas_emulator.py --tour taiga
```

### Live surface art restoration

Before the camera reads a surface tile and its layer, `AtlasStream_RestoreArt`
compares the bound 35×34 backup grid with the ready entry at that grid
coordinate in the 49×49 ring. An equal entry needs no classification.
A mismatch can restore ordinary water, a cliff or dry floor/border art only
within its role, with the same packed flags and native attributes. A crown
must have all nine ready pieces of one family and an existing blocked
same-family tree at every position. The complete backup stamp is validated
before any part is written. Background graphics refresh as cells are drawn.

This assumes generated surface artwork owns these roles. Future persistent
terrain edits must update or invalidate the corresponding ring entries before
redraw. This path cannot correct art that is already wrong in the ring.
It does not resample, scan the viewport each frame, or replace pending
entries, reeds, ice, cascades, portals, pass details or ordinary decorations.
Entering a cave resets the ring binding.

Run `python3 dev_scripts/test_atlas.py --case restore --case restore_stream`
for host fault injection and `python3 dev_scripts/test_atlas_emulator.py --tour forests`
for normal traversal and cold Continue.

### Dry terrain and vegetation diagnostics

Use the original proposals from `AtlasTiles_Describe` and final packed map
entries from the same generation. Keep output buffers separate from inputs.
The diagnostic calls return suggestions without writing to the map.

| Function | Required input | When the output changes |
| --- | --- | --- |
| `AtlasRules_Dry` | Final entry, base floor, row-major 3×3 semantics | `ATLAS_BAD_TRANSITION` restores ground borders or cliff art with matching collision, elevation and behavior. The proposal must agree with the center material. |
| `AtlasRules_Reed` | Final entry, three original floors north to south | `ATLAS_BAD_GROUP` restores a blade, root or plain grass fallback at a proposed blade. Check each proposed blade in the run. |
| `AtlasRules_Crown` | Nine final entries, nine proposed parts, 5×5 semantics centered on the same tree, all row-major | `ATLAS_BAD_GROUP` restores the whole 3×3 stamp only after all nine blocked tree parts and the proposed terrain pass validation. |

A walkable hole in a crown, a resolved root used as a proposal, or an
attempt to paint across a different native behavior leaves the output
unchanged. A legitimate mountain pass may be three cells wide. Never
infer a missing cliff from a gap alone.

```sh
python3 dev_scripts/test_atlas.py --case dry_rules --case dry_stream --case crown_repair --case reed_repair
python3 dev_scripts/test_atlas_emulator.py --tour material-corners
```

### Shoreline diagnostics

Run `python3 dev_scripts/test_atlas.py --case shore --case tile_rules`.
The live renderer chooses the bank material from the eight neighbors, then
`AtlasShore_Select` returns a raw ID for the requested waterform, shape and
material. The renderer packs that ID with collision and elevation.

For a stale rendered bank, pass `AtlasRules_Shore` its packed entry, the
original packed center floor, nine row-major semantics from
`AtlasTiles_Describe` and a separate output halfword. Keep the same active
generation. Only `ATLAS_BAD_BANK` supplies a changed entry. A dry center,
invalid proposal, bad flags or conflicting native water behavior leaves the
entry untouched. A final screenshot or wet/dry mask cannot identify hidden
ice or flow intent. This diagnostic does not resample or write to the ring.
It detects disagreements with the renderer, including stale bank material,
but cannot judge how natural a valid river shape looks.

### Directional evidence and cave repairs

```sh
python3 dev_scripts/atlas_tile_neighbors.py --evidence --tileset Cave > build/cave-evidence.csv
python3 dev_scripts/atlas_tile_neighbors.py --evidence --tileset Fortree 0x208
python3 dev_scripts/test_atlas.py --case caves --case tile_rules
```

Omit IDs to survey every used ID in the chosen tileset. For each center,
counts in each of eight directions sum to its placement total including
boundaries. Example coordinates are zero-based center positions. These
are observations across layouts, including map variants. They do not
establish hard dependencies. For example, Cave 0x23E appears five times
in Granite Cave B1F/B2F with 0x211 north, but Atlas assigns the artwork
its own blocked exit role. General 0x1B1 has no placement in this survey.

The catalogue's cave_role column separates the six floor stamps, 47 wall
contours, five enclosed rock details, one ladder and four unused stamps.
Use `AtlasRules_CaveWindow` for a row-major 3×3 interior window with its
center in local coordinates (exclude seven apron cells). The caller supplies
a separate replacement halfword. Only ATLAS_BAD_TRANSITION proposes a
changed center. It uses the generator's wall selector and retains collision
and elevation. Invalid domains, flags and ladder placement require review.
Scan every center to check the complete layout, including the tile south
of the ladder. The outdoor checker separately requires a walkable southern
approach to the cave mouth. Neither checker rewrites a save or modifies
the live stream. The cave flood test checks connectivity independently.

## Layout and authority

Keep the Expansion build layout. `FULL_PLAN.md` is the owner's game vision,
including explicitly undecided mechanics. `src/` is the implementation authority;
`tests/atlas/` contains executable host contracts; `test/` is Expansion's native
battle test framework. Do not describe a host mock as emulator evidence.

| Task | Entry points |
| --- | --- |
| Physical location names and boundary announcements | `src/atlas_place.c`, `src/atlas_location.c` |
| Contextual regional relief | `src/atlas_region.c`, `src/atlas_map.c`, `src/atlas_geo.c` |
| World seed, position, startup | `src/atlas_world.c`, `src/atlas_creation.c` |
| Regional weather and atlas layers | `src/atlas_weather.c`, `src/atlas_map.c` |
| Geography, hydrology, habitat | `src/atlas_plan.c`, `src/atlas_terrain.c`, `src/atlas_water.c`, `src/atlas_habitat.c` |
| Streaming, rendering, art | `src/atlas_stream.c`, `src/atlas_tiles.c`, `src/atlas_tiles_data.c`, `assets/atlas-native/` |
| Exploration journal and map | `src/atlas_state.c`, `src/atlas_map.c`, `include/atlas_state.h` |
| Wildlife selection and ownership | `src/atlas_wildlife.c`, `src/atlas_behavior.c`, `src/atlas_sight.c`, `src/atlas_pokemon.c`, `src/atlas_actor_*.c` |
| Engine integration | `src/fieldmap.c`, `src/overworld.c`, `src/event_object_movement.c`, `src/main_menu.c`, `src/new_game.c`, `src/start_menu.c` |
| Original changes and exact hashes | `migration/atlas/` |

Use `rg` to follow callers. A callable subsystem is not necessarily wired into
play: the wildlife loop wires up to three habitat-selected, wandering native
actors; identity/admission tests do not demonstrate persistent populations,
autonomous ecology or relationships. No implementation-status mirror is maintained.

## Build and verify

On Debian/Ubuntu, install `build-essential binutils-arm-none-eabi gcc-arm-none-eabi
libnewlib-arm-none-eabi libpng-dev python3` using your environment's package manager.
Host tests need a C compiler with AddressSanitizer and UBSan. The native asset
regeneration contract also needs Pillow (`python3-pil`, or a local virtual environment). Emulator checks
use `libmgba-dev`. No private repository credential is required for normal development.

For a private incremental QA tree, a correct source hash is necessary but not
sufficient to establish the linked artifact. Copying/restoring with `copy2`
preserves an old source mtime, so a newer experimental object can appear
up-to-date even after exact source restoration. Give every changed/restored
compile source/header a new mtime or force the affected object/dependency
rebuild. Verify the source Git blob IDs, rebuilt object timestamps and final
ROM/ELF hashes; if memory deltas disagree, compare text-symbol sizes against
the expected change before trusting the link. Label obsolete stale-linked
receipts, re-run relevant native tests on corrected source, and never report a
stale artifact as the exact published implementation. No need to delete an
unrelated checkout, original input, or save to force this verification.

Run the commands in README. For a built development ROM, run
`python3 dev_scripts/test_atlas_emulator.py` for key-driven mGBA checks of world
entry, map isolation and save/reset/Continue; screenshots stay in `build/atlas-emulator/`.
Focused native checks are available with `--tour materials`, `--tour floodplains`, `--tour mesa`, `--tour headwaters`, `--tour coasts`, `--tour rock-sand`, `--tour karst`, `--tour snowline`, `--tour landmarks`, `--tour canyons`, `--tour wetlands`, `--tour lakes`, `--tour distributaries`, `--tour rivers`, `--tour forests`, `--tour blooms`, `--tour ice`, `--tour corners`, `--tour material-corners` or `--tour hills`,
optionally with `--save path/to/a/copied/test.sav`; the harness copies supplied
saves and still uses genuine key input and emulation. The native runner holds a
POSIX file lock before copying the shared ROM/save/symbol/executable files; an
additional invocation exits before mutation. The emulator child inherits that
lock, so a terminated wrapper cannot expose a still-mapped ROM to overwrite.
An isolated host fixture verifies the busy-workspace rejection. Full tours allow up to ten
minutes of host wall time as inspector coverage grows; GBA frame budgets are
checked separately. Do not describe this host timeout as game loading time.
 `make` builds the Emerald target; other Expansion game
targets are retained engine code, not supported Atlas releases. `make release`
enables the engine's release/LTO mode. Build artifacts stay in `build/` or the
engine's existing ignored output paths. CI checks; it never commits or publishes ROMs.

Preserved tests exercise real Atlas C with host mocks. `dev_scripts/test_atlas.py`
compiles separate cases with sanitizers. Repeat `--case NAME` to select relevant
contracts for a focused change; omit it for the complete suite. Native asset/script
contracts still run. New regressions should protect behavior
or data integrity, not mirror source formatting. Use `git diff --check` before commit.

Check an original metatile's graphic layers, behavior, layer type and actual map
usage before adapting it. NORMAL=0 draws ground on BG2 and foreground on BG1;
COVERED=1 draws on BG3/BG2; SPLIT=2 draws on BG3/BG1. Bounds and regeneration
checks do not prove correct visual usage. The metatile-role contract compiles live
engine behavior predicates; native forest QA checks foreground leaves over land.

Regenerate art with `python3 dev_scripts/compile_atlas_native.py`; review the C,
header and manifest diff. The PNG preview and detailed role index go to `build/atlas-native/`. Preserve original native inputs and credits. Do not add arbitrary art from other ROM hacks.

## Compatibility contracts

- Start from Expansion commit `d7ee392a2ca13fb708258940614a48b32a90992c`.
  The original Atlas engine was a different pret/pokeemerald revision. Do not
  copy its allocator, linker script, sprite engine or save code over Expansion.
- World generation version and save-journal version are separate identities.
  New worlds retain version 5's five seeded, periodic continental cores with varying
  aspect ratios, slanted axes and irregular coast detail. This morphological model
  replaces fragmented short-wavelength outlines; it is not a tectonic simulation.
  Version 6 adds symmetric trade/westerly/polar wind belts, latitude-dependent ocean
  vapor supply, inland vapor depletion, windward precipitation and lee drying, plus
  smooth equatorial/subtropical/storm-belt rainfall envelopes. Climate is ordinal,
  not measured mm/year; there is no ocean-current or numerical atmosphere solver.
  Generation 8 preserves the macro land/ocean mask and component identities while
  compressing the inland foundation and adding curved, tapering uplift belts tied
  to the seeded continental frames. Belts vary their side and orientation. The
  resulting heights feed climate and drainage before any local terrain is sampled.
  Atmospheric rise from an ocean cell starts at sea level, not its underwater
  floor, preventing ocean depth from manufacturing coastal orographic rainfall.
  This is bounded macro morphology, not tectonics, physical erosion or measured
  Earth hypsometry.
  Versions 4 onward normalize macro height to approximately 29.2% land before mountain
  uplift. Generation 7 adds vegetation collision, retaining generation 6's macro
  height/climate/drainage rules. Generation 9 retains generation 8's macro atlas
  while shaping dry riverbanks from cached channel pieces: eight distance bands
  taper incision back to the original floor across an 80-tile apron. Wet channel
  membership and water levels retain their previous ownership rules. Soil moisture
  blends toward saturation near rivers without changing atmospheric humidity or
  rainfall. Lake-bank wetness uses the existing fitted dry apron and height above
  its own lake; warm elevated lake shores can therefore become wetlands. Newly
  lowered inland banks do not become beaches; coarse coastal context also requires
  a sea corner in the interpolation footprint. These are bounded local profiles,
  not sediment transport, channel migration or full regional erosion.
  Generation 10 adds one bounded regional erosion pass after initial runoff.
  Incision depends on discharge and downhill grade, is capped at 12 ordinal
  height units, and cannot cut below the downstream base level or sea margin.
  Frozen input heights make the pass independent of iteration order. The pass
  reuses temporary scratch, then rebuilds climate, flood routing and runoff;
  statistics and lake spill levels come from that final reconstruction. Importing
  final height notes skips erosion, avoiding a second incision on restore.
  Creation progress accounts for both passes and land/ocean component labeling.
  This does not simulate transported sediment or repeated geological epochs.
  Generation 11 shapes submerged relief after land outlines: nearby land defines
  shelf/slope bands, periodic broad noise defines basin-floor variation, and three
  curved submerged ridge belts cross deep water. All outputs remain below sea
  level and preserve the macro land mask. Atmospheric and fluvial rise from ocean
  neighbors uses sea level, never floor depth. Imported final notes skip both
  bathymetry and erosion; different creation batch sizes reproduce the same nodes.
  The elevation atlas reads seabed heights in close sea views as well as distant
  summaries. This remains coarse morphological bathymetry, not ocean circulation
  or an underwater traversal layer.
  Generation 12 applies a shared periodic domain warp to continental and uplift
  frames. Sparse ridge-associated oceanic island seeds take land out of the same
  1345-cell budget before the continental quantile; a deterministic fallback ensures
  an island seed. Each seed feeds normal climate, erosion, drainage and component
  labeling. This creates morphological chains, not a plate/hotspot simulation.
  Island GEO TP uses the existing physical naming threshold (fewer than 32 connected
  land cells) and validates a real dry 3x3 landing. Developer searches yield and
  stop after 4096 steps; retry continues the search cursor, and cancellation remains
  available. A failed bounded search does not establish that a feature is absent.
  Continental seed descriptors are cached in creation scratch without changing
  older generation results. The native test prints generation-stage frame costs.
  Generation 13 adds rare dormant cones on final dry lower upland nodes, excluding
  lake centres and main river nodes. Hash-selected sites have 2–5 km radii, bounded
  octagonal cone profiles, raised rims and lower crater floors. The same uplift
  feeds direct ground height, hydrology's terrain queries and final habitat; local
  native cliff tiers follow the cone profile. A radial gap permits walking through
  all tiers. Water and carved-valley ownership retain priority. Site descriptors
  use a single-owner spatial cache, reset with the world seed; no all-world scan,
  extra saved state, or permanent site list is needed. Macro climate/drainage and
  land percentage remain generation 12's. This is dormant morphology, not eruptions,
  lava, plate tectonics, a crater-lake model or a cave entrance. Close admin map
  summaries include local uplift without preparing remote hydrology. GEO TP checks
  the real dry landing and scans a camera viewport for native cliff art, yielding
  between points. Physical popups distinguish volcanic cones from caldera floors.
  Generation 14 exposes rock ground in the inner three quarters of dormant cones
  and on non-tundra terrain above height 205. Native Cave floor pixels are compiled
  into the shared secondary graphics with a derived rock palette; Atlas alone uses
  a clone of General's primary metatile catalogue. Reclaimed primary roles 384–430
  supply 47 rock cliff masks and 431–434 supply four floor variants. All other
  primary definitions/attributes initially remained byte-identical; primary graphics, palette
  ownership and animation callback remain General's. Other layouts keep General.
  Rock, grass and snow cliff selections preserve the same collision/elevation
  topology; snow retains priority. Exposed rock clears vegetation, so new saves
  receive generation 14 rather than changing old worlds' walkability. This is a
  material/exposure layer, not sediment/soil ageing or every biome transition.
  Generation 15 flares selected lowland main-river outlets near their fitted sea
  intersection. Selection uses the existing runoff threshold 600, node water
  height at most 30 units above sea, and a seed predicate. The final straight
  coastal piece contributes a tapered overlay up to 3000 tiles long, widening
  from the main-channel width to four times that width (capped at 400). Original
  endpoints are retained for short tapers, so adjacent water buckets evaluate
  the same width, height and bank profile without independent clipping rounding.
  The 80-tile dry apron remains inside the 480-tile cache margin. Macro nodes and
  climate are unchanged. New worlds admit up to 96 pieces per bucket: 16 owners
  times four base pieces, one possible receiving-shore split and one flare.
  Older generations retain their original 24-piece admission cap and fixed
  widths. The four bounded piece banks add approximately 4.6 KiB of static RAM;
  no world-sized river list or new saved state is introduced. Estuary GEO TP
  searches a safe visible bank upstream of the sea cut; ordinary river-mouth TP
  still requires both sea and river in its viewport. These are flared outlets,
  not simulated tides, salinity, sediment transport, deltas or distributary fans.
  New-world admin views at 100 tiles/pixel use actual prepared local terrain and
  water rather than macro summaries, so resolvable outlet widths are visible.
  A minimum-width cartographic stroke reads prepared channel capsules with a
  bounded 71-tile footprint to keep narrow stretches visible between samples;
  this does not change physical water membership or any other climate layer.
  The stroke never touches LRU state or prepares terrain. Painting still yields,
  accepts input and leaves the exploration journal alone.
  Generation 16 renders every qualifying small-channel edge (runoff 240–599)
  whose parent is another qualifying channel, a main river or the sea. This
  exposes upstream chains and small coastal outlets that the previous direct-to-
  main-river filter hid. Tributary classification retains land receivers, while
  the small-river predicate also includes coastal outlets. Each selected path
  follows the existing priority-flood parent graph all the way downstream;
  no random disconnected stream or new macro runoff is introduced. Existing
  receiving-shore fitting, narrow channel width, bank carving and wetness apply.
  The small-river inspector and coarse river overlay use the same predicate.
  River statistics still count main channels at runoff 600 and above. Coarse
  notes remain approximately 420 km apart: this is not metre-scale drainage
  refinement or a claim that all local creeks have been generated.
  The hot native planner, continental-frame, neighbor and heap-push routines use
  ARM mode together; the ARM7 long multiplier accelerates exact reciprocal and
  constant-divisor arithmetic while avoiding repeated ARM/Thumb handoffs. Other
  engine code retains its existing mode. This changes compilation, not formulas,
  generation identity, saved geometry or storage. Native checks compare real save
  checksums and journals across builds and time the same saved location.
  Seed-only continental reciprocals replace repeated divisions with a high
  product and exact remainder correction. Signed frame calculations retain C's
  truncation toward zero. They use creation scratch only and preserve older
  macro outputs; the full-width arithmetic contract covers every frame divisor.
  Generation 17 scales the dry bank apron to 16 times the sampled channel half-
  width, bounded to 80–1600 tiles. Eight distance bands retain the graded floor
  and soil-moisture profile; broad rivers therefore have wider low, wet ground.
  Tapered outlets use their local interpolated width. Cache clipping expands to
  a 2000-tile apron so a wide floodplain survives a bucket boundary; older
  generations retain their original 480-tile clipping and 80-tile bank reach.
  This reuses the same piece storage and does not alter macro notes or add saved
  fields. Low dry inner plains receive the physical Floodplain descriptor;
  adjacent water still takes shoreline naming priority. GEO TP validates dry
  low ground with actual valley/moisture semantics and a safe 3x3 landing beyond
  the immediate bank. The close moisture atlas exposes the same sampled wetness.
  Larger clipped geometry belongs to the new generation identity; no universal
  bit-identity with an older generation's detailed raster is implied. This is
  bounded incision/riparian moisture, not sediment deposition, levees, seasonal
  inundation or a complete flood model.
  Generation 18 adds one local tributary level beside suitable dry inland reaches.
  Seeded root sites follow the existing channel at 8192-tile intervals; rainfall
  controls density, branch lengths are 4096–8191 tiles, and heads angle upstream.
  Widths are 2–10 tiles. A root check plus 16 ground probes reject lake crossings
  and profiles lacking two units of clearance below sampled original terrain.
  Root water height is resolved in its own canonical main-channel bucket; creek
  profiles descend into a flat receiving reach across the parent floodplain.
  All main pieces are prepared first and retain water ownership. The second
  preparation pass yields after at most one ground query, including when four
  cache frontiers interleave. Only nearby branch geometry is considered. The
  128-piece bank reserves 96 main slots and 32 local slots; static RAM increases
  by approximately 2.1 KiB, with no world-sized creek list or new save fields.
  Short creek endpoints remain uncut across bucket boundaries. Internally the
  high widthB bit marks a creek, its upper fraction bits encode the flat reach,
  and TipWidth decodes the physical width; callers must not treat flags as width.
  Local creeks receive Creekbank naming and a real safe inspector target. Close
  admin terrain strokes also preserve visibility at 4/20 tiles per pixel;
  read-only queries never prepare terrain or mark player discovery. Native QA
  additionally saves at a creek and times cold Continue, checking identical
  visible terrain, position, seed and journal. This is one bounded local branch
  level, not a complete fine-resolution watershed solver, spring/groundwater
  simulation or proof of physically exact flow everywhere between probes.
  Generation 19 adds elongated sand ridges in coherent warm, dry lower-upland
  fields. An independent broad substrate field and smooth climate/height envelope
  bound their occurrence; local relief contributes 0–6 ordinal height units to
  both direct ground queries and final terrain before water carving. Volcanic
  cones suppress dunes with a surrounding fade. New local creeks reject dune
  fields during their existing bounded terrain probes; established river and lake
  ownership retains priority. This is seeded morphology, not wind transport,
  sediment conservation or migrating dunes. Macro nodes remain generation 18's.
  Dune trough/crest landforms append existing cell enums without changing layouts
  or saved fields; the native fauna validator admits both. Atlas primary roles
  435–481 reuse original cliff quarters over sand, with derived sand colors and
  native sand behavior. These ridge faces remain walkable at the ground elevation,
  unlike mountain walls. Other layouts retain General. A yielding Dunes GEO TP
  search validates a safe 3x3 patch and visible native ridge faces. The ninth admin
  layer shows local relief, including dunes, at close zoom; queries do not mark
  exploration. Native QA checks cold Continue independently at a creek and dune,
  preserving visible tiles, seed, position and discovery. Floodplain inspection
  additionally checks the location announcer's three-tile shoreline stencil and
  rejects volcanic precedence, so a curved bank is not mislabeled as a plain.
  Generation 20 adds rare flat-capped dry-country uplands on warm, relatively
  dry macro nodes at heights 156–185, excluding flooded centres and main channels.
  A seed predicate selects sites; 2–5 km bounded octagonal footprints receive
  smooth local outline perturbations. The inner half-radius adds a constant
  24–39 ordinal units; surrounding shoulders taper to zero. Existing small ground
  variations remain, so a cap is locally subdued rather than a perfectly level
  mathematical floor. The same uplift feeds direct ground and final habitat before
  water carving. Riparian floors/water keep priority. Dunes fade outside the mesa
  footprint rather than crossing the cap. Native rock ground and three contour
  tiers follow uplift, with snow priority and a narrow walkable axial approach.
  A single-owner descriptor cache, an exact repeated-point memo and existing noise
  fields avoid a permanent site list, new graphics or saved fields. Macro climate/drainage notes remain generation
  19's. This is bounded morphology, not stratigraphic geology, sediment transport
  or a regional erosion reconstruction. Mesa naming, a fifth-page inspector and
  close relief views use the actual feature. Inspection bisects a contour on the
  approach, then validates dry mesa ground, safe collision and visible native rock
  walls. Native QA checks cold Continue there independently. Older generations
  retain their terrain identity; never retag a save to add this feature.
  Generation 21 adds one smaller tributary level on validated local creeks.
  Up to two seeded roots lie at thirds of each parent segment; branches are
  nominal spans of 512–1535 tiles with a bounded upstream bias and channel
  half-widths 1–3. Root rain must
  be at least 96. One root check and 16 profile probes reject lake/dune crossings
  and insufficient original ground clearance. Head rise is capped at three
  ordinal units above its receiver; the flat join covers the parent bank apron.
  Whole parent endpoints and canonical world-coordinate root hashes keep child
  geometry, validation and receiving heights independent of the querying bucket.
  Parent culling expands to 1900 tiles to include children reaching nearby banks.
  Three preparation passes preserve main-river, parent-creek, then child ownership;
  each step still evaluates at most one ground point, with state kept per bucket
  for interleaved frontiers. New worlds admit 192 pieces (96 main/96 local), while
  generations 18–20 retain their 128-piece admission limit. Permanent banks add
  4096 bytes, and bucket bookkeeping adds 16 bytes. No save fields are added.
  WidthB bit 0x80 marks a child alongside the existing 0x8000 creek flag; join
  fraction bits 8–14 are unchanged. Always decode physical width with TipWidth.
  A read-only resident-piece query supports a safe fifth-page Headwater inspector
  and the Headwater creek descriptor. Close terrain-atlas strokes include the
  new water without changing exploration. Macro drainage notes remain generation
  20's; this is two bounded local tributary levels, not a complete fine watershed,
  groundwater, discharge-conservation or spring model.
  Native QA saves/resets/Continues at a child creek and checks actual resident
  children, visible tiles, position, seed and journal. Legacy snapshots also
  fingerprint the visible metatile words, in addition to macro/habitat checksums. A separate six-seed host
  streaming check runs across both 4 km water-cache axes and reverses direction;
  it compares visible tiles only after walking, so the direct oracle cannot warm
  hydrology ahead of the streaming scheduler and mask a readiness wait.
  Generation 22 adds a periodic 20 km coastal-exposure field over original dry
  low coast ground (pre-modifier height 121–135), excluding lake context. Its
  0–24 ordinal uplift fades inland. Interpolated ocean contribution from the same
  four macro corners fades influence smoothly to zero at inland cell boundaries;
  the sampler memo holds one extra byte, without a world-sized distance field.
  This modifier never raises a floor below sea level. Mobile dunes yield to the
  raised coastal material. Direct ground and final terrain use the same rise;
  macro notes remain generation 21's. This is resistant-coast morphology, not
  computed wave energy, tides, sediment transport or a coastal erosion solver.
  New rocky-coast cells encode relief tier 6. Prepared stencils emit a blocking
  native cliff only toward sea at least eight height units below, leaving inland
  shoulders and river openings traversable. Grass/rock/snow tops and water priority
  retain their behavior; humid tops keep native ground cover, while dry exposure
  uses rock. Groves are excluded from this wind-exposed cliff context, avoiding
  canopies that hide its edge. Water banks below grassy cliff tops use rock/snow
  geology independently of the top's vegetation color. No new graphics are needed.
  The native coastal wildlife selector admits the new landform using the existing
  coast roster and climate precedence. Location popups distinguish Coastal upland
  from Sea cliffs near actual ocean water. A fifth-page inspector bisects a dry/
  sea interval, validates a safe inland 3x3 patch and scans the camera for both
  real sea and native cliff faces. Close relief views show this local feature.
  Native QA verifies blocked wall words, safe approach, journal-isolated map reads
  and cold Continue. Host streaming fixtures cross the cliff and both 4 km cache
  axes at running cadence, comparing visible terrain afterward to avoid oracle
  prewarming. Diagnostic tours can retry exhausted headwater/coast search batches
  through real menu input; each game search remains bounded and cancellable.
  Generation 23 adds rare closed surface depressions on wet, warm lower uplands
  (macro height 145–175, rain at least 132, moisture at least 128 and temperature
  at least 100), excluding flooded centres, qualifying river nodes and dormant
  cone/mesa sites. Seeded selection produces 512–1280-tile warped octagonal bowls
  with a subdued inner quarter and 16–31 ordinal units of potential lowering.
  Actual lowering is capped at eight units above sea level. One owner descriptor
  and exact repeated-point memo add 60 static bytes including the inspector cursor;
  no world-sized depression list, new graphic tiles or saved fields are needed.
  Direct ground and final terrain use the same cut before normal water/bank
  ownership. Macro climate/drainage notes remain generation 22's. This is bounded
  karst-like surface morphology, not limestone chemistry, groundwater transport,
  sinkhole collapse, new lake impoundment or an underground cave implementation.
  Dry, uncarved bowl cells use relief tag 7; native rock contours face lower actual
  eight-unit height bands. Existing river/lake openings retain priority. A clear
  axial corridor crosses the contours; humid floor cover stays, but groves do not
  hide the depression. Physical naming identifies Sinkhole, and close local-relief
  views show pits in pink. The sixth inspector page bisects a real contour just
  outside the walkable axis and validates safe landing plus visible rock walls.
  Bisection follows that off-axis column, avoiding errors from a warped outline
  shifting the centreline contour outside the camera. A 64-seed search contract
  checks inspection coverage; worlds without suitable karst sites can legitimately
  report no safe destination. Searches remain bounded and cancellable.
  Native QA checks actual walls, naming, safe approach, journal-isolated atlas,
  cached crossing and cold Continue. Six-seed streaming checks compare visible
  words after 15360 camera steps, without oracle prewarming. Older-world native
  snapshots check visible tiles, macro/habitat checksums and the unchanged journal.
  Focused emulator tours fail if they never reach an actual matching feature.
  Generation 24 derives a 576-byte ocean-draining/no-intervening-lake bitmap in
  the existing parent-first flood-order pass. Detailed channel levels on those
  routes are incised by three quarters of their height above sea+8, capped at 24
  ordinal units. This monotone height transform preserves downhill node joins;
  nodes whose route enters a lake retain their original level, as do the lake
  receiving planes. Source interpolation and fitted sea/lake outlets use the same
  channel level. Macro nodes, their water notes, climate/runoff and journal format
  remain generation 23's; the derived bitmap is rebuilt on Continue.
  Suitable non-creek channels (half-width 16–96) in original dry ground at least
  145 and at least 16 above the river acquire a bounded canyon section within the
  existing bank apron. Incision strength fades over a further 16 height units.
  The eight-band section has a subdued inner floor and steeper outer shoulders;
  lowest fitted floor owns its material, with order-independent ties. Main channel
  paths stay connected; local tributary admission can change with their receiving
  levels, which is why this is a new generation rather than a save retag.
  Dry canyon banks use actual eight-unit height contours and native rock/snow
  walls. Inner floors and existing smooth saddle fields supply walkable openings.
  Groves do not hide these walls. Canyon naming remains contextual within its
  catchment, not a separately component-labelled gorge. The sixth-page inspector
  filters local river/ground relief, then searches both perpendicular banks at
  four-tile spacing to avoid aliasing narrow walls; it validates a safe 3x3 patch
  and actual visible rock faces. Searches still yield, stop at their budget and
  remain cancellable. Close local-relief views also use the existing read-only
  minimum-width river stroke, so narrow water stays continuous at map resolution.
  Tests cover monotone levels, lake-route exclusion, unchanged macro notes, bank
  overlap order, native walls/naming/map isolation/save reload and six-seed strict
  running-cadence streaming across both water-cache axes. This is bounded incised
  morphology, not geological epochs, sediment transport or a full erosion solver.
  Generation 25 shapes suitable humid, low-relief riverbanks into natural levees
  and backswamps. The existing connected channel supplies position and water level;
  original dry ground must be at most 155, 4–16 units above the river, with rainfall
  at least 96 and vapor supply at least 80. Non-creek channels have half-widths
  24–128; lake context is excluded. These are ordinal bounds, not measured slopes
  or sediment transport. The profile does not depend on bucket-clipped endpoint
  grades, avoiding a cache-boundary-dependent eligibility test.
  The innermost bank band lies three units above the river, followed by lower
  two- and one-unit floors. The outer three bands taper back to original ground.
  Levee wetness is lower than the backswamp's, while atmospheric vapor/rain notes
  stay unchanged. No ground is raised above the original floor or lowered into
  the channel; river/lake membership and receiving planes retain their ownership.
  Lowest fitted floor owns its feature flags, with order-independent ties.
  The temporary bank profile adds one shape byte; no persistent geographic array,
  raw art or saved fields are added. Macro notes remain generation 24's.
  Warm backswamps use the native wetland biome and marsh cover; frozen/cold climate
  retains its priority. Levees retain native ground rather than marsh-cover art.
  Groves are excluded from these generated bank shapes. Both remain walkable and
  use contextual Backswamp/Natural levee names inside the catchment. Sixth-page
  inspectors search real perpendicular bank sections and verify dry 3x3 landings
  plus the announcer's three-tile shoreline stencil, so a bank is not mislabeled.
  Tests cover the cross-section, climate/lake/width/creek gates, overlap order,
  six-seed unchanged macro notes, safe names/habitat and running-cadence streaming
  across both cache axes. Native tours check marsh/levee contrast, actual popups,
  map isolation, cached walking and cold save reloads. This is static bounded
  floodplain morphology, not deposition history, seasonal flooding, groundwater
  flow, cut-off lakes or distributary deltas.
  Detailed map painting shares a budget of eight water-preparation steps per
  frame across all pixels. This replaces the previous one-step cold-pixel stall,
  retaining bounded work and responsive menu input. Pixel-for-pixel native image
  comparisons verify that batching changes preparation timing, not final colors
  or exploration state.
  Generation 26 adds two short coastal distributaries at suitable fitted estuary
  mouths. Their canonical split is 1,600 tiles upstream of the sea cut, with
  outlets 512 tiles seaward and 640 tiles to either side. Parent receiving height
  must lie within half a height bin of sea level, keeping both branches on the
  same integer plane. Width follows parent runoff, capped at 48. Both branches
  must pass 17 fixed ground probes: dry lowland root, no lake, ground at most
  sea+12, a sea endpoint, and no sampled return to land after entering sea.
  Both pass or neither is admitted. This is sampled morphological validation,
  not a continuous slope proof, sediment model, tides/salinity or deposited land.
  The parent and existing estuary flare remain intact and own overlapping water.
  Whole short endpoints are retained in neighboring water banks; flag decoding
  preserves the real width. Warm steps still make at most one ground query.
  Four banks grow from 192 to 224 pieces each (2,048 bytes total), covering the
  conservative bound of 128 main plus 96 local pieces. The three validation bytes
  reuse bucket padding; its size stays 68 bytes. Older generations retain their
  original admission caps. No new raw art or journal fields are added.
  Sixth-page Coastal distributary inspection warms the actual branch, bisects its
  bank and validates safe 3x3 collision plus proximity. Location announcements use
  Distributary bank; close atlas strokes include the prepared branch geometry.
  Seven-seed tests check connected centerlines and unchanged macro notes; strict
  camera walks check streaming, with a one-query budget/rejection fixture.
  Native QA visits, labels, maps, cached crossings and cold save reloads cover the
  actual feature. Use a generation-26 or newer world for these channels.
  Generation 27 adds screen-scale lowland relief. A cached 32-tile noise field
  supplies up to ten positive ordinal height units on inland macro heights
  133–159, tapered toward the range ends and capped at absolute elevation 164.
  Lake contexts, sea-level ground and terrain already modified by a special
  uplift/cut are excluded. The same helper feeds hydrology's ground fitting and
  final terrain sampling. Dry non-desert rises of at least three units outside
  river-bank influence become Low hills. One native visual tier follows their
  shape; southern ramps keep summits accessible. These are ordinal morphological
  knolls, not calibrated metres, geology or a physical erosion model.
  A 52-byte noise cache is added; macro notes, water-bank capacities, art glyphs
  and journal size are unchanged. Sand slope roles 128–174 reuse existing sand
  ridge art with separate blocking IDs, preserving walkable dunes. Generation-27
  semantics now follow actual sand floors in savanna patches as well, so their
  banks and slopes do not acquire a false grass fringe.
  Complete groves may occupy low raised surfaces only when the full 3x3 crown and
  its 5x5 semantic halo stay on the same low tier, with at most two height units
  across the crown. Direct and streaming rendering share this validation. The
  ring reads sampled semantics and revisits pending trees within radius three;
  it performs no extra geography sampling for the halo. Cliff/ramp edges stay
  clear; older generations retain the original flat-ground tree policy.
  Eighth-page Lowland hills / ramps and Wooded lowland hills targets require safe
  walking patches plus actual visible contours; the wooded target also requires
  native trees in the camera. Both retain bounded yielding, Retry and cancel.
  Only a new world uses these physical changes. Never retag a saved world.
  Generation 28 reserves two height steps for a waterfall when a southbound
  river reach descends at least six units. Drops of two through five units
  get a single rapid step. The upstream and downstream nodes must both be
  outside lakes and the lower channel must remain above sea level. The
  original river network, save format and freshwater movement rules remain.
  Page eight checks both banks for a dry 3×3 landing with the drop in view.
  Run `python3 dev_scripts/test_atlas.py --case cascades` for fixed seeds
  with and without falls. Run `python3 dev_scripts/test_atlas_emulator.py
  --tour cascades` to check animation, collision and cold Continue at the
  sites found on a new world. The tour can skip absent landmarks.
  Generation 29 adds mountain crossings. A seeded axis in each 64-tile
  square reserves a three-tile-wide strip through ordinary dry mountain
  terraces outside river valleys. The existing pass bit opens cliff edges
  without changing elevation or drainage. Original saddles remain in place.
  Page eight's Mountain crossing search requires different endpoint tiers,
  a walkable 3×9 strip and blocking cliffs on both flanks. It checks one
  location per update. This guarantees a local crossing only.
  Run `python3 dev_scripts/test_atlas.py --case passes` to compare the
  crossings against generation 28 and check streaming across 64 seeds.
  Run `python3 dev_scripts/test_atlas_emulator.py --tour passes` to walk
  across the opening in both directions and verify a cold Continue.
  Generation 30 places cave mouths on dry, south-facing mountain cliffs.
  Candidate columns depend on the seed. The shared renderer checks the
  loaded neighborhood for a lower approach before replacing a blocking
  cliff. Page nine of GEO TP checks the final tile and a clear 3×3 landing.
  The player walks north into the mouth or ladder from its entrance approach.
  The portal remains collision-blocked; only a settled, on-foot player with
  verified directed input can invoke the layer transition. Release Up after
  entry/exit before stepping back; no A press is required.
  Each cave fills one enclosed 20×20 map, including a blocked camera apron.
  The generator joins the entrance and four outer chambers to a central hub
  using cardinal tunnels. Chambers can merge. Each cave has one ladder back
  to its own surface entrance and no links to other caves.
  `VAR_ATLAS_CAVE_ANCHOR` (previously unused 0x40F7) holds zero on the
  surface or one plus the row-major entrance approach index (1–400).
  Surface chunk coordinates remain unchanged underground. The saved local
  coordinates track the player inside. Continue checks the entrance against
  the regenerated terrain and restores a blocked interior position to the
  ladder landing. Older generations ignore the variable. No new save sector
  is involved. The clock advances underground while surface discovery,
  weather, wildlife and GEO TP are suspended. The player World Map now has independent cave-local exploration.
  Run `python3 dev_scripts/test_atlas.py --case caves` for deterministic
  layouts, flood-fill coverage, surface searches and streamed tile checks.
  Run `python3 dev_scripts/test_atlas_emulator.py --tour caves` on a fresh
  game to walk to the farthest open tile, save, cold Continue, walk back,
  climb the ladder and compare the returned surface chunk.
  **Generation 45 entrance framing.** The owner identified the Gen44 mouth
  as a tiny hole drawn on a thin gray cliff ledge. Source-derived Emerald
  examples (Route116 west/east Rusturf Tunnel, Route106 Granite Cave,
  Route114/115 Meteor Falls, Ever Grande Victory Road, and Jagged Pass)
  show connected opaque side faces and a clear arch leading onto a dry
  approach. Regular General art uses 0x09F/0x0A7 (Route106 0x064/0x0A7);
  the more elaborate Jagged Pass volcanic arch is a specialized local
  motif, not a generic cave stamp. The original native tile words,
  opaque glyphs, palette, warp locations and surrounding collision are
  independently verified against source map layouts.
  Use real physical cliff support on both sides of a new entrance, a
  genuinely higher backing surface and a lower walkable approach. A
  connected upper solid row can support the full native two-row arch.
  The first compact implementation was proved in actual native gameplay,
  but looked too squat relative to the source. The follow-up evaluates
  only a supported integral crown immediately above an admitted mouth,
  using the proven same-tier walking detour rule. If the physical
  bypass cannot be proven, fit the native glyphs within the actual
  one-row cliff. Never paint an opaque roof over walkable ground or add
  an isolated decorative boulder. Keep the existing
  directed step-to-enter/exit lifecycle and deterministic interior.
  The new rules are generation-scoped; older cave anchors, geography
  and save behavior remain unchanged. See the dedicated acceptance
  contracts for the placed and rendered results.
  **Gen45 host and native results.** Seven surveyed worlds find a
  genuinely supported, now full-height entrance on their first normal
  Cave GEO search (51–678 steps before the crown pass; final search
  retains those exact mouths). The old selection had unsupported
  single-sided openings. A bounded sampled stencil checks both actual
  solid jambs, higher backing and dry approach; the optional natural or
  safe integral exposed-rock crown uses the same-tier detour rule and
  a four-unit reciprocal ordinal grade bound. The only new blockers
  are individually admitted crown cells directly north of a real framed
  mouth. Independent tests verify 9 such cells over eight 19×19 site
  windows, preserving every old cardinal route by actual dry detours,
  unchanged height/water/semantic/floor, and exclusive crown collision.
  Another physical contract covers 11 actual mouths, eight rejected
  isolated old mouths, ten qualified new crowns, 6,510 direct/row/
  streamed/wrapped geometry comparisons and 336 warm camera steps.
  Sampled and READY decisions agree; mouth publication waits for its
  crown dependencies. Extra frontier work is restricted to the relevant
  seeded cave column; ordinary 7×7 sample render fan is preserved.
  Host history freezes 2,527 local Gen44 terrain cells and actual
  cave-anchor interiors; broader oracle freezes 134,400 historical
  physical tiles through Gen44. 5,184 physical facade mask/material
  fixtures and 16 rounded roof cases prove exact native source words
  and material-matched floors, including deferred neighbors. Original
  0x09F/0x064 plus 0x0A7 arch and 0xE0 rounded exposed upper quarters
  use resident General graphics; brown stone palette3 for grass/sand,
  gray stone palette8 for exposed rock/snow. No palette/VRAM additions.
  The physical dimensions, collision and resource budgets are not
  inferred from a rendered icon.

  Exact final production ROM SHA256
  `596cf0e96214afdad6135ba244225ae9d3f496fe4f70818cd24e8aadc3f194d6`;
  ELF `96fffb485d2f91e4a1384da3ba4169c9ed8c785b72f64fbb51425c12fc4d1606`.
  Two natural mGBA scenes at the same before/after sites:
  - Seed2928217779 mouth (2087191,3191946): full two-row arch with
    one actually exposed rounded corner, seven native lower shoulders
    and one additional upper face. Real 36-step walking approach to
    crown, held input blocked, two-step bypass and exact reverse.
    Cold Continue inside 18.668s, outside 24.545s.
  - Seed1571784640 mouth (2922085,3617562): full arch with both
    exposed upper corners rounded, twelve real native shoulder faces.
    62-step access, held inputs against the crown and its flank,
    safe two-step bypass and exact reverse. Cold Continue inside
    18.919s, outside 24.880s.
  Both pass automatic north-step entry and exit with no A press or
  held-key bounce, exact cave anchor and all 400 surface entries after
  return and cold Continue. Actual screenshots show gray exposed stone
  on these rocky highlands; not every cave is gray. Earlier compact
  candidate also passed playthrough, but was visually too squat, so
  the supported two-row crown was implemented and retested. EWRAM
  258,588/262,144 B (3,556 free), IWRAM 28,760/32,768 B, ROM
  27,082,640/33,554,432 B. No extra linked RAM. Physical GBA remains
  untested. Final exact ROM passed all 276 native smoke receipts,
  29 save completions and 29 cold Continues; additional native dive,
  aquatic, independent underwater wildlife, map and elevated-waterfall
  tours passed. Both historical Gen44 cave tours pass on the final
  disposable generation-marker replay. ARM observer ABI, linked
  500-species roster, historical rock frames, stream frontier, cave
  geometry, original asset provenance and waterfall host regressions pass.
  CI includes the two current and two historical cave-landform tours.
  Existing versions 3 through 29 retain their original
  algorithms, checksums and walkability. Never retag an existing world to add trees
  or upgrade terrain.
  Version 4 also labels connected ocean/sea components using a tagged existing
  node field, without increasing permanent plan storage.
  Restore validates them and the seed. Unknown Atlas formats fail closed.
  Saves from the old engine still need a fresh world. This port's historical version-1 and version-2 journals upgrade in memory on
  Continue, preserving permanent coarse history and exact records as space
  permits; the migrated journal is written on the next Save.
- The original optional recipe cache wrote sectors 28–31. Expansion owns these
  sectors and its per-sector SaveBlock3 extension. The port deliberately uses
  native save blocks and reconstructs terrain from the seed. Do not enable the
  raw-flash backend from the recovery patch.
- `AtlasSaveState` lives in SaveBlock3, subject to the engine's compile-time save
  budget assertion. Historical version 2 uses the same 1456 bytes: lossless row/column
  intervals or exact bitmaps preserve every recorded tile. Up to 130 compact
  chunks fit; highly fragmented coverage fits fewer (at least 25 maximum-size
  entries). It never evicts earlier visits; an update that cannot fit is refused
  without mutation. The map warns when space is low. This is bounded exploration
  persistence, not unlimited planet history. Version 3 retains that fixed allocation with permanent coarse layer history, bounded adaptive exact records and four pins; see [map revamp](MAP_REVAMP.md) for the current policy and migration tests.
- The saved clock advances during overworld simulation, pauses in menus, and
  saturates instead of wrapping. Regional weather is deterministic from
  seed, place, saved time and climate. A longitude-periodic field drifts and blends
  over six-hour epochs, avoiding arbitrary hourly/grid rerolls. Regional macro
  climate drives native rain, snow or fog effects, checked once per unpaused
  overworld second and on map entry. Weather queries never prepare remote detailed
  hydrology. The atlas footer uses the same regional model. This does not implement
  terrain changes or a complete seasons/ecology simulation.
- Physical names derive from connected macro landmasses, water bodies and drainage catchments.
  The local label describes the terrain inside that catchment; individual forests
  and ridges remain contextual descriptors. Bounded volcanic
  cones/calderas, mesas and sinkholes additionally receive a landmark identity from
  their seeded macro site, not their containing render chunk. Their root names are
  deterministic and distinct across site IDs; a cone and its caldera share one
  root. Local labels fit the existing 21-byte buffer. Shoreline priority replaces a bounded
  landmark identity when the local label becomes a bank/coast. Switching landmarks
  in one catchment queues only the changed leaf, with normal debounce/cooldown.
  This identifier lives only in the ephemeral place/tracker; no saved fields,
  world generation, geometry, map fog or journal format change. Native landmark
  tours verify actual owner IDs, visible proper-name labels and cold reloads.
  Lakes additionally retain stage 8's connected equal-level component identity
  in a 1,728-byte packed cardinal forest. Roots use the smallest node ID, with
  longitude wrapping and latitude capped. The existing lake-fitting owner supplies
  that identity on actual lake water and nearby shores; it does not reuse the
  surrounding catchment ID. Different lakes in one catchment can have distinct
  names. Dry shoreline detection still reads only resident terrain semantics.
  This derived index is rebuilt during normal New Game/Continue, never saved;
  it preserves generation-3 through generation-25 geometry and the journal.
  `--tour lakes` verifies a proper-name shore popup and identity after cold reload.
  River names follow the drainage graph: at each confluence the greatest incoming
  runoff continues the mainstem, with the smaller node ID breaking a tie. Other
  incoming branches retain a distinct identity ending at that confluence. Rivers
  end at a receiving lake or the sea; dry outflow reaches take the downstream
  river identity. This is a deterministic naming convention using ordinal runoff,
  not a claim about historical real-world river names or simulated discharge.
  Four-bit owner slots retain each prepared piece's macro source (448 bytes total,
  no RiverPiece/bucket size changes). Read-only bank lookup uses only resident
  geometry, gives the larger river priority at overlaps, and follows the graph
  once for the selected source. It never prepares water, changes LRU order or
  marks discovery. Creek/headwater/distributary descriptors keep their priority.
  Proper river names reuse the existing place/leaf debounce and 21-byte buffer.
  No generation bump or saved fields are needed; supported older saves gain names
  while retaining terrain. `--tour rivers` checks native main/estuary/tributary
  labels, bank travel and identity after cold Continue. Host checks use an
  independent strongest-child oracle across legacy/current worlds, include lake
  outflows and verify that identity queries leave resident buckets untouched.
  Generic forest/ridge labels remain contextual descriptors. Names are seed
  stable, cross chunk boundaries and announce only changed hierarchy levels after
  a debounce/cooldown. This adds no terrain or save identity change.
  Dry riverbanks/lake shores/coasts use nearby prepared terrain semantics, within
  three tiles, without generating geography or changing discovery during the query.
  Regional plateau/valley/ridge descriptions compare an interpolated 400 km
  neighborhood. Valley/ridge axes can slope: their center must fit the opposite
  longitudinal samples, with higher/lower cross-slopes on both sides. Closed pits
  and isolated peaks fail that profile test. A relative ridge need not exceed an
  absolute highland threshold. These descriptions do not carve terrain heights.
  The nine-layer admin atlas exposes this relief classification;
  GEO TP can locate a classified plateau with a safe final 3x3 landing. These are
  annotations of existing geography, not newly carved features or individually
  named components. No generation/save version change is needed. Regional queries
  do not prepare hydrology; map rendering uses a bounded two-pixel budget.
  Ground presentation uses native floor details on high grass/snow and four
  sand variants. Sand behavior/layer matches the engine's original sand floor;
  these details preserve collision/elevation and require no new world version.
  Routes 119 and 120 and Faraway Island Interior use 1,381 General 0x015
  blades. Immediately south are 1,046 more blades, 320 Fortree 0x208 roots
  and 15 secret-base bottoms (0x281–0x283). See also the repair logic in
  `src/fldeff_cut.c`. Ordinary tall grass (General 0x00D) is a separate role.
  Atlas samples reed density every four tiles and interpolates between
  samples on flat wetlands. A small coordinate-based threshold variation
  breaks up straight edges. Sample columns wrap at the longitude seam and
  rows use floor division south and north of zero. Levees stay clear.
  This affects cover in existing saves without changing the world seed,
  wetland boundaries or collision. For shape references, the horizontal
  grass runs on Routes 119 and 120 average about seven tiles including roots.
  Each vertical run reserves its last cell for a walkable Fortree root
  (Atlas 223). Isolated candidates become plain grass. The blade (Atlas 900)
  uses MB_ATLAS_REEDS with the native NORMAL layer. Sprite table 3 puts
  the bottom eight pixels behind BG2 when standing in reeds. Keep the
  full-height long-grass effect separate so the face stays visible.
  Reeds preserve running and cycling without grass encounters or Cut.
  The wetlands emulator tour checks the player sprite table on reed landings.
  Run `python3 dev_scripts/test_atlas.py --case marsh_groups` to check both
  resolution orders and the Pelaval River save location.
  It takes priority over generic coast sand on dry wetland cells.
  Its prepared bank material is green as well, matching the ground floor.
  Sand/grass borders use eight-neighbor semantics and native sand quarters,
  preserving movement/elevation and the native sand behavior. The ring waits for
  the already scheduled stencil; border rendering performs no terrain queries.
  Thirty-one diagonal inner-corner variants reclaim Atlas-only primary roles
  256–286. They supplement the unchanged cardinal catalogue, covering all 47
  canonical eight-neighbor configurations. Four static glyphs append after the
  ice graphics (124/512 total), combining native sand texture with native pond
  inner-corner alpha recolored to the established grass fringe. A 256-byte ROM
  lookup selects the corner using already prepared neighbors; it adds no terrain
  queries, runtime buffers or saved fields. Water and non-green materials continue
  sand, preserving their existing priority. Other layouts keep native General.
  Sand / grass inner corner on inspector page seven validates a safe dry landing
  and an actual corner inside the camera. Bounded searches can require Retry.
  Tests cover all 256 neighborhoods, pixel-exact quadrant selection, safe seeded
  searches, strict streaming and native save/Continue. This changes presentation;
  geographic heights, collision, generation and journal schema remain unchanged.
  Rock/grass and snow/grass boundaries use primary roles 482–496 and 497–511,
  with rounded native cardinal geometry and derived palettes 10/11.
  Each also has 31 diagonal inner-corner variants, reclaiming Atlas-only primary
  roles 192–222 for rock and 224–254 for snow. Four shared transparent grass-mask
  glyphs append after the sand corners (128/512 total). They overlay the original
  rock/snow floor, preserving every interior pixel rather than requantizing its
  texture. The three green-facing materials share one 256-byte ROM topology
  lookup. Existing cardinal words, palettes and prior graphics remain intact.
  The Rock / grass inner corner target is on page seven; Snow / grass inner corner
  is on page eight. Both require a visible corner and safe dry 3x3
  landing. A nearby corner is kept outside the player sprite footprint, with the
  shifted landing revalidated. Snow search can trace up to 128 tiles each way along a real boundary,
  yielding one point per update, and inspects a new camera only when it turns.
  The normal 4096-step bound, cursor Retry and cancellation still apply. The
  inspector adds two temporary coordinates and two cursor entries; no gameplay
  cache or saved field is added. Native tours check both targets, page wrap,
  cached crossings and cold Continue. Complete colored-material pair cornering
  and three-material blending remain future work.

- The Atlas renderer shares a contour stencil across grass, snow, rock,
  sand, dunes and cave walls. Order the neighboring bits N, E, S, W, NE,
  SE, SW, NW. Each quarter sees only the two adjacent sides and their
  shared diagonal. The 256 possible neighborhoods reduce to 47 shapes.
  The compiler sets the material underneath the beveled edge and samples
  the General stone face along the rim. The taller south face gives
  cliffs a consistent light direction. Movement remains a separate choice.
  Cave wall roles 64–110 use solid neighbors as the inside of the contour.
  Roles 111–116 vary clay and rock without mirroring the seams. The cave
  bitmap, ladder position, seed and save format stay unchanged.
- Waterfalls and rapids use a contiguous strip of 16 Atlas secondary
  graphics. The compiler exports its first tile and four animation frames.
  The primary callback queues one 512-byte update every eight frames on
  a tick separate from the native water transfers. Keep static roles out
  of this strip. Bank overlays and freshwater attributes remain independent.
  Regenerate with `python3 dev_scripts/compile_atlas_native.py`. Run
  `python3 tests/atlas/test_native_assets.py` for mask, animation and
  palette checks, then `python3 dev_scripts/test_atlas_emulator.py --tour cascades`
  to exercise the two animation strips in VRAM.
  Interior quarters retain the existing floor art; no graphic tile, height,
  collision or saved-state expansion is needed. Flat material floors wait for
  the already prepared ring stencil, with no terrain query during border rendering.
  Rock connectors retain their floor behavior. Water and other colored materials
  suppress a false green fringe. A fifth GEO TP page bisects real dry material/
  grass transitions and validates an actual edge tile plus the safe 3x3 patch.
  Native QA times cold Continue at the snow boundary and checks cached crossings.
  The 512 secondary metatile slots and previously reclaimed primary roles 384–511
  are occupied; additional catalogues require explicit unused-role/bank planning. These are presentation
  changes; supported worlds retain their existing height and collision rules.
  Fourteen spare roles plus one shared full-water duplicate supply the sand catalogue
  within 512 slots. Rock/sand borders additionally reclaim Atlas-only primary building roles 352–366.
  They use the same native rounded cardinal geometry, textured rock interiors and
  derived secondary palette 12, whose outside color matches the dominant native
  sand floor. Palette 12 participates in the normal terrain weather/time blending.
  This uses no new graphic tiles, saved data, height changes or terrain queries.
  Water/snow continue the rock edge. At three-material junctions, existing green
  outlines retain priority; a complete three-material blend remains future work.
  The sixth entry on the fifth inspector page bisects a real dry rock/sand interval,
  validates the border and checks a safe 3x3 landing. Other layouts keep General's
  original building roles. Rock/snow transitions reclaim primary roles 337–351 and reuse the same rounded
  silhouette with native snow texture outside and actual Cave rock interiors.
  Eleven compiled 4bpp subtiles initially raise graphic use to 68/512; primary/secondary
  catalogue sizes and RAM stay fixed. Previously unused palette-12 entries 1–4
  hold native snow colors, preserving its rock/sand entries 11–15. The selector
  reads existing prepared cardinal semantics and adds no geography queries.
  Green and rock/sand outlines keep priority at mixed junctions. A sixth-page
  Rock / snow inspector validates an actual dry edge and a safe 3x3 landing.
  Native QA checks visible edges, cached walking and cold save reload there.
  Primary roles 382–383 now supply cold-water fragments; roles 367–368 supply leafy understory
  and 369–377 supply the alternate broadleaf crown.
  Snow/sand boundaries additionally reclaim primary roles 322–336 and eleven
  compiled subtiles, bringing graphic use to 79/512 before the alternate canopy. They retain actual
  snow interiors and textured native sand outside. Palette-12 entries 5–8 hold
  native sand shades; all first 68 graphic tiles remain byte-identical. Water,
  green and rock junctions retain their existing priority. A controlled coastal
  terrain fixture verifies the actual temperature boundary and ring/direct
  agreement; six-seed random worlds are not assumed to contain this rare pair.
  There is no dedicated snow/sand inspector entry, and no claim of a native visit
  to a natural cold beach. Native snowline travel/save checks cover the combined
  graphics bank. Diagonal-only notches between colored material pairs and complete
  three-material blends remain future work.
  GEO TP's fourth page finds a real sand/grass boundary by resumable bisection of
  dry ground, rejecting water interruptions and verifying a final safe 3x3 patch.
  Generation-7 forests/jungles/taiga can propose 3x3 groves from the native
  tree catalog. Whole footprints must be suitable, dry, flat and free of terrace
  connectors; incomplete proposals become ordinary grass, never partial canopies.
  Grove proposals leave periodic rows/columns free of tree collision. These are
  ground/cover corridors, not generated roads or a proof that every forest has a
  global route through pre-existing cliffs/water. Direct and ring rendering share
  footprint rules. The ring reads prepared semantics and retries within a two-tile
  radius as cells arrive; it adds no terrain query while rendering a grove.
  The two Atlas broadleaf families use complete 2×3 source groups from
  Rustboro City at (6,55) and (26,26). Both start with General 0x1CE/1CF.
  The first continues with 0x1D4/1D5 and 0x1E4/1E5, the second with
  0x1D6/1D7 and 0x1E6/1E7. Assemble all six pieces before removing grass
  and detached edge pixels and fitting each tree into its 3×3 Atlas footprint.
  The compiler reserves graphic tiles 616–623 for flowers independently of
  how many distinct tree graphics it produces.
  Warm, moist forest/jungle clearings use a miniature of the complete narrow
  tree at Route 111 (1,134), General 0x00E above 0x016. The foreground from
  0x1EC alone leaves an unfinished crown. Fit the pair into one grass cell
  for roles 367–368, preserving horizontal mirroring, normal walking behavior
  and the NORMAL foreground layer. `tests/atlas/test_native_assets.py`
  reconstructs both groves and both miniature variants to check the margins,
  crown, trunk and connectivity after compilation.
  Coordinate hashing selects sparse clumps, with denser cover in the existing
  96-tile cover field; variant bits are independent of the density bits. Only
  plain grass floors qualify, preserving complete grove proposals, tall grass,
  material edges and protected connectors. This changes artwork without
  changing terrain height, collision or save fields. This presentation update applies
  to supported existing saves. `--tour forests` checks actual visible plants,
  complete trees, cached movement and exact forest save/Continue terrain. Host
  checks cover biome/climate gates, hardware attributes, independent variants,
  world wrap and strict direct/ring agreement through real forest regions.
  This does not implement new tree species, canopy walk-under collision,
  waterfall animation or the reference image's overall art direction.
  Existing flower sites gain climate colors: temperature at least 160 and soil
  moisture at least 155 select purple blooms; temperature at least 150 with
  moisture below 155 selects gold. Other mild/moist sites retain native flowers.
  Site density, protected cover and walkability are unchanged. Primary roles
  378–381 reuse native General 0x004 geometry and grass, reindexed to audited
  unused palette 10/11 entries 1–9. Cliff/snow entries 11–15 and UI palettes
  13–15 stay intact. Two reserved four-tile strips bring use to 112/512. Three original General
  flower animation frames are reindexed at compile time; mirrored plants run
  half a cycle apart in the same 0,1,0,2 sequence. An Atlas-only General callback
  retains the native water/shore/flower schedule and queues two 128-byte VBlank
  transfers every sixteen frames, reusing the native counter/buffer. No animation
  RAM is added. The strips are excluded from static deduplication and asset tests
  reject other terrain references into their mutable glyph range. Host checks
  compile the live callback bodies with a recording DMA adapter over all 256
  counter values. Native checks observe 80 consecutive VRAM states per visit,
  verify both phases against live native/ROM frames, keep adjacent glyphs intact
  and confirm that water continues animating.
  Pixel-level asset tests verify leaf/grass colors and allocation separation.
  Seventh-page Warm flowering clearing and separate purple/gold targets search
  real final flower tiles and land
  two tiles west, with a safe 3x3 patch, keeping blooms visible beside the player.
  Search remains bounded/cancellable. L/R jumps inspector pages, wrapping and
  clamping the final partial page; arrows retain item navigation. Native QA checks
  page wrap, visible blooms, cached travel and cold Continue. Host checks cover
  climate gates, both variants, native mild flowers and streaming in three seeds.
  No world/save generation change is required; this is visual flora, not seasonal
  ecology or flowering simulation.
  Sparse ice fragments decorate sea and lake cells below ordinal temperature 65,
  using a periodic seed hash at one site in 32. Rivers are excluded. The renderer
  retains fragments only in fully surrounded water; all shoreline masks keep their
  normal banks. Atlas-only primary roles 382–383 preserve native fresh/sea water
  behaviors and animated water bottoms, with a recolored General 0x13B foreground
  in the existing snow palette. Eight static glyphs bring use to 120/512 and remain
  outside the mutable bloom range. Water collision and elevation are unchanged;
  this is decorative surface ice, not freezing, walkable ice or seasonal physics.
  The seventh-page Cold sea / surface ice target validates a dry 3x3 landing and
  an actual fragment inside the camera. Searches yield and retain the bounded
  retry/cancel behavior. No generation or save schema change is required.
  Two native flowering ground tiles decorate suitable mild/moist clearings without
  changing collision, elevation or normal-ground behavior. They retain native
  animation references and fill the remaining two secondary metatile slots (512/512); future
  catalog expansion needs reuse/bank planning, not an out-of-range tile index.
- The player map reveals exact terrain only for genuinely observed tiles; high zoom also shows neutral coarse coastline outlines and coarse history. Admin-map
  reads never mark discovery. L+SELECT toggles debug admin; START cycles nine diagnostic layers in admin view.
  Distant admin pixels summarize macro notes; close views use final terrain, with
  resumable water preparation and bounded sampling work to preserve input response.
  Large terrain/elevation/basin views overlay major macro drainage paths with a
  bounded node budget; player fog never uses that global overlay.
  GEO TP also verifies real forest/desert/tundra/wetland destinations and 3x3 final
  collision before travel. Developer teleport is not normal traversal.
- Atlas reserves the upper 55,296 bytes of Expansion's existing 115,968-byte
  heap while its world is active. Native allocation then uses the lower 60,672
  bytes. Save relocation is compile-time checked against that boundary; the
  complete heap remains available outside Atlas scenes. The reservation begins
  only after the previous UI releases its allocations. Do not enter modes using
  fixed upper-heap scratch (such as contests) while Atlas owns that region. Check
  linker EWRAM/IWRAM/ROM totals and emulator allocations after changing budgets.
  Host sanitizers cannot establish ARM memory safety or frame performance.

## Branches, continuity and research

Use `master` as the single active branch. Direct commits are authorized by the
owner after checks. A short local worktree is useful for risky research; merge only
reviewed changes and remove the worktree. Avoid standing experiment branches.
A commit message should state behavior, checks actually run, and remaining limits.
Use Git history for decisions rather than a second taskboard or daily diary.

Reference research considered the bounded reading route and source/evidence
separation in `despairarc000/dgunmod`'s development workspace, and onboarding in
`despairarc000/pokeemerald-expansion`. Their separate status catalogs, gameplay
rules and branch policies were not imported. Atlas uses this short guide, the
vision and source searches because its source is directly available.

Before implementing further vision, trace the current call graph and choose an
observable vertical slice. Larger ecology, trust, terrain alteration, caves,
legendaries, evolution, survival and shared-world play need real integration and
acceptance tests. Design questions explicitly left open in FULL_PLAN remain open;
a mock, debug screen or document does not finish them.

### Generation 34 mountain grades

The mountain profile returns the original terrace and pass flags, plus an
optional local height. Zero means the caller should use geographic elevation.
The local height feeds the tile stencil, grade animation and local relief map.
It leaves the global climate and drainage inputs unchanged. The existing
climbing system reads one grade per four height units on matched materials.
Cliffs retain their blocking masks, and terrain types handled before ordinary
mountains keep their dedicated profiles.

Compare the same seed and window, then verify the movement contracts.

```sh
python3 dev_scripts/atlas_preview.py 0 32978464 3617288 --width 48 --height 48 --generations 33 34
python3 dev_scripts/test_atlas.py --case ascent34 --case slopes --case passes
python3 dev_scripts/test_atlas_emulator.py --tour passes
```

### Planetary biome survey

Run `python3 dev_scripts/atlas_survey.py 0` with the host preview dependencies
and DejaVu Sans installed. Replace 0 with a decimal world seed. The default
is generation 34. Use `--generation 33` or `--generation 32` for older worlds.
Output under `build/atlas-survey/g<generation>/<seed>/` includes the
paired generation 32 and 33 maps in `comparison.png`, the
96 × 48 planner nodes in row-major order in `plan.csv`, the 256 × 128 grid, a
4,096-point equator transect, site coordinates and native preview panels.
Each survey point represents the center of an equal-sized rectangle in tile
coordinates. The grid can miss islands and narrow rivers. Shares describe
sample counts, not spherical surface area. One selected window per biome
illustrates local terrain and does not measure its full variety.

Planner heights, rainfall, humidity and runoff are internal units. Land
begins at 121. The mountain inspector uses a candidate threshold of 195.
Follow the parent node east or west across the map seam when tracing drainage.
Sea nodes point to themselves. The local terrain renderer adds detail after
planning, so a highland node does not guarantee a cliff at every tile.

Generation 33 widens uplift belts and varies shelf and basin depths. The wind
solver retains more vapor in moist belts. Only local rainfall is reduced by
the runoff loss term. Incoming discharge remains subject to the existing
16-bit saturation limit. No new save fields or planner stages were added.

Run the paired regression checks with
`python3 dev_scripts/test_atlas.py --case planet33 --case ocean33 --case rain33 --case drain33 --case opening`.
After an ARM build, `python3 dev_scripts/test_atlas_emulator.py --tour planet`
checks the generation and land quota and visits coasts, highlands and river outlets.
The planet test compares the largest four-connected group at height 195+
on 64 seeds, wrapping longitude only. The opening test looks for a walkable
exit from an 81 × 81 window and replays the route in both directions.

Generation 32 seed 0 shows overlap between jungle and forest, and between sandy savanna
and desert. Mirrored leaves and dry tufts each use one secondary graphic.
The stream records a two-bit accent per sampled slot (601 bytes before alignment).
Check the
camera against the preview with `python3 dev_scripts/test_atlas.py --case biome_art`.

Open `tools/atlas-preview/travel.html` locally to compare hypothetical map
travel with normal step cadence. The seed 0 equator presets use the measured
water fractions for generations 32 and 33. It does not test route connectivity. Mount speeds are proposals
in world tiles per second. A future map mode should advance coordinates and
check destinations separately from local walking and rendering.
