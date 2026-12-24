# Earth geography, Emerald terrain presentation (December 24, 2026)

The user wants natural, rich, non-sparse terrain using the visual grammar of
Pokemon maps at playable scale, with physically coherent Earth-inspired
geography at world scale. The supplied visual reference has layered shaded
cliff faces beneath raised ground, overlapping canopy and trunks, coherent
vegetation pockets, flowers, and a pool with readable water transitions.
A field of thin dotted contours and scattered crystals is not the target.
Preserve the distinction between decoration and physical geometry.

## Source art and existing mechanisms

Audit inspected actual stock General, Fallarbor, Lavaridge, Mt. Pyre and
ocean-area tiles and source map layouts, not invented role definitions.
Original Route 114/115, Mt. Chimney, Jagged Pass and Mt. Pyre use continuous
wide rocky faces with contrasting tops/sides, rock motifs, trees and designed
navigation; complete role groups are important. Stock General 0x79/0x7C
supply vertical rock textures, 0x7B/0x7D side motifs; 0xE0/E1/E2 contain
complete boulder foregrounds. Original Route 124/126/128 use General dark
water 0x14E/14F, normal ocean 0x170, shallow water 0x19E and neighboring
boundary art. The implementation uses the repository's existing
source-derived assets through the regenerating native art compiler.

## First visual pass, no physical generation change

- Replace overly thin mountain bevels with wider native-derived face/
  shoulder quadrants, using the **existing** canonical 47 adjacency masks.
  New fronts read as a thick south-facing rock surface, sides get
  orientation-specific shading, while cave/sand/dune art and all original
  collision/role words remain intact. Ordinary grass/rock/snow cliff
  families use these graphics; no extra blocked tile, height or step
  is introduced.
- Replace blue crystal-like rocky floor stamps with two complete miniature
  native boulders using gray rock shades. Their existing passive placement
  continues; no new obstacle or harvest site.
- Generation-34 highland dry grass, rock and snow within a physical
  same-tier height stencil use broader low-contrast slope shading instead
  of stark bright dotted edges. The old quantization, masks, grade policy,
  lowland slopes, entrances, sand and earlier generations' slope overlays
  remain. Native terrain height and collision do not change.
- Forests retain complete actual blocked crown groups. Add denser ground
  cover near resolved crowns only, using single small leafy/fungal accents
  and whole existing green shrub pairs, with coherent patch density and
  directional placement. No added collision, raw tree proposal fragment,
  blocked route, or change to open meadow density. Preserve slope/riverbank
  flower priority.
- Surface water uses three visual bands from the existing bounded ready-ring
  distance to shore: shallow 1–2 tiles, diveable open 3–5, broad water >=6.
  Threshold 3 is the actual minimum dive distance; >=6 is the existing
  basin-depth query threshold, **not a new bathymetry model**. Only deeper
  sides use connected cardinal/diagonal feathered quarters. Native animated
  water palettes/phase and original bank/foreground words remain. Stale,
  pending, non-water, ice, cascades and fords are not granted a visual
  depth category; underwater view and actual meter/depth remain unchanged.
  Surface rendering has no new Plan sampling, extra cache array or terrain
  mutation. Ready-ring distance uses equivalent precomputed circular
  indexes and bounded probes.
- No additional metatile IDs, palette slots or persistent RAM. Art compiler
  appends 63 secondary graphics to the previous 438, total 501/512; 11
  remaining. New IDs: mountain faces 950–975, water transitions 976–983,
  scree 984–985, highland shade 986–1012. 8 native-phase animated depth
  frames copy eight 4bpp tiles (256 bytes) per native water phase.
  Generated source and manifest are reproducible. Source inputs unchanged.

This is a presentation improvement for existing and new worlds, not a
generation version bump or claim that cliff faces are now 3D volumes.
Climbing, flight, physical tree heights and player clearance still require
actual shared properties; visuals alone are no new traversal permission.

## Mountain morphology (generation 35)

The thin repeated straight terrace bands were partly presentation, but
partly geometry. The generation-35 local relief morphology pass addresses this: preserve <=34 exactly, keep macro climate/drainage and
special landforms, derive locally warped mountain ridge/shoulder shape,
continuous height and terrace tiers from the same bounded deterministic
profile. Design winding ridges, different terrace widths and real steep
rock faces occupying the physically blocked terrain. Preserve pass/valley
connectivity, complete biome vegetation, world wrapping, reliable landing
search, and matched collision and grade. A taller multi-metatile cliff
must correspond to actual height/occlusion/blocked footprint rather than
painting a fake wall over navigable ground; exhaustively validate native
tile/graphics budgets before changing morphology. Do not substitute noise
or random isolated fragments for geological shape. Natural denser canopy
placement likewise changes real collision and belongs in a new generation
with connectivity validation, not the old-world presentation pass.

## Validation

Host tests freeze the released pre-change physical observations across
all 32 historical versions (3–34), 102,400 samples at eight fixed native,
habitat and seam sites: actual geography, physical entries, behavior,
depth, grade, direct/streaming and checksums (not art IDs). 275,520 old
and optimized water perimeter comparisons preserved wrap/apron/pending
and independent actual/synthetic depth and ford behavior; all native
quarter masks and animated depth frames are checked for seams and source
pixels. Slope presentation tests compare 527,680 synthetic cases and
actual 1,522 new ready-map quarters (169 grass, 1,219 rock, 134 snow),
preserving the physical grade and lowland transitions. Existing mountain
crossing, lowland grade, swim and ford suites passed. Four matched
forest samples retained 1,536 exact native entries; forest-edge coverage
improved from 46/195 to 115/195 eligible samples, 386 meadow outcomes
unchanged.

Host-rendered contact sheets are source/preview evidence only. Native
mGBA before and after on actual seeded paths, real hardware tilemap
graphics, collision and swimming/diving are final qualification, distinct
from physical handheld tests.

### Native verification receipt

Exact before ROM reconstructed from original source/object inputs:
`5e963e966cec3cc3065716c8d324a5ea184c36cc61157a3db0ab10c9689014b6`,
ELF `7dd3db7eb72852680fe8368a3c0cbe31ae178b9e5d80610f1a0a7edf2951c17a`.
After art/stream/camera changes: ROM
`a1e6b11e37f64bd8481bd0894d4000d5335ccb62aad605c5e0d17bde02c25627`.
Both normal input terrain tours passed on the before and after ROMs; six
land scenes and shallow-water scene match position, native tile entries,
semantic and physics hashes exactly. Deep and underwater scenes were
one tile apart due to native frame timing but have identical physical and
semantic hashes and six-tile bank distance; do not treat their screen
coordinates as matched comparisons. Actual hardware tilemap/buffer hashes
matched per settled scene. Native mountain/cliff tile 422 blocked walking;
rocky ridge had 82 new mountain words, 213 highland words, 24 scree words.
Dense grove used 31 complete shrub pairs, wooded slope six. Navigation
crossed cached chunk boundaries without a synchronous miss. Actual water
hardware included 136/160/288 shallow/open/broad words and 64 transition
words at the matched shallow scene, with animation frame bytes matched
against linked art. Native dive, safe automatic ascent and shallow dive
refusal passed; shallow ascent took 86 movement frames (before 106).

A focused underwater regression originally read 40 stale bed words during
mid-redraw at the surface (and 72 on breath expiry). Naturally advancing
CPU/display frames proved exactly two frames of remaining buffer rendering,
then no stale words. `sBedVisible` now publishes **completed** background
buffer only after `DrawWholeMapView`; observer verifies exact completed
RAM and hardware BG2/BG3 occupancy, with bounded waits when redraw/DMA
publication is in progress. The existing layer/identity checks remain.
Final ROM `b61770900052da7f202bf8ed3d88b48f4c48afd594256e02038da4ffddfadff5`,
ELF `6461b292b7ed8d0db9ae76666dcb7790bbfb717abb74ce50bbaf030675a4ad28`.
Both exact final underwater and dive tours passed. Manual surface and
breath expiry wait two redraw frames plus one VBlank publication; RAM and
hardware have exactly zero underwater floor/detail words on surface. No
additional linked RAM. Native EWRAM 258,072/262,144 (4,072 free), IWRAM
28,752/32,768; ROM 27,014,136/33,554,432 (+4,104 vs prior). The linked
roster remains 500 and no physical handheld was tested.

Actual Stantler mounted route on the pre-marker after ROM needed a refreshed
natural observer approach (same birth, changed boarding due native timing):
three earned greetings, 16 normal riding steps, four sustained steps,
both chunk axes, same resident/presentation, retained territory and cold
Continue passed. No spawn or movement policy adjustment for the test.
The full fixed-RTC broad smoke passed all 29 saves on that pre-marker ROM.
The final visual matched tours and focused native checks are separate
receipts; see final verification below. CI includes both terrain visual
tours and underwater regression.

Final exact marker-enabled ROM passed both optimized normal-input terrain
tours and the natural Stantler transport tour. All nine terrain screenshot
PPMs matched the preceding after-art run byte-for-byte, and matched
before/after comparison images were generated from the final binary.
All nine previous focused habitat, aquatic, population and map-revamp tours
passed; underwater and dive separate tours passed as above. The targeted
host surface-depth, highland, ascent, lowland-slope and grove tests also
passed with current sources. The full exact final broad replay is separate
from the completed pre-marker broad run. No change to immutable historical
vision documents; provenance verification passed.

### Final broad native replay (completed)

The exact final ROM `b61770900052da7f202bf8ed3d88b48f4c48afd594256e02038da4ffddfadff5`
passed the full fixed-RTC native smoke (`--smoke-rtc=1744718435000`, exit 0),
including all 29 save/Continue operations. Cave discovery pressure preserved
permanent histories and removed only the oldest 23-byte surface detail record
when the 967-byte journal required space (964 − 36 + 40 = 968); all 40
new exact writes succeeded. Final taiga observation counted 198 blocked tree
tiles and 204 conifer foreground quadrants. Cold Continue completed in
22.084 seconds in the observer wall-clock measurement. No source changes
were needed after this replay. Physical handheld validation remains open.

### Generation 35 terrain and cave contract

The 60 numbered native location survey and stock Emerald layout review
identified thin fence-like mountain boundaries, disconnected-looking
terrain transitions, a mismatched square cave opening, and misleading
physical roles. This batch addresses ordinary dry mountains, visible
terraces, and cave thresholds; it does not claim complete topographic,
waterfall, underwater, or vegetation polish.

- Ordinary dry hills/mountains with the standard valley profile now use
  one deterministic local height field: a warped 128-tile ridge, a sheared
  20-tile scree field sampled at doubled frequency, broad 1024-tile
  support and a shallow saddle taper. Height and tiers share the same
  score. The threshold run is 48/88/132. Preserve three-wide authored
  pass corridors and the pre-existing hydrology, macro geographic
  height, protected landforms and prior generation 3–34 geometry. No new
  same-tier blocking invented from visual art.
- Updated Mountain GEO location selection to require actual visible
  cliffs and walkable raised shoulders, rather than the old pass detail
  stamp. Safe landing checks and actual cliff evidence remain. Ridge and
  foothill searches use the current profile.
- Camera-only cave entrance uses the exact material and cliff contour
  reconstructed from the ready 3×3 semantic ring, with four contiguous
  native-derived charcoal aperture quarters. The existing blocked mouth
  entry, anchor and neighboring collision remain. Reuses native grass,
  rock and snow palettes without new metatile IDs, four new glyphs
  (505/512 secondary graphics). Missing/stale stencil refuses composition.
- A settled, on-foot northward movement intent at the exact verified
  mouth/ladder triggers the existing map reload/return. A is no longer
  required. A session latch prevents immediate reverse entry on held Up
  during load, and is rearmed only on direction release/change. Applies
  to all cave-capable saved worlds; geometry and persistent cave anchor
  encoding are unchanged. UI hints and GEO label updated.
- Independent historical validation: 32 versions ×4 seeds ×6 windows
  ×99 cells = 76,032 sampled tiles with direct/stream equivalence,
  unchanged packed entries, terrain/semantics/geographic/grade
  fingerprints. Gen30–34 also check 142,800 cave-map packed tiles.
  Prior fixed 102,400-tile visual-geometry fingerprint remains unchanged.
- Final host generation35 morphology suite: 196,608 local profiles,
  129,780 changed tier samples and turning boundary cells 2,682→22,260;
  all three synthetic tier0→3 traversal graphs connected; 368,640
  seed seam/envelope comparisons, 120,000 distributed neighbor pairs
  with no >1 tier jump and max adjacent surface change8, 43,394
  protected profiles exact. Ten sampled real windows preserve macro,
  water/depth, direct/stream/seam parity; eight actual GEO crossings,
  450 reversible grades incl 96 cross-tier; 12/12 Mountain GEO
  searches across three seeds succeed. Cave art checks include actual
  native source-derived aperture pixels and 24 real old/new mouths.
- At matched 48×48 host terrain windows, rocky cliff entries 131→249,
  longest straight run 17→9; green cliffs45→127; snowy cliffs143→437.
  All 9,216 geographic elevations and landforms sampled exact.
  Additional blocked steep faces create some enclosed scenic pockets;
  not every portion of the terrain has a demonstrated walking route.
  Green window has all 1,898 walkable cells connected; largest rocky
  component1782/2050 and snowy1338/1865. The preserved authored passes
  and walking contracts are verified, universal connectivity is not.
- New-game generation is selected by a bounded readonly ROM value
  defaulting to35; old save schema unchanged. Historical native witnesses
  use an explicit disposable ROM copy, byte-verified against linked
  ELF then patching only this single value to34. Production remains35,
  current native tests exercise gen35 independently, and generation
  selection/persistence is asserted. Do not use historical fixtures as
  evidence of new terrain.

Remaining work: thicker connected high/low cliff surfaces and biome
materials at narrower scales, coherent forest and ground cover edge
transitions; correct shallow dune grades/wildlife slope behavior and
cascade bank fallback semantics; animated waterfall and rippling rapids
with actual connected elevations; layer-aware underwater relief/objects.
The user's 60-site visual audit guides these follow-up batches.

#### Generation35 native verification receipt

Final ARM ROM `2a090f8a9f42e9a1f648b49901ab9a9fd963f096563fd14dec9aa63046efac2a`,
ELF `2894952925cb45cbc382be1c5690cc30a2e0d317623c6c23729d5dbeb10348b4`.
Linked EWRAM 258,072 / 262,144 (4,072 bytes free, unchanged);
IWRAM 28,760 / 32,768 (+8); ROM 27,015,856 / 33,554,432 (+1,720).
Readonly generation selector 35 and the four linked cave graphic words
verified; no new save fields. Linked roster verification: 428 land,
72 aquatic, 500 total, intact volcanic eligibility and native path.

Current35 native mountain-cave-visual pass, fixed seed 2928217779:
three actual stock GEO views (cliffs20/30/11, raised cells117/117/105);
actual terrain tile400 blocks held movement. Native rocky and grassy
cave masks2 and0, matched cliff bases400/962. For both, hardware and
software BG1/2/3 complete aperture and exact linked glyph bytes match.
Northward ordinary input enters and exits, A does not, held north does
not bounce. Distinct cave coordinates incl grassy mouth
(38405163,4043116); exact saved anchor and 400 surface entries restored
on both trips, save/cold Continue 18.568 emulated GBA seconds.
Historical34 isolated one-byte readonly New Game selector replay on
the same exact final engine: old natural mouth (1669737,3191937),
123 reachable interior tiles, 22-step far-room walk, cave archive/map,
save/Continue and exact exit; old/new native facade images matched at
same location. The A-to-enter behavior intentionally changes across all
cave-capable generations while physical geometry/save identity is kept.

Historical34 independent native habitat-sand, habitat-penguin,
habitat-woodland, river-marill, roster500-water, habitat-volcano,
terrain-land-visual and terrain-water-visual passed. Actual production35
aquatic, underwater, dive and map-revamp passed. Targeted ascent34,
highland slopes, slopes, passes, caves, tile rules, surface depth, swim,
transport terrain, mountain35, cave_art, visual_geometry, plan_storage
and planet33 host contracts passed. Historical native observer fixture
uses the confirmed production35 ROM/ELF pair with exactly one readonly
byte changed and asserts historical generation34 on startup and Continue.
No physical handheld test claimed.

Historical34 natural Stantler transportation also passed. Same recorded
birth (4591862,3617472) boarded at a newly observed (4591865,3617473)
following three ordinary earned greetings; prior observer enumerated three
boarding positions so rejected this new timing outcome. The test route now
contains the two additional verified dry rock-floor west steps, retaining
all identity, native step and seam assertions. 18 ordinary riding strides,
four sustained south steps, both chunk axes, same carrier/resident,
safe dismount and retained anchor (4591859,3617482), cold Continue21.079s
passed; no gameplay policy was changed to accommodate the observer.

Exact production35 broad fixed-RTC smoke (`--smoke-rtc=1744718435000`)
passed exit0: 276 PASS markers, 41 native physical GEO inspection receipts,
all 29 save/Continue checkpoints; world readiness22.653s (1353 emulated
GBA frames) and initial Continue21.665s (1294). Mountain crossings both
directions, original stream/physical checks, cave normal movement,
far path24 steps/135 reachable cells, 45 exact cave discovery writes,
capacity-necessary oldest surface detail eviction23 bytes, unchanged
permanent histories, cold cave Continue18.769s and exact surface return.
The fixed seed now runs in CI, alongside the explicit historical34
witnesses and current35 mountain-cave visual tour.

## Ground ecotones, solid obstacles and dune grades (generation 36)

The previous fixed 60-site survey identified abrupt material boundaries,
similar-looking cliff and vegetation roles, and decorative-looking terrain
whose movement properties were difficult to predict. This pass keeps the
continental plan, climate/biome identity, drainage, height model and cave
anchor generation. Generation 36 changes local physical placement;
existing saves retain their selected generation rather than silently
regenerating the surface.

- Dry cover at plausible desert/grass and snow/grass boundaries varies
  coherently using the existing smooth deterministic local fields. On
  upper moist sandy beaches, native grass extends irregularly down toward
  sand; low beaches, water, dunes and protected terrain retain their
  geography. The prepared neighborhood selects the native material-edge
  and corner art. This is local cover, not a second ecological classifier.
- Scree and snow-line thresholds follow a local deterministic field on
  ordinary uplift, retaining actual cliff/pass geometry. Solid rock and
  grass-ground boulders reuse existing native complete-object artwork in
  two previously unassigned primary metatile roles. These are physical
  obstacles, not camera overlays; a bounded local dry clearance stencil
  protects navigable bypasses. Small stones and understory details remain
  intentionally walkable. Existing crown, cliff and cave collision
  contracts remain independent.
- Dune trough and crest grades use signed local sampled height differences
  for ordinary on-foot traversal. Terrain grade is shared with transport
  readout; neither a visual ridge nor unsupported special artwork alone
  establishes a legal slope. Wildlife and mounted traversal retain their
  conservative native movement contracts; new slope animation/clearance
  support is not implied by adding terrain-grade semantics.
- Match current-generation art against true native hardware BG layers and
  entry collision, distinguishing the prepared host selector from actual
  gameplay. Historical 34/35 observers explicitly replay the verified
  disposable ROM's readonly new-game marker; production selects 36.

Known limitations: This is not a wall-height, cliff-climbing or underwater
geometry overhaul. Rapids and waterfall bank semantics remain a separate
hydraulic presentation/collision batch. Existing native and roaming wildlife
reject verified nonzero grades rather than pretending to support player
climb animation (AtlasField_Legal, AtlasField_ClearLane, PermitStep).
In a surveyed 20x20 dune window at seed 2928217779 (8766086,-2341302),
all 400 cells remain dry/physically walkable; 32 nonzero-grade cardinal
contacts now limit the largest conservative NPC component to 232 cells
instead of 400, an explicit limitation of the current NPC motion adapter.

#### Generation36 host and link receipt

Exact linked ROM SHA256
`0bcd507b18434906c4aae7486817110c2b993763da17dd7e166f843f1b71b94a`,
ELF `e0cdb79df7339d747ddb898e7291826d74602e38750d4cdd555e9fe7cd41b67c`.
EWRAM 258,072 / 262,144 (4,072 free, unchanged), IWRAM 28,760 /
32,768 (unchanged), ROM 27,020,112 / 33,554,432 (+4,256). No save
layout fields or additional graphics/palette slots; 505/512 secondary
graphics. Two unused primary roles 255/287 now have complete foreground
and blocked packed entry. Existing tree selection was factored into the
same pure crown-proposal function; a conservative maximum-density
3x3 candidate test prevents meadow boulders overlapping possible groves,
independent of ring render order. The real seed0 taiga boundary conflict
(6679152,-7501135) is now passable meadow with the adjacent native crown
unchanged. No additional terrain sampling or persistent cache.

Final combined sanitizer wrapper passed: visual_geometry, terrain36,
ground_ecotone, boulders, transport_terrain, grove_spacing and tile_rules,
plus byte-exact native asset regeneration, native script lookup and
emulator lock. 105,600 historical physical tiles across versions 3–35,
8,800 additional exact gen35 native entries/semantics/grades from the
immutable released source, and 8,800 gen36 direct/row/stream samples:
206 changed materials, 327 art changes, exactly two newly blocked boulders,
207 directional grade changes, intact macro/habitat checksums, height,
relief, cave identity and sampled water/depth/dive/ford (2,887 water,
zero altered swim). 65,536 synthetic margin samples each; 1,800
invalid boulder halo perturbations rejected; three natural solid rock
and meadow boulder locations retain dry detours and stream/rebase parity.
Actual upper beach sample has 692 sand, 508 green including 51 tall-grass
cells, 87 native borders and no wet cells. Dune/transport contract
exercises 1,179,648 synthetic cases plus actual 32 rises/32 falls,
768 level edges and 32 trough/crest contacts.

Independent 5,120 running-cadence stream steps (4 natural sites; 25,600
visible exact direct matches) passed with no frontier waits. Host-only
cold ring CPU measurement (1,000 calls per version, concurrent build
noise) averaged 0.796 ms old, 0.902 ms new; these are not GBA cycles.
At two sampled mountain sites grade-rejecting NPC largest components
shrank 146→52 and 134→103 while player-walkable counts 290/309 were
unchanged. Wildlife mobility is therefore a required follow-up; no claim
of full slope-aware AI. Separate generation35/36 cascade audit across
40,960 actual samples, 10 natural sites, five seeds: all 592 actual
hydraulic proposals (443 waterfall phase tiles, 149 rapids) had unchanged
water mask, material vote, final ID and swim state. Unsupported-mask
hydraulic fallback remains unresolved; this is sampled non-regression,
not universal correctness.

#### Native gameplay receipt

Exact original released generation35 ROM
`2a090f8a9f42e9a1f648b49901ab9a9fd963f096563fd14dec9aa63046efac2a`
and final generation36 ROM above independently passed the key-driven
terrain-transitions tour, seed 2928217779. Both saw all four materials,
two walkable ground borders, coast, solid tree and passive small cover.
At identical dune location (8766085,-2341302), actual native tile
892→469, trough/crest tier4→5, height141→142. Historical stride had
zero lift/no ascent timer. Current native ascent lift -4..1 pixels and
27-tick timer, downhill -1..3 and 16 ticks, exact reverse. Current mixed
material grass→rock grade heights189→192 gives the same actual lift
and return. Matched snowline (421151,8299085) reached the old world by
122 actual dry steps and the new by native GEO travel; physical height
158 remained unchanged, current actual framebuffer differs. Matched
solid rock (14610524,2340492) reached by 53 actual dry steps in both
worlds: old role431 passable with exact reverse; current role255 has
packed flags0x3400, all adjacent BG2 foreground words match the linked
definition and live hardware screen, held East leaves player stationary.
These are actual ordinary input and framebuffer receipts, not mock
terrain or a manually injected actor.

Current generation36 native aquatic movement, independent underwater
layer/return and map-revamp tours also passed; native swim-area cold
Continue 21.699 emulated GBA seconds, identical terrain, position,
seed and discovery. No physical handheld qualification.

The current native broad fixed-RTC smoke also completed exit0 with 276
PASS markers, 42 native physical GEO inspection receipts and all 29
save completion checkpoints. Exact cave entry, 24-step far-room path,
135 reachable open cells, 45 exact discovery writes, capacity-required
27-byte old surface-detail eviction, permanent histories, cold cave
Continue18.802s and surface return passed. Taiga cold Continue22.385s.
A separately verified disposable marker35 replay of the final engine
passed the historical mountain/cave observer: all three original
mountain views, actual blocked cliff, rocky and grassy aperture
materials, hardware metatile/glyph receipts, exact return, save and
Continue without held-key bounce. Linked wildlife roster verification
retained 428 terrestrial and 72 aquatic species (500), 540 memberships
and the five volcanic specialists.

## Hydraulic terrain and waterfall/rapid presentation (generation 37)

The generation-36 survey showed a narrow waterfall stripe and a flat
rapid row. More importantly, some actual cascade bank masks used ordinary
water IDs as a rendering fallback; the ID-only movement check incorrectly
allowed entry at these banks. The new generation changes local hydraulic
geometry and the movement contract together:

- On a fitted south-flowing reach with adequate drop, preserve the owner,
  receiver and macro drainage. Reserve five water rows (lip, three face,
  foam) for a four-unit local descent, or three rows for a two-unit rapid.
  Upstream and downstream ordinary river rows meet the real profile.
  The dry bank fitter reads that same bed level. Local bank heights,
  slopes, and consequent biome labels may change; do not describe the
  entire local valley as unchanged. No new channel path is introduced.
  GEO inspection checks the actual connected phase sequence and
  monotonic elevations before accepting a safe dry landing.
- The river's otherwise-unused packed relief bits now encode lip/face/
  foam/rapid, with dry columns retaining their original grade and pass
  bits. Ready-ring tile identity and semantic role determine entry,
  dive/depth, ford, aquatic admission/roaming and plants. Unknown river
  relief is rejected conservatively. Water that cannot be swum through
  is not falsely classified as land. Continue rejects actual unsafe
  surfaces even where the bank artwork happens to be a normal-water ID.
- Camera flow owns only the lower water plane; the original native bank
  foreground, metatile behavior and collision word remain matched.
  Every unsupported old bank mask uses its exact shoreline silhouette
  with the correct animated phase underneath. The native waterfall and
  rapid animation slots are reused; historical frames remain byte-exact,
  with no extra palette, graphics slot, or persistent RAM. This is
  southward flow only, not a simulated current pushing the player.
- Existing generations 3–36 retain their physical terrain and old
  hydraulic movement policy. The historical native replay uses a
  verified disposable readonly marker, not changes to production
  generation. Future current traversal or climbing needs an explicit
  movement adapter, not merely a changed animation or native forced
  current behavior.

Host geometry probe: 10 real sites across five seeds, 93 valid adjacent
columns; nine identical GEO landings, one opposite bank for the same
reach. Matching 10,240 cells had zero waterform-footprint change, 4,289
local height changes (1,303 fitted dry banks), 401 landform and 258
derived biome changes. Independent 36,000-gen36 and gen37 sample
contract checks exact historical native entries, role/depth/grade, row,
cold-stream and 72,000 wrapped comparisons. All five falls and five
rapids are connected descending sequences; 17 historical bank-fallback
hazards and 28 current bank-fallback hazards observed, the latter
correctly blocked. Current physical phases: 146 lip, 446 face, 148 foam,
445 rapid. 16,577 ordinary wet tiles, no macro, habitat checksum, waterform
or valley footprint changes in the sample; 12,440 bed and 4,910 bank
height entries changed. 4,096 mask/material/phase combinations tested
(3,978 ordinary-art fallback cases), exact native bank foreground/lower
flow words and collision. 24 stale/pending/grafted map refusal tests,
malformed semantic and polar apron checks. 400 warm stream steps across
20 chunk seams, 10,250 exact direct/semantic observations and 7,270 live
hydraulic overlay reads with no frontier wait. Frozen 108,800 historical
physical observations over 34 versions, including generation36
fingerprint 0x247fcfde, passed.

Native-art iteration: original stock waterfall face extraction produced
repeated horizontal scallops in the actual framebuffer. The revised
generation37 flow frames use continuous vertical lanes and animated
descending highlights between a single lip and foam basin, with exact
per-column joins between face rows. Native pond-compatible palette and
existing 16 animated slots are retained. Four animation frames differ;
both 256-frame native animation scheduler schedules preserve old DMA
cadence and other native animations. Byte-exact compiler regeneration
and historical asset hashes pass.

The first integration caught an underwater surface-redraw timing
regression despite correct depth/role logic. The original no-count
implementation exceeded the existing four-frame completion observation
window; diagnostic runs measured eight/seven additional redraw-wait
frames. A counted sampled-hydraulic invariant now allows the original
fast ordinary-water perimeter whenever the current ring has no hydraulic
samples, including pending frontier cells in the count. Sample publication
increments, every ring invalidation decrements, reset/cold load clears.
Independent tests recompute that count across synthetic and warm actual
ring paths. The rare hydraulic ring uses the exact semantic-aware
perimeter; ordinary rings avoid redundant role/ford sampling and retain
the historic direct-window visual bed. Camera scheduling avoids
performing the same ford query again after successful depth shading.
This adds one transient u16 ring counter (alignment increases linked
EWRAM by four bytes), not a new array or saved field.

#### Generation37 final link and native receipts

Final ROM SHA256
`0cb67a737788ccfe8aa4665fdcd4f2e364374ba2bb3e3ddb65be9bfc1cdc4d4c`,
ELF `85ee3cb80511c98fc86ee57487872e54351342a4e8e7e72311ae03f1f027792f`.
Linked EWRAM 258,076 / 262,144 (4,068 bytes free, +4),
IWRAM 28,760 / 32,768 (unchanged), ROM 27,024,128 / 33,554,432
(+4,016). The final fast ordinary-water path passed the original
unchanged four-frame underwater completion assertion. At the same
seed1571784640 and player coordinate (22114232,-5532745), same-life
species129 underwater movement, independent retained resident and
surface return/redive all pass, with safe manual and automatic ascent.
Compared with exact gen36's 2/2 additional observed redraw waits and
one DMA wait, final gen37 had zero additional waits at those
checkpoints, and zero DMA waits. These waits are after the observer's
existing fixed input/settling interval, not total transition latency.
58 transient ownership observations, maximum unresolved two frames.
World readiness22.770 emulated GBA seconds, equal to gen36. No
handheld timing or result claimed.

Native hydraulic comparisons use released gen36 ROM
`0bcd507b18434906c4aae7486817110c2b993763da17dd7e166f843f1b71b94a`
and the actual generated gen37 ROM, seed2928217779. The same waterfall
landing (33412339,-4255968) has three rows with height127→125 in gen36
and five rows 128→124 in gen37. Current 13 connected fall columns
across four actual visits, three rapid columns with rows132→130 and
ordinary upper/lower river pools. Verified actual hardware 512-byte
animation slots match all four linked frames, 68 bank foreground
words, seven ordinary-art hydraulic cells; ordinary water entry and
return remain functional. Held movement against wet waterfall foam
and ordinary-art rapid bank leaves player stationary. Old rapid bank
tile536 at (15042096,3404742) was actually swimmable; current same
world coordinate and exact tile536 now has semantic0x8342 (rapid),
and correctly blocks held input after 50 ordinary native travel
steps (43 swimming) from the current GEO landing. No forced-position
writes or injected gameplay state.

Exact final current37 broad fixed-RTC smoke exit0: 276 PASS markers,
42 physical GEO inspection receipts and 29 successful save completion
checkpoints. Original mountain/cave, river, lake, coastline, bloom,
ice, slopes, discovery and native cold Continue contracts pass; cave
24-step farthest-room movement, all 135 open tiles reachable, 45 exact
discovery writes, 27-byte capacity-required old surface detail eviction,
permanent histories and exact surface return. Current aquatic and
map-revamp native tours exit0, swim-area cold Continue21.648s with
identical terrain, position, seed and discovery. Verified one-byte
historical36 replay from exact final ROM also passed hydraulic visual
tour. Final focused host wrapper (historical geometry, hydraulic37,
surface depth, plan storage, caves, transport terrain, ford, lilies,
polar, frontier, poison recovery and cascades) exit0, plus asset
regeneration and emulator lock. Linked wildlife verification retained
500 species (428 land, 72 aquatic), 540 memberships and five volcanic
specialists. No physical handheld qualification.

Remaining terrain work: independent, readable underwater relief/reef/
kelp/rocks and native layer collision plus safe ascent; then graded
wildlife traversal, actual physical cliff side geometry and travel
capabilities. Fast-water traversal and downstream drift deliberately
remain unimplemented rather than enabling unsafe native current
handlers.

## Rock formations around hydraulic terrain and cave mouths (generation 38)

The owner's correction after seeing the actual generation37 views: the
waterfall and rapid still looked like flat stripes ending at grass, and
the cave appeared like a dark hole rather than part of a rock formation.
Inspect the actual original map data and pixels as the design authority.
Emerald Route119 General/Fortree has a three-cell-wide curtain, with
solid 0x07C/0x0A9/0x1B0/0x091 wall tiles on both flanks through the lip
and face (y25–28), and walkable ground beside the lower foam at y29.
Route132 General/Pacifidlog uses actual rocky shoals and shaped current
strips rather than a second waterfall curtain. Outdoor Route114 mouth
0x261 (8,63) has blocked cliff0x265 at each side and0x259 above, open
approach0x241 below. JaggedPass mouth0x25e (16,18) sits inside rock
mass0x274 with north diagonals0x278/0x27a; its approach0x271 stays open.
These are source-layout observations, not claims of a recreated route.

- Actual hydraulic reach owner and distance from its dry capsule edge
  determine local rock formation, on both banks. The generation38
  waterfall mass tapers from a four-tile-wide central face to two at
  the lip and two short upstream cap rows, with two outer rocky
  shoulders; lower foam and downstream skirt remain walkable. The
  rapid has two-wide central wall, one-wide flanking rows, and tapering
  dry shoulders. Actual fitted dry heights rise by up to six ordinal
  units near the fall and three near the rapid relative to the bed;
  the shoulder is low exposed rock. The bank fitter defers dry rock
  decisions until all water capsules/receiving planes have won, so
  existing wet footprints and hydraulic roles do not become dry rock.
  Local rock checks are bounded to the actual capsule and maximum
  six-tile rock footprint; no additional water/terrain sampling or cache.
- New explicit dry WALL and SHOULDER landforms. Wall uses a raw blocked
  native rock floor marker plus the existing relief tier-six domain;
  render resolves the actual bounded shoreline/height stencil to
  solid native cliff artwork. Even closed interiors render a solid
  native rock cap, not a falsely walkable flat floor. No extra
  serialized semantic bits; shoreline vote sees rock material, not
  grass. The existing native collision flags block both player and
  wildlife. Walkable shoulders use native rock floor, permit ordinary
  suitable resident births (not automatically woodland or sandy coast)
  and classify geographic foothills. The wall itself cannot host births.
- GEO selects a clear dry lower-pool landing (three rows below waterfall
  midpoint) rather than inside new cliff walls; rapid landing shifts
  one tile outward. Validation still checks the same original connected
  water column, actual phases and elevation descent. Existing <=37
  selectors and physical terrain are not altered.
- Cave arch is a thick irregular shaded rock rim with a connected dark
  opening, using native General 0x1B1 rock and aperture pixel motifs
  rather than a bright manufactured border. Four new foreground glyphs
  (1017–1020), existing palette8; older 505
  byte-exact. The current real entrance's rock base is reconstructed
  from the actual ready stencil, native mask and collision unchanged.
  Actual neighboring blocked mountain faces around W/E/N, including
  diagonals, use matching native exposed rock only around verified
  mouths. Do not recolor arbitrary grass, create a fake cliff, or paint
  the open south approach. Existing cave position, interior and
  walk-in/return anchor remain authoritative.

- Where the dry plateau immediately north of a verified mouth has
  sufficient room, add a real solid rock crown. A prepared five-by-five
  native stencil must prove every previously open cardinal route has
  a connected dry same-grade bypass; reject water, passes, vegetation,
  unsuitable relief, existing obstacle candidates and narrow terraces.
  No crown on the south approach. The two additional foreground glyphs
  (1021–1022) reuse palette8; 511/512 secondary glyphs total, all 505
  historical glyphs unchanged. Camera decoration checks for the actual
  blocked boulder and verified mouth immediately south. No new metatile,
  serialized state, or collision-only visual proxy. Narrow cave sites
  retain the existing rock-side treatment instead.
- Controlled comparisons use actual natural-world generation37 and 38
  sites, not handcrafted emulator fixtures. Across five seeds and
  fifteen natural water/cave sites: 54,000 physical samples, 17,013
  unchanged water cells, 122 new blocked rock walls, 147 walkable
  shoulders, four converted cave shoulders and 17 safe solid cap
  placements; all observed old open cardinal routes remain connected.
  112,000 historical physical samples across generations3–37 retain
  their digests. Direct, row, streamed and wrapped outputs agree.
- Native mGBA on both exact released generation37 and generation38
  builds and on the final engine's historical generation37 replay:
  same waterfall/rapid and three cave anchors. Four live hydraulic
  animation frames match linked bytes; held movement cannot enter
  new solid rock banks. Three caves enter/exit by movement without A
  and restore the original 400-cell surface windows. Actual solid
  crown at (2087191,3191945) has verified collision and matching live
  BG1 art; material-zero mouth at (38405163,4043116) has two stone
  shoulders instead of two grass shoulders. Natural caves whose
  narrow approach fails the cap guard retain open routes. Comparison
  images reveal remaining presentation limitation: some rock crowns
  still read as a separate faceted boulder above the rim, rather than
  a completely connected hand-authored arch. Future visual polish
  should improve that continuity without weakening collision checks.
- Linked release candidate SHA256 ROM
  15123fe92466b4e783a032bae0201bed807a5d33c68ed4fc51000ce85eadff83,
  ELF 17bcf750d030b847a8b0e0d8f7031b37a91b4b469bf0bade724ae668028b2936.
  EWRAM 258,076/262,144 (4,068 bytes free); IWRAM 28,760/32,768,
  both unchanged from generation37. ROM 27,029,424/33,554,432
  (+5,296). No new save fields. Linked 500 species verified (428 land,
  72 aquatic), 540 memberships. Focused ASan/UBSan host suites and
  isolated native aquatic, underwater, and map-revamp tours passed
  including layer retention, redive, safe ascent and save/Continue.
  Physical handheld hardware not tested.
- Broad fixed-RTC native smoke: 276 PASS receipts, 42 physical GEO
  location receipts and all 29 save/Continue checkpoints passed. The
  first observer run failed because its original camera window cropped
  the upstream lip from the new lower-pool landing. The revised observer
  inspects the same ready native map up to eight rows upstream, still
  requiring all three fall roles and blocked collision, animation and
  the dry landing; focused cascade and full smoke then passed. Exact
  ROM/ELF unchanged. Dedicated rock-frame tour also verifies connected
  upstream/downstream water columns, not merely the visible pixels.

## Connected native cliff faces and waterfall artwork (generation 39)

Owner's visual correction to generation38: a waterfall is cut through a
continuous rock **wall**, not a small freestanding rock cluster on each
bank. The source visual reference is the actual Route119 and Route114
waterfall, where the original General 0x07C crest, 0x0A9 body and 0x091
foot form linked transverse cliff faces directly adjoining the water.
The native waterfall water is blue with horizontal moving white foam
bands, not the vertically streaked secondary strip introduced in gen37.
Cave mouths should similarly be openings in an existing cliff,
not a boulder sitting separately above the doorway.

- Generation39 retains the same water network, fitted water heights,
  connected five-row waterfall/three-row rapid profile and hazardous
  traversal rules. On both sides of the waterfall, the lip and three
  descending face rows extend into a continuous collision-bearing
  transverse escarpment up to 32 tiles in each direction, proportional
  to channel width. The taper occurs at the far landward ends rather
  than making small decorative contour islands near the actual water.
  The raised upper terrace is walkable ordinary biome floor; the lower
  pool retains an open approach. Rapids use a narrower three-row
  escarpment. GEO inspection chooses dry lower-pool 3x3 approaches.
- The native physical wall proposal is still a blocked rock entry.
  Generation39 dry semantic marker 0xE8 distinguishes this role from
  ordinary coastal cliff 0x68 without adding another bit or cache.
  Terrain movement consumers check collision before pass semantics;
  host tests reject traversal onto every verified new wall.
  The camera only selects original General primary metatile art
  (0x07C crest, 0x0A9 body, 0x091 foot, 0x07B/0x07D terminal
  side faces) after matching the ready physical wall and four ready
  cardinal neighbors. Palette 3 and the original primary glyphs are
  already resident. No new art for wall islands; absent/pending
  ready neighbors fall back to the existing physical wall shape.
- Native General waterfall B3/B9/C1 supply exact animated lower
  plane words: native primary tiles 496..501, mirrored right halves,
  original palette 4, with the existing General callback. The physical
  shoreline's upper plane remains unchanged. The prior 16-slot
  secondary animated strip is preserved byte-exact for historical
  generation through 38 and current rapids. No new waterfall glyphs,
  palette allocations or animation DMA. Do not recolor unrelated
  surrounding pool water globally.
- Generation39 replaces isolated gen38 camera cap boulders with a
  continuous actual blocked cliff face. Existing mountain faces within
  two cells laterally and one row behind are converted to matching
  rock art only if connected by an actual cardinal path through
  existing blocked cliff cells to a verified mouth. Use bounded sampled
  raw/ready ring stencils, never create new blocking cells on the
  surrounding plateau. Shape, solid physical collision, mouth, interior
  and southern walk-in approach remain authoritative. A new mirrored
  top-rim foreground glyph (1023) keeps the existing lip visible above
  the rounded aperture, integrating the rounded stone rim into the
  vertical face; the two lower jambs reuse the generation38 tiles.
  512/512 secondary glyphs occupied, all 511 preceding glyphs byte
  exact. Historical gen38 cap behavior, art and world geometry remain.
- Host qualification: five seeds, fifteen natural terrain regions,
  54,000 exact point/row/stream/wrap comparisons; original 17,013 water
  samples remain exact. 70 wet-edge flank runs (40 fall-side runs with
  20–24 consecutive solid cliff tiles, 30 rapid-side runs with 10–14).
  616 observed solid cliff cells, 2,324 walkable shoulders. All ten
  waterfall/rapid GEO landings retain 3x3 dry clearance. 17 historical
  cap sites restored to their original gen37 open floors, nine new
  connected cave-facing conversions and 28 cover collision deltas
  attributable to complete nearby tree-footprint changes; no unrelated
  dry collision changes. Supplementary eight natural caves span rock,
  grass and snow. 400 warm native-sized stream steps over 20 seams,
  no readiness waits. All 36 historical generation3–38 physical
  fingerprints remain exact across 115,200 samples. Sanitizer and
  native asset-regeneration tests passed. Source art sheets are
  composited reference evidence; actual native mGBA proof follows.
- Exact linked generation39 release candidate SHA256: ROM
  dcdb9e9fd49d8018396d7be140ced4432ccceb58a075a1886bdb6c21144ba8a4,
  ELF cb57e65bab60c52708ffcb932fa2d4c43df36996f4e9df50f109713fef611e5f.
  EWRAM 258,076/262,144 (4,068 free), IWRAM 28,760/32,768,
  both unchanged. ROM 27,032,744/33,554,432 (+3,320 bytes relative
  generation38); no new save fields. Linked 500 species (428 land,
  72 aquatic), 540 memberships, ARM observer ABI check passed.
- Actual same-coordinate native mGBA comparison uses generation39
  and generation38 disposable marker-only replay of the linked engine
  (not another handcrafted map). Waterfall at (33412339,-4255965):
  visible blocked wall count 29 vs 12, continuous ready bank run
  12 vs 4. Rapids at (15042141,3404745): 29 vs 4 and run 11 vs 2.
  Every visible direct wet/dry wall contact is solid; held D-pad
  cannot penetrate the new walls. Exact General linked palette3 and
  palette4, live primary slots496–501 and all four waterfall animation
  frames verified. Actual weather/time tint affects displayed color
  naturally; the linked artwork uses the original blue palette.
  Three natural cave sites enter and exit by sustained walking; exact
  400-cell surface windows restored, former cap site now open, grassy
  cliff shows four matching exposed stone neighbors instead of two.
  The native layer retention, aquatic movement and map-revamp
  save/Continue tours also passed. No physical cartridge qualification.
- Fixed-RTC full native smoke: 276 PASS receipts, 42 physical GEO
  receipts and all 29 save/Continue checkpoints passed. Exact historical
  gen37 rock-frame replay also passed. Both gen38/reference and gen39/current
  linked-terrain visual tours passed again after location banners were
  dismissed using the live map-popup task; five paired gameplay
  comparisons use exact matching world coordinates. All native tests
  used the same verified linked production ROM or its disposable
  one-byte historical New Game replay. The ordinary surrounding pool
  still uses Atlas surface-depth art; current rapids keep the existing
  animation rather than pretending to be a vertical waterfall.

## Structured submerged seabeds and real layer obstacles (generation 40)

The owner asked for organic, readable underwater landscapes rather than
a sparse flat depth tint. Original Emerald source maps Route124/126 use
large connected seaweed beds with open swim corridors and rock islands;
Routes127/128 use contiguous dark depth terraces and no seaweed. Native
0x213 and the 0x206–0x223 wall family are blocked reef surfaces (except
walkable 0x216), while 0x232–0x25F deeper colors are not collision by
themselves. 0x201/0x281 use native animated seaweed source glyphs and
0x2A9 is open substrate. Source-map placement audit found 1,041 seaweed
tiles in cardinally connected clusters, including 167–233-cell groups.
The reference informs procedural shapes, not a copied map.

- A pure, bounded AtlasBed_Classify descriptor combines actual ready
  water membership, waterform, bank distance (1..5), actual cached macro
  ocean floor ordinal and latitude. It produces substrate (sand, silt,
  rock), feature (bare, freshwater eelgrass, marine kelp/coral/reef,
  rock), depth tone and relief. Bilinearly blended sediment avoids
  independently scattered pixels. A canonical 10×10 longitude-periodic
  parcel uses connected overlapping elliptic relief, with a two-tile
  clear perimeter on each side and only a bounded solid rock/reef
  core. Its outer relief is genuinely traversable. Passable plants use
  broader 20×20 irregular connected fields, clipped by real wet
  clearance and rock/reef/coral formations. Warm sunlit marine shelves
  permit coral/reef, cool shelves kelp, freshwater eelgrass, deep sea
  only rock/sediment. Shallows retain clear approaches. The actual
  surface terrain, depth meter and hydraulic exclusion remain exact.
- AtlasStream_BedGeometry, AtlasStream_BedSolid and
  AtlasStream_SubmergedPassable read the same exact ready map/stream
  binding and use the same classifier. Solid status is invariant at
  bank distance>=3; the collision query checks candidate before a
  bounded actual dive-clearance perimeter. Cached macro interpolation
  supplies the sea floor height because surface semantic heights
  correctly store sea level. No surface semantic bits, new arrays,
  hydrology generation during rendering, or persisted bed records.
- Submerged player collision, initial dive admission, live actor
  movement/LOS/admission, loaded detached resident movement, underwater
  resource eligibility and map discovery sight share real solid cores.
  Surface strokes and movement are unchanged; no collision imposed on
  decoration, plants, low shoulders, or shallow escape. A solid tile
  cannot be entered by a submerged player or used as a new dive point.
  Manual and air-expiry ascent always succeed, and approaching shallow
  water still auto-surfaces. Distant unobserved residents keep existing
  statistical/trail simulation rather than querying distant bed geometry
  every frame. Existing resource diets/food identities are not rewritten.
- Gen40 alternate bank uses the existing 36 exclusively dive-only
  secondary tile slots914–949, 512/512 total secondary capacity.
  Source-native floor quadrants, shelf edges, real reef walls/rock
  interiors, complete source-art boulder composition and seaweed shapes
  retain coherent tile boundaries. The boulder composition uses native
  catalogue halves, not a pairing witnessed on the sampled routes.
  Existing coral silhouette is retained. The final source-native
  underwater palette correction is described below. Real
  solid cells use opaque reef edge/interior art based on actual ready
  neighboring obstruction (including ready apron and longitude wrap).
  Walkable shelf trims and transparent flora/coral are distinct from
  solid rock. Only an isolated proven solid rock core may use the
  complete boulder overlay. Underwater coastline and hydraulic
  boundaries remain actual obstructions; a shallow ford is an ordinary
  escape route, not a fake rock wall.
- The alternate 1152-byte bank is copied once using the existing
  FIFO DMA loader after Atlas secondary tiles on gen40 map load,
  including heap-assisted paths, regardless of dive state. No new
  tiles, per-frame DMA, extra layer buffer or dive/ascent tile upload.
  The original 512-glyph bank and every generation<=39 visual word
  remain exact. Native plant source frame is static for this batch;
  dedicated animation and ties between plant habitat and environmental
  food availability remain later ecosystem refinement.
- Pure geometry stress: 100 seeds × three waterforms and shelf/deep
  settings, 18,000 parcels /1.8 million cells; 105,651 solid cells
  (5.9%) unchanged across broader vegetation iteration. All cores
  cardinally connected within parcel, open perimeter connected,
  solid classification invariant for clearance3..5, no solids at
  clearance2, no freshwater marine flora or deep photosynthetic
  vegetation. Larger plant patches reach 150–260 cells before shore
  and rock clipping. Independent 17-site host contract freezes old
  surface words, depth/ford/hydraulic and gen39 bed hashes, includes
  real river/lake/coast, warm/cold shelf, deep sea, longitude wrap
  and falls/rapids. Actual river, lake and sea physical witnesses
  agree between direct classifier, live ready stream, solid query and
  submerged passability. Native mGBA screenshots and exact binary
  link evidence follow.
- A first native run of the new collision/render implementation needed
  five display frames to publish surface after breath expiration, one
  beyond the established strict four-frame redraw allowance. The hot
  collision/LOS path now checks the shared AtlasBed_Formation geometry
  directly through AtlasBed_SolidAt, refusing parcel margin cells
  before cached macro lookup and avoiding irrelevant sediment/plant
  hashes. The independent classifier equivalence suite passed
  12,254,400 comparisons including depth, latitude, invalid forms,
  polar bounds and wrapped longitudes. Final native automatic ascent
  published its surface after two display frames, hardware DMA1,
  with strict redraw deadline retained. Surface shader restoration,
  shallow escape and shallow dive refusal are verified.
- Pre-palette-correction linked candidate SHA256: ROM
  af8dbd73afe11143b44006921059197dbfba7f78f2ee9f890648c684773e3d4a,
  ELF 3db938f195468eedf97fc7b25cd923beccfdce67c3485e82e25808e726a92129.
  EWRAM 258,076/262,144 (4,068 bytes free), IWRAM 28,760/32,768,
  both unchanged. ROM 27,037,752/33,554,432 (+5,008 from gen39).
  All 500 linked species (428 land, 72 aquatic) and 540 memberships
  verified; ARM observer ABI verified. Initial source-timestamp link
  failed on stale field-map object and was corrected by rebuilding all
  three changed objects before any native evidence. No save fields.
- Final independent ready-stream regression: 17 natural sites exact
  surface hashes; 386 physical solid and 5,064 open diveable cells;
  120 warm streaming steps at six seams, 3,075 exact cold-replay
  comparisons, 160 apron checks and no waits. Broad connected
  passable vegetation reached 259 contiguous tiles. All historical
  gen3–39 fingerprints preserved over 118,400 general physical
  samples; gen39 native bed hashes unchanged. Sanitizer, exact
  art regeneration and all 12 native-loader source contract cases
  pass. The older asset bank remains byte-identical.
- Pre-palette-correction mGBA generation40 and generation39 historical
  New Game marker-only replay both passed the three natural sites:
  river (22114217,-5532737), lake (7931497,1607618), sea
  (10760424,1915160). Live BG and actual VRAM words match the
  expected sourced alternate bank; river displayed 27 actual solid
  tiles, sea 5. Held D-pad cannot enter a physical submerged core,
  but surface swimming crosses the same tile and diving into that
  solid is rejected; gen39 historical swimmer can cross the future
  rock. Actual freshwater eelgrass crossing at (22114209,-5532744)
  remains passable. Three natural resident scenes, two same-life
  movement observations, layer retention, manual/air-expiry ascent
  and shallow auto-ascent passed. Dedicated dive, aquatic, underwater
  and map-revamp save/Continue tests also passed. The three paired
  native comparison screenshots and a separate real eelgrass meadow
  image come from that intermediate linked binary. The owner rejected the
  land-colored palette approximation; it was never published. Natural
  marine coral/kelp encounter has not yet been captured in mGBA:
  the marine screenshot site has no such plants, but eligibility
  and fields are verified by pure and actual ready host samples.
  Do not treat the source-art catalog as a gameplay screenshot.
- Owner visual review rejected the intermediate tan/pink land palette
  approximation. Rather than shipping it, the alternate tile bank was
  rebuilt with the actual native Emerald Underwater source pixel
  indices and palettes 6–11. The 36 existing slots are still reused;
  real native shelf/reef edge metatile quadrants and connected solid
  interior replaced the invented recolored gray bevel. Shallow tone
  uses native palette11, middle10, deep9; native plant6 and boulder7,
  coral retains its existing silhouette reindexed to underwater
  lavender in palette11. Exact source palette data is 96 halfwords.
  Source-asset regeneration verifies the exact palette colors and
  native art pixels, opaque solid faces, and all historical 512
  graphics unchanged. Source colors and gameplay areas retain the
  original native purple/cobalt aesthetic rather than surface earth
  tones.
- Only while gen40 is submerged, existing BG palette banks6–11 load
  the exact native underwater palette before the normal full redraw.
  It uses existing unfaded/faded palette buffers and the normal weather
  pipeline. Submerged BG6–11 are excluded from surface time-of-day
  color blending, while other BG/OBJ/UI and actual clock behavior
  remain untouched. On ascent the same banks restore immutable Atlas
  base palettes, and normal weather/time mapping reapplies. Both
  graphics reload paths and the secondary palette reload path preserve
  the active layer and honor the existing skipFaded contract, including
  menu return. No new persistent RAM, surface metatiles, extra tile
  slots or per-frame palette allocation. Native loader contracts:
  12 DMA path combinations and 16 palette reload combinations pass.
- Corrected palette build SHA256: ROM
  56544f6b2f334d0eb51ee82afc8627326a693d0d017ac2fe9f8a7bb5ad24197b,
  ELF 972363b0915e0775ea9af6f6187e6f589a4e9f1cd8fb4c6981e9097d1455bc12.
  EWRAM 258,076/262,144 (4,068 free), IWRAM 28,760/32,768 unchanged.
  ROM 27,038,152/33,554,432 (+5,408 from gen39). The previous
  geometry/solid predicate, 17 natural and historical host hashes,
  12,254,400 collision equivalences, all 500 linked species, and
  exact source asset regeneration remained green. Current palette
  native proof and broad smoke follows.
- Corrected-palette final native gen40 and gen39 marker-only replay
  both pass all three exact-coordinate river/lake/marine playtests.
  There were nine clear submerged hardware palette checks: all 96
  colors match the original Underwater source, unfaded/visible/VRAM
  state verified, and 23 surface palette restore checks with actual
  unfaded Atlas palette restored and normal daylight blend visible,
  all DMAwait0. The same 27 river and 5 marine visible solid cells,
  actual submerged collision refusal, surface crossing, rejected dive
  into rock, passable eelgrass, native resident movement, manual and
  forced ascent and shallow escape passed. The strict separate dive
  test confirms two display frames to publish surface after air expiry.
  Aquatic movement, underwater layer ownership and map-revamp
  save/Continue pass on the exact corrected binary. Menu reload
  palette handling is host-tested; no dedicated native palette
  assertion for a menu-return reload or physical GBA hardware.
  The corrected three numbered actual comparisons have the native
  blue-purple/lavender palette; rectilinear rock silhouettes and
  clustered grid-style vegetation remain a visible limitation.
- Final corrected native-palette ROM fixed-RTC broad smoke also
  passed: 276 PASS receipts, 42 physical GEO location receipts and
  all 29 save/Continue checkpoints, retaining the strict dive
  hardware redraw deadline. No physical GBA cartridge test.
