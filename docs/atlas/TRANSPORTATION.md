# Property-driven transportation

## Design decisions (2026-12-24)

Travel is an extension of the living-world simulation, not a separate list of
species-specific vehicle scripts. The player may attempt an interaction even
when the outcome is awkward or impossible. The properties of the individual,
rider and environment determine what happens. Failure has a readable reaction
and must leave everybody at a valid location.

* **Land** is a domain containing locomotion, riding, sprinting, climbing,
  jumping and digging.
* **Water** includes wading, swimming, fast swimming, diving, deeper diving and
  dealing with currents.
* **Sky** includes takeoff, hovering, gliding, powered flight and landing.
  A cavern is not intrinsically a no-flight zone; real clearance, the body and
  its wings decide whether a movement is possible.
* **Spatial** includes teleportation and portals. A Pokémon can remember places
  it personally visited, independently of permanent player exploration history.
  Memory decays gradually; successful visits reinforce familiar locations.
  Teleportation must not expose unvisited areas or land on invalid terrain.
  Portals are separate, established connections; their precise mechanics remain
  open.

## Free-dive pace: time or range (Gen54+)

On an unassisted dive, the D-pad makes easy strokes. Hold B with a direction
for a hard kick: quicker travel and a fuller bubble trail, but a shorter
journey on one breath. Surfacing is always available with A. There is no
new stamina bar. A real fast stride consumes an extra unit of air per
active movement update; merely holding B, a paused field and being carried
do not trigger the surcharge. Surface pace, old-world breathing rules,
carrier safety, terrain and save formats are unchanged.

On the same four natural riverbed tiles in two fresh Gen54 mGBA games
(seed 1571784640), easy strokes used **80 air in 111 display frames**.
On the parent, fast strokes used only 48 air in 76 frames: B was better at
both speed and range. Now those kicks use **92 air in the same 76 frames**.
Only hard kicks showed the extra bubbles in uploaded OBJ tiles. Holding B
at rest used 63 air over 64 display frames with no extra bubbles. At low
air, the mid-stride ascent restored the same surface buffer and VRAM as the
parent (20 + 3 display frames); that existing redraw delay is not a new
movement bonus. At-rest expiry separately took 18 + 2 frames on both ROMs.
The previous observer sampled after a fixed sleep and rejected the unmodified
parent mid-redraw; the new check starts at the actual zero, bounds both
phases and inspects all 1,024 hardware entries per layer. Gen53 replays
retain the original 48-air fast stride and show no extra bubbles. The separate
unmounted surface tour had implicitly used wall time: seed 1733660254 could
not execute its fixed nine-step return. That observer now uses the same fixed
RTC as the dive tour. Both reference and candidate completed 20-/12-update
surface strokes, a wet cold Continue, and the exact return to dry ground.

The soundtrack-free ARM link against `21a119df` uses 261,232 bytes of EWRAM
and 28,840 bytes of IWRAM (both unchanged); linked ROM rises by 128 bytes
to 15,900,172. The route numbers above are one corridor's measurements, not
a cross-world average or a physical-GBA timing claim.

Replay with `ATLAS_DIVE_PACE=easy` and then `ATLAS_DIVE_PACE=strong` before
`python3 dev_scripts/test_atlas_emulator.py --tour dive`. Without the variable
the existing manual/expiry/shallow-water tour is unchanged. The next qualification targets a longer route with an optional underwater
sighting, not a larger air budget.

### Natural underwater expedition (Generation 54)

A separate ordinary New Game tour uses the same seed `1571784640` (fixed
RTC `1744718435000`) and ordinary keypad input. No GEO inspection
teleport, injected actor, supplied save, or Dex flag write. First measured
on `f7575b0`. The 17-tile west/north/east/south
route with turns and rests took 561 display frames and 405 air at the easy
pace, versus 442 frames and 476 air with hard kicks on a separate new game.
Both reached the same local endpoint `(17,22)` with 179 versus 108 air.
After integrating the familiar-call and fin-animation changes, the three
optional tests repeated: 561/406 (178 left) and 442/476 (108 left), with
the same Study, red-air and cold Continue readings below.
These are measured route costs, including rests, not a universal per-tile
rate. The six-segment gauge gives feedback on remaining air, but the
screenshots do not establish that a human will discover B's cost unaided.

The same ordinary approach yielded a visible Goldeen and Magikarp after
four westward submerged steps. Goldeen was three tiles due east. A brief
right input turned the trainer without walking toward it; normal
START → FIELD STUDY recorded only seen bit #118. The menu occupied 383
display frames with 485 air before and after; 90 more locked frames left
air unchanged. B dismissal followed by another study showed recognition,
not another new Dex bit or any caught bits. Continuing the route reached
a red gauge with 89 air after 19 submerged tiles. B+A restored the real
surface map, then normal Save and cold Continue (21.632 emulated seconds)
restored the swimming state, seen/caught arrays, position, seed, terrain
and flash. Earlier diagonal approaches correctly returned the empty Study
hint, but it did not explain the head-on/three-tile requirement; this is a
wording/discoverability issue, not evidence of incorrect line-of-sight.

Reproduce with `ATLAS_EXPEDITION=study`, `ATLAS_EXPEDITION=loop-easy` or
`ATLAS_EXPEDITION=loop-strong` before
`python3 dev_scripts/test_atlas_emulator.py --tour underwater`. These are
optional **current generation** fixed-route regressions, not a replacement
for the existing independent underwater wildlife/layer tour. All three
modes assert the current world, each ordinary cardinal step and visible
field exit. The study mode also verifies the actual air gauge OBJ and the
Dex/save contract. No ROM/runtime or save-layout change in this proof.

## Shared model

Species supply default physical characteristics (height, mass, reviewed width
and length, shape and load support), abilities, strength, carrying capacity,
traction, buoyancy and movement efficiency. Individual condition, experience and
growth can later modify effective values. Do not infer passenger carrying from
a type, visual size alone, or the existence of an animation. Species exceptions
belong in data, not branches in movement logic.

Environment inputs come from authoritative terrain and collision properties:
support, slope, water depth, obstruction, horizontal and overhead clearance,
and later currents and weather. Unknown clearance must never be advertised as a
measured three-dimensional space. A locally authored cave ceiling or clearance
proxy is an approximation, not reconstructed 3D geometry.

Results distinguish comfortable, impractical and blocked. Reactions should
generalize (no room to mount, flail, fold wings, struggle, stop, fatigue), reuse
native animation/emote systems, and be bounded. A struggling fish on dry ground
and a large-bodied mount in a narrow passage are examples of the same model,
not hardcoded character scripts. Never grant passage through solid collision
merely because an attempt was requested; failed transitions must not strand the
player.

Consent is separate from physics. Trust is individually earned; an occasional
ride with a willing wild Pokémon does not automatically recruit the creature,
make it a permanent companion or imply instant friendship. Existing peer
relationships must not masquerade as player bonds. Injured, threatened and
unwilling creatures may decline.

## Local and planetary travel

The world circumference is 40,075,000 tiles. At ~59.7 updates/s, 8 updates per
running stride imply roughly 62 uninterrupted real-world days to circle it.
Native mounted movement cannot alone solve planetary scale. Keep local play at
natural readable cadence. A later map-scale travel system should advance
bounded route checkpoints, preserve world continuity, inspect terrain and
safe destinations, spend simulation time, and reveal only legitimately observed
areas. Speeds and stamina/food management balance are intentionally undecided.
Do not silently convert developer GEO teleports into gameplay transport.

## First implementation batch

Establish shared feasibility and reaction policies, reviewed carrier profiles,
terrain adapter, and actual player consent and ground riding where native
collision, ownership, presentation and save/load guarantees can be demonstrated.
Other domains' policy support does not prove playable sky, water, climbing or
spatial traversal. The first native interaction must preserve existing cave,
dive, duel, save and ordinary field controls. Stay within GBA EWRAM/IWRAM/ROM
limits and leave generation and save versions unchanged unless a separate
compatibility plan is approved.

Validation must distinguish pure host properties, linked ARM code, controlled
emulator fixtures, natural encounters and physical hardware. Verify refused
attempts, successful motion, terrain stop, release and ordinary control
restoration. Maintain the current 500-species roster. Record actual receipts
and limitations after integration.

### Implemented foundation

- `data/atlas/transport_profiles.csv` is the reviewed source for 48 of the
  500 active species, with 11 ground, three surface-water, three sky and
  one spatial passenger candidate; 30 are noncarrying profiles. Source
  height and mass are extracted from native species records; other
  physical estimates are authored and auditable.
  `python3 dev_scripts/atlas_transport_profiles.py --check` verifies the
  generated 960-byte ROM table. The remaining 452 active species are not
  yet reviewed for transportation and fail closed. Sobble's added brisk
  ground self-mobility supports the separate native escape cadence; it
  carries no passenger and changes neither roster nor consent.
- `AtlasTransport_Evaluate` / `AtlasTransport_EvaluateSelf` share physical
  checks while explicitly separating self mobility and passenger carriage.
  They return a feasibility state, reason mask, reaction class and local
  pace. No per-species conditionals or runtime memory in the pure policy.
- Native terrain readout uses ready ring semantics and matching collision,
  grade, depth and lateral clearance. Cave geometry reports horizontal
  passage width; vertical clearance is unknown. The ground pilot uses
  conservative authored width scale, outdoor open clearance and solid
  footing, not simulated three-dimensional body physics.
- The player's temporary consent table tracks four exact resident birth
  identities (88 bytes). A nonthreatening deliberate greeting on a separate visit,
  at least four tiles away between visits and after a 90 active-tick
  cooldown, earns one point; successful existing injury care earns two.
  Three points permit a request but physical suitability, health and
  current willingness still have to be checked. Cautious stationary creatures
  may acknowledge an ordinary approach; active retreat, recent sprint threats
  and combat prevent it. Riding still requires zero fear and noise. Failed requests never earn
  trust. No capture or permanent companion transition occurs. The existing
  native player-threat response receives earned trust only for the exact
  resident. New Game and Continue reset this session-only state.

### Ground-riding pilot controls and boundaries

Face an adjacent calm surface wildlife individual on dry land:
**A** greets, **hold R and press A** attempts a ride, **A while riding**
requests dismount. Start/Select must successfully dismount before opening
the usual menu/item action. D-pad uses existing native cardinal steps,
collision and streaming. A currently occupied, blocked, wet, ice or graded
tile cannot become a riding shortcut. An unsuitable request produces a
generic native curious, surprised, pensive, upset or sad emotion according
to the failure. No dedicated physical flail, stumble or mounting animation
has been created yet.

The rider is the existing player object. One already loaded native 32x32
carrier sheet and palette is reused beneath the raised trainer sprite; this
is not final seated rider artwork. The exact native resident is pinned in
the existing tracked pool, owns no second collidable world object while
mounted, and is restored under its original birth identity at a verified
adjacent dry vacant site. The bounded wild excursion stays within five
Manhattan tiles of its birthplace to reserve a legal release near its
existing territory; longer journeys require actual companion ownership and
safe handoff across world streaming. Dismount rejection keeps the carrier
until a valid release is possible. Save and terrain generation formats are
unchanged. The initial verified success path was flat, dry, surface ground
travel only. Later increments extend this pilot; see the mounted-ramp
section below and [transport transitions](TRANSPORT_TRANSITIONS.md).

Run focused host contracts:
```sh
python3 dev_scripts/test_atlas.py --case transport --case transport_profile --case transport_terrain --case ride_trust
```

The GBA link is required to verify native code and the explicit profile ABI.
Host-only tests and proposed capability rows do not establish playable
transportation modes.

### Verification receipt

Final ARM ROM SHA-256:
`c7a2e2e8d73496f1d588501b6dc6a0e9d42272b4390b72efcad72cd25a01d6ad`.
ELF SHA-256:
`d9083a80d266574fba3b8ea51afe6cc3f02715aac2be27ec93c09296a9e35ef7`.
Linked memory: EWRAM 258,016/262,144 (4,128 bytes free, +112 vs previous
257,904); IWRAM 28,752/32,768 unchanged; ROM 27,006,528/33,554,432
(+10,648 vs 26,995,880). Physical GBA hardware is not yet qualified.

Host checks include 300,000 independent 64-bit feasibility comparisons,
4,608 slope/traction/known cases, 256 capability combinations, 65,536
profile lookups, input catalog refusal tests, 400 dry/400 swimming
terrain samples, 58 reversible grades, 26 blocked cliffs, and 400 cave
tile checks. Four-recent-individual consent checks use distinct
immutable resident keys, departure/cooldown, care and refusal.

Native acceptance (`python3 dev_scripts/test_atlas_emulator.py --tour transport-ground`)
passed on an **unmodified production ROM**, using ordinary key input:
seed 2928217779, fixed RTC 1744718405000, fifth GEO plateau stop
(4591863,3617476), natural Stantler birth (4591862,3617472).
An unearned attempt gave an actual surprised emotion hardware sprite
without trust or mount. Three distinct greetings earned 1, 2 and 3 points.
At (4591860,3617474), calm carrier mounted with native carrier sprite 4 and
exact pinned resident 13. A south stride moved both to (4591860,3617475).
Sustained outward input preserved the exact position and mount at its
territory limit. A restored the original native birth identity, ordinary
foot controls and the map worked, save count advanced 0→1, and cold
Continue restored identical terrain, position, seed and discovery in
21.230 emulated seconds, with transport cleared. Screenshot shows the
existing raised trainer/carrier sprites, not final riding animation art.
The native tour proves the territory refusal, not every physical terrain
reason or every candidate mount. It is now included in CI.

Ten existing native focused tours (sand, penguin, woodland, Marill river,
500-roster water, volcano, aquatic, underwater, population and map revamp)
passed on this ROM. The Marill observer previously accepted an endpoint
inside the engine's intentional near-player no-spawn square. Exact
endpoint navigation and shorter pulses restored the same natural underwater
birth (22114201,-5532764) on the previous and current ROM. No spawn policy
was changed. The old broad save-menu cursor failure was reproduced on
the previous ROM after the mountain crossing: the raw START press happened
before movement finished. The observer now waits for actual stationary
menu readiness; the exact focused Save26→27 and cold Continue path passed
on both previous and current ROM. Broad smoke is a separate qualification.

Next: establish longer-lived companion/expedition ownership so local rides
can leave their home territory safely. Then extend actual terrain-aware
climbing and shore transitions, with reviewed carrying capabilities and
generic physical attempt animations beyond emotion bubbles. Water, sky and
spatial queries exist as policies only; native gameplay and individual
decaying teleport destinations still need implementation. Expand remaining
species properties gradually, retaining independent physical and social
semantics.

Full fixed-RTC smoke on the exact final ROM subsequently passed the repaired
mountain-crossing save path (27 successful saves). It then reached GEO48,
entered a native cave, opened the cave map twice with fog and traversed the
farthest reachable site (22 steps, 129 open tiles). The next existing strict
`caveTour` surface-exact-detail-count invariant at `emulator.c:592` failed.
The independent broad suite remains incomplete; the cave/discovery issue
requires investigation, and the invariant was not weakened.

## Extended local excursions (second batch)

The initial five-tile birthplace radius above was a qualification boundary,
not the final design. A consented ground ride now uses a separate **boarding
coordinate**, with a 48-Manhattan-tile temporary local excursion radius.
That coordinate is distinct from the immutable spawn key. The radius is a
deliberately bounded first streaming test; it is not the planned cruise
distance or a finalized fatigue system. Legal backtracking remains available;
a refused outward direction never automatically unloads a rider. The normal
physical, native collision and dry/flat checks still apply.

The resident pool appends four session-only relocation anchors (48 B) without
changing the 50 × 24-byte track layout or original key/track offsets.
At most one active mount owns a pinned resident. The ownership transaction
reserves an anchor and checks capacity before retiring the native actor.
Completed cardinal movement records canonical world coordinates (including
longitude wrap) and does not fabricate a return trail. During in-place
chunk streaming the carrier remains the same native presentation. Global
native teardown clears presentation and leaves the last proven location.

After a safe adjacent dismount beyond the original neighborhood, the
resident retains its original birth identity but gets a local roaming anchor
at the actual release location. Native movement and detached ecology
recognize this anchor. Returning within the original six-tile neighborhood
releases the extra anchor; riding the same individual again reuses it.
Retained relocation records are protected from normal eviction, and
fresh habitat admissions cannot recreate their old birth. Capacity
preflight follows the existing native reserve/commit contract. This is not
a permanent companion system: anchors, trust and resident records still
reset on cold Continue/New Game, and a fifth distinct relocated individual
cannot receive an anchor until one is freed. No persistent save fields
or terrain versions changed.

Further proposals for swimmer carrier transitions and general
self-locomotion reactions are in [transition design](TRANSPORT_TRANSITIONS.md).
The native ramp and later surface-water increments are implemented here;
underwater/sky/spatial and self-locomotion proposals remain separate designs.

### Extended excursion verification

Initial full-link ROM was built before the excursion source changes and did
not contain the new anchors; it was not accepted for transport qualification.
After recompiling the native callers, the verified linked ROM is SHA-256
`be87695445271efe96d7cb2d075c57a40dead23636c2d58b8cad9783e9b93e64`,
ELF `94f16ce955dcb180113ddbd0741d6edc448ee8e60b4d1e226e19586e49a67831`.
Linked EWRAM 258,072/262,144 (4,072 free, +56); IWRAM 28,752/32,768 unchanged;
ROM 27,010,024/33,554,432 (+3,496). Linked roster remains 500.
The native mount radius uses the shared tested seam/pole geometry helper.

Host sanitizer regressions passed for roam, orchard, water/land ecology,
behavior, encounters, bonds, native groups, state codec, discovery and caves.
Four anchors, transactional rollback, retained eviction refusal, correct
re-attachment, local roaming and home return were tested; 122,412 excursion
seam, pole and radius checks passed. No physical GBA hardware test yet.

The optimized native `transport-ground` observer on the unchanged production
ROM found the same naturally admitted Stantler birth (4591862,3617472), seed
2928217779, fixed RTC 1744718405000. It verified an unearned refusal and
three real greetings. The actor had wandered since the previous build;
boarding actually occurred at (4591857,3617475), not the former scripted
route position. Fourteen normal cardinal riding strides crossed the east
chunk 229592→229593, back west to 229592, and south chunk row 180873→180874.
Four uninterrupted south strides used held D-pad input, each recording exactly
one completed pinned coordinate. Native sprite 4 and resident 14 were unchanged
through both streaming axes; the original birthplace was outside the loaded
map at destination (4591859,3617481), twelve Manhattan tiles from birth.
Ordinary A restored the same original native key into the retained local
territory (4591859,3617482). Foot controls, map, saving (0→1) and cold Continue
(21.062 emulated seconds) passed; transient trust and anchors cleared as
documented. No fixture substitution or game-state injection. The native test
proves this actual 14-step route, not the full 48-tile physical limit or all
mount profiles.

The separate cave-discovery observer now verifies exact-record pressure
compaction rather than assuming a shared bounded journal never evicts old
surface details. A host pressure fixture validates minimal oldest-prefix
eviction while preserving other exact records in order, permanent layer
histories and pins. On the final ROM a natural cave entry at
(3339611,4043105), 22 steps to the farthest point and 129 reachable open
tiles passed; 40 exact writes with no eviction in the focused empty-journal
case, map viewing/pins, cold cave Continue and return to original surface
also passed. Full broad pressure replay is evaluated separately.

Full pre-publication-token ROM `be876954...` fixed-RTC broad smoke passed
all 29 saves, including the previously failing full-journal cave path.
At frame 235157 the actual old journal used 964 bytes; expanding the
cave record from 36 to 40 bytes required 968 bytes, exceeding 967. The
observer proved that exactly the minimum oldest surface record (23 bytes)
was evicted, leaving 945 bytes; 40 cave writes, every surviving record and
all permanent histories preserved. Cave Continue and the final taiga
Continue passed. The supposed previous cave regression was expected
compaction, not cross-layer corruption.

A focused map-revamp run on that ROM exposed a second observer issue:
the emulator display boundary interrupted the engine inside native journal
memmove, so a snapshot could read partially copied bytes. Read-only natural
CPU stepping recovered a valid journal without injecting state. Added
a one-byte volatile publication marker around the synchronous discovery
batch in `atlas_world.c`. The observer waits at most 100,000 native CPU
instructions, asserts the same display frame, and still fails malformed
committed records or more than eight new marks in a display frame.
No save or discovery-policy change and no additional linked memory.

The final token-enabled ROM SHA-256 is
`5e963e966cec3cc3065716c8d324a5ea184c36cc61157a3db0ab10c9689014b6`,
ELF `7dd3db7eb72852680fe8368a3c0cbe31ae178b9e5d80610f1a0a7edf2951c17a`.
EWRAM/IWRAM remain 258,072/28,752 bytes; linked ROM 27,010,032 bytes.
Final optimized natural 14-step transport tour re-passed with identical
identity, positions and save/Continue; all nine previous habitat,
aquatic, underwater and population focused tours passed. Map-revamp
passed 21/21 held field positions, peak seven marks per display frame,
independent layers, pins, map and native Continue (21.447s).
The repaired observer waited 23,955 instructions at the former failure
frame 5073, without extra display frames (max observed 59,142).
The complete fixed-RTC broad smoke subsequently passed **on the exact final token-enabled ROM** as well (exit 0, all 29 native saves and Continue operations). At frame 235157, the native cave journal grew from 36 to 40 bytes against its 967-byte budget (964 - 36 + 40 = 968), evicting exactly the minimum oldest 23-byte surface record, leaving 945 bytes. Forty exact cave writes preserved every surviving exact record and all permanent layer masks; cave Continue (18.769s), ladder return, separate archive and final taiga Continue (22.067s) all passed. The focused map-revamp observer used 14 bounded publication waits, maximum 59,142 native instructions within the same display frame, with 21/21 positions and peak seven new tiles per display frame.

## Mounted native ramps (Gen54 transport increment)

Ground riders may now traverse **ordinary native walkable ramps** with
verified signed grades of +1 or -1. The mounted gate shares the existing
ready-grid, collision, clearance and physical carrying policy. Grade is a
signed native movement receipt, not an estimate from the artwork. Boarding
and dismount still require verified level dry terrain; unknown,
obstructed, aquatic, ford, ice and cave conditions remain refused.
The 48-tile excursion and immutable birth identity remain unchanged.

The exact accepted grade chooses the existing native 27-motion-tick ascent
or 16-motion-tick descent. Carrier height is the native climb displacement;
the rider is always raised by twelve pixels relative to that carrier at
committed presentation. Both return to their ordinary offsets on touchdown.
The original held-cardinal ownership receipt now recognizes the stair action
range. No species-specific paths, new save fields, or new terrain generation.
The existing volatile field transaction marker covers native sprite
movement, camera/wildlife synchronization and OAM-buffer publication so an
observer can distinguish interrupted work from a committed sprite mismatch;
the marker is not a hardware double buffer and does not change field actions.
Run `python3 dev_scripts/test_atlas.py --case mount_motion` and the
current-generation `--tour transport-ramp` native acceptance.

Host sanitizer checks passed 819,205 terrain/readout/traction/boarding
cases and 121,772 native action/offset/cadence checks. Generic transport,
44 reviewed profile lookups, trust, roaming, terrain readout, slopes,
highland and mountain contracts passed. Provenance, native assets and
emulator lock also passed. The linked roster remains 500 species and
the ARM image consumes 259,088/262,144 B EWRAM, 28,760/32,768 B IWRAM,
27,116,392/33,554,432 B ROM (+344 ROM bytes, unchanged RAM).

Native acceptance used the exact final production ROM SHA-256
`4d790b79e672ac59e82ba95bbe30f3679f2a52d9ccf860236e051459450553c9`
(ELF `a9c6d63aa8cc30f6688ffbfbbd1fe14f090f5940e726ee5a7271b1045eb7effe`).
Fixed RTC 1744718405000, seed 2928217779, current Gen54 plateau GEO16
visit 5 lands at (4591871,3617476), eight tiles east of the historical
Gen34 landing; the same Stantler birth (4591862,3617472) remains legal.
Ordinary R+A refused unearned consent, then three separate A greetings
earned points 1, 2, 3; the trainer mounted at (4591861,3617469) with
exact resident 11 and carrier sprite 5. The natural ramp from
(4591858,3617476) to (4591857,3617476) has exact native entry and semantic
words 31b2/b708 → 31af/b808. Both directions traversed with actual keys,
each motion pixel 1–15 observed (mask fffe), exact ascent lift -4..+1
and descent -1..+3, 27 native ascent motion ticks and 16 descending pixels;
native sprite ownership and relative offset were checked throughout.
A genuine 359a cliff at (4591839,3617476) refused 48 held input frames
at adjacent (4591840,3617476). Ordinary A released the same birth identity,
neutral rider offset restored, save counter 0→1, cold Continue 25.533s
with identical position, terrain, seed and valid local discovery. No test
game-state writes and no physical GBA qualification.

During the first natural trial the display boundary interrupted the native
sprite advance before carrier publication (rider already -11, carrier
still 0 at pixel 2). The old camera-only marker missed this phase. The
expanded field marker allows the observer to wait for bounded real native
execution and then assert the exact same motion contract. On the final run
13 logged waits completed within at most one additional display boundary,
maximum 188,780 native CPU instructions. Actual OAM receipts and screenshots
were captured at the ascent/descent extrema. The native motion policy was
not changed to satisfy the observer. The test is in CI; the older historical
ground tour remains separate.

This qualifies local ground climbing, not autonomous wildlife climbing,
long-distance companion ownership, water/sky/spatial rides or final
seated artwork. Next: surface-water carrying with Floatzel, using the same
consent, capability and ownership model and native swimming collision.

The historical Gen34 flat-ground regression passed on the final source ROM
through the verified disposable replay. The broadened marker altered
observer timing and the naturally consenting individual boarded from
(4591859,3617475), an exact independently sampled flat component
(entry31af, semantic c618). The observer added only this newly witnessed
start route, retaining the original endpoint, both chunk rebase checks,
four consecutive held south strides and full identity assertions.
Twelve actual strides retained resident14 and sprite4 to
(4591859,3617481), safely released the original Stantler at
(4591859,3617482), restored map and foot controls, and passed save0→1
and cold Continue21.498s. Transient consent/anchor cleared normally.

Full fixed-RTC native smoke also completed on the exact final ROM, with
283 gameplay receipts plus ARM observer ABI, 30 successful saves and
30 cold Continues (including initial Continue), final taiga Continue
25.985s. The real cave-discovery pressure journal grew 52→56 bytes and
evicted exactly the minimum oldest 23-byte surface prefix; 36 cave writes,
all surviving journal records and permanent histories remained intact.
The broad result did not require changes to ordinary unmounted movement,
save storage or the terrain-generation contract.

## Surface-water carrying (Gen54 transport increment)

A player already swimming on ordinary surface water can earn consent
from an adjacent reviewed water carrier, then request a ride. Ordinary
A greets a facing eligible carrier; other ordinary A interactions retain
their priority, and a swimmer facing no eligible carrier can still dive
with A. R+A is an explicit request, including generic refusal for a
noncarrier or empty facing square, rather than inadvertently diving.
An active rider cannot dive. A requests safe release, and Start/Select
require successful dismount first as for the existing ground rider.

Ground and water use the same 28-byte native mount session, immutable
birth key, excursion origin, single resident pin, shared resource
reservation and existing 48-tile voluntary local excursion. The mode
uses existing byte19 padding; no new save or world generation version.
No direct land-to-water boarding: both swimmer and carrier must be on
verified ordinary surface water. Each step uses native collision and
the exact surface habitat rule, then validates both endpoint depths
and both perpendicular side lanes. The side clearance uses the minimum
depth along each lane and a carrier-specific draft. Native walk collision
on legal water remains intact; only the existing verified swim exception
applies. Fords, hydraulic hazards, ice, unknown and dry terrain cannot
pass. Within allowed water, Floatzel, Lapras and Mantine have reviewed
physical profiles and native 32x32 sprite assets; a profile is not an
observed live ride. Shallow or narrow permitted paths may slow travel.

Water riders reuse native local motion paces rather than ordinary
swimmer stroke delays. Boarding restores the native trainer tile frame
from the existing sprite sheet and yields swimmer presentation ownership.
The carrier and raised trainer update through the existing native
presentation transaction. Dismount requires an actual vacant same-layer
ordinary-water neighbor that passes the same depth/width policy and
native aquatic habitat check, with the same original resident restored
through the existing reservation/commit path. The ordinary swimmer
renderer and diving control resume after release. No new sprites beyond
the existing carrier presentation mechanism; no persistent companion
or underwater mount implemented.

Host ASan/UBSan: 19,446 water-policy cases, the previous 819,205 ground
gates and 121,772 native stair/cadence checks; 9,142 real water-edge
receipts (514 narrow, 7,669 wide, 1,001 shallow, 7,235 deep), 374 dry
refusals, 16 ford, 150 hydraulic, and 60 stale source/side vetoes. Tests
verified reciprocal lane depths, raw native collision and unchanged
stream/cache state, including current Gen54 and historical ford/hydraulic
sites. Existing profile, trust, behavior, encounter, water ecology,
swim, discovery, roaming and source asset/provenance checks passed.

Final ARM candidate SHA256
`ccf755c48209e93c068876cfe9693dfd1e28636dd963e6d6853dc57b6a479441`
(ELF `47135c04f1fd4ee8beddbe55ef77951172ebba76e977d31d8a26844a02c36387`).
EWRAM 259,088/262,144 B and IWRAM 28,760/32,768 B unchanged from
mounted ramps; ROM 27,117,776/33,554,432 B (+1,384). Linked 500 species
verified, no geographic or save schema change. The initial parallel
cold-build object predated the new mount API, so its failed link was
not used; final incremental relink succeeded before any native test.

The first real Floatzel at (21916164,626017) demonstrated refusal
and one earned greeting, but its timid temperament and repeated close
approaches kept the subsequent consent unobserved. We did not change
the live fear policy or insert an actor. A second, independently source-
qualified steady individual at (21916161,626023) in the same actual
river admitted naturally using normal input and quieter approaches.
Fixed RTC 1744718405000, seed 2928217779, stock Gen54 GEO River visit2
landing (21916160,626010). Three separated greetings earned 1,2,3;
R+A boarded at (21916160,626025), resident11 and sprite5. Exact native
trainer source pixels matched mounted OBJ VRAM, distinct from the ordinary
swimmer frame. 22 cardinal movement receipts plus one deep six-motion-
tick native current-action stride retained the same pin and carrier.
At (21916164,626013), 48 held north frames into dry bank (21916164,626012)
failed to move or drop the carrier. Normal A on deep water released the
same individual and restored native swimmer OBJ VRAM and neutral rider
offset. The no-target R+A preserved breath0; ordinary A at
(21916164,626019) dived, ordinary A surfaced, and normal swimming/walking
returned ashore (21916164,626010). Save0→1 and actual cold Continue
22.519s restored identical visible terrain, seed, position and valid
discovery, with the transient mount/trust cleared. No native memory
injection or fixture substitute. Actual hardware OAM and screenshot
receipts were captured; physical GBA hardware remains untested.
A fixed post-release south stroke was initially obstructed by ordinary
wildlife. The observer instead selected a naturally vacant facing position
within an independently surveyed 45-cell passable deep-water area, preserving
all actual dive and release assertions.

Lapras/Mantine share the property-driven water policy but have not been
individually qualified in a natural ride. Fords/rapids and width limits
are host-proven, not all individually exercised by this Floatzel tour.
Long-distance ownership, direct shore boarding, true underwater mounts,
sky and teleport remain future batches. The raised rider/carrier prototype
uses existing native sprites; mounted reflections and final seated art
still need dedicated visual polish. The game does not yet grant flight
or amphibious traversal merely because a species can physically move.

Regression on this exact water ROM: historical Gen34 Stantler flat
excursion passed 16 real strides from newly observed boarding
(4591864,3617474), source-verified level route, two streaming axes,
four held successive steps, same identity and cold Continue21.498s.
Current Gen54 natural Stantler ramp ascent/descent also passed the
unchanged exact signed grade, full fffe pixel masks, rider/carrier
presentation, blocked cliff, release and cold Continue25.533s.
The observer's instruction ceiling expanded from 250,000 to 500,000
while retaining the strict maximum two display advances; actual max
296,458 instructions over two frames. All alignment, identity and
motion assertions remained exact. Broad fixed-RTC native smoke passed
283 gameplay checks plus ABI, 30 saves and 30 cold Continues,
final25.985s; cave journal pressure retired only the minimal old
23-byte prefix, preserving all survivors. These ran in isolated
harness output directories to avoid concurrent save/ROM mutation.

## Submerged carrying (Gen54 transport increment)

Underwater riding is a separate current-layer capability, not a change of
identity for a surface carrier. Enter an ordinary free dive first. Face a
reviewed aquatic individual on verified submerged-passable terrain:
ordinary **A** quietly greets it within three straight cardinal tiles
through a clear native lane; **R+A** requests a ride from an adjacent
tile only, **A** while mounted
requests safe dismount, and **B+A** explicitly surfaces even if a vacant
release tile is unavailable. Ordinary A away from eligible individuals
still surfaces, R+A with no adjacent target refuses, and B swimming is
unchanged. A remote greeting requires a settled approachable individual,
verified current-layer habitat and unobstructed native lane; an intervening
actor or solid bed vetoes it. It does not command movement or grant a
ride, even after familiarity is earned.
Trust requires distinct visits, cooldown and the current exact full
birth key including layer. A same-species surface individual does not
inherit underwater trust or vice versa.

The transport CSV's previously reserved final byte now stores reviewed
maximum submerged passenger depth: Floatzel 12m, Lapras 80m and Mantine
60m. These are authored gameplay envelope estimates, not canon or
real-world physiology claims. Zero means no reviewed dive capability.
The 18-byte profile ABI and 28-byte mount session remain unchanged.
Surface-water carriage alone does not authorize underwater transport.

Both center endpoints and each candidate side lane need exact ready
submerged-passable terrain, verified depth, draft and maximum envelope.
A clear side lane must remain within the carrier's depth range at both
ends. Native collision, actual aquatic current-layer habitat and
existing submerged bed-rock checks remain authoritative. The shared
48-tile local excursion and one-carrier resident ownership remain.
No land, ice, ford, hydraulic hazard, shallow or solid-bed shortcut.

The ordinary free-dive breath clock is not extended or refilled by a
mount. The existing diver silhouette and breath indication stay active.
Upon safe submerged release, the original native individual is restored
to a verified free adjacent underwater tile with the same full identity.
Emergency or expired-breath ascent may occur during a movement;
the carrier's detached record retains its last committed position
and original underwater identity before presentation is freed and
the ordinary surface layer transition begins. The player remains
free to surface even when all neighboring release cells are obstructed.
No new saved state and no automatic cross-layer migration of mounts.

Host regressions passed exact independent same-coordinate layer
ownership/trust, last-committed dive retirement, 50,084 submerged
policy cases and 6,817 actual ready submerged edges, including
426 side-lane refusals, 782 bed-solid contacts and 3,008 edges deeper
than 60m. Existing surface 9,142 edges, 19,446 water policy checks,
819,205 ground gates, stair cadence and transport profile/reference
checks still pass. Existing behavior, encounters, water ecology,
swim, roam, native art/provenance and script contracts passed.

The final native production ROM is SHA-256
`1ec709e3a0a0493e88cf3c5bc6577a57014a3410e1e43bcfd00363ddc6ca9437`
(ELF `a140afab18eb6d7e3b2a4044303335427f05b5a3f891ffe20d1be237f4fba52c`).
EWRAM259,088/262,144 and IWRAM28,760/32,768 unchanged, ROM
27,119,656/33,554,432 (+1,880 bytes versus surface carrying).
All 500 linked species preserved.

Natural test: fixed RTC1744718405000, seed2928217779, ordinary GEO
River visit9 (208534,4881824). Bold native underwater Floatzel exact
birth(208518,4881836), resident22. Actual ordinary travel and dive
admitted this identity; no fixture or game-state writes. Earlier
native runs observed an independent steady carrier near River visit10,
but adjacent chasing exhausted breath and greeting remained unobserved.
The prior adjacent-only ROM nevertheless passed with the bold River9
individual and ordinary fast/slow swimming. We improved the live UX
rather than reducing trust or fear thresholds. On the final quiet-
greeting ROM, distant R+A at range3 safely refused with no native ride,
trust increase or accidental surface. Three distinct ordinary-A
greetings at actual range3 earned points1,2,3 over separate dives.
Only an actual adjacent range1 request boarded at (208518,4881837),
native resident22 sprite4. True cardinal mounted movement and continuing
breath decrement, real shallow north-bank refusal, nine cardinal cells
to actual connected solid seabed at (208528,4881831) held East 24 frames
without movement/ownership loss, nine return cells, ordinary A release
of the same underwater identity and actual diver art in OBJ VRAM passed.
Re-dive/reboard, actual B+A ascent, second re-dive/reboard and natural
breath expiry all passed; the original underwater resident was
detached at the last committed position, old carrier presentation
retired, and ordinary swimming restored. Dry return, save0→1, and cold
Continue22.000s restored exact terrain, position, seed and flash.
No physical GBA hardware tested.

Only Floatzel has a natural ride receipt; other two reviewed profiles
remain source/host qualified. Bed-solid collision and deep-depth caps
have extensive real ready-grid host receipts, and actual shallow-water
and connected solid-bed refusal both passed native play. Automatic
expiry was observed while mounted at rest; the mid-stride last-committed
retirement rule remains source and host qualified. Cross-layer mounts,
full companion ownership, air transport and final riding animations
remain future work.

The dedicated existing underwater native tour passed the exact final
ROM and a previous source baseline with all original actor/identity
and redive assertions. The legacy observer occasionally sampled a native
camera transaction at consecutive physical display boundaries. Bounded
ordinary CPU stepping now requires the actual markers to clear before
inspecting native state, with a two-display bound for ordinary updates
and 24 only during a real bed-visibility/breath-layer transition.
Measured on both ROMs: 226 marked observations, 136 crossed physical
displays across the tour, six layer transitions (13/23/14/22/14/20
display frames); maximum23. The held-key frame budgets account for
these waits. This is an existing synchronous full-bed redraw delay,
not a performance improvement or new mount overhead; a later incremental
layer-rendering optimization could improve the transition experience.
Dedicated ordinary dive, layer safety and old controls still passed.

Final exact-ROM regression: 283 broad native gameplay checks plus one ABI
check passed, with 30 saves and 30 cold Continue checks. The last taiga
Continue restored terrain, position, seed and flash in 25.985s. Historical
generation34 ground, ramp and surface-water mount tours passed on the
same final ROM, including ordinary diving after surface release.
Host sanitizer contracts and generated data verification passed.
Linked EWRAM 259088/262144 and IWRAM 28760/32768 are unchanged;
ROM 27119656/33554432 (+1880 bytes from the surface batch).

## Local sky carrying (Gen54 transport increment)

Outdoor voluntary flight extends the exact resident excursion instead of
teleporting or pretending the player is walking on solid terrain. Reviewed
Braviary, Yanmega and Corviknight profiles have SKY passenger capability.
Self-flying species do not implicitly grant passenger support. Existing
trust/consent gates apply to an adjacent calm, healthy individual; R+A
requests a ride on dry level boarding pads, A requests safe landing.
No change to world generation, resident identity, or save format.

A separate cardinal sky adapter requires ready native surface entries at both
centers and four side cells, excluding unassigned, cave-only and portal
centers. The exact native walking collision remains unchanged; the air
corridor counts recognized paired surface lanes. An independent dry level
pad corridor excludes water, crown, boulder, cliff and blocked terrain.
Width remains an authored metre-per-tile proxy; outdoor length and height
are open-axis estimates, not 3D or wing clearance measurements.

Native camera, map border, range, directional/elevation gates and
projected actor current/previous coordinate reservations remain in force.
Only the sky adapter allows a verified otherwise floor-blocked edge.
Every cardinal travel receipt updates the original pinned carrier, with the
same 48-tile excursion radius and reversible air edge policy; no fuel
cutoff. Dynamic actors can temporarily obstruct return lanes. Cave or
underwater takeoff, native follower NPC transport and automatic
cross-layer riding are not supported.

Sky travel suppresses ground effects, forced currents, interaction, native
encounters, cave/warp triggers, and menu/registered-item activation until
landing. Ordinary swim pose and breath remain inactive above water.
Presentation uses native carrier art 16 pixels above its projected floor
and the trainer 12 pixels above; sprites render ahead of terrain. This is
low-altitude local flight, not full species-specific takeoff/landing
animation. Landing requires dry adjacent native carrier placement and exact
ownership commit. Failed landing retains the ride; no ordinary menu or
save is allowed over unsafe tiles. If presentation/ownership unexpectedly
fails during a valid surface excursion, field input reloads the original
verified dry boarding location in the same world. This failure recovery
is not a teleport ability or ordinary landing fallback. It preserves the
last committed carrier record but does not guarantee immediate
re-admission if the detached individual is over unsafe terrain.

Host qualification before the temporary cloud workspace was interrupted:
132,326 pure sky capability/clearance/landing cases; 12,168 real
ready reciprocal edges across current and historical terrain, including
2,262 wet and 2,999 raw walking-blocked contacts (328 crown and 426 cliffs);
8,118 independent level pads, 1,969 narrower than air and 1,051 uneven dry
non-pad edges. Twelve portal center and 42 stale-stencil vetoes passed
without mutation of stream/map counters. Exact extracted native-space
helper tests passed 4,128 gate and 960 actor-occupancy permutations.
All three approved sky carriers and six self-only flyers pass distinct
load/capability/clearance tests; 44 profiles and 65,536 species lookups
retain the existing ROM ABI. Prior ground/water/dive, ride trust, roaming,
behavior, encounter, water ecology and actor ownership contracts passed.
The interrupted workspace was recovered and the above contracts rerun
successfully. The first native Corviknight pursuit could not achieve calm
adjacency reliably. In response, ordinary A now allows a quiet clear-lane
greeting at range 1–3 for reviewed sky carriers on dry surface only.
Existing adjacent R+A, exact identity, trust, fear, noise and health gates
remain unchanged. Other land and surface-water greeting ranges remain
unchanged. The final quiet-greeting ARM ROM is
`17e62b25f1e2bab84ac2a826df5c9b64708847a713fc8f57e241bfdd2bf67a66`,
ELF `b340e5dc20f35539722bfcc8c542c678325afefb9fa811a0788fda9d03e9b99a`.
EWRAM 259088/262144, IWRAM 28760/32768 unchanged, ROM
27122600/33554432 (+2944 bytes versus underwater carrying).
All 500 linked species (428 land, 72 aquatic) preserved.

Two independently sampled natural native routes passed:

- Corviknight, fixed RTC1744718479000, seed1704718496, Taiga visit11,
  actual birth(18367660,7022245). Three distinct range3 A greetings
  earned trust1/2/3; distant R+A and actual adjacent one-point request
  refused without granting points or ownership. Takeoff at
  (18367660,7022248), resident10 sprite5. Five ordinary cardinal strides,
  native six-update sky action and complete three-cell raw-blocked tree
  crown crossing, center tile370 at (18367664,7022245). Above the solid
  crown A/START/SELECT/R+START refused without changing screen, save or
  carrier. Landed opposite dry side with original native identity,
  neutral trainer Y2 and native priority2 restored. Save0→1, cold
  Continue24.444s restored exact terrain/position/seed/flash with no
  transient carry ownership.
- Yanmega, fixed RTC1744718405000, seed2928217779, Tributary visit19.
  Actual birth(11062491,4897729), original native resident28 sprite5.
  Same three range3 greetings, distant and adjacent one-point refusal,
  physical takeoff(11062492,4897727), native cardinal flight north to
  surveyed bank and actual raw-blocked river overflight. Ordinary
  swimming and breath remained inactive; A refused over water.
  Returned to legal dry pad, same identity and ordinary trainer
  restored. Save0→1 and cold Continue21.816s passed exact position,
  terrain, seed, and flash. One native OAM receipt required one neutral
  frame; observer permits at most three while retaining strict actual
  OAM, pin and position assertions.

No fixture writes or fabricated habitat. The Corviknight quick-step
observer measured six native updates; one real publication required
263287 CPU steps across two physical displays (bounded max two; prior
250k CPU cap too short). These are test observer timing improvements,
not gameplay changes or relaxed movement/ownership checks. Existing
historical ground, ramp, surface-water, current submerged riding,
ordinary dive and underwater ecology native tours passed on the quiet
ROM. Physical GBA remains untested; Braviary is host/source qualified
only, and cave flight and long-distance air travel are separate future
work.

Final exact-ROM regression: fixed RTC1744718405000 broad native smoke
completed with 278 PASS receipts (including ARM observer ABI), 30 save
completions and 30 cold Continue checks; final taiga Continue25.298s.
The first non-fixed-RTC run on the quiet ROM stopped on the old
single-pulse GEO entry observer, not on a sky/ownership assertion.
The test now allows only bounded retries from an observed ready start
menu or unlocked ordinary field and retains the actual GEO callback
assertion; fixed-RTC full smoke passed without weakening gameplay
checks. The earlier non-quiet candidate also passed broad smoke
(266 PASS, 27 saves/Continues; seed-dependent opportunities differ).
Both final combined native sky tours reran successfully on the exact
quiet ROM. CI runs both tours using ordinary native game inputs.

### Choosing the route, rather than always choosing a mount (Gen54)

Matched real field itineraries on the silent ARM QA image of `d9dccaac`
used separate fresh games, ordinary D-pad/A/R+A/B inputs and native
read-only terrain/ownership observations. GEO visits are geographic
inspection-assisted staging, not ordinary long-distance travel. The
observer selects a route from committed terrain, rather than simulating
a player's ability to navigate or proving a human's enjoyment.

| Natural itinerary | Mode | Cardinal steps | Display frames from same departure to same endpoint |
| --- | --- | ---: | ---: |
| Taiga, seed 1704718496 | Dry walking detour | 6 | 176 |
| Same single 3-cell tree | Willing Corviknight, including landing | 4 | 104 (78 in flight) |
| Tributary, seed 2928217779 | Ordinary surface swim | 40 | 1208 |
| Same broad river | B-assisted surface swim | 40 | 924 |
| Same broad river | Willing Yanmega, including landing | 40 | 700 (674 in flight) |

The Taiga walk starts at (18367662,7022245). A genuine held east input
for 48 frames plus four neutral frames could not cross the solid tree;
a one-tile north detour reached (18367666,7022245). The consenting
Corviknight crossed all three actual blocked tree cells directly and
landed at that same dry endpoint, preserving its distinct birth
identity. Both cold Continues restored that endpoint in 23.875s.
The blocked test is separate from the measured walk time.

The second site starts at (11062491,4897720). The initial survey saw
32 northward cells without reaching the opposite bank; it was a
censored partial route, not an uncrossable river. Both ordinary and
B-assisted swimming reached (11062491,4897680), with 36 wet commits
and the first dry step at 38. The voluntarily boarded Yanmega
traversed the same 40 tiles from that dry starting point without
switching to swimming or consuming underwater air, and remained
visible in hardware OAM throughout the actual chunk rebases. Flight
used 45 of the existing 48-tile excursion radius at the destination.
A safe ordinary A landing restored the rider and same resident.
All three routes completed normal Save and cold Continue (21.230s)
with exact position, seed, visible terrain and flash, without a
residual mount.

The flight times exclude acquiring the individual. The observed
approach, refusals, three deliberately separated greetings, consent
and travel to the matched departure cost 1679 display frames for
Corviknight and 1639 for Yanmega. These are actual staging costs of
this observer, not a minimum cost for every player. Frame times include
single-step readiness and neutral waits; they are not sustained top
speeds. This is a useful short-route tradeoff: existing transportation
is not a universal upgrade, and a brief local shortcut alone does not
justify chasing a new mount. Swimming is already a viable alternative
over a real broad river; an already willing resident provides a
different route and bypasses the wet environment. Do not increase speed
or lower consent simply because the initial acquisition can dominate
one short trip. Long-distance progression, meaningful activities along
routes, and readable responses when a carrier must refuse a terrain
or excursion edge remain distinct design problems.

Reproduce the optional comparisons with `ATLAS_TRIP_CHOICE=walk` or
`fly` and `python3 dev_scripts/test_atlas_emulator.py --tour transport-sky`;
for `river-swim`, `river-fast` or `river-fly` use
`--tour transport-sky-water`. Without these variables, the original
native acceptance routes are unchanged. Keep each emulator run's ROM
and SRAM sidecar independent (the wrapper creates a fresh disposable
copy). Focused sanitized transport, mount-motion, trust, physical
profile and terrain contracts, native asset provenance and the ARM
observer ABI passed. This is a test/documentation-only addition:
EWRAM 261,292 B, IWRAM 28,840 B, silent linked ROM 15,905,844 B,
unchanged from the exact parent. No additional terrain, save data,
assets, movement rules or physical hardware qualification.

### Readable aborted landings (Gen54)

An ordinary landing attempt is now physically visible when the current
verified outdoor projection itself is water or solid terrain. After the
real settled native release transaction fails, a read-only ready tile
receipt decides the gesture: water causes a cautious four-pixel dip and
return, while a solid tile causes a four-pixel clearing lift and return.
A dry non-solid refusal (for example a temporarily occupied pad or
resource pressure) does not invent a terrain reason. Missing/stale
terrain and unsettled/recovery transactions do not start this gesture.

This is presentation, not actual vertical movement or a new collision
exception. The carrier remains 12–20 pixels above its existing projected
floor during the gesture and the trainer remains 12 pixels above the
carrier. The local signed 12-update countdown lives in data[0] of the
copied carrier sprite, which is cleared at ownership transfer and is
owned by the mount callback. No new sprite or palette, shared HUD,
static state, saved field, input lock, movement speed, sound, consent,
release rule or terrain-generation change. Repeated requests during a
pulse do not restart it; the first actual moving update clears the
offset. Successful native release still restores the original ordinary
trainer and same immutable resident identity.

Independent ordinary new games on the exact integrated parent
`40c4a11f` and candidate used the same geographic inspection-assisted
Taiga Corviknight solid crown and Tributary Yanmega water witnesses as
the previous accepted transport routes. Actual A holds, release, and
repeat input were used. The parent had zero displacement while still
refusing the unsafe attempt. The new native observer recorded the
committed carrier/rider offsets and hardware OAM and checked actual
tile, pin, carrier identity, menu, save counter, swim and breath state
throughout. The integrated receipts were:

- Parent crown: actual solid unsafe landing: offset 0..0, starts=0, 40 committed/37 rendered samples, stable tile/ownership/menu/save
- Parent water: actual water unsafe landing: offset 0..0, starts=0, 40 committed/37 rendered samples, stable tile/ownership/menu/save
- Candidate crown: actual solid unsafe landing: offset -4..0, starts=1, 40 committed/30 rendered samples, stable tile/ownership/menu/save
- Candidate water: actual water unsafe landing: offset 0..4, starts=1, 40 committed/29 rendered samples, stable tile/ownership/menu/save
- Crown resume: ordinary valid movement canceled landing gesture at first committed stride, prior phase=-8, input frames=1
- Water resume: ordinary valid movement canceled landing gesture at first committed stride, prior phase=8, input frames=1

A reverse-direction water input in the preliminary trial did not claim
a tile until after the brief pulse elapsed; it was not proof of early
cancellation. The final forward-ready native air edge instead required
that the still-active phase clear on its first committed moving
transaction, followed by the ordinary retreat and actual safe dry
landing. The former unsafe A/START/SELECT/R+START guards remain active.
Cold Continues restored the exact dry endpoint, visible terrain, seed
and flash after both accepted landing witnesses.

The existing native Stantler ramp/cliff, surface Floatzel release and
ordinary dive, underwater carrier breath rescue, and the real 40-tile
Yanmega route are the adjacent regressions. Five focused sanitizer
transport/terrain/consent contracts include 327,967 new classification,
phase and cancellation comparisons; the ARM observer layout contract
also passes. Silent link 261,292 B EWRAM, 28,840 B IWRAM, 15,906,620 B linked ROM (+384 B versus parent; RAM unchanged); candidate SHA-256 `a402deaabc7b1af4cf964271eacf2ef564fcf66b1825309bc05c804c52837148`, ELF `936c3b86dd9b1f39f4fd2d0309ba8cf5a80f47948878a7fcc60218d9a6858ba5`.
No physical GBA or human enjoyment qualification. A similar feedback
for genuinely blocked ground or water strides and clearance-based cave
attempts remains separate, not implemented by this batch.

For a native before/after observer, set
`ATLAS_SKY_LANDING_PROOF=baseline` on the verified prior ROM or
`ATLAS_SKY_LANDING_PROOF=candidate` on the new ROM, then run
`python3 dev_scripts/test_atlas_emulator.py --tour transport-sky`
and `--tour transport-sky-water` with the matching ELF. Do not combine
this optional observer with `ATLAS_TRIP_CHOICE`. Each run must have an
independent disposable ROM/save sidecar. The normal uninstrumented
input sequence remains unchanged when the observer is not selected.

### An organic dry-bank refusal (Gen54 ground passenger)

A willing ground carrier should react to an ordinary attempt to enter
swimming water without overriding its physical limits or forcing the rider
off. Previously an actual blocked shore stride had no visible carrier
response. A verified ground-policy `DOMAIN` refusal, independently checked
with `AtlasSwim_RequiresStroke` (not a ford), now yields one short physical
hesitation: the copied carrier and rider rise up to three presentation pixels
and settle (12 updates). The copied sprite's direction latch suppresses
repeated reactions to the same continuously held direction; a separate
release/repress can ask again, without restarting an active gesture. Normal
movement cancels the gesture immediately. This is a tentative body lift, not
a new species pose, collision exception, motion, swimming capability or
forced dismount. Other blockers, water/dive/sky and native mount consent and
safe release remain unchanged. No added static RAM, sprite allocation or
save field; the callback-owned copied carrier already clears its data.

Exact matched natural native comparison on `5307aa31` (fixed RTC
1744718405000, seed 2928217779, Gen54) used 13 ordinary GEO Tributary
inspection visits for geographic staging, then actual player controls,
no habitat fixture, actor injection, writes to gameplay state or forced
trust. A naturally generated Ursaluna (birth 22751114,3175777) refused
unearned R+A, accepted three separate genuine A greetings, voluntarily
carried the trainer to dry bank (22751114,3175777), and refused actual
swimming water (next native entry 361f, semantics 7d02). Parent and
candidate replays used separate fresh flash files:

- Parent: held ground-water refusal: 48 committed/46 rendered samples, offset 0..0, starts=0 stable tile and identity.
- Updated: held ground-water refusal: 48 committed/40 rendered samples, offset -3..0, starts=1 stable tile and identity.
- Updated: first valid dry retreat before phase=-11, input frames=1; no residual gesture.
- Updated: deliberate safe release following refusal, prior phase=-10.

Both ordinary journeys release the same living individual, swim two tiles
south as the trainer alone, return to the exact bank, Save and cold
Continue. Native OAM receipts distinguish actual on-screen presentation
from logical coordinates. Reproduce using the ARM silent QA build and
`ATLAS_GROUND_SHORE=1 ATLAS_GROUND_BANK_PROOF=candidate
ATLAS_EXPECT_GENERATION=54` with the native observer `--transport-ramp`
mode (`baseline` for the former behavior). Ground ramp/solid cliff, surface
water, submerged and sky native controls passed independently; five focused
host suites and ARM ABI checks passed, including 552 new held/repress/
cancellation cases. Exact linked RAM was 261,292/262,144 B EWRAM and
28,840/32,768 B IWRAM; linked ROM 15,908,044 B (+448 B against
exact parent). Only `AtlasMount_Step` (+172 B) and `AtlasMount_Update.part.0`
(+276 B) changed text-symbol size. Silent QA ROM SHA-256
`bb3d1f794dfcaeaceb17040671e8bd00c30e3be92c31a87ae40575cfecf929be`, ELF `0946d60a332c965afb7b6e05702f5418e055e1887fd18d3c5b208bd8633ae1ad`.

This qualifies one natural ground-to-swim choice, not broad-carrier cave
travel. Native cave width readout describes lateral passable cells, not
verified ceilings; cave wildlife admission and cross-layer mount release
are not currently implemented. Do not infer Aggron cave fit or a 3D body
simulation from that width proxy. Further useful traversal work should
investigate real narrow dry corridors with suitable willing animals,
conditional terrain and resident ownership, not add unrestricted cave
riding or repeatedly rebalance this witnessed bank route. Physical GBA and
human enjoyment are still unverified.

### A natural foothill route choice and a measured tree-render stall

On the exact Gen54 runtime `1d251346`, fixed RTC 1744718405000 (world
seed 2928217779), the ordinary GEO inspector staged eight real geographic
windows (four Low Hills, four Wooded Hills). No habitat fixture, supplied
save, state writes or forced wildlife. At the fourth Wooded Hills landing
(25046859,-212831), two actual dry routes reach the same wooded destination
(25046861,-212841): the shortest qualifying path climbs and descends one
native grade each (18 tiles); the flatter alternative takes 20 tiles with
no grades. The read-only planner uses the loaded ready grid and ordinary
same-material floor receipts; estimated 8-update running, 27-update
ascent and 16-update descent weights are not wall-clock measurements.
The real segmented B+D-pad routes preserve native stair displacement
(-4..+1 ascend, -1..+3 descend). Return on foot along both exact paths,
then save and cold Continue. These are genuine route alternatives, not a
universal minimum-energy/fastest-world routing algorithm or developer
teleport presented as a gameplay ability.

During both ordinary return paths the same southward edge at
(25046859,-212832) interrupted native field publication. Two parent
transactions took 362,916 instructions/4 displays and 355,507/3, out of
511 interrupted transactions. The earlier strict two-display observer
aborted. The separately named diagnostic records the parent failure, not
a newly acceptable latency. PC sampling every 256 **stepped instructions**
(not cycles) on the two longest transactions returned 2,805 samples:
`Render` 999, `Index` 638, division/remainder helpers 723, LR `Render` 2233;
only 81 with the wildlife-update marker. Terrain cache hit/miss/wait
counters did not change. The exact ARM disassembly places 571 signed
division/remainder samples at `Render`'s tree footprint loop (formerly
`i%3`, `i/3`, `Index`). `Index` itself already uses bounded conditional
subtraction, so replacing it with another modulo scheme is not warranted.

The fix replaces only those nine inner stencil coordinate calculations
with nested row/column increments, preserving identical row-major order,
`Index` bounds and sampled checks, early returns, both tree styles, existing
halo, terrain rules, stream work budget and published tile words. No new
state or changed motion speed. Linked `Render` is +2 text bytes; no other
text-symbol size changes and aligned EWRAM/IWRAM/ROM are unchanged.

Matched fresh native replays with the final strict observer:

| Receipt | Former | Updated |
|---|---:|---:|
| Short 18-tile route, display frames | 445 | 435 |
| Flat 20-tile route, display frames | 403 | 393 |
| Longest wooded-edge transaction, instructions | 362,916 | 256,431 |
| Second path same edge, instructions | 355,507 | 255,005 |
| Maximum interrupted transaction display frames | 4 | 2 |
| Transactions exceeding two displays | 2/511 | 0/516 |
| PC samples of two longest edge transactions | 2,805 | 1,997 |
| Cold Continue, emulated seconds | 22.603 | 22.402 |

The 29.3% reduction is the worst observed instruction transaction here,
not a whole-game FPS or physical-device benchmark. Both routes retain the
same target, ordinary movement, return and flash journal. The loaded
625-entry terrain/semantic survey, actual peak ascending screenshot and
cold Continue framebuffer were byte-identical; other screenshots can
legitimately differ in wildlife/popup timing. Settled on-screen native
OAM sightings were two individuals (Kricketune, Chespin) on the shorter
path and four (one Kricketune, three Chespin) on the flatter path before
and after. The routes occurred sequentially: this is a real observation
of optional nearby activity, not proof that flatter terrain necessarily
has more residents.

Host direct renderer controls pass 15,840 cases (1,248 complete crowns,
14,592 missing/outside deferred), both tree families, six physical wrap
phases, Gen34/45/49/54; byte-exact full ring entries and semantics. The
same new controls passed the unmodified renderer first. Existing 405
frontier cases, 627,884 uniquely sampled new cells and 3,224 bounded
prewarm retries pass; separate cave45, terrain36 including frozen Gen35,
terrain_final54, Gen53 grove/coastal and stream-wrap suites pass. Actual
native cave entry, farthest exploration, map and cold Continue/return,
plus the natural tree overflight/dry landing/save/Continue control pass.
ARM ABI syntax and exact source-blob parity passed. Silent QA RAM and ROM:
261,292/262,144 EWRAM, 28,840/32,768 IWRAM, 15,908,164 linked ROM bytes;
ROM SHA-256 `07532768e48ad5b312d363b81e35eb746ba17b248527ce9680c5d7f9d511e2a9`, ELF
`d871a6193e994a0bd3e179c00fbafa1ea43f06cce98c2ead6ba2f8b1947600aa`.

Reproduce the optional native hill expedition with the linked silent QA
ROM, symbols and `--transport-ramp`, environment `ATLAS_HILL_CHOICE=1
ATLAS_HILL_PROFILE=1 ATLAS_EXPECT_GENERATION=54`. For the former exact
parent only use `ATLAS_HILL_BASELINE=1`: it must report its known two
latency failures. The normal updated regression requires every interrupted
transaction to complete within two display frames, without changing the
existing other native observers. The observer writes
`build/atlas-emulator/hill-edge-pc.tsv`; pass the matching `arm-none-eabi-nm
-S` symbol listing and that TSV to `python3
tests/atlas/hill_profile_summary.py` for sampled function/caller counts.
No protected audio, ROM or assets are part of the source publication.

Further traversal work should add a reason to visit a naturally different
route (environmental discoveries and Pokémon interactions) rather than
speed up all movement. The cave's current interior still has no admitted
wildlife or verified overhead clearance; this surface renderer optimization
does not establish cave mounts. Physical GBA and human enjoyment remain
unverified.

## Local remembered spatial carrying (Gen54 transport increment)

This is the first gameplay teleport adapter, not a GEO shortcut or a
global fast-travel system. The existing native transport policy treats
SPATIAL success as a nonblocked zero-pace result. The active 500 roster
was audited against current native Gen9 level-up Teleport data: Natu,
Xatu and Claydol qualify as reviewed spatial self profiles. Only Xatu
has a reviewed *gameplay estimate* for passenger transport (850hg
transported load, not canonical muscle strength). Natu/Claydol
self-teleport is profile data only; no autonomous teleport AI is
implemented by this increment. The 18-byte profile ABI is unchanged.

Individual memory is 396 bytes: four full immutable world/seed/version/
birth/species/layer keys, four exact observed places each. The initial
strength is four; every 3600 unlocked active wildlife ticks reduces
strength by one. Genuine departure beyond two tiles and return to
the exact remembered tile reinforces by four, capped at 15; stationary
observation does not refresh familiarity. Place spacing is at least
four Manhattan tiles. Weaker new observations cannot displace stronger
familiar locations. Expiry and bounded eviction are independent of
the player's permanent map history, pins and discovery. A native
settled, genuinely owned, surface passenger-capable Pokémon on an
exact ready passable dry pad is the only source of memories in this
increment. No inferred home, player position, GEO result, offscreen
prediction or intervening teleport path is treated as a visit.
Cave and paused/unloaded field time do not advance this active
wildlife clock. Memory and consent survive ordinary native culling
within a session, not cold Continue.

Ordinary A greets a reviewed spatial carrier from a clear cardinal lane
within three tiles, under the existing calm/settlement criteria. R+A
requires adjacency, three separately earned trust points, healthy
willing exact individual and no current encounter. The in-field
selector locks the existing field, displays up to four nearby safe
remembered locations with direction/distance and strength, supports
up/down, A confirmation and B cancellation. The opening R+A gesture
must be released before confirmation. Empty memories show an empty
state rather than inventing a destination. Every row is independently
revalidated against its key, original memory slot and exact
coordinates, current ready native dry collision/elevation, flat
adjacent player pad, same medium, actual actor current/previous
occupancy, detached resident occupancy, profile physical limits and
the original source's exact live ownership/willingness.

The destination is the **companion's actual personally observed tile**;
the player arrives on a verified adjacent dry tile, at least three
tiles from departure. First increment is local, both cells on the
currently verified loaded grid and companion jump at most 24 Manhattan
tiles. There are no arbitrary coordinates, underground/underwater
teleports, automatic party travel, cross-world or unvisited destinations.
A separate non-cardinal relocation receipt uses the existing reservation to protect the exact
resident; ordinary walking/mount excursion movement retains its
cardinal contract. Native retirement must succeed before the detached
resident is relocated at the remembered tile; no synthetic birth or
trail is created. Priority admission after the native reload attempts
the same resident before it can wander, including adjacent arrival,
with bounded retries; failure keeps the last committed relocated
record, does not invent a replacement. Confirmation and warp execute
in the next CB1 field input boundary, never from old-map RunTasks;
therefore old native actors cannot be reconciled against a new save/
stream origin. Cancellation changes no position or trust points.
Cold Continue clears the transient menu, memories and trust without
changing the save structure.

Host: 12,000 randomized spatial memory transitions plus deterministic
decay, reinforcement, eviction, seam, invalid identity/version/layer
and malformed-coordinate checks passed. Exact pure spatial profile
gates (known verified dry destination, payload, clearance/support,
zero pace, self-only refusals), 47 reviewed profiles and 65,536 lookup
IDs passed. Relocation reservation, collision/occupancy/range and
surface layer refusal, dateline relocation without inferred trail,
same-key detach/reattach and retained anchor tests passed. Extracted
native selector tests passed 1,200 controlled cases, including exact
pad, coordinates, adjacent pair, list formation, stale memory,
failed relocation, cancel and CB1 pending transaction.

Actual native qualification: the hardened exact ROM SHA256
`ae0072d6c728d7694c7ea9ff30f4d915c6f205563ccdc1b6570e8b2684a334a8`,
ELF `e365f7bac861a8f2d1d6f8a769023a4cdf8dc03c9f88150f722cf9d52730d388`.
EWRAM 259608/262144 (+520 bytes); IWRAM 28752/32768 (-8);
ROM 27131544/33554432 (+8944 bytes vs sky carrying).
All 500 species (428 land,72 aquatic) and the exact linked selector
memberships remain intact.

Fixed RTC1744718479000, Gen54 seed1704718496, ordinary Low Hills GEO43
visit5 landing(25464308,3617524), original bold Xatu birth
(25464309,3617522), resident4. Native actual settled observations
recorded distinct sites including (25464310,3617519) and
(25464310,3617515); the independently walked player-only location
(25464320,3617516) did not enter the Xatu's memories. An independent
same-species resident19 did not share the chosen memory. The distant
R+A and adjacent one-point request refused; three separate quiet
range3 A greetings earned consent. Real selector listed the exact
observed (25464309,3617522), strength3 from initial4 after active
decay, with verified adjacent player pad(25464309,3617523).
Cancellation preserved source/player/trust. Confirming via actual
A transported the original resident4, native generation12→15,
with actual hardware OAM visible at remembered tile after four
neutral frames. Player arrived at the listed adjacent pad; ordinary
walking resumed. Save0→1 and cold Continue22.201s restored exact
terrain, position, seed and flash, and cleared transient memory
and trust. No injected native game state, no hidden teleports
in the test; ordinary GEO used only to reach the natural test habitat.
No physical GBA test yet.

The initial real run proved memory observations but lost the roaming
target after the player-only trip; observer now follows its last
actually witnessed location rather than pretending a mobile animal
stays at its birth site. The subsequent pre-hardening gameplay route
passed. Source review identified that invoking map reload inside
RunTasks could mix new coordinates with old native actors before
camera/wildlife publication. Hardened CB1 transaction and strict
native pad revalidation repeated the actual route successfully.

Final strict native Xatu observer also verified the selected memory was
genuinely departed, followed by same-individual native arrival
reinforcement strength3→7, visits1→2 and departure reset. Decay4→3
occurred without an extra visit. A separate Xatu did not inherit
the selected memory or ride consent. Only one currently safe menu
row was available on this natural route; multiple selectable rows
are qualified by controlled host cases, not yet naturally observed.

Exact hardened-ROM broader regression completed with 278 PASS receipts
(including ARM observer ABI), 30 saves and 30 cold Continue checks on
fixed RTC1744718405000; last taiga Continue25.298s. Existing historical
ground, native ramp, surface-water, submerged ride, ordinary dive,
underwater ecosystem, Corviknight tree flight and Yanmega river flight
all passed on the same ROM. CI includes the spatial native tour.

## Fading individual memory map (Gen54 transport increment)

The trusted spatial interaction opens a personal map instead of a simple
destination list. It reuses the player atlas's terrain color conventions and
local/overview zoom model while leaving the live field ownership and lock
intact; the ordinary map's permanent discovery, pins, history and renderer
remain separate. No geographic outline, generated map tile, route or player
discovery is copied into a Pokémon's knowledge. Unknown/forgotten cells
are opaque black, not transparent windows onto underlying gameplay.

Personal place memory (the existing 396-byte ABI) and the new footprint
are independent evidence. The footprint stores 48 exact *personally
observed* terrain cells for each of up to four full immutable individual
keys. Its 856-byte compact pool uses signed birth-relative coordinate
offsets within ±127 tiles, wrap-safe longitude, bounded latitude and
packed terrain/strength/visit/age/departure data. A stable currently
owned native surface actor's settled exact cell must have a ready dry
passable native entry and actual semantic terrain class. No guessed
biomes, neighboring cells, hidden tracks, camera rectangle, or synthetic
routes are added. Terrain classes are captured from the native entry
and material/actual plant art, not generated on map open. Repeated idle
frames do not replenish memory. Stronger familiar cells are protected
against replacement by newly visited weak cells within the bounded pool.

At the same active wildlife clock as destination memory, each strength
point lasts 3600 unlocked active field ticks. Strength 4–15 uses full
terrain color; 3 uses a muted version; 2 uses faded/gray spatial
stippling; 1 is gray and too imprecise for travel; 0 is absent/black.
A real departed visit reinforces familiarity. Paused, cave and unloaded
field time remain excluded in this session-level prototype. Save layout
is unchanged; cold Continue clears both personal memories as before.

A selectable gold destination requires **both** an exact known
destination record and matching personally observed footprint cell with
strength at least two, plus original exact individual trust, current
ready dry collision and adjacent vacant arrival pad, native capacity
and ownership. Weak gray, expired, evicted and unsafe locations cannot
be selected for travel. The final CB1 commit independently revalidates
the same two memory records; the existing native atomic relocation,
cancel, bounded arrival and save/load behavior remain intact.
The cyan current-position marker is navigational, not evidence of an
otherwise unobserved tile.

This batch remains local remembered travel: personal memory is a bounded
visited-tile atlas, not a permanent world-scale journal, and does not
create a long-distance travel path or portal. Expanding the footprint
across the globe requires persistent individual companion records,
bounded adaptive compression and remote safe-arrival qualification.

The in-field modal is a real native BG0 map window using the same terrain
RGB values as the player atlas, with its own bank13 palette snapshot
(64 bytes saved/restored from faded and unfaded buffers), 16-byte view
transform, and unchanged 120-byte spatial selector ABI. Unknown black
uses opaque palette index1 rather than transparent index0. The existing
field popup and start/menu/message ownership are checked before drawing;
the enlarged 26×15 window uses 12,480 bytes of the existing dynamic
window heap, below the active message tile range. No map callback
reinitializes the original native actor or screen before confirmation.
Overview fits the known individual cells at a maximum two pixels per
tile (bounded coarse stride when necessary); local and detail scale
to four and eight pixels per tile, centered on the selected safe pin.
The native species title, legend (Fresh/Fade/Gray/Lost), relative pin
distance and controls fit the 240×160 display. D-pad cycles usable
destination pins; L/R zoom, A confirm, B cancel.

Host ASan/UBSan: 10,000 bounded randomized footprint transitions with
independent observed-cell/class bitmaps; deterministic strength stages
4→3→2→1→0, genuine revisit reinforcement, no stationary refresh,
stronger-cell protection, 48-slot/4-key eviction, invalid classes,
identity/world/layer/date-line/polar/local-offset bounds and exact
Get/Find agreement. Existing 12,000 destination-memory transitions
pass unchanged. Terrain/color adapter passed 7,168 invalid observation
gates and 131,072 terrain/strength/alternate combinations. Selector/
renderer completed 2,596 controlled checks (1,029 pad/local,17 pair,
17 list,1,024 confirm,9 pending,256 fading pin and244 map render),
including opaque black, phase glyphs, known-cell projection, coarse
fit and revalidation. Prior roam, consent, behavior, encounters,
native assets and emulator locking passed. Main player map source
and save format unchanged.

Final polished ARM ROM SHA256
`3996aa3a6413113252f898d0bfdebe0a69f2d4137940c3a564bbfe71332846fc`,
ELF `099e06463b59568e166420709c027f9b4251ae834020113b1cf2ce0178311696`.
EWRAM 260544/262144 (+936 bytes, 1600 free), IWRAM 28752/32768
unchanged, ROM27136104/33554432 (+4560 bytes). Linked 500 species,
540 habitat memberships and existing calibrated overlays verified.

Actual native qualification on exact polished ROM: fixed RTC
1744718479000, seed1704718496, same natural Xatu resident4 from
Low Hills visit5. All nine retained footprint cells matched actual
native settled observations; ordinary player-only visited coordinate
(25464320,3617516) was absent in Xatu's footprint and destination memory,
and rendered opaque black at all three zooms. Actual BG0 packed window
pixels and mGBA framebuffer matched the independent expected raster
for 14,400 viewport pixels per observation across seven observations
(100,800 pixels checked), including mixed fresh/faded green cells,
map pin, actor marker, and opaque black; legend swatches matched.
The real D-pad and L/R controls, menu read-only checks on both the
permanent journal and individual memory, and B cancel passed.
The natural menu had one safely selectable pin: multiple concurrent
pins are host qualified, not yet observed as multiple selectable
rows in this native route. Gray/expired data transitions were verified
by the native aging supplement below; their actual on-screen aging
was not recaptured after the Pokémon left the native actor roster.
Another Xatu did not inherit this one's history or consent.
Real confirmation transported resident4 to exact remembered
(25464309,3617522) with player adjacent(25464309,3617523),
native generation12→15 and ordinary movement. Return reinforced the
destination strength3→7 visits1→2 and its actual exact footprint
strength7→11 visits2→3. The ordinary permanent player atlas visually
and structurally retained its independently discovered area. Cold
Continue22.201s restored exact terrain, player position, seed and
flash and cleared transient memories. Post-arrival optional immediate
map request was declined naturally; no invented refreshed-map screenshot.
No physical GBA device tested.

Independent native aging/palette supplement on the same polished exact
ROM: B cancel restored the saved palette bank13 byte-for-byte in both
native unfaded/faded buffers and actual hardware palette RAM. After
ordinary walking away to the player-only location, original Xatu
was naturally culled throughout the aging observation. Its actual
weak observed cell(25464308,3617521), one visit, faded 3→2 at 2850
unlocked field frames (initial decay clock750), 2→1 at6450 and
1→0/record absent at10050; no additional visits or native/game
state writes. Genuine native memory expiry and no stationary
re-observation are therefore independently verified; phase1 gray
and phase0 opaque black color rendering are verified by the host
raster tests, not fabricated in a native reopened map screenshot.
Save and cold Continue22.167s also passed after the aging route.

Final exact polished-ROM broad native smoke passed all 278 PASS receipts
(including ARM observer ABI), 30 save and 30 cold Continue checks on
fixed RTC1744718405000. Final taiga Continue25.298s. The historical
ground, native ramp, surface-water, submerged carrying, ordinary dive,
underwater ecosystem, Corviknight tree flight, and Yanmega river flight
tours all passed on this same ROM. The successful aging/palette
supplement is included in the standard spatial native CI tour.

## Hierarchical personal memory: area is not a landing

The existing adjacent, trusted surface Xatu interaction (hold **R**, press
**A**) now opens REGION 1024 first. L/R changes the geographic scale;
left/right chooses a safe gold pin; A confirms, B cancels. The cyan cross is
the current carrier, not a destination. The permanent player atlas is separate.

| View | Personally remembered evidence | What a mark means |
|---|---|---|
| REGION 1024 | Up to six 1,024×1,024 world-tile areas | Xatu visited somewhere in the outline. The interior is not surveyed. |
| DISTRICT 128 | Up to six 128×128 areas | A more local visit, not an inferred path or known terrain. |
| LOCAL 16 | Up to six 16×16 areas plus 48 exact observed tiles | Outline for familiarity; interior terrain pixels only at witnessed coordinates. |

Four individual histories, each keyed by immutable birth identity, share one
fixed 1,424-byte EWRAM pool (856 old + 568 new bytes). Seven-byte area records
encode canonical longitude column, signed latitude row, bounded recency, visits
and strength. The dateline wraps; final partial columns and polar rows are
clipped, not duplicated. An observation can record a coarse area anywhere in
the world without allocating full-world grids; the exact-tile cache remains
within ±127 tiles of that individual's birthplace. Standing still, zooming,
walking without the Pokémon, or toggling across a boundary by only one step
cannot reinforce an area. Returning after a real departure of over one tile
from the area's boundary gives +4 strength, capped at 15. On saturation each
tier prefers to retain reinforced memories over new one-off sightings.

Exact terrain loses one strength per 3,600 unlocked simulation ticks; local,
district and region lose one per 7,200, 14,400 and 28,800 respectively. Strength
4+ is fresh, 3 is faded, 2 is dithered, 1 is gray and 0 goes completely black.
These are simulation ticks, not wall time. No lines, terrain, or eligibility
are invented between observations. A coarse outline alone **never grants a
teleport**: the separate destination memory and exact footprint must both be
strong enough, the two live landing tiles must be safe, and the same
individual must still be present and willing when the player confirms.
No new save allocation/schema; personal memories and consent remain transient
on cold Continue. This is not long-range teleport, persistent companion memory
or a portal system.


### Qualification and limits (Generation 54)

- **Natural menu and landing:** Gen54, seed `1704718496`, normal new game,
  fifth Low Hills destination, real wild Xatu born at `25464309,3617522`.
  No injected actor, position, game-clock advance, memory write or trained save.
  Three ordinary greetings earned consent. R+A opened this resident's map;
  B canceled without moving either party. The hardware framebuffer and BG
  window matched an independent 14,400-pixel raster at each of the three
  scales. A player-only journal visit did not become a Xatu cell/destination.
  The second same-species resident did not inherit consent or pins.
- **Actual teleport:** the trainer reached `25464312,3617522` and the same
  Xatu (resident 4) reappeared on its remembered adjacent tile
  `25464312,3617521`. The exact memory strengthened from 3 to 7, visits
  1 to 2; returning did not grant a second trainer-only memory. A later
  optional re-open was declined by the live animal, not counted as a pass.
- **Real forgetting:** a D-pad walk moved the trainer out of actor range.
  During unattended normal field simulation, the tracked weak exact tile
  reached zero at frame 9,180 of the observation; the initially fresh
  local, district and regional area records respectively reached zero at
  23,580, 52,380 and 109,980. These numbers include the clocks' starting
  phase; the intervals are listed above. A cold Continue in 21.732 emulated
  seconds preserved its permanent player map and position while starting a
  fresh personal-memory session. The native scene occupied one real area
  per tier, not an intercontinental excursion; wrap, multiple occupied areas,
  independent owners and capacity pressure are additionally covered on host.
- **Host:** 13 related transport/map/identity/save test cases passed,
  including 10,000 randomized per-owner footprint transitions, 12,000
  destination-memory transitions and 275 controlled render checks. The
  selector's pad/pair/list/confirm/deferred/fading-pin checks also passed.
  Full spatial and broad mGBA routes ran against the same ARM game executable.
  The broad route reported 278 pass lines, 42 geography inspection landings,
  30 saves and 29 cold restores. All eight separate old tours passed:
  ground, mounted ramp, surface-water carrier, underwater carrier, free dive,
  underwater residents, sky over land and sky over water. Both the baseline
  and candidate inherited a Stantler script that stopped after a legitimate
  boarding one tile south of its known route. The observer now joins the
  same route via a real northward mounted stride; it still proves both
  chunk seams, unchanged pin and sprite and cold Continue (21.180 s).
- **Budget:** the matching baseline/candidate soundtrack-free ARM links used
  260,544 → 261,112 bytes EWRAM (+568; 1,032 bytes remaining), 27,232
  bytes IWRAM unchanged and 15,665,668 → 15,668,356 bytes of linked ROM
  (+2,688). The soundtrack-free ROM digest was
  `2948c0c4da556745b1b0aca66be846ab1d11bf01e9f7e0490d63392c5715ac12`.
  These are test-build measurements, not full production ROM size/running
  time on a physical cartridge. Audio assets, save ABI and terrain
  generation are unchanged by this patch. Rerun with
  `python3 dev_scripts/test_atlas_emulator.py --tour transport-spatial`;
  the final natural region-expiry segment deliberately runs a long interval.
- **Next:** cold-save individual companion memories require a separately
  budgeted, versioned save design. Do not conflate Earth's permanent
  exploration journal, these temporary personal areas and safe landing pins.

### A practical remembered-place expedition using a permanent Guide

Gen54 exact parent `93c9d3ed`, RTC 1744718479000, seed
1704718496: ordinary GEO staging supplied five Low Hills landings, not
an earned player transportation ability. The real wild Xatu
(resident 4, birth 25464309,3617522) walked to two retained personal
destination tiles and accepted three normal A greetings. No spawned
fixture, forced trust/memory, clock injection, supplied save or position
write. At player origin (25464312,3617515), real R+A exposed two safe
gold landing pairs: companion (25464311,3617520) / trainer
(25464311,3617521), and companion (25464309,3617522) / trainer
(25464309,3617523). The latter trainer pad was independently discovered,
not previously occupied by the trainer. A separately explored tile
(25464320,3617516) stayed absent from Xatu's exact individual memory.

The permanent world map can guide to an already discoverable trainer
pad, but previously the personal memory menu showed a Manhattan distance
to Xatu's adjacent tile labeled **steps**, and no indication which
already-qualified landing corresponds to that Guide. Here the world
Guide read **S 8 tiles** while the personal menu read **10 steps**.
The footer now uses the same floored Euclidean distance as the ordinary
Guide, from the player's origin to the verified player pad: **8 tiles**.
It is geometric, not a walking route. **To guide** labels exactly the
already verified safe surface player pad which equals the active saved
surface Guide. Merely adjacent pins, inactive remembered pins, the
companion's own tile, or the same coordinates in another layer do not
qualify. Selection, carrier consent, memory strength/decay, Manhattan
safety/range constraints, landing validation and save layout are unchanged.
No automatic selection, new memory, permanent discovery, pathfinding or
additional safe pin is granted by the label.

Matched native tests used ordinary world-map Guide, Remember another
surface pin and Remember an undiscovered same-coordinate underwater
pin, then returned to the same willing Xatu. Two no-guide and two active
surface rows in each main replay independently reproduce 2,080 footer
window pixels and actual hardware framebuffer pixels each. A separate
fresh ordinary same-coordinate **underwater Guide** replay shows
"Pin: change layer" and no footer badge on either of its two real safe
surface choices; cancelling preserves player position, trust and pins.
The two no-guide rows also reproduce in this negative replay (eight
footer samples / 16,640 pixel positions per build). Exactly one surface
row gained the non-overlapping annotation. The real acceptance returns
the same original resident (new live binding, not a fabricated actor)
to its witnessed tile and reaches the exact trainer Guide pad with
"Pin reached!". There was no underwater discovery write.

Actual teleport transition was 238 display frames. Ordinary segmented
D-pad alternatives between the same endpoints took 11 committed tiles /
322 displays back and 15 / 451 displays forward in both builds; route
selection and controller pauses differ, so this is one observed excursion,
not a matched speed benchmark or a claim that teleport universally wins.
Cold Continue took 21.766 emulated seconds on each build; three
post-arrival/Continue framebuffer captures and the complete final native
flash save were byte-identical. Personal memories and consent reset
cold, while the permanent atlas, saved Guide/Remember pins, exact
location and terrain survive. Separate native surface and underwater
Remember/Guide regressions, six related host suites (map navigation,
spatial memory, footprint, ride consent, profile and transport) plus
132 exact/missing/neighbor/wrong-layer/wrapped footer cases and existing
selector qualification passed. The unchanged original geometric
distance algorithm is now shared by two callers; no change to
guide behavior or cue state. The exact silent QA ARM link retained
EWRAM 261,292 bytes (852 remain) / IWRAM 28,840 bytes; ROM
15,909,892 → 15,910,300 bytes (+408). Only the exposed distance
function and personal Draw text/constants changed the linked sized
symbol multiset. Candidate ROM SHA-256 `6bda8de7d64e2dd1f2c686b3b5339f87ee67c8721ea88cd91073d66ba84132b2`.
Native hardware here means emulated GBA framebuffer and OAM, not physical
device validation. Further work: test other naturally encountered
willing spatial companions and larger remembered-area choices when
host evidence supports them; no assumption that cold memory persistence
or remote long-range transport exists.

Replay using the existing silent QA ROM/ELF and native observer with
`ATLAS_SPATIAL_GUIDE=1 python3 dev_scripts/test_atlas_emulator.py --tour transport-spatial`.
For the independent wrong-layer control also set
`ATLAS_SPATIAL_LAYER_CONTROL=1`; the original decay/aging observer is
still the default when these variables are absent. The natural observer
returns an explicit nonpass if live occupancy leaves too few qualifying
rows; no forced destination is substituted.

### Known cave ladder approach: support intentional exploration

Gen54 exact parent `97866ac5`, fixed RTC 1744718405000, seed
2928217779, ordinary cave GEO staging at (2087175,3191962) and real
north-step entrance approach (2087175,3191961). GEO is a test setup,
not a player transportation unlock. The already existing deterministic
interior holds 129 open tiles and a 22-step farthest point. Two real
separate open 3×3 horizontal room cores at local (4,4) and (16,14)
demonstrate a meaningful optional route: 18 normal steps from the
ladder to room A, 22 between A and B, then 20 back to the ladder.
Native display counts 622/746/668 respectively match both builds.
This establishes only horizontal route choices, not measured ceiling,
rare geology, new wildlife, hidden treasure or inter-cave connections.

The former known return approach (10,2) was indistinguishable from
ordinary mapped floor. The exact cave-local map now marks the *walkable
ladder approach*, never the collision-blocked ladder at (10,1), using
small pale rails with the existing resident map palette. A narrow
eligibility check requires the trainer's actually current cave,
matching native surface anchor, exact retained discovery of that
approach, local one-tile map projection and no archive/admin view.
Unknown, coarse, evicted or different-anchor/pinned-only locations
do not become visible. The cursor subtitle is **Ladder approach**
only on that exact eligible tile. Without an active Guide the local
legend explains **Rails: exit**; ordinary pin actions and a real active
Guide keep their priority. The marker is drawn before the existing
saved pin center, selected corners, actual player marker and final
white cursor. It consumes no pin slot and neither sets a destination
nor discloses a route through fog. The ordinary Guide is still
geometric, not pathfinding, and portal input remains unchanged.

Matched native mGBA test: remember real room A using ordinary map
Remember without selecting a destination, walk to room B, inspect the
known ladder, use the existing Set / guide pin action on its exact
approach, return by native ordinary steps. The field cue remains
**Pin NW 13 tiles** (straight-line distance against the actual
20-walking-tile return), then **Pin reached!**. Native cold Continue
18.534s restores the same saved cave location, exact terrain, permanent
pins and reconstructed landmark; the normal held north step exits once
and all 400 original surface entries return.

The independent native raster oracle reconstructs the exact discovered
floor/wall cells, fog, saved pins, selected corners, player/cursor and
marker. Nine actual cave-local windows each match 22,400 map pixel
positions against both the native BG window and GBA framebuffer per
build (201,600 positions per build): seven eligible active-cave frames,
including player/pin/cursor overlap and cold Continue, and two known
archived-local controls with no live ladder annotation. Actual native
FONT_SMALL render receipts confirm **Ladder approach** at 73 pixels
and the no-guide 164-pixel legend; the existing 130/135-pixel Guide
and 151-pixel surface entrance Guide are unchanged. Surface, underwater,
archive overview, both archived-local and four field/route framebuffer
captures and the entire final native flash save are byte-identical
across the matched builds. No new fog, persistent state or terrain
generation. Separate native ordinary four-slot surface Remember/revisit
and wet layer Guide/Save/Continue regressions also pass.

Six scoped host suites (ride trust, spatial memory, spatial footprint,
state codec, map navigation, discovery), plus the focused actual
source host test's 3,456 eligibility/cursor cases, 418 projection,
raster and precedence checks and 11 footer scenarios passed. ARM ABI
observer syntax passed; 1,544 exact nonaudio source/test blobs merged
before the five narrowly owned source/test changes and all 84 forced
linked native units rebuilt from current source. Linked symbol-size
differences are confined to the map translation unit and its text.
EWRAM 261,292 bytes (852 available) and IWRAM 28,848 bytes unchanged;
silent logical ROM 15,912,116 → 15,912,476 bytes (+360).
ROM SHA-256 `07e1dfa6a50a688e5f5fb1d409dedf8b6e26c478e1d5d1212bfdc627837ffe9e`. These are local quiet QA
emulator measurements, not full soundtrack release size or physical
GBA hardware validation.

Replay with
`ATLAS_CAVE_LADDER=1 python3 dev_scripts/test_atlas_emulator.py --tour caves`
on a fresh authorized local ROM/ELF. The former unmarked-render
comparator uses `ATLAS_CAVE_LADDER_BASELINE=1` only against the old
ROM. Original cave tour still runs with neither option. A future
explicit cave environmental Study can describe genuinely observed
open chamber/passage geometry and invite optional Remember/revisit;
do not infer permanent personal visits from visibility marks, add
artificial ceiling/food or native wildlife, or invent cave mining
without a suitable bounded resource/lifecycle design.
