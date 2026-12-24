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
unchanged. The current actual success path is flat, dry, surface ground
travel only, not full land climbing or water/sky/spatial travel.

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
