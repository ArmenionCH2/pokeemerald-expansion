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

- `data/atlas/transport_profiles.csv` is the reviewed source for 44 of the
  500 active species, with 11 ground, three surface-water and three sky
  passenger candidates. Source height and mass are extracted from native
  species records; other physical estimates are authored and auditable.
  `python3 dev_scripts/atlas_transport_profiles.py --check` verifies the
  generated 880-byte ROM table. The remaining 456 active species are not
  yet reviewed for transportation and fail closed. The active encounter
  roster is unchanged.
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
