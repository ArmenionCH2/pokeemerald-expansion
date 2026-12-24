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

## Remaining mountain morphology

The thin repeated straight terrace bands were partly presentation, but
partly geometry. A reference-quality, varied natural mountain landscape
will require a separate version-35 local relief morphology pass (not yet
implemented): preserve <=34 exactly, keep macro climate/drainage and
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
