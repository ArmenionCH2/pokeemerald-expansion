# Exploration atlas revamp

Owner decisions (2026-12-24): prioritize the map before the next wildlife
expansion. One pannable atlas with semantic zoom, coarse unexplored
coastlines, separate discovery by layer, dynamic sight-based discovery,
manual pins and destination guidance. Permanent coarse exploration
history with adaptive fine detail under real cartridge save constraints.
No teleportation or route generation through unseen terrain.

## Player experience

- World / continent scale: show the macro outline of unknown land and
  ocean; do not reveal unknown inland rivers, mountains, biomes or names.
- Region / local scale: show appropriately detailed terrain only where
  discovered. Unexplored is black. Distinguish previously explored but
  generalized areas from exact detailed records; a historic mark is not a
  certificate that every point in its cell was visited.
- The existing eight zoom scales provide intermediate levels; zoom/pan
  changes presentation only. Use labels at a scale where they are useful,
  do not display an undiscovered location's name.
- Surface, underwater and individual caves have independent discovery.
  Start on the current layer, allow switching between known layers.
- The current location and selected pin are separate markers. Direction
  and straight-line tile distance are guidance, not a path or a guarantee
  of traversal. Cave-local coordinates must be scoped to their actual
  surface entrance; a different cave is not navigable as the same local map.
- Choosing **Set / guide pin** opts into an ordinary field notice: the
  existing location banner gives a bearing and straight-line distance on
  selection, and reports **Pin reached!** at a genuinely occupied destination.
  Press **SELECT** while unmounted and without a registered item to glance
  at the selected pin again. The map footer advertises `Field SEL` only
  when the item shortcut is available; the map remains the fallback.
  Moving dismisses a distance snapshot so an outdated number never follows
  the trainer. Arrival is an event, not a constantly refreshed HUD.
  Clearing the destination disables guidance but keeps its saved marker.
- Choosing **Remember pin only** records the cursor location without
  replacing the selected guide. Use it at a noteworthy viewpoint, cave
  tile, underwater location or place to revisit, not to track a roaming
  individual. **START** centers on the trainer's current place/layer. The
  existing **Set / guide pin** can later deliberately select that marker.
  There are still four shared slots, no species labels or automatic
  markers; repeated locations reuse their existing pin, and a full
  table cannot evict a marker. At a broad zoom, multiple projected
  matches require zooming in. Both forms of Cancel preserve the
  selected destination and its transient field cue.

## Engineering constraints

The current production map already implements incremental drawing, eight
scales, longitude wrap, panning, exact visited-tile rendering, a center
action and a debug-only admin overlay. Reuse the real terrain and native
window pipeline. The planner owns an existing 96×48 macro grid; read-only
coastline outlines may use macro height, never detailed hidden geography.
Zoom and map viewing must not mark exploration or change the world seed,
generation, wildlife population, or save position.

The previous 400-species build uses 257,904/262,144 B EWRAM and
28,648/32,768 B IWRAM. Save state v2 is 1,456 bytes including the
1,440-byte journal. Exact planet-wide history, all cave tiles and unlimited
pins cannot fit. Use fixed-size per-layer coarse discovery masks, bounded
fine records and a small bounded pin table. Only exact records reveal
fine terrain. Generalized history must be explicitly distinguishable,
and no earlier coarse discovery may be lost during routine compaction.
Keep existing save block size, protect original seed/clock and validate
supported older journal versions on migration; reject unknown schemas.
No raw flash sectors or emulator-only RAM.

Discovery comes from actual native world positions and layer, never map
panning, preview sampling, administrative inspection or a teleport's
untraversed interval. Bound reveal work per update and base the local
radius on actual traversal/visibility/elevation. Cave admission and
medium changes reset discovery context; retain the surface anchor and
cave-local coordinate distinction.

## Release gates

1. Host tests: old valid migration, bad version/corruption, exact and
   approximate distinction, no lost coarse discovery when full, dateline
   and poles, independent layer/cave identities, pin limit and persistent
   selection, distance and bearing, bounded reveal scheduling.
2. Actual linked ARM ROM: save ABI, EWRAM/IWRAM/ROM fit, no roster change.
3. Native mGBA: open the player map, pan and zoom unknown territory,
   inspect the fog states, switch layers, create/select/remove pins,
   save/reset/Continue, and verify the actual state has not been changed
   except by exploration and deliberate pin actions. Verify cave entry,
   return, diving/re-diving, and existing debug inspections.
4. Review screenshots and frame pacing, disclose any failed/unobserved
   paths separately, and retain physical hardware as its own qualification.

The approved visual concept is a design reference rather than a screenshot
of the game or a promise of the precise illustrated coastline.

## V3 storage and interaction contract

The 1,440-byte payload is partitioned into 967 bytes of adaptive exact
records, 432 bytes of coarse history (three 48×24 bitmaps, one per
surface/underwater/cave layer), four compact ten-byte pin slots and one
destination byte. The header stays 16 bytes: total 1,456. Coarse coverage
means at least one location in that cell was observed. At high zoom these
are neutral marks, and at close zoom an approximate-history indication
must not be interpreted as observed terrain. The cave history bitmap is
a geographic summary of caves visited somewhere in the macro cell; exact
cave-local records are keyed by the canonical entrance coordinates and
are bounded. If an old exact cave record is compacted, it cannot regenerate
the individual cave fog merely from its macro bit. A pinned cave can
still be accessed for pin management without inventing its lost detail.

V1 is first converted to its compact V2 representation in place.
Migration to V3 captures every old exact surface visit's coarse history
before discarding only enough older detail to fit the smaller fine
journal. No player terrain, seed or position is regenerated. V3
compaction discards oldest modified exact records first, never coarse
history or pin slots. Inexact coarse history is not an exact query
result. Unknown or invalid save versions are rejected.

Existing controls: D-pad moves the map cursor (one tile at the most
detailed level), L/R zooms, A opens cursor pin actions, START returns to
the actual player layer/location, SELECT switches discovery layers, and
B exits or cancels. L+SELECT is developer-only admin mode, with START
cycling diagnostic layers. Cave archive shows regional history and known
entrances, with separate local cave views. Pins may be placed in fog
without revealing it. Ambiguous same-pixel pin matches require closer
zoom rather than deleting an arbitrary pin. Four slots is an actual
storage limit, not an eviction policy.

Discovery uses bounded Manhattan rings from the actual occupied tile:
walk radius 3, walking at elevated terrain height 180+ radius 5
(200+ radius 6), surface swimming radius 4, submerged and cave radius 2.
Heights are existing planner values, not meters. Solid target faces
can be discovered, but do not reveal beyond blocked rays or corners;
underwater only water cells qualify. At most eight candidates per frame,
center first, with up to four compact chunk writes and a small recent
mask to avoid repeated expensive scans; stationary completed positions
do not continually re-record. These are empirical initial gameplay
parameters, not unlimited line-of-sight or implementation of flying.

Renderer uses the current eight zoom distances (1, 4, 20, 100, 1,000,
10,000, 100,000, world-fit tiles per sample), grouping them into semantic
Local/Region/Continent/World categories. At local tile-scale, actual
explored metatile classes drive small map glyphs. The neutral world
outline is drawn incrementally from the already resident macro plan;
fine terrain sampling has its own budget and never samples unexplored
points to fabricate detail.

### Continuous movement regression

An initial integrated ROM revealed when the player stopped, but a real
held-key trace exposed unrecorded intermediate tiles. The native camera
updates after the world tick, and holding a direction can initiate the
next step before camera offsets return to zero. Requiring settled camera
and avatar transition state simultaneously was therefore incorrect.

The corrected discovery origin uses the authoritative native actor's
previous coordinate during a valid cardinal stride (the last occupied
tile), or its completed current coordinate when the two agree. The camera
save position must match one of those endpoints; malformed stale bindings,
noncardinal jumps, unsupported actions and unready terrain are refused.
The world's chunk/local offset conversion handles adjacent apron tiles
and canonical longitude; cave-local geometry remains anchored to the
actual entrance. No predicted or interpolated path is recorded.

Native held-key walk/run/swim trace on the final linked candidate:
27/27 distinct authoritative occupied tiles recorded exactly, including
a chunk boundary crossing; maximum seven new exact tiles in a frame,
within the eight-candidate budget. The old trace ended with 96 exact
tiles but missing intermediate occupancy; the corrected one ended at
218. This is a real input-driven comparator, not a claim of unlimited
precise history. Physical dateline movement was not exercised in this
trace; the host contracts exercise wrap arithmetic. Trace SHA256
`d4a5287e0ffdf89f3f31b64307c869a4b054512b5f4bfc046390d517f38f5163`.

### ARM memory and bounded scheduling

Final candidate ROM SHA256
`58a2a16414d4c1967b83057177b84ea960e7e5879b45e84363ce860adf6c71e0`,
ELF SHA256
`d9431a0ec1c8561888532d86acb92e78eaf4b5ed00da2e1fab084e60aab32928`.
Linked EWRAM 257,904/262,144 bytes (4,240 free), IWRAM 28,752/32,768
(4,016 free), linked ROM 26,988,144 bytes. Relative to 400 baseline:
EWRAM unchanged, IWRAM +104 B, ROM +13,880 B. The linked roster verifier
confirmed the same ordered 352 land + 48 aquatic species.
All focused host state/codec/weather/discovery/navigation/cave tests
passed, as did prior selector fingerprints, terrain restore, swim,
stream and world-wrap regression tests. Sanitized final discovery test
also passed after the held-travel fix.

The actual final population tour reached all 50 resident records,
at most three sprite bindings, and 600/600 stationary scheduler
advances. The held-discovery fix also incurs more work during travel:
the fixed population route reaches 50 at display frame 5,882 versus
5,417 on the intermediate build with the missed-travel bug. These are
emulator display-frame measurements, not a measured physical GBA FPS
claim. Further travel-frame optimization is worthwhile; do not trade
correctly recorded exploration for an artificially faster broken route.

### Final native mGBA qualification

All three focused tours passed on the exact final ROM (above):

- `python3 dev_scripts/test_atlas_emulator.py --tour map-revamp`:
  eight selectable zooms, unknown black local area after panning 96 tiles,
  world outline, pin in fog without revelation, pin add/select/clear/remove,
  actual direction/distance, nonmutating map view, real walking discovery,
  21/21 completed positions during a held run/swim route (peak seven new
  exact tiles per frame), independent natural underwater discovery,
  surfacing with retained underwater records and selected pin, actual
  native Save/reset/Continue (21.464 emulated GBA seconds) with matching
  terrain, position, seed and discovery. Close zooms drew in 34 display
  frames from key input in the observer; broad zooms about 162–164.
- `--tour caves`: seed 2022020917, 23-step path to farthest reachable
  cave tile (137 open tiles), independent cave fog and real encoded local
  pin plus entrance, native Save/Continue (18.685 seconds) matching terrain,
  position, seed and discovery, climb back to original surface and open
  the known cave through the archive without mutating discovery.
- `--tour map-v2-continue-fixture`: explicitly controlled disposable
  version-2 records (current position and dateline/polar boundary).
  Actual native Save and cold Continue migrate to version 3, retaining
  seed/time, both exact tiles, coarse history, empty other layers and
  pins. No user save or synthetic production gameplay was involved.
- `--tour population`: 50 resident records and three native sprite
  bindings maximum, 600/600 stationary advances, independently confirmed
  with the same unmodified linked ROM.

Earlier native observer failures were traced to ambiguous local ELF
symbols and post-cave menu input readiness; corrected test observers
retained the corresponding assertions. The earlier genuine held-motion
discovery gap was corrected and retested above. An intermediate UI
revision also removed viewport-wide coarse stipple that made fresh
unexplored local terrain appear archived. Native screenshots verified
black unknown terrain, coastline outline, local pins, cave and dive
views, and a contiguous explored surface path after Continue. Physical
GBA performance and indefinite exact cave-local history are not claimed.

### Field guidance: temporary compass, not a route

The original uncurated Gen54 playtest (seed `2811747619`, RTC
`1798905600000`) placed a pin five tiles east in fog, overshot it by two
and reopened the map repeatedly to consult Guide E5, W2 and Here0. The
field implementation reuses the existing location banner and
`AtlasMapNav_Guide`, using the discovery caller's already validated and
actually occupied tile. The reusable cue tracker is transient: no pin
write, journey interpolation, fog change, pathfinding, auto-steering or
new persistent memory. A cave entrance anchor is explicitly an entrance,
not arrival at a location inside it. Wrong-layer/different-cave guidance
uses the existing status; actual layer changes refresh the notice. Sky
projection is not an occupied arrival; native carrier, registered-item
and field script/menu ownership retain priority. Non-guided markers do
not create notices, and no-registered-item SELECT remains the original
native interaction when no pin is selected. On a long journey the compact
`t` suffix means straight-line tiles, not route length.

Native replay modes:

```sh
ATLAS_PIN_CUE=surface python3 dev_scripts/test_atlas_emulator.py --tour map-revamp
ATLAS_PIN_CUE=layers python3 dev_scripts/test_atlas_emulator.py --tour map-revamp
python3 dev_scripts/test_atlas.py --case map_nav --case discovery --case state --case place
```

The surface tour sets a pin in genuine fog using ordinary map controls,
walks seven tiles east across it, requests a west-two glance, returns two
tiles west, waits for the arrival notice to expire, opens the real pause
menu with popup ownership released, clears only the selection, and tests
normal field SELECT and Save/Continue. The layer tour uses the ordinary
river dive site on seed `1571784640`; it requests guidance underwater for a
surface pin, surfaces, saves and restores the selected destination. No
teleports, injected item/actor/save, or hidden terrain operations. The
shortcut host test compiles the actual admission routine for all 64
combinations of world, valid save pointers, item, mount and selected pin.

#### Qualification on integrated `431af744`

- Actual surface field: five-east selected pin displayed `Pin E 5 tiles`;
  seven real east steps crossed the pin once, without leaving ordinary
  field control. One SELECT glance showed `Pin W 2 tiles`. Returning two
  west steps produced another exact arrival, then the notice expired at
  rest. Zero intermediate map openings (the original route used three
  map consultations). The displayed text and native popup's 22×3 tile
  allocation at base `0x107` were checked. Opening START removed that
  popup before the menu acquired its window. Clearing selection preserved
  the actual pin and restored the original no-registered-item SELECT
  script. Normal cold Continue in 22.067 emulated seconds preserved it.
- Actual freshwater layer: a surface pin at the swim position reported
  arrival on the surface, `Pin: change layer` underwater, arrival again
  after native ascent and after wet cold Continue (21.615 s). Pin and
  destination bytes were unchanged through ordinary dive/save/restore.
- Sanitizer host map-nav/state/discovery/place and the actual-function
  shortcut matrix passed. The matching silent ARM parent/candidate
  links were 261,240→261,292 EWRAM bytes (+52, 852 free), 28,840 IWRAM
  unchanged, and 15,901,964→15,903,636 linked ROM bytes (+1,672). The
  existing popup/window, palette and heap budget are reused, without
  another permanent HUD tile or sprite allocation.
- No destination: the fast path only checks the saved map schema and
  nonzero destination byte before calling the cue owner; successful map
  actions invalidate transient tracking. On this ARM link the local
  no-pin gate has 12 Thumb branch/load/check instructions in discovery
  and nine popup-state instructions in the location tick; this is static
  inspection, not measured CPU-cycle timing. No geo distance, nav decode
  or new window work occurs for the unselected pin. The native underwater
  Study route retained New Game readiness 23.021 s, the same 19 completed
  steps and first/repeat sights. Both ROMs reached the red gauge at display
  4100 and real surface at 4132 and restored at 21.632 s. The old fixed
  B+A pulse on the candidate landed during its last movement transition
  (previous tile 17,23 vs destination 17,24); three neutral frames reached
  actual stationary readiness at 84 air. A single new B+A edge caused
  immediate ascent; the parent was already stationary at 89 air. The
  regression now requires actual ready position within 12 display frames,
  at least 21 remaining air, and zero breath within four displays of the
  real input, not automatic expiry. Game ascent logic is unchanged.

This establishes native operation against the fixed ordinary routes, not
physical hardware performance, human route-finding ability, or proof
that every geographic destination is reachable. Cave/longitude/layer
selection and registered-item/mount admission have additional host
coverage; this batch did not equip a real registered item or sky carrier.


### Remember a place without replacing the current guide

An ordinary observation route on 42c5d90 (fresh world 2019744997)
established the usability gap: a Pikipek sighting at (26720581,-18)
could be marked only by replacing the existing guide to (26720589,-18).
The original pin was retained but manually recovering its selection
required panning back eight tiles. This is location memory, not a
prediction that the same Pokémon will be there again.

The new **Remember pin only** action reuses the existing 10-byte v3
pin slots and cursor projection/normalization logic. It does not call
the selection or transient field-cue reset operation. Existing guide
selection, removal and clearing remain explicit. The old A-confirmed
Cancel branch could reset transient cue identity even though it did not
change the saved pin table; both A-confirmed Cancel and B now do neither.
There is no new save version, persistent field or discovery write.

Actual native replay on fresh Gen54 world 2811747619 with the existing
ordinary east path: select five east, walk two east, Remember the
current occupied tile. The exact new slot's ten bytes changed, not the
other 1,446 save bytes or the 44-byte transient cue tracker and its
request/popup flags. The same-coordinate underwater marker is distinct.
A projected ambiguity refuses either action, duplicates (including at
capacity) preserve all bytes, four full slots refuse a new point,
and both forms of Cancel preserve the cue. The original active guide
still reads E3, guides to actual arrival, and all four pin records plus
selection survive normal Save/cold Continue. Deliberately selecting
the remembered surface pin later gives W3 and actual return to the
same occupied vantage, without claiming its former residents are
present. The footer and field captions were visually inspected.

    ATLAS_PIN_CUE=surface ATLAS_PIN_REMEMBER=1 python3 dev_scripts/test_atlas_emulator.py --tour map-revamp

The independent real dive route on world 1571784640 remembers the
occupied underwater point while keeping the original surface
destination. It continues to say change layer, then actual surface
arrival, and preserves both pins and selection through wet Save and
cold Continue:

    ATLAS_PIN_CUE=layers ATLAS_PIN_REMEMBER=1 python3 dev_scripts/test_atlas_emulator.py --tour map-revamp

The cave compatibility route verifies the actual cave entrance
anchor/local tile with no selected destination, including deliberate
later Guide/Remove, cave map and deep-tile discovery. The dedicated
cave persistence mode retains the detached entrance marker across
ordinary traversal, Save and cold Continue (the route first reaches
the cave with the existing developer GEO-assisted test setup):

    ATLAS_PIN_REMEMBER_CAVE=1 python3 dev_scripts/test_atlas_emulator.py --tour caves

The host map_nav suite independently verifies detached same-coordinate
surface/underwater and cave records with an existing active guide,
fixed capacity and identical cue identity after each added/duplicate/
refused marker. The existing state, place, discovery, old field
pin route and ordinary map presentation regressions remain separate
gates. These tests prove native emulator behavior, not physical GBA
hardware testing or automated species tracking.
