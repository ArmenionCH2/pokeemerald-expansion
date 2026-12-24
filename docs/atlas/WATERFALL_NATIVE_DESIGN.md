# Native-looking procedural waterfalls — research and design

**Status:** generation 41 compact waterfall prototype implemented and
verified in mGBA on two natural seeds, with five natural host witnesses.
The original six-agent research is retained below as design provenance.
Cave and underwater re-research are intentionally separate later tasks.
The ordinary scene is now functional and original-like; final subjective
visual review confirmed that the surrounding landscape is still too flat.
See the [terrain-first research and next implementation plan](TERRAIN_FIRST_WATERFALL_DESIGN.md). Broad-landmark redesign is pending.

## Primary observations and reference provenance

Review the actual [gameplay reference](https://projectpokemon.org/home/uploads/monthly_2018_12/Screenshot_6.png.e0a0e6383b22bd2b827160011ee27e7e.png)
(which is a publicly posted original-era emulator capture; its author
discusses a Feebas encounter, not a documented vanilla ROM hash).
The same layout matches Route119's northern fall. Source crops were
reconstructed directly, at native scale and integer nearest-neighbor
enlargement, from the checkout's binaries and native General + regional
secondary tilesets, including native waterfall animation frame 0:

- data/layouts/Route119/map.bin, 40x140, General/Fortree
- data/layouts/Route114/map.bin, 40x80, General/Fallarbor
- data/layouts/EverGrandeCity/map.bin, 40x80, General/EverGrande
- data/tilesets/primary/general/metatiles.bin, tiles.png, palettes,
  anim/waterfall/0..3.png; regional secondary tile data where appropriate.

These are **source layout renders**, not emulator gameplay. The separate
gameplay image and previous AtlasGBA generation38/39 actual, matched
coordinate before/after gameplay comparison (33412339,-4255965) are
the visual reality checks. Generation40 does not change that surface
terrain or its waterfall art.

| Original scene | Curtain bounds, width x height | Actual visual arrangement |
|---|---|---|
| Route119 northern | (17,25)..(19,28), 3x4 | Feeder, one-sided/minimal native lip corner, B9 body to last falling row, dark toe into lower pool |
| Route119 southern | (21,79)..(23,82), 3x4 | Another small fall, actual stone lip corners, direct body-to-pool join |
| Route114 | (9,10)..(12,12), 4x3 | Compact drop, local ochre stepped cliff returns, dark receiving water, wider lower pool |
| Ever Grande | (15,60)..(26,68), 12x9 | Landmark-scale wide curtain framed by multiple terraces, explicit bright C1 foam row, broad lower waters |

The source evidence distinguishes two grammars, not a single default
white-footer waterfall. In all three small source falls **no C1 foam
row** is used; the B9 body feeds immediately into the dark first pool
row (02C/034/03C where appropriate). On the northern Route119 fall,
the channel stays three tiles wide across and for the first two lower
rows, then opens to five; Route114 opens from four to five to six.
Only the much larger Ever Grande sample uses the broad C1 foam strip.
The native B3 lip has source variants BB and BC with a tiny stone
corner (native quadrants 0x309C and 0x309F); an actual corner is used
only where the real bank meets that side. Native water feeder/pool
uses the 190/170/192 bank/floor family in the examined examples.
Bridges, rocks, trees and other environment details differ by scene;
they are not mandatory waterfall parts.

Visually similar source layouts do not always have identical physical
flags. For example the southern Route119 curtain has packed collision
1 whereas the northern Route119 and Route114 use collision 0 in
their water cells and collision 1 on solid side cliffs. Do not copy
a source cell's gameplay collision or HM behavior into Atlas by
visual association: preserve our own hydraulic hazard and walkability
semantics.

## Why generations 37–40 did not achieve the requested appearance

1. The actual falling pixels are no longer the key deficit. Since
   gen39 the Atlas renderer uses original General animation tiles
   496..501, four native frames and palette4. This genuinely matches
   B3/B9/C1 source water. Ordinary surface-depth water also uses
   palette4. Different pattern selection, generic upper-bank masks
   and game time/weather appearance are not a missing palette.
2. AtlasWater_Drop accepts established south-flowing reaches
   (runoff at least 240, excludes lakes/deltas and flagged local
   creeks), and Sample's runoff-sized capsule is considered wet
   before BedHeight assigns the drop. Its minimum eligible radius
   is 8+240/32=15 tiles (roughly thirty wet tiles across, larger for
   ordinary main rivers; cap radius400). Even the GBA's 15-tile
   horizontal viewport cannot see both edges of a typical fall.
   The current five-row profile renders a full-width waterfall
   and places the inspector at runoff-width+3 on the flank.
3. Gen39 attached real continuous cliff walls, a substantial
   improvement over gen38's isolated rocks, but the transverse
   face is nearly a rectangular repeating expanse and one bank
   appears outside the screen. The natural narrow opening, upper
   bank returns, slight irregular lateral stepping and downstream
   widening of the original are absent. Generic bank foreground
   also leaks into the falling water and makes a notch/finger.
4. The existing native art selects C1 at every FOAM role, including
   ordinary falls. This is the correct *source graphic in the
   wrong scene*. A small fall should end in moving face then a
   shadowed receiving pool; a grand fall can use bright splash.
5. Previous host and native checks validate hydraulic continuity,
   animation, collision and safe clearance, not visual equivalence.
   The linked-terrain visual test can find a complete wet chain in
   the ready map outside the actual visible frame, accepts just one
   directly abutting bank and the maximum wall run, and does not
   require the upstream lip or opposite wall on screen. The 276
   passing smoke receipts were necessary but not a sufficient
   visual acceptance check.

## Original research proposal (retained for provenance)

Generate a **local bedrock-notch profile**, instead of adding a rock
wall or just changing tiles after the water channel is assigned.
Reuse native resident primary graphics; no new VRAM tiles, palette
bank, per-frame DMA, or extra whole-ring array. The current 512/512
secondary slots and 4,068 bytes of linked EWRAM free prohibit casual
new per-cell storage (a byte per 49x49 ring would cost 2,401 bytes).

**Step 1: prove the ordinary Route119-style scene before expanding.**
Select a naturally modest, physically qualified south-facing channel
with adequate fitted elevation drop, away from confluences, estuaries,
lakes, or receiver overlap. Existing local creek radius2..10 and
headwater radius1..3 present a much more appropriate scale than the
main-drainage radius15..400. Their fitted vertical relief may only be
three ordinal units (headwater) or six (tributary), so select an
appropriately short curtain or reject the event rather than invent a
larger drop. Alternatively a genuinely modest existing reach may have
a bounded, flow-appropriate constriction. Do **not** turn a massive
main river into an arbitrary 3-tile needle and call it hydrology.

The engineering addendum resolves the identity question from source:
the main-line owner index is not available for local microstreams,
but creek/headwater generators call AddTaper with nonzero widthB.
AddTaper keeps their complete, unclipped endpoints (bounded short
taper extent) and only encodes the creek/headwater flag, receiving
join fraction and width afterward. Their canonical A→B coordinates
are recoverable as bucket origin + local endpoint, with longitude
wrapping; A→B runs downstream. Derive the stable feature identity
from these endpoints and seed, use actual stored ha/hb and the
join fraction, and place the drop in the flowing upstream portion,
not across the flat receiver. BedHeight needs a distinct CREEK_FLAG
branch before its current widthB early return. Thus the first
prototype should favor naturally narrow creeks/headwaters, avoiding
a mainline width rewrite. The remaining qualification is real
candidate frequency, sufficient drop and overlapping bucket
admission/peer context agreement across seams. Use a bounded
prepared-bucket feature enumerator (the existing HeadwaterProbe
gives bank points) rather than a world-wide terrain scan or fake
sOwnerSlots metadata. No new per-piece RAM or unbudgeted cache.

For an accepted event:

- Recover a canonical, unclipped owner-relative center and orientation
  (south-facing native animation), seed-based size/terrace variation,
  stable across longitude wrap. Mainline can anchor at
  AtlasWater_Point(node,2); narrow microstreams use their recovered
  unclipped endpoint identity above, pending actual seam validation.
- Define longitudinal rows and lateral bounds once, including
  normal feeder, gently approaching throat, short horizontal crest,
  moving body at the true descending height, dark/shadowed first
  receiving row, wider lower pool and taper back to original river.
  An ordinary curtain target is 3–4 wet cells wide and 3–4 rows
  tall, where actual drainage and fitted drop permit it. Both outer
  cliffs physically connect into the raised terrain. Derive stepped
  or mildly asymmetric banks from measurable terrain/capsule
  clearance, not independent random rocks or copied route coordinates.
- First enforce receiving water ownership and real wet/dry/collision
  continuity, then classify true hydraulic faces and swimmable pools,
  stepped solid cliff sides and walkable upper/lower shelves from the
  same geometry. Never overlay rock art on a live wet cell or draw a
  narrow waterfall over dozens of still-wet broad cells. Respect
  existing surface/swim/underwater, movement, ford and habitat rules;
  no accidental walkable ford in a newly contracted channel.
- Keep the familiar native palette4 and four frames. At the actual
  lip/wall contact, choose B3/BB/BC source words. Continue B9 across
  small falling rows and use the native dark 02C/034/03C-style
  receiving shadow on the verified physical ordinary-water foot,
  then normal pool/bank patterns. Generic shore masking must not
  protrude into the curtain. Retain existing hazard policy and avoid
  using a nonzero hydraulic code for a genuinely swimmable pool:
  nonzero river hydraulic bits are intentionally not swimmable.
- Use real dry cliff shape/neighbor topology to select the resident
  General rock face and returns, choosing compatible material. The
  Route114 ochre cliff is a Fallarbor secondary family, not a free
  interchangeable General tile; either use a consistent existing
  material or separately qualify compact regional art within the
  budget. Avoid massive uniform straight walls, isolated boulders
  as a substitute for cliff, or globally recoloring all rivers.
- Ensure AtlasWater_Sample and SampleBank (with/without bank output),
  AtlasWater_RiverNear/cartographic widths, point/row/ring streaming,
  local depth/collision and GEO inspection agree. The GEO inspector
  must seek a genuinely playable lower dry 3x3 landing with a
  useful viewpoint; a narrow event must actually fit on camera and
  have both banks. Reject a candidate that cannot meet the physical
  or visual contract, not pretend a cropped one-sided view is a pass.

**Step 2: expand the same profile grammar after the ordinary site is
visually accepted.** Use physically appropriate medium sizes and
rare grand curtains (Ever Grande 12x9 as the landmark reference),
with actual available water levels and width. Grand faces can use C1
white splash and extended terraces; wider high-discharge rivers may
need compound/split channels or overlapping native camera views
rather than narrowing to a few tiles. Avoid a global drainage rewrite.
Version new geography (proposed generation41) and retain <=40 terrain,
map, saves, art and existing proven systems.

## Acceptance gates before implementation can be called complete

- Require a natural, non-fixture small waterfall, at least one 3–4
  wide event in a single unobscured, actual 240x160 mGBA view showing
  feeder, whole lip/body, **both** rock contacts and receiving pool.
  Show actual daylight, original source/reference and released Atlas
  comparison beside the candidate. No pixel-diff goal for the whole
  different procedural landscape: verify the scene grammar. No
  location popup covers the evidence. Additional normal approach
  view demonstrates connected cliff geometry and playable dry shelf.
- Test medium and broad events separately across at least three
  predetermined seeds, and retain five-seed/15-site physical contract
  coverage. For broad cases, label overlapping left/center/right
  shots plus feeder/receiving views where necessary. If a natural
  stratum remains unobserved, report that limitation, not an
  artificial screenshot or a claim of visual parity.
- Four verified original live native animation frames; lower shadow
  vs C1 behavior appropriate to actual class. Actual blocked wall
  contacts and swimmable feeder/receiving pool, clear approaches
  and no false ford, steep grade, accidental dry obstacle, hazardous
  swimming admission or invisible wall. Peak per-tile and ready
  stream cost bounded; point/row/ring/map and bucket/wrap agreement.
- Preserve historical generations3–40 exact surface/bed and save
  fingerprints, all 500 wildlife and other established features.
  Review hydrology overlaps and lake/coastal receiving waters.
  ARM compile, sanitizer, full native smoke and specific live
  animation, swim/dive, slope, streaming and save/Continue
  regressions. Measure EWRAM/IWRAM/ROM with no additional persistent
  memory, zero extra slots or animation DMA, and existing strict
  four-display-frame underwater surface redraw bound. Physical GBA
  hardware remains a separate qualification.
- Owner visual review of the three-way comparison is required
  before reporting that the actual waterfall appearance is fixed.
  Passing generic smoke tests alone is not evidence of this.

## Original research decision

All six agents independently converged on local physically coherent
shape and class-specific native composition, rather than further
texture swaps. Research supports a narrowly scoped ordinary-fall prototype now.
The canonical microstream identity is source-proven; actual site
frequency and seam/profile qualification are concrete implementation
tasks, not a reason for another unfocused research swarm. Cave and underwater morphology must
subsequently get their own reference-first reviews. No source
implementation, ROM or save was changed in this research.

## Generation 41 implementation and validation

The compact carrier is a naturally narrow headwater with radius 1 or 2,
a well-aligned southward grade of two or three ordinal units, and a stable
unclipped endpoint identity. The whole changed piece and bank apron must
be inside its canonical water bucket. Preparation examines other ready
channel envelopes and every point in the bounded local scene; unsuitable
carriers remain entirely unchanged. It stores only the accepted anchor
variant in previously unused creek flags, and reuses the existing exhausted
creek scratch. No added persistent storage or graphics slots.

The engine uses the same genuine wet capsule across every row. Local
physical banks provide two connected solid rock runs, with narrowing stepped
returns, an upper terrace and flat lower shelves. The physical profile
retains the fitted high and low endpoints and genuine ordinary water below
the last descending row. Code 5 and 6 describe hazardous lip and face;
code 7 describes the swimmable, shaded first receiving row, not a hazard.
Fords reject marked hydraulic cells. Existing broad waterfalls and rapids
retain their geometry, animation and historical roles. The ready-only
camera stencil selects resident native B3/BB/BC, B9, 02C/034/03C and
190/170/192 art; no global palette rewrite, new DMA or new graphics.
The selector accepts occasional 2–5-cell physical carriers; the inspector
requires actual 3–4-cell compact scenes with both solid banks and a
safe dry landing. Some seeds have no qualifying compact inspector target.

Five natural host cases; all yielded 4×4 curtains, with actual terrain
and safe lower dry landing (no injected cells):

| Seed | Lip center x,y | Landing x,y | GEO steps |
|---|---|---|---:|
| 2928217779 | 25467960,-190067 | 25467963,-190062 | 371 |
| 1571784640 | 7102619,-1302211 | 7102622,-1302206 | 1710 |
| 42 | 5843148,-2514360 | 5843151,-2514355 | 803 |
| 4220706268 | 18785060,1512788 | 18785063,1512793 | 324 |
| 3833228140 | 10857188,1095064 | 10857191,1095069 | 2223 (third attempt) |

Seed 0 and 1704718496 did not yield a qualified compact site during
the bounded survey. The strict renderer/physical host test verified
9,600 frozen gen37–40 observations, 80 directly attached blocked bank
contacts, 160 hazardous cells and 40 swimmable shadow-foot cells, 80
native water joins and 140 ready reload reads. An independent geometry
audit checked 130 actual wall cells, 375 walkable shoulder cells and
1,433 exact ready ring matches against point, row and wrapped queries.
The pure profile test passed 1,876,992 dry cross-section checks.
The general historical physical fingerprint retained all 121,600
samples in gens3–40 and the macro planner matches through gen41.
A complete natural 129-point headwater trace remains wet and monotonically
descending. Its cold preparation expanded from 185 to 398 bounded
steps; 200 warmed host stream steps crossed 11 chunks with zero waits,
and 80,000 paired ready queries had unchanged host timing. Host timing
is not hardware cycle evidence.

The production ARM link measured EWRAM 258,076/262,144, IWRAM
28,760/32,768 and ROM 27,046,264/33,554,432 bytes: RAM unchanged,
ROM +8,112 bytes from generation 40. No new palette banks, tile slots,
or animation transfers. Exact verified ROM SHA-256
`ad55bc6eb39978846109cd533eaab5ef3379a34e855bd29edb7b95db80dc17a7`;
ELF SHA-256
`2a55fc1179b25bd40b37121bc2f6146399a3806333230e7a9939d92e8b077a28`.

Native mGBA tour `--waterfall-visual`, using two fixed hardware RTC
seeds (external RTC is advanced to local noon after New Game, without
changing the world or injecting a scene), verified:
- Seed 2928217779, left lip cell (25467958,-190067), complete scene
  bounds [144,240)x[24,136) within the actual 240x160 display.
- Seed 1571784640, left lip cell (7102617,-1302211), complete bounds
  [0,96)x[24,136) within the actual display.
- Both have native daylight 32/32 exact hardware palette entries with
  no weather gamma; all four live animation phases observed; real
  controller attempts into both solid walls blocked.
- The player swam in the ordinary receiving pool and its shadowed toe;
  an upstream stroke into the falling face was blocked.
- Native full-scene and centered swimmer screenshots are actual gameplay,
  not source renders. The centered view shows both tapered sides and
  the player under the fall. The full side view includes the upper feeder.
- The full native smoke passed all 276 PASS receipts, including compact
  waterfall, broad rapids, 42 geographic visits and 29 save/Continue
  checks. The waterfall-area Continue retained visible terrain, position,
  seed and discovery exactly. Aquatic, underwater, dive, map-revamp and
  generation-40 historical seabed native regressions also passed.
  Physical GBA remains untested.

**Visible remaining work:** the stock blue pool joins pale Atlas depth
water too abruptly beyond the immediate native rows; the outer rock
terraces are flatter and shorter than original Route 119 hills, and
the second scene has an inconsistent gray patch. These are visible
differences, not hidden by the passing animation and collision tests.
Before claiming identical appearance, extend the bounded, contiguous
native blue feeder/pool treatment with a natural outer transition, and
develop physically connected raised hill returns. Do not recolor every
river or add visual-only impassable geometry. Medium/grand waterfall
morphology, varied ordinary heights, rare-region coverage and the
cave/underwater reference-first swarms remain separate.
