# Native-looking procedural waterfalls — research and design

**Status:** research only, not implemented. Current released master is
generation 40 (de1bdfeeaad78700690292012163d2471e75695d).
The owner requested that six Astra 6.2 Ultra agents study real original
Emerald reference images together before changing the waterfall. Cave
and underwater re-research are intentionally separate later tasks.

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

## Proposed approach (design, NOT a committed implementation)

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

## Decision

All six agents independently converged on local physically coherent
shape and class-specific native composition, rather than further
texture swaps. Research supports a narrowly scoped ordinary-fall prototype now.
The canonical microstream identity is source-proven; actual site
frequency and seam/profile qualification are concrete implementation
tasks, not a reason for another unfocused research swarm. Cave and underwater morphology must
subsequently get their own reference-first reviews. No source
implementation, ROM or save was changed in this research.
