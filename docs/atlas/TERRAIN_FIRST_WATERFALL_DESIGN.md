# Terrain first: elevated river landscapes and waterfalls

**Status: generation 42 landscape foundation implemented and verified.**
Generation 41 (c2e0e761) provided compact waterfall art; the research and
observations below record why a landscape-first change was needed. The owner observed that
the waterfall itself resembles Emerald, but the surrounding ground is
flat: the original fall is part of an already elevated landscape. Six
Astra 6.2 Ultra specialists re-examined actual original source layouts,
two new native gameplay scenes, and the source-level landscape and
hydrology pipeline.

Previous art and verified hydraulic behavior remain valuable. See
[the ordinary waterfall prototype](WATERFALL_NATIVE_DESIGN.md). The next
generation must fix causal terrain composition, not simply enlarge the
waterfall-specific rock stamp.

## What the original really does

The stock layouts in `data/layouts/Route119/map.bin`, Route114, and
EverGrandeCity, and the [actual Route119 gameplay reference](https://projectpokemon.org/home/uploads/monthly_2018_12/Screenshot_6.png.e0a0e6383b22bd2b827160011ee27e7e.png), show:
- A raised, continuous upper landmass with tree/ground cover and a river
  channel already incised into it.
- The short waterfall crosses a gap in the transverse rock face; the two
  banks do not end at the final falling-water row.
- A lower valley bounded by long, oriented, connected rock returns; open
  grass benches beside the receiving pool, sometimes stairs/ramps and
  additional terraces. Rivers widen or turn with local topography.
- A natural traversable route through the larger landscape. Not every
  fall has identical symmetry, a bridge, or a fixed number of ledges.

For Route119's northern fall, the native curtain is 3×4, rows25–28;
rows29–30 have walkable grass immediately beside the receiving water
and further solid rock returns. Both cliff contacts continue through
row32, four rows beyond the falling face; the landscape continues beyond
the bridge. The southern fall has different surrounding returns. An
independent conservative blocked-rock component measurement of the north
layout found 52 west and 42 east connected cells (47 and 42 within a
16-tile window); the current Atlas compact scene has 26 total wall
cells and none beyond its artificial footprint. Different component
counts in other audits reflect the deliberately conservative source
rock-ID sets; they agree on the connected landscape.

Native packed map elevation/Z labels are **not real-world metres or the
Atlas ordinal terrain height**; upper and lower grass can both be
native Z3. Do not copy those raw flags as a substitute for true
terrain geometry or collision.

## Quantified cause in Atlas generation 41

All five original accepted compact falls were in macro plains. A direct
49×49 generation40 baseline sample at each site found zero ordinary
hill/mountain/knoll cells and zero cliffs. Gen41 adds exactly 26 local
hydraulic walls per site, but still no surrounding hills. Independent
65×65 point/row/semantic inspection agreed: every passable dry cell
had relief tier0. At both native sites no ordinary relief appeared in
the ±64 sampled windows.

| Seed | Lip center | Raw ground around fall (41×37) | Raw upper mean / lower mean |
|---|---|---|---|
| 2928217779 | 25467960,-190067 | 136–148 | 140.24 / 140.34 |
| 1571784640 | 7102619,-1302211 | 135–140 | 137.68 / 137.80 |
| 42 | 5843148,-2514360 | 142–155 | 146.10 / 146.07 |
| 4220706268 | 18785060,1512788 | 149–162 | 153.00 / 152.76 |
| 3833228140 | 10857188,1095064 | 140–143 | 141.37 / 141.76 |

The primary site's raw terrain center is actually slightly uphill moving
south (138 north, 140 south across the larger sampled window). Gen40
actual upper/lower fitted dry bank medians were 134/134; gen41 forces
135/132 around water134→131. This is not merely a visual mismatch.
No existing topographic drop was required to choose the site.

The source explains why:
1. `AtlasTerrain_GroundHeight` and the initial ground stage in
   `AtlasTerrain_Sample` provide macro-interpolated height plus
   terrain-specific modifiers. Macro planner/drainage is coherent at
   96×48 scale. Ordinary local mountain relief (`MountainField35`,
   20/128/1024-tile fields, `AtlasMountain_Profile`) is evaluated
   **after water and bank fitting**, in `AtlasTiles_Describe`. It is
   not available to hydrology's ground qualification. That relief is
   only enabled for suitable dry hills/mountains with elevation >165
   and valley255; absolute altitude alone cannot prove a local cliff.
2. `BankReach` returns at least80 even for radius1–2 streams. The
   quadratic bank-weight (band²/64) leaves the closest approximately
   ten tiles at almost bed+1, eroding natural contours across a
   roughly 160-tile-wide river corridor. Bank wetness can set valley0,
   which suppresses ordinary mountain relief. Ecology and physical
   incision are currently too tightly coupled.
3. Gen41 accepts a fitted 2–3-unit drop over a long headwater and
   compresses it into 3–4 rows. `SmallFallPrepare` does not require
   a pre-existing local step or high landmass; `AtlasSmallFall_Bank`
   stamps forced heights for shoulders and walls. `AtlasMountain_Profile`
   returns zero relief for hydraulic shoulders. Changed bed levels
   affect the bank fit along a much larger stretch than the neat
   21×10 local profile: approximately 3,787–3,961 samples outside that
   footprint changed within sampled 65×65 windows.
4. Ordinary mountain cliff selection in `AtlasTiles_Render` returns
   ordinary ground on any wet neighbor. A raised dry tier alone
   will therefore not render a real cliff at a river. The current
   special hydraulic camera stencil only supports the 7B/7D/7C/A9/91
   cliff vocabulary, while the original has longitudinal cliff returns.

## Why a simple height threshold will not solve it

A second bounded source survey inspected 6,595 distinct prepared
buckets across the five seeds, 7,040 naturally generated headwaters;
1,422 had midpoint raw elevation≥166. Of 573 existing narrow
southward carriers, 247 width3/4 anchor variants and 79 clear
(non-overlapping) variants were found. Only seven of those 79 clear
variants had both upper-bank raw ground≥166 (all one seed), only
one had nonzero diagnostic pre-water ordinary mountain tiers on both
upper banks, and zero had both banks' lower tiers descending. Six
lowland clear variants had raw banks drop≥3 in the sampled
longitudinal interval, but no upper mountain tier. The diagnostic
queried genuine unmodified ground and the dry mountain profile;
it is not a production scene or edited game state.

Current GEO's runoff1024–3071 and cardinal parent prefilter has no
north/south source owner with height≥166 in **all five** surveyed seeds.
The largest runoff streams and highest headwaters do not coincide
uniformly. Simply demanding high macro elevation would eliminate
many candidates and would not guarantee the right scene.

There is an informative **elevated gorge candidate** in the existing
generation41 source: seed2928217779, lip center (27554403,-165318),
3×4, parent macro elevation184, water161→158, raw flanks174 in the
±16 window (13–16 units above water). A separate 41×37 audit found
all 1,517 raw samples exactly174 and only 12 diagnostic nonzero mountain
tier cells. This is a promising naturally
elevated landmass for experiments with preserving rock shoulders
and cutting a lower valley. Raw ground is locally flat, however;
it is **not a qualified pre-existing longitudinal waterfall drop**.
Do not pretend selection alone solves the upstream-to-downstream
height transition. Use it as an explicit diagnostic candidate with
the new landscape field, and search for genuinely descending
terrain-derived outlets independently.

## Decision: landscape, then channel, then waterfall

We do **not** need a new planetary generator or a handcrafted route
stamp. Keep the macro continent/elevation/climate/drainage topology
and all <=41 generation contracts. Build one shared deterministic
terrain/river composition pipeline in an explicitly new generation,
proposed **42**, and qualify in small reversible stages.

### 1. Shared pre-water terrain field

Refactor the existing local/medium relief into a pure, seed/coordinate
ground query shared by terrain, river preparation and tile description.
Use actual atlas ordinal units and one source of height/terrace
information; do not simply add the current compressed visual
`surface` output of MountainField35 to raw height or apply relief twice.
Preserve the existing noise channels and bounded 32–128-tile local
relief/256–1024 regional envelope as appropriate, with continuous
upland/foothill and lowland gating. Respect protected lake, coast, dune,
volcano, karst, mesa and historical surfaces. Climate/habitat change
must be an explicit intended consequence, not a rendering side effect.

A proposed interface is a pure `AtlasMountain_Potential(x,y,rawGround,
ordinaryEligible,...)` adapted from current field math, consumed through
`AtlasTerrain_PreWaterRelief`; keep geographic elevation used by macro
climate/drainage distinct from the normalized native surface byte.

The first implementation should qualify connected raised high ground,
lower valley floor, and walkable passes **without any waterfall**
present. Use a read-only terrain/profile diagnostic without recursive
water sampling. Local relief must be based on underlying geography,
not calculated from whether a fall was selected. Use a targeted
prototype/scoped feature domain before widening ordinary landscape
changes. Keep the macro plan and its hashes unchanged.

### 2. Fit channel/valley to that shared landscape

Separate physical incision distance/weight from ecological wetness.
For local narrow streams retain the wet footprint and receiver
topology where possible; cut the bed and a plausible narrow lower
bench (typically1–3 cells), blending out to natural high flank terrain
over a local scale (an initial 8–16-cell lateral range is a hypothesis
to measure, not a universal constant). Keep the wider moisture
influence without using it alone to force flat terrain or pass bits.
Retain high ground with actual elevation/grade, not invisible blocking
or decorative mountains. Add cliff-water contact semantics where real
high dry ground meets the lower water; ordinary shallow shore, lake
and sea must keep their existing grammar. Water and rock ownership
must still agree on final wet/dry continuity.

Fit height along the carrier monotonically within actual source/receiver
constraints. A local waterfall must concentrate a terrain-derived grade
at an existing steep step (for example, a plateau outlet or bedrock
sill along an incised valley). It must not arbitrarily compress a
kilometre of gentle endpoint descent. If the channel is incompatible
with terrain, retain ordinary river/rapid or reject the candidate.
If existing microstream routing is too sparse, improve bounded local
routing/eligibility in pre-existing elevated terrain with proper source,
drainage and receiving join, rather than widening all rivers or stamping
a cliff. Test deterministic admission across prepared bucket seams and
longitude wrap. No recursive terrain→water→terrain query.

### 3. Derive cliff art and actual movement from geometry

Prefer physically connected upper landmass, an open lower bench beside
the pool, and authentic longitudinal uphill returns. An ordinary
first-style ravine can have at least one enclosing cliff return four
or more rows beyond the falling face, and another upper contour
connected to the pre-existing landform. Do not require artificial perfect
symmetry or a fixed wall length everywhere. Only the immediate verified
fall contact cells need explicit hydraulic roles; retain ordinary
high ground/grade where possible. Derive steep solid walls from
real elevation discontinuities/contours, not from all high cells.
Maintain safe pass/ramp routes to both elevations.

Resident General art already has the required vocabulary:
- front crest/body/foot: 07C/0A9/091, terminals 07B/07D;
- exposed west edge 070 and return 073; exposed east edge 072
  and return 075 (left valley wall 075/072, right 070/073);
- concave corners 074/089, rounded grass heels 078/07A;
- compatible sand/material counterparts only where native tile group
  and actual floor match.

Select these with existing ready, bounded neighbor geometry/physical
height and solid roles. Do not allocate new graphics slots, change
native packed collision due to source art, or add camera-only fake
obstacles. Retain verified native falling-water animation and ordinary
swimmable toe. Once the landscape silhouette qualifies, extend stock
blue feeder/receiving water along the **connected bounded** local
corridor and transition gracefully into existing depth art. Avoid
global changes to river palette or ford/dive roles.

## Acceptance and implementation queue

- **A. Pre-water geography proof.** Fixed seed and area surveyed with
  and without the proposed fall role. A connected uphill plateau/ridge,
  at least two genuine relative-height tiers or measurable steep
  topographic break, a lower valley and legitimate routes must exist
  before the waterfall-specific art/role is applied. Compare raw,
  pre-water fitted and final terrain values for profiles at 1/4/8/16
  tile spacing across and along the stream. Include negative controls:
  the released five flat sites without actual terrain support are
  not automatically relabeled as mountain waterfalls.
- **B. Channel continuity.** Point/row/ring equality, identical
  deterministic shape under repeated preparation/longitude wrapping,
  stable source/receiver water ownership, monotonic bed height,
  no false ford or collision, moisture still works. Quantify footprint
  changes with explicit bounds; protect unrelated terrain and generations.
- **C. Landscape-native gameplay proof.** Actual mGBA view at lower
  pool, side shelf, upper feeder and a legitimate D-pad route
  between elevations. Show connected cliff contours beyond the
  4-row falling face, lower navigable shelf/basin and upper
  highland ground, not just both rock contacts in a close screenshot.
  Current host BFS forecasts easy same-bank lower-to-upper bypasses
  of 32–35 steps, with zero native grade or tier changes on the two
  photographed seeds. The new traversal gate must observe a real
  reachable ramp/pass and actual native grade/climb behavior, not merely
  a different encoded elevation. Capture wider regional terrain context via separate native views
  or an actual terrain map export identified as such. In current gen41,
  the side view fits the drop but the surrounding terraces are all
  flat; that must fail the new landscape gate. Keep the native
  full-view, all four animation phases, collision and swimmable
  pool acceptance from gen41.
- **D. Regression/budget.** Preserve gen3–41 exact historical
  terrain/bed/macro fingerprints, actual save/Continue, and normal
  water/ford/swim/dive/wildlife/transport/cave behavior. Multiple
  fixed real seeds and unmodified native scenes, report candidate
  scarcity rather than fake a witness. Recheck EWRAM/IWRAM/ROM;
  gen41 only has 4,068 linked EWRAM bytes free. No large persistent
  arrays, no added VRAM slots or animation DMA, bounded preparation,
  warm seam timing and 4-display-frame underwater redraw contract.
  Test physical hardware separately from emulator.
- **E. Release.** Owner reviews actual upper/side/lower screenshots.
  Only then expand medium/grand falls or generalize to broader
  landscape systems. Cave entrances and underwater remain separate
  reference-first studies.

This plan is not a generation42 implementation or a claim that its
natural candidates have been qualified. The recommended next swarm
implements A and the bounded B prototype first. A useful immediate
experiment is a gorge on the verified elevated candidate (raw174 versus
water161–158): let the naturally raised flanks survive a narrow incised
valley, and require its surrounding terrain and legitimate paths to
qualify independently of the curtain. Trace at least 24–48 cells along
the channel, then use the shared pre-water field to qualify an actual
outlet step or reject it. If source availability remains too sparse,
refine the local carrier eligibility/routing without rewriting macro
drainage. Do not select an arbitrary point in an elevated but flat
plateau and call it a proven natural waterfall. Compose the verified
water feature only on a terrain-defined outlet.


## Generation 42 implementation: qualified landscape before the waterfall

The independent terrain foundation is now implemented, with no claim
that a genuine new compact waterfall has been found. A pure
`AtlasTerrain_PreWaterProfile` and `AtlasMountain_PreWaterProfile` expose
the pre-water terrain height and existing continuous relief in the
same ordinal datum. Ordinary foothill physical uplift is limited
to base156–178, smoothly bounded by both ends of the envelope and a
ten-unit cap. The shared field depends on actual geography and seed,
not whether any river or fall is selected. The legacy normalized
mountain surface is not applied a second time. Existing high mountains,
lowlands and protected terrain retain their prior profile. Diagnostic
mountain potential is distinct from the physically applied height.

The production gorge profile qualifies a naturally elevated existing
narrow headwater (radius1–2) using 12 bounded pure ground probes across
actual flanks, plus receiving/peer envelope and bucket containment
checks. The actual uncut river's width, original bed and receiver are
not changed. Landscape incision no longer forces the wide wetness
apron's dry ground to remain flat. It creates a narrow, three-cell lower
shelf, true raw-supported rock returns, preserved outer high terrain,
and a real graded passage on the verified flank. Full local fit spans
the anchor±24 projected tiles, tapering back to the old fit out to±40;
unrelated water wins in overlapping ownership. Water moisture remains
unchanged. A two-column stone face and actual steep ramp-edge neighbor
contours use a generation42-specific collision/semantic role (D8).
The latter protects genuine height discontinuities, not decorative
walls; the actual high ground remains at its supported elevation.
The physical plateau exit and real cardinal uphill path are separately
qualified by the GEO inspector. No new compact waterfall stamp is
generated on a flat or unqualified site in generation42. Older
generation41 compact falls and broad legacy falls remain intact.

The renderer chooses existing Emerald oriented rock edges, long native
longitudinal side-face strips, corners, crests and foot tiles from
the actual ready blocked cliff topology. It does not add camera-only
solids, palettes, glyphs or graphics transfers. The ecology adapters
recognize open benches and ramps as existing shoulder-equivalent
habitat, retain ordinary flank biome and forbid solid wall births.
The dedicated **Elevated river gorge** GEO entry is gen42-only, ID53;
the historic labels/numbers and old generation menu count remain.

### Host evidence

- Isolated and integrated independent landscape contract:
  3 seeds, 1,049 physically raised foothill samples, 1,200 actual
  native-semantic grade receipts, 3,600 exact unaffected lowland/high
  mountain/river cells. Stratified pre-water impact audit (3 seeds,
  8,000 cells) found no biome, landform or waterform changes with
  this bounded field and 30 existing GEO cases unchanged including
  their status, coordinates and search steps. Macro plan/habitat hashes
  identical. The wider initial unbounded uplift was rejected.
- `gorge_profile42`: 1,447,200 physical cross-section samples,
  157,759 ramp, 16,256 base wall, 283,284 independently supported
  ramp-side return checks, generation/marker/habitat parity.
- `gorge_water42`: independently discovered known elevated headwater,
  actual prepared marker isolation on host only; 4,949 exact
  waterform/surface/ecological moisture comparisons, 882 exact
  samples beyond the bounded projected corridor, 129 monotonic
  actual river-center samples and longitude replay; 237 warm steps.
- `gorge42`: five genuine sites with 12,005 actual sampled cells;
  990 solid wall cells, 1,573 open benches, 288 ramp cells, 876
  selected native art (469 oriented side faces), 508 unchanged wet
  cells. All five bounded GEO landings admit real graded uphill
  routes, including a second or later search where required. Five
  former lowland compact sites do not qualify as gorges. Ten
  pre-existing deterministic ford cells verify direct/ready equality
  and zero depth only when actual ford. 21,600 historical gen41
  samples exact. Before ramp-boundary refinement there were
  grade-zero sideways steps as high as23; explicit actual
  neighbor-discontinuity support removes the false shortcuts.
  Final permanent multi-site test: 597 passable ramp-adjacent edges,
  11 with
  ordinal difference4, all signed reciprocal native grades; no
  grade-zero or >4 shortcuts in these sampled scenes.
- Historic gen3–41 physical fidelity: 124,800 frozen samples;
  macro plan hashes exact through gen42. Prior native compact
  waterfall's 9,600 historical terrain/art samples and five natural
  host witnesses retained. 11 isolated historical water contracts
  passed, including 4,544,768 independent water comparisons. Existing
  slope, cave, swim, ford, underwater, transport and stream tests
  passed. Synthetic roster remained 500/500; open ramp/bench habitat
  exact shoulder parity with wall exclusion over 28,672 positions.

### Native game evidence

The exact linked production ROM
`8e2245eae525bd3b48bcdca39dc09f7e6bf1620d580cf6d1df06c2022b2bd3be`
and ELF
`ffe2883575a4f7a4cf641fdd53415c39177addec55552ebc32f1b73aa5b6ce31`
were used for two true `--gorge-visual` native gameplay witnesses:
- Seed2928217779: lower elevation168 to upper186 via 29 actual
  controller moves; four genuine uphill native climb motions, exact
  inverse 29 moves with four downhill sprite dips and exact dry return.
  Actual two wall connected spans18/35 rows and raised land masses
  409/323 cells. Rain/angled landscape.
- Seed1571784640: lower143 to upper169 via 29 actual controller
  moves, seven genuine native uphill climbs, exact reverse seven
  downhill dips and dry return. Wall spans28/34 rows; raised land
  masses585/197 cells. Clear daylight with 16/16 stock rock hardware
  palette colors, both longitudinal orientations verified. Player
  swam real river, held against real blocked banks. Both routes
  have maximum ordinal step3. Captured actual upper/lower/side/ramp
  play views, not fixtures or rendered mockups.

Neither scene contains a verified independent terrain-defined compact
falling outlet. This is a proved **river landscape foundation**.
The first stage is deliberately complete independently of a waterfall.
The user can inspect a gorge from upper and lower land, walk around
the terrain, and climb/descend genuinely. New broad legacy falls remain
separate; the gen41 historical native compact waterfall replay passes
with original animation and swim/collision; gen40 historical seabed
also passes. Current aquatic/underwater/dive/map revamp tours passed. Full native
smoke on the final exact ROM produced 276 PASS receipts, including
29 save/Continue checks, broad waterfall/rapids, cave walk-in/out and
real GEO cancellation. As designed, some optional bounded searches
(types22,23,29 on this traversal) reported no safe destination, not
false terrain receipts. All required smoke assertions passed.

Linked memory: EWRAM 258,072/262,144 (4 bytes less than gen41,
4,072 free), IWRAM 28,760/32,768 unchanged, ROM 27,058,048/33,554,432
(+11,784 bytes); no new graphics slots or palette banks. Physical
GBA remains untested.

### Next development

Select a genuine steep longitudinal channel outlet in the qualified
landscape, or independently generate a geologically meaningful
bedrock step before fitting the local stream to it. A waterfall must
arise from that actual terrain: do not resurrect the lowland stamp.
Then integrate the proven gen41 native lip/body/shadowed pool with
both physically connected valley walls and walkable terrain.

Visible limitations of the gorge stage: long cliffs sometimes resemble
straight parallel strips; adjacent raised grass and lower grass have
similar color, the upper terrain could use more recognizable stepped
contours, small gray rock patches interrupt the brown ramp-side faces,
and ordinary narrow water is still pale with thin reddish banks.
Address those by coherent physical contour/material/terrain transitions
on the qualified landscape, not by adding imaginary rocks or globally
recoloring rivers. Verify the eventual waterfall with actual native
upper/side/lower views before reporting original visual parity.

### Terrain-defined outlet qualification: interrupted research (2026-12-24)

The next experimental pass evaluated an independent, deterministic foothill
bedrock field rather than a waterfall-specific terrain stamp. The terrain
profile was generated before water fitting, with a bounded six-unit ledge,
asymmetric lateral returns and gradual northern and lateral blending. Five
real dry sites demonstrated 3–10 ordinal elevation differences across the
ledge (12,005 targeted cells, 779 blocked cliff cells). Existing macro
geography and 1,620 sampled protected volcano, mesa, karst and lake cells
remained unchanged in that prototype. These are historical experimental
receipts, **not a released implementation**.

The first strict hydrology prototype inspected 9,347 prepared natural
buckets over seven seeds: 635 existing narrow southbound carriers, 344
independent terrain intersections, only three exact 3–4-wide initial
cross sections. All three failed constant-width or peer-clearance
qualification. Thirty-five bounded GEO attempts found no safe elevated
waterfall. This established that the missing component was not a
frontend, tileset or animation issue: the rasterized river path and the
terrain ledge must meet in an actual connected, suitably aligned throat.

The uncommitted experiment was interrupted before release. Generation 42
remains the authoritative playable version. For the next implementation,
fit a short local channel bend through an independently generated ledge,
with a constant-width native falling-water segment and smooth entry and
exit to the unchanged source and receiver. Do not force a waterfall at
an arbitrary point in a flat region. Qualify water ownership, actual
dry-bank support, no unintended shortcuts, and upstream/lower access
before publishing. Prior failed checks are evidence to improve routing,
not reasons to weaken all acceptance tests.

### Generation 43: terrain-defined elevated outlets

The terrain-first outlet now has production implementation and observed
native gameplay. The independent bedrock shelf is applied before hydrology
only within the bounded ordinary foothill envelope, with up to six ordinal
height units of extra relief, variable asymmetric returns and a taper.
Water preparation identifies its canonical lip in an existing narrow
descending headwater. The near-vertical local channel aligns to a short
stock three/four-column curtain, reconnecting to its unchanged natural
source and receiving geometry through bounded taper rows. All local wet
cells, falling-row contacts, adjacent rows and original carrier stations
are qualified against the real underlying terrain and peer envelopes.
No macro plan changes, no hard-coded world destinations, no fictional
camera-only walls. The gorge shares the local water metric; true supported
D8 cliffs retain raw height, and its lower shelf and grade permit climbing.
Four cache banks retain at most sixteen 8-byte outlet descriptors each;
the water bucket ABI remains 68 bytes. This adds 512 bytes of retained
outlet storage plus 4 linked bytes for GEO state/alignment.

The directed GEO survey adds an **Elevated waterfall** entry (ID54,
page10; prior labels and indices unchanged). It verifies actual lip,
water, solid flank contacts and a three-by-three lower landing facing
the real ramp side. The familiar ordinary waterfall and gorge destinations
remain separate. The native-ready renderer uses resident Emerald lip,
falling face and shadowed foot words, connected blue source/receiving
water, and ordinary shoreline masks when the channel bends. It preserves
real ford stones, vegetation and all original collision. No extra
graphics slots or palettes.

**Host validation:** Seven surveyed worlds, six with 217 distinct
naturally qualified outlets. All observed outlets were 3 columns × 4
falling rows; other allowed sizes remain unobserved. Six first-press GEO
destinations (103–1508 steps), with 15–19 cardinal steps to higher
ground; the seventh world (seed3833228140) returns no safe destination
rather than fabricating one. Two isolated physical water witnesses
verify contiguous wet rows, taper joins, exact raw rock contacts,
actual cartography and cold LRU replay (18/57 changed wet cells in
the sampled local corridors). 14,162 terrain samples measure bounded
independent uplift, including remote dry land. Historical generation42
2,500 local cells match the immutable baseline; 128,000 physical samples
across generations3–42 pass; macro plan checksums remain unchanged
through 43. Prior Gen41 waterfall and Gen42 gorge contracts pass.
Dedicated host ready-only art, actual elevated GEO, and outlet-water
ASan/UBSan tests pass. The previously frozen headwater budget fixture
remains unchanged in its assertions and passes after adapting its
private helper call.

**Native gameplay:** Exact ROM SHA256
`f7acb4ff2c14356b92816a831d9901e392538946d1529115502bda44240307a1`,
ELF SHA256
`744ec45d2e7f3c3cb2d6a668ba7a1186f4694fddee99f511597a3f0baf35c2f8`.
Both first-press real GEO destinations with unmodified production
New Game, native key input and game saves passed:
- Seed2928217779, lip (27546585,-124463), river 160→157; real 21
  upstream and 5 downstream ordinary river rows, two 67-cell
  connected cliff returns, all four animation phases, both solid walls,
  swim and hazard rejection, real uphill and downhill moves
  158→167→158; cold Continue 26.822 emulated seconds, exact location
  and terrain retained.
- Seed1571784640, lip (4183146,1128335), river 140→137; 21 upstream
  and 7 downstream ordinary river rows, both solid rock contacts,
  all four native animation phases, lower-pool swimming, two uphill
  and two downhill actions 138→147→138; cold Continue 27.123 emulated
  seconds. An initial observer sampled before streaming brought upstream
  rows into view; moving the measurement to the actual reachable camera
  viewpoint resolved the test without changing the terrain or relaxing
  qualification.

Historical native Generation41 compact waterfall and Generation42
gorge replay both pass on this linked ROM with the explicit disposable
New Game marker only. Linked memory: EWRAM 258,588/262,144 (3,556 free),
IWRAM 28,760/32,768, ROM 27,065,696/33,554,432. Physical GBA is untested.

**Visual limitation:** Actual screenshots show a coherent short fall
inside the taller land, but long straight longitudinal rock strips
still reflect the fixed three-cell shelf plus two-cell wall cross
section. Downstream blue water also returns abruptly to ordinary pale
water/ford art in places. The next polish should vary actual dry
bench width and bank shape from terrain, fan out the lower receiving
valley asymmetrically and soften material transitions. Preserve the
qualified waterfall, route and collision rather than adding decorations
as false obstacles. Original visual parity remains an aesthetic goal,
not a claim of this release.

Final combined regression on the exact linked Gen43 ROM passed: 276 native
smoke receipts, 29 save completions and 29 cold Continue checks. Actual
native dive, aquatic movement, independent underwater wildlife, and
map-revamp/save tours passed separately. ARM observer ABI and linked
500-species roster validation also passed. Fifteen selected host contract
suites (transport terrain, outlet art/water, elevated GEO, landscape42,
gorge42/water42, native-route41, historical geometry, hydraulics37,
underwater40, swim, ford, stream wrap and plan storage) passed under
ASan/UBSan, plus the independently rerun headwater budget and legacy water
contracts. CI has the two actual elevated-waterfall seed tours as well as
historical generation41/42 tours.

### Generation 44: connected cliff and receiving-pool polish

The owner annotated the native Generation 43 screenshots: exposed gray
rectangles interrupt the crest and ramp returns, isolated corners do
not join the transverse wall, two long uniform walls look artificial,
and a seeded row of stepping stones cuts across the receiving water.
These defects have different physical and presentation owners.

* Keep the independent bedrock shelf, the qualified hydraulic curtain,
  its native animation and the actual source/receiving channel. Vary
  the dry cross section with bounded asymmetric shoulder profiles;
  a wall must still be supported by its real pre-water rock height.
  Preserve a navigable lower shelf and the existing graded ramp.
* Widen the actual receiving water and taper to the untouched natural
  channel, qualifying all newly wet cells and connected row overlaps
  before publication. Ordinary pool water has an explicit river-only
  semantic, not a new hazard; stepping-stone fords must not occupy the
  receiving basin. Ordinary fords elsewhere are unaffected.
* Use the original Route119 connected crest, rock face and return
  vocabulary and classify actual adjacent solid cliff cells, not
  decorative rectangles. The broadened blue water uses real ready
  shoreline contacts and native blue animation; material-sensitive
  shorelines retain the correct local foreground. No artificial
  collision, extra graphics allocation or save-schema change.
* The new-game terrain generation changes to 44. Existing generation
  43 and earlier saves preserve their physical geography and
  generation-specific rendering. Validate exact historical
  fingerprints and play through both the prior and current terrain.

**Host qualification:** Six surveyed seeds retain the exact Gen43
natural lip on the first Gen44 GEO search. Receiving width grows from
three to nine cells, with 64–65 genuine swimmable pool cells per site,
measured center depth three, cardinal continuity and no fords in the
basin. The original upstream/downstream channel is unchanged beyond
the taper joins. Dry shelf intervals overlap, and the actual uphill
routes require 15–21 signed cardinal moves. 10,086 exact historical
local terrain/material/collision/ford samples match Gen43. The general
historical physical oracle now freezes 131,200 samples through Gen43;
the macro planner checksums remain unchanged through Gen44. The
variable-bank fit and semantic contracts exercise 2,784,000 combinations.
768 cliff and 256 shoreline ready-mask fixtures pass; an independent
real ready-stream survey of the two previously shown sites reports
13 unmatched old cliff cells versus zero of 280 Gen44 cliff cells,
and all 122 marked receiving cells use the native blue presentation.
Host tests are not a screenshot or native hardware pass.

**Native-discovered frontier defect and fix:** The first linked candidate
passed the primary site but exposed a pale horizontal stripe halfway
through the secondary site's blue basin and a gray fragment on the same
prefetched camera row. Exact native BG reads at (4183144,1128346)
showed ordinary pale water word 0x41C0 instead of blue 0x41C6 on an
authoritative marked pool tile. All neighbors were ready by observation
time; the earlier draw had rejected incomplete neighboring data. The
Gen44 renderer now uses the proven ready center's blue native plane and
its actual bank foreground if the additional stencil is unavailable.
Likewise a known solid D8 wall center uses opaque native rock instead
of a gray fallback; no guessed corner, transparent opening, or collision
change. A stale or mismatched center is still rejected; all historical
generation gates remain intact. Added regressions for each missing pool
neighbor, unexpected neighboring water and deferred wall stencils.

**Final native verification:** Exact production ROM SHA256
`276119424feddedcc9411043e12e67fe52f6ff569f061ca5f7ae544578376679`,
ELF `b99ab920c70a9fce59ce62b823eac14dba4dedc7199e5a539f748313980a604d`.
Both previously marked natural sites passed the same first-press
in-game GEO, real key movement, original animated waterfall, wall
collision and actual native save/reload:

- Seed2928217779, lip center (27546586,-124463), genuine water
  160→157, actual basin width nine. Native connected curtain-arm art
  20/20 instead of the Gen43 17/20. Swam from the center across to
  the expanded western edge. Verified lower outflow at
  (27546585,-124448), including one correctly feathered tail tile;
  actual uphill and downhill actions 158→167→158; cold Continue
  26.654 emulated seconds.
- Seed1571784640, lip center (4183147,1128335), water 140→137;
  native curtain-arm art 20/20 versus historical 17/20.
  Actual basin was nine tiles wide and visible blue water included
  31 cells outside the original curtain width. The previously mismatched
  prefetched row now displays blue correctly, and the gray fragment
  is absent. Swam from center to expanded edge and onward to the
  outflow at (4183147,1128350); two exact blended tail cells.
  Uphill/downhill 138→147→138; cold Continue 27.123 seconds.

Both scenes retained all four animation phases. Actual comparison
screens show the curved outer banks, uninterrupted crest, broader
basin and ordinary downstream river with legitimate ford beyond the
receiving pool. Terrain and discovery remained identical after native
Continue. Actual screenshots were captured in rainy daylight; this is
not a claim of every possible seed, visual perfection or physical GBA
hardware verification. Linked usage: EWRAM 258,588/262,144 B (3,556
free), IWRAM 28,760/32,768 B, ROM 27,070,288/33,554,432 B.
Memory residency is unchanged; ROM increases 4,592 bytes from Gen43.

Final exact-ROM regression: all 276 native smoke receipts, including
29 save completions and 29 cold Continue checks, passed. Native separate
dive, aquatic movement, underwater wildlife and map-revamp tours passed.
Historical explicit Gen41, Gen42 and Gen43 native tours passed on
verified disposable generation-marker replays of the final ROM.
The ARM observer ABI and linked 500-species roster passed. Selected
host geometry, hydraulic, bank, ford, swim, stream-wrap, underwater,
macro-plan and art regressions passed under ASan/UBSan; CI now includes
both historical Gen43 waterfall tours and both current Gen44 tours.
