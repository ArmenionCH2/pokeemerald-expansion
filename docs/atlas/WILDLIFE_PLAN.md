# Overworld Pokémon and field encounters

See the [regional species rollout and survey](REGIONAL_SPECIES.md) for the 1,025-species target.

## Playable now

The three visible residents have their own turns, hunger, social and danger
decisions. Seeing a quiet trainer no longer stops a resident from eating,
attending to peers, or wandering. A newly recognized visitor can get a
single glance if the resident is free; the normal callback still owns every
step. An individual that already trusts the trainer may approach on its
idle turn, stopping short. Trust, riding consent and combat are independent.
At zero trust, close approaches still threaten timid, steady and bold
residents at three, two and one tiles respectively; running adds two.

**What they can actually perceive.** One resident has a decision opportunity
every four unlocked field ticks (each resident every twelve), and finishes
its current native step before reconsidering. Clear frontal movement is
easier to recognize than a still silhouette at the edge of view. Tall
grass, marsh grass and understory can obscure a stationary trainer; walls
and trees block the ray. Clear swimmable water is not a wall to land eyes.
Ordinary sight reaches 30 tiles ahead in clear conditions; the separate
close tactical ray remains six Manhattan tiles. A missed look cannot refresh
the last confirmed location. Confirmation takes accumulated looks, with
a stable, individually varied attention threshold. Psyduck has a bias
toward needing another look, not a guarantee of one personality. These
are game design settings, not biological measurements or an anime rule.

A completed footstep can be heard from any facing: up to two tiles walking
or five running before solid cover attenuates the sound. The memory is a
one-tile cue along the bearing from the listener at the instant of the
step, *not* the unseen trainer's coordinates. A free listener can turn;
an already oriented, rested, bold listener can investigate one legal step.
Fear requires visual recognition or an independent danger signal, not a
footstep alone. A confirmed sighting lasts at most 120 unlocked ticks
without renewal and can guide the first 36 ticks of escape. A trapped
resident faces the remembered location. Slot replacement and layer changes
discard transient evidence; no save storage or new native actor is required.

**Test this slice.** Use `python3 dev_scripts/test_atlas.py --case sight
--case behavior --case perception_native --case encounters --case ride_trust`
(on one line) for bounded evidence, field-adapter and ten-resident host
contracts. `python3 dev_scripts/test_atlas_emulator.py --tour perception`
runs a separate 7,200-frame, fixed-clock New Game input route; it neither
injects actors nor writes game state. It records actual recognition, calm
movement not toward the trainer within two ticks of fresh recognition,
audible cues and defensive withdrawal. Captures are in the ignored
`build/atlas-emulator/perception-*.ppm`. Use `--wildlife-rtc` to change
the seed. The independent forage-while-seen case is asserted by the host
field adapter; a natural tour is evidence of a meal only when consumption
itself is observed. That original perception batch did not extend peer
vision; the wide-field pass below does. Neither adds smell or a diary.

**Native acceptance (Generation 54).** On seed 2928217779, identical
7,200-frame inputs gave zero quiet, non-approaching steps within two ticks
of fresh recognition on the prior build, versus two on this build. On seed
1704718496 there were ten. The same Exeggcute observed the stationary
trainer from four tiles at frame 1195, started an unrelated step at 1245,
and visibly advanced fourteen pixels by 1259, increasing the distance to
five tiles. A different Dewpider withdrew. The historical Stantler tour
also verified earned boarding, both chunk seams, dismount and cold
Continue; the berry tour observed a natural Smoliv reducing hunger after
harvesting. The former two-grove alternative-food route saw four detached
meals but no visible meal on *either* build. Continuing the actual route to
a forest in seed 1704718496, the same native Chespin ate stock 600 and its
hunger fell 1,174 → 1. Five detached meals were excluded from that receipt.
The general wildlife patrol also passed its original all-three-slot hearing,
sight, fear and busy-decision masks (7/7/7/7), awareness expiry, recovery
of five returning native bindings, and 29 independent steps. Its extended
route supplies ordinary controller input; neither tour moves actors by write.

These were ARM/mGBA runs on identical isolated, soundtrack-free QA
configurations, not physical GBA or full-production ROM-size measurements.
Linker delta: +1,128 ROM bytes with identical EWRAM (261,112 B;
1,032 B free) and IWRAM (27,296 B). The confidence nibble reuses the old
per-visible-resident emotion byte; there are no new saved fields.

### Learned moves in field encounters

**What you can see.** Once a disagreement has already become an encounter,
a qualifying Mareep can stop two tiles from its rival and send a yellow
Thunder Shock across the lane. A Torkoal can lob a flickering Ember; a
Chikorita can move outward before flicking a spinning Razor Leaf. The ring
marks a tile, not a guaranteed hit. A rival that leaves the tile can watch
the sparks, ash or leaf chips scatter where it stood. A real hit instead
gets the existing contact flash and wound. These moves do not start fights
or give everyone within eyesight a reason to join.

| Field move | Clear cardinal range | Tell / counter | Recovery | Damage at 2 / 3 tiles |
| --- | --- | --- | --- | --- |
| Thunder Shock | 2 | 40 / 38 ticks | 50 | 3 / out of reach |
| Ember | 2–3 | 54 / 44 | 36 | 3 / 2 |
| Razor Leaf | 2–3 | 46 / 40 | 52 | 2 / 4 |

The electric pulse holds at its caster and jumps, the cinder follows a
small arc, and the leaf turns edge-on and flutters through its own lane.
Razor Leaf favors distance. The pulse won't target or wound a Ground type,
including a Ground-type helper stepping in. At contact all can use the
existing Tackle. Healthy fast contact fighters keep their old running
approach, but can use a learned shot when movement leaves a clear opening.
Recovery and action commitment are the present costs, not an invented PP
or stamina meter. There is no terrain ignition, chaining, burn, paralysis,
critical-hit roll or full type chart; the harmless flutter is not an area
attack.

**Source of eligibility.** [The adapter](../../src/atlas_field_repertoire.c)
reads the configured native species/form level-up learnset on joining the
encounter. It considers the first 32 entries and only moves learned by
level 12; this is an eligibility convention for a wild resident without a
party level, not a fabricated level or a copy of the trainer's party.
The masks stay in spare bytes of the existing 96-byte encounter and its
helper. No per-frame learnset scan, larger roster, new sprite slot/palette,
save field or generation change. Each two-tile art frame replaces the
previous one in the same native OBJ. Exact-life and legal-lane checks,
normal native walking, withdrawal, bystander protection and the existing
food/territory triggers still own outcomes.

**Verification.** On the 500-species compiled roster, 62 residents qualify
(19 Thunder Shock, 23 Ember, 20 Razor Leaf); the complete native learnsets
agreed with the bounded lookup for every resident. The worst sampled cold
lookup cost 1,566 emulated ARM cycles; this is not a whole-frame budget.

Six controlled mGBA encounters used ordinary post-start AI and real native
movement, sprites and wounds. Bidoof sidestepped all three techniques.
In separate same-species trials, the observed Mareep landed two Thunder
Shocks, Torkoal three Embers and Chikorita one Razor Leaf. All six trials
showed the corresponding flight and miss/landing art in hardware OBJ VRAM;
the third resident retained 12/12 HP. The test substitutes habitat pools,
places the actors around a genuine flower, then starts the encounter:
**this is not a measurement of how often these events occur in the wild.**

To replay on an ARM build, run
`python3 dev_scripts/test_atlas_emulator.py --tour thunder-shock-controlled`
(and substitute `ember-controlled` or `razor-leaf-controlled`). Repeat each
with `--field-mirror` for two casters. The original tactics, Water Gun,
close-footwork/peer-witness and perception tours also passed. Twenty-two
focused ASan/UBSan host suites passed, including blocked lanes, stale
targets, Ground immunity, damage by range, old trajectories and misses.
A pre-change cartridge save cold-loaded on both ROMs with identical
terrain, position, seed and 1,456-byte atlas journal.

In matched soundtrack-free QA links: EWRAM 261,228/262,144 (916 free),
IWRAM 28,760/32,768 (4,008 free), ROM 16,038,944 → 16,040,832 bytes
(+1,888). This is not a production soundtrack size or a physical GBA test.
**Next:** watch unmodified habitat pools at ordinary speed and journal a
witnessed contrasting interaction or disengagement. Don't increase
aggression merely to make a new move appear.

### Wide-field individual awareness (surface and underwater)

A clear **30-tile radius measured from the observer**, not the trainer or camera,
is 480 pixels: two full screen widths, three screen heights. The forward
cone has narrow peripheral movement detection; a stationary figure in thick
cover is not visible beyond three tiles. Trees, cliffs and diagonal corner
gaps interrupt sight. The local weather shortens visual reach to 16 in fog
and 22 in heavy storms/snow. Sight never crosses surface/underwater layers.
The physical terrain reader only accepts already-ready entries in the
49×49 streaming ring; on the 35×34 native grid it also checks the current
map word. An unready region does not turn transparent. Submerged checks
need actual loaded seabed. No terrain generation is launched by sensing.

An individual can notice the trainer, a battle, or a passing wild neighbor.
Raising this **perception** range doesn't extend **attack** range, make
strangers friends, or force every observer to stop. Normal sightings can
produce a glance; an already-oriented or busy animal may carry on. Actual
native warning/impact cues, unlike simple combat membership, can be heard
from behind (at most 16 Manhattan tiles, with four tiles lost per solid
crossing). Hearing gives only a bearing, not range, identity or a target.
A bystander may turn, confirm the display by eye, or back away from a
close fight if timid. Hunger, recovery and an individual's own encounter
retain priority. No offscreen injury or spectator enlistment is invented.

**Scheduling.** The default three native residents use staggered 0/4/8 turns,
not three big scans each frame. A due active observer considers the other
live generations and rotates through up to four registered candidates, with
at most one detached-target ray. The existing round robin for 50 population
records gives one actorless resident a turn per field tick. Only nearby
records with concrete positions on the current loaded grid project sight;
native-cull is not the same as simulation-cull. They can orient to a real
neighbor, pause after a disturbance and age their cue even when moving
farther away. No extra native actors, global all-pairs scan, growing event
list or save fields. These are short-lived attention cues, not permanent
identity memories or a simulation of all distant Pokémon.

**Verification on native ARM/mGBA.** On seed 2928217779, a controlled
Pikachu bystander heard the warning, turned toward it, then visually
confirmed the clash. Across 167 observed frames it remained 12/12 HP and
never joined. There were 12 sound-only and 132 sighted observations.
In a separate 7,200-frame ordinary New Game input route, 135 fresh
actorless visual notices were observed; 129 listeners were outside the
viewport. Sixteen fresh long-range live-to-actorless notices were resolved
with no qualifying native peer at that distance. The same route also had
14 calm looks at the still trainer and three independently chosen steps.
These are receipts on one real route, not claims that every pair sees
one another or that every look produces visible movement.

The ARM optics microbenchmark sampled 372 cardinal rays in a generated
place: 282 clear (maximum 15,615 CPU cycles), 78 blocked (maximum 15,992),
12 out of range (maximum 82). Longest clear cardinal on **that terrain**
was 29 tiles. Moving the test witness into the camera frame produced a
native clear 30-tile ray (sample maxima 16,128 clear, 15,558 blocked,
82 out of range). Host tests independently verify 30 clear, 31 out,
diagonals, occlusion and sound-only bearings. The sampled maxima are for one sensing primitive
with interrupts masked, **not** worst-case frame times or measurements on
a physical console. Matched soundtrack-free ARM links: EWRAM
261,112 → 261,228 B (+116; 916 B free); IWRAM 27,232 → 27,240 B (+8);
ROM 16,036,192 → 16,039,344 B (+3,152). The native Stantler ramp/cliff
route passed, including a cold Continue with identical flash, terrain and
position. The separate historical `transport-ground` script fails its
second GEO-menu assertion on **both** parent and candidate.

Repeat with `python3 dev_scripts/test_atlas.py --case peer_attention --case
stream_optics --case perception_native --case tactical_choices` (one line).
Set `ATLAS_POPULATION_SENSES=1` on the `perception` tour; set
`ATLAS_PEER_TRACE=/tmp/peer.csv` on `close-footwork-controlled` for the
witness timeline and cycle probe. Optional `ATLAS_BYSTANDER_SCENE=1` selects
a same-terrain observer position in the camera frame without changing its
response. A hardware field-time profile and broader species/light differences
are separate follow-ups, not prerequisites for ordinary wider vision.

### Severe danger is local, not a global alert

A committed field hit that actually injures or faints a participant can now
interrupt an unrelated resident. A direct witness, the conscious victim’s
cry and one witness’s warning carry different evidence. The ordinary and
controlled results, limits and regression commands are in [Local danger](LOCAL_DANGER.md).

### Independent aquatic resource diets

Submerged wildlife now shares eight renewable depletion records for
algae, plankton and benthic invertebrates (104 bytes, two records reserved
for visible wildlife). Eligible sites are deterministic by world seed,
generation and wrapped coordinate; 1/16 of coordinates are candidates.
Only loaded, diveable ordinary water and verified depth qualify. Shallow
water favors algae, intermediate water mixes food types, and deeper
water contains plankton and benthic resources. No food resource is
inferred from camera-only seabed decoration.

All 24 aquatic species have authored diet masks; the pure diet catalog
also contains 21 experimental land profiles. The live underwater
decision visits at most 13 nearby cells per scheduled turn.
A hungry conscious creature that is not fleeing, alarmed or in a combat
encounter may approach a visible food source, or eat from its own or
an adjacent tile. A detached underwater resident may eat from its own
or one adjacent verified tile only when the same layer is loaded.
A single successful harvest resets that resident's hunger and starts
the shared site's 300/600/900 unlocked-tick countdown (plankton/algae/
benthic respectively). Native and detached actors cannot consume the
same depleted site; no persistent hunger or food storage in flash is
added. The visible creature displays an existing happy emote.

The current implementation does not add visible food icons, apply
favorite ranking in the live selector, simulate distant aquatic food
sites individually. Pokémon are never an edible resource, alive or fainted.
Surface berry behavior is unchanged. [Land diet design](LAND_DIET_DESIGN.md)
records proposed profiles for all 126 active land species; special
resources and strict land diets need separate implemented alternatives.
Hostile species relationships are distinct from dietary resources; see the
relationship policy and historical movement qualification below.

Run `python3 dev_scripts/test_atlas.py --case diet --case water_food --case water_ecology`
for exact diet masks, capacity, depth, renewal, same-layer restrictions,
shared visible/detached stock and hunger behavior. Run
`python3 dev_scripts/test_atlas_emulator.py --tour water-food` to see
real native feeding and regrowth. The fixed river route (seed 1571784640)
observed a naturally admitted Goldeen (species 118) with the same birth
key and generation through consumption of a benthic food site: resident
hunger 1201 (encoded full) to 1 (encoded satisfied). The depleted
resource survived surfacing, then regenerated after 887 display frames
with 887 ticks remaining at surfacing. Detached feeding is host-tested,
not a native observation in that route.


**Gen54+ addition: surface-water foraging.** Previously surface fish could
become hungry without an ordinary aquatic meal path: both native WaterForage
and detached WaterMeal excluded surface residents. Four prior
200-step unassisted river-start outings identified nine visible river
individuals; in the selected observations Marill appetite rose 1,024→1,126,
and Buizel reached the cap. These observations are an appetite/behavior
gap, not evidence of damage or starvation.

Surface residents can now search and consume compatible floating algae
or plankton in their own loaded ordinary water layer. Their separate
deterministic site identity is seeded by world/generation and wrapped
coordinate with a surface salt. They share the same eight countdown
records with underwater residents, two still reserved for visible
wildlife. The existing per-site padding identifies layer; identical
coordinates in different layers are not the same stock. All old
underwater hash, resource, depth and renewal rules are unchanged.
Earlier world generations do not gain surface sites.

The visible decision checks at most 13 cells and requires the resident's
actual species/medium, current water, appetite, sight for an adjacent
source, and lawful connected water for a farther approach. The detached
decision only checks its own and four adjacent loaded water cells. Dry
land, unloaded cells, fords, hazardous water, wrong layer and unsuitable
diets cannot generate a meal. Land foraging, berry contests and existing
fear/injury/combat priority remain separate. The visible surface meal
reuses the aquatic morsel images/emote with a distinct layer-bound cue;
no additional sprite art, persistent data or resource pool is needed.
There is no Pokémon predation. Pure benthic diets cannot feed from
surface floating stock; genuinely accessible shallow-bottom resources
are not inferred from approximate bank depth.

Evidence:
- The specialist resource tests compare 307,200 legacy underwater and
  307,200 floating surface classifications, plus wrapped alias, exact
  same-coordinate layer independence, shared-capacity and renewal
  controls (Host, ASan/UBSan).
- With the resource module alone, a verified surface site still gave
  native appetite 900→900 and detached encoded hunger 1,201→1,201.
  Integrated field adapters gave 900→0 and 1,201→1 on that site, rejected
  subsequent duplicate harvests, and preserved original submerged and
  land-food cases. The dry-gap control rejects a disconnected visible
  food approach but accepts the same target over a continuous water lane. `python3 dev_scripts/test_atlas.py --case water_food
  --case water_ecology --case land_ecology --case diet`.
- Native mGBA: `ATLAS_SURFACE_FOOD_PROOF=1 python3
  dev_scripts/test_atlas_emulator.py --tour water-food`. Ordinary New
  Game, Gen54, seed 1571784640; real controller movement and waiting
  only, no injected hunger, actor or stock. Two same-generation native
  meals (Araquanid: algae stock 600, hunger 725→1; Goldeen: plankton
  stock 300, hunger 966→1); one genuine detached Goldeen meal
  (plankton, encoded hunger 1,201→1). The latter visible Goldeen meal
  had one matching on-screen aquatic OBJ cue with exact generation,
  source coordinate and surface layer. On the exact older parent, the same
  beginning route plus an extended search produced zero native/detached
  surface meals through frame 10,217. The integrated route witnessed all
  three meals by frame 2,732. The first visible Goldeen plankton site
  renewed naturally after another 300 actual field frames.
- Silent ARM comparison on `e27d710f`: EWRAM 261,240 / 262,144 bytes,
  IWRAM 28,840 / 32,768 bytes, ROM 15,901,964 / 33,554,432 bytes
  (+0 / +0 / +936). This is not a soundtrack build or a physical
  cartridge performance/timing result. Eight sanitized host suites and
  five positive native tours (surface food, original underwater food and
  renewal, land food, layer distinction/redive, Study cold Continue) passed.

Next useful observation: visit another naturally populated surface
habitat (lake/coast) and witness post-meal activity, rather than rerun
the same deterministic river setup. Surface diet coverage and natural
meal frequency at world scale remain open.

### Terrestrial food alternatives

The live terrestrial diet table projects all 126 land species into
berries (universal fallback), leaves/seeds and ambient invertebrates.
No individual Pokémon is consumed or damaged by these food handlers.
Six independently renewable depletion records (80 B) reserve the last
two for native consumers. A ready ring tile must be verified as ordinary
dry green, passable cover (native tall grass, understory, marsh grasses
or roots). Flowers, water, cave entrances, stale tiles, collision, ice
and unresolved streaming entries cannot become alternative resources.

The current decision checks up to 13 cardinal cells, prioritizes the
existing berry claim and encounter logic, and prefers a species'
preferred food within equal distance. Detached residents check at most
five current/adjacent cells; alternate sites share exactly one depletion
timer. Harvest resets hunger and displays the existing happy reaction;
leaf/seed and ambient invertebrate sites regrow in 600 and 900 unlocked
ticks respectively. Berry site capacities, existing food calls, cultivation
and warning logic remain unchanged. No resource-specific graphics or
save fields were added. Environmental diet and hunger remain separate
from the species-hostility relationship policy.

Run `python3 dev_scripts/test_atlas.py --case land_food --case land_habitat --case land_ecology`
for complete species coverage, masks, actual stream classifier against
native tile attributes, resource bounds and shared visible/detached
transactions. The `land-food` and `berry-food` native tours seek actual
natural feeding events without synthetic actor or terrain state. The
first verified native route showed Psyduck consuming ambient invertebrates;
a second naturally generated bloom-clearing route verified actual berry
consumption by Pidgey and Buneary. The strict historical contested-warning
and cultivation trace remains a separate qualification gap.

### Species hostility and ecological relationships

Current project direction (2026-12-23): Pokémon never eat other Pokémon.
Hunger affects foraging and resource competition only. Use explicit species
relationships inspired by Pokémon lore, territory, fear and rivalry;
do not infer hostility from a dietary class. Keep movement nonlethal,
perception-limited, same-layer, generation-verified, and subject to existing
safety, food and combat priorities. No new save or population limits are
needed for the first relationship replacement.

#### Implemented species relationship pilot

The explicit [relationship catalog](../../include/atlas_rivalry_pairs.def)
defines seven directed, lore-inspired challenge/avoidance relationships:
Poochyena approaches Buneary, Sentret, Rattata or Pidgey based on its
[intimidating temperament](https://www.pokemon.com/us/pokedex/poochyena);
Sharpedo threatens Remoraid in water based on its
[territorial reputation](https://www.pokemon.com/us/pokedex/sharpedo);
Crawdaunt challenges Krabby and Dwebble based on its
[defense of territory](https://www.pokemon.com/es/pokedex/342).
These exact counterpart selections are Atlas-authored, not claims of named
canonical species rivalries. Territory ownership, boundaries, and remembered
home ranges are not implemented by this pilot.

The chooser has no appetite field and never derives threat from a diet mask.
Species relationship direction (challenger vs opponent), sight, familiarity,
health, and movement eligibility determine approach or avoidance. Actual
resource claims, escape, injury and existing encounter actions retain their
priorities. The native receipt is still 12 bytes per slot and the two-byte
intent ABI is unchanged. Existing nonlethal duel rules remain independently
authorized; rivalry itself issues only movement/facing, not damage, feeding,
or an automated duel.

Both former creature-food IDs are reserved and refused by every profile.
Land and water environmental resource masks are unchanged. Host tests covered
3,783,896 food-offer calls across all 1,574 species-ID values and appetites
0–1201; all 2,477,476 directed species-ID combinations admit exactly seven
pairs. The real Think/Action host fixture covers land, aquatic and new
Crawdaunt coastal behavior at multiple appetite values, including changing
appetite between request and execution. Fifteen sanitizer-backed regression
groups passed. The historical CLI names `--case predation` and
`--tour predation` remain aliases; use `--tour rivalry` for the live
key-driven qualification.

The linked ROM passed both natural rivalry routes on seed 1704718496:
eight Poochyena→Pidgey approach movements and thirteen Pidgey escape
movements, with real native actor/generation and displacement checks.
Poochyena approached at appetite 301–505, well below the retired 900
threshold. The accepted moves stop at a two-tile approach distance.
The strict `--tour rivalry-coast` experiment visited three naturally
forecast coastal neighborhoods, including admitted Crawdaunt at two
sites, but did not observe qualifying simultaneous opponents/movement.
Crawdaunt and Sharpedo relationship adapters pass host tests only;
native coastal/aquatic relationship qualification remains open.

#### Historical predation movement pilot (superseded design)

The following measurements describe the earlier ROM, not the current
relationship rules. Retain as evidence of native approach/escape mechanics
only; old pair selection and hunger authorization are retired by this policy.

Live native actors now use five explicit directional ecological pair
hypotheses: Poochyena toward Buneary, Sentret, Rattata or Pidgey, and
Sharpedo toward Remoraid. These are reviewed game-design relationships,
not canonical creature biology. Other theoretical class matches remain
in the isolated diet tests and cannot initiate live pursuit. Pidgey
is a small ground-encountered bird in this pilot; flight behavior is
deferred. The 47 authored diet-role profiles are separate from all 150
active species' resource diets.

Only currently observed, exact native generation-owned neighbors in
the same layer and medium qualify. A hungry healthy hunter considers
a reachable, unfamiliar, unguarded prey after existing food, safety
and encounter actions; it approaches at most one legal cardinal step
and stops at two tiles. A visible nearby unfamiliar predator may cause
escape before ordinary food/social decisions. An actual observed
approach toward the same target may also be threatening. Fish sight
uses verified water along the ray, not dry intervening tiles or a
shallow underwater bank. Player fear, injury, protected duels and
retreats keep priority.

The one-step request stores exact observer and target generations
(12 bytes per native slot, 36 bytes total at the production cap).
The existing intent remains two bytes with a source tag. The actual
movement callback revalidates the receipt, target sight, relationship,
spacing, legal step and current ownership; ordinary action, failed
validation, world/layer exit and consumed requests revoke authorization.
There is no remote pursuit, prey damage, consumption, hunger reward,
new sprite art, save state, or automatic combat. An active approach
or escape suppresses new calm familiarity while ordinary aging
continues. Escaping releases only that creature's own berry interest.

Host `--case predation` exercises the actual Think/Action adapter for
land and underwater pairs, stale target generation, diet-role gates,
familiarity, injury-related behavior, blocked sight and movement,
claim priority, receipt cancellation and exact step spacing. In the
native procedural world, the ordinary key-driven test searches an
authored seed and a deterministic natural birth neighborhood:
Pidgey fled Poochyena three times with the same valid actor/target
generations and native distances 2→3, 2→3, and 3→4. Use
`--tour predation-escape` for the escape-only acceptance criterion.
The subsequent group-movement batch qualified the strict `--tour predation`
on the same seed with normal walking near the natural pair rather than
running close to them. Poochyena stalked Pidgey three times (6→5, 5→4,
5→4 Manhattan tiles), and eight native escapes were observed. The
older escape-only route still passes. Natural stalking is now measured
for this land pair; aquatic stalking has not yet been observed in native
gameplay.

### Local herd, pack and school movement

Seven authored same-species cohorts have a bounded group-motion option:
Bergmite/Snorunt herds, Houndour/Sentret packs, and
Goldeen/Remoraid/Mantine schools. These profiles are inspired by their
species descriptions (Sentret cooperative lookout, Houndour pack calls,
Bergmite and Snorunt groups, Goldeen/Mantine schools and Mantyke's
description of Remoraid schools). Other species retain ordinary
individual/social behavior. Birth rates, regional pools, three native
actor slots and 50 resident records are unchanged.

The original same-species cohort policy uses current same-layer native
lifetimes within four Manhattan tiles, using directional sight and connected-water
sight for fish. Followers recognize familiar peers (ten calm
observations), not private intent or distant populations. A stable
birth-key rank permits following strictly lower ranks, avoiding follow
cycles. Separation improves distance from adjacent familiar peers,
cohesion closes a gap beyond three tiles for herds or two for packs
and schools, and alignment uses an actually moving guide's observed
cardinal step. All observed compatible peers, including wary/busy
ones, constrain spacing; the step must be legal and must not crowd
another peer. This is local movement, not a guaranteed formation.

The decision runs at most every other scheduled turn, after existing
danger, feeding, combat, retreat and hostile-relationship priorities. Nearby
player movement still takes precedence. Same-cohort distant generic
friend movement is skipped to avoid reciprocal pursuit; close
greetings remain available. The native callback recomputes the decision
and verifies both exact generations, action and direction; cancellation,
lifecycle changes and unrelated actions revoke the one-shot request.
Three 12-byte transient receipts use 36 bytes, without additional
save fields or graphics. No persistent group ownership, coordinated
attacks, offscreen group movement or population/roster expansion.

Host `--case group` exercises 97,200 local spacing properties, legal
steps, rank ordering and current headings. `--case group_native`
exercises the actual Think/Action adapter with representative herd,
pack and school fixtures, stale target refusal, blocked sight, wrong
layer, blocked movement and superseded intents. These are host
contracts, not all-species native gameplay qualification. The native
`--tour group` observes accepted real displacement in naturally
generated populations, requiring cohesion or alignment, not mere
candidate proximity. On seed 2928217779 the test naturally admitted
two Houndour in taiga and observed two native cohesion movements:
4→3 and 3→2 tiles, with exact owner/guide generations 8/5. The
original unfocused routes did not observe group action on three seeds;
the qualified route used source-only candidate forecasts followed by
real key travel. No ROM/save changes or forced admission. Natural herd,
school, and alignment remain unobserved; the other style/spacing cases
are host-tested.


### Directed mixed-species cooperation

[Explicit innate role pairs](../../include/atlas_cooperation_pairs.def)
supplement the original seven same-species group styles. [Remoraid](https://www.pokemon.com/us/pokedex/223)
can prefer [Mantine](https://www.pokemon.com/us/pokedex/226) as a guide,
reflecting its canonical association with Mantine; [Litleo](https://www.pokemon.com/us/pokedex/667)
can prefer [Pyroar](https://www.pokemon.com/us/pokedex/668) in a pride-inspired
association. [Politoed](https://www.pokemon.com/it/pokedex/politoed) is described
as gathering members of its evolutionary line with its call; [Poliwhirl](https://www.pokemon.com/us/pokedex/poliwhirl)
can live on land as well as in water. Atlas adds a local wetland Politoed→
Poliwhirl guiding role using the existing two-tile group-spacing policy. The
current roster admits Poliwag as aquatic, while Politoed and Poliwhirl are
land wetland species: no cross-layer or cross-medium grouping is enabled.
These associations do not create literal attachment, dependence, guaranteed
pride membership, kinship, obedience, or instant friendship.

Species eligibility and individual knowledge are distinct. Existing calm
observations independently earn familiarity in each direction (ten observations
each); both are required for mixed guidance, and any wariness stops it.
Foraging, fear, retreat, injury, encounter/actor ownership, directional sight,
connected water, a four-tile range and legal native movement remain gates.
Unfamiliar peers are considered for safe spacing but cannot drive a guided
step. Leaders can separate to avoid crowding but never pursue designated
followers through this guidance; generic distant social movement cannot
bypass the rule. Close greetings remain available. The explicit guide
edges are acyclic, and same-species guidance still strictly decreases
birth-key rank. Existing directed memories and group receipts are reused;
no additional runtime record or save field is required.

The original two-pair host tests exercised all 2,477,476 species-ID pairs
(exactly four directed roles at that stage), real observation progression to reciprocal familiarity,
both land and aquatic native Think/Action fixtures (including surface
water), refusal of stranger/unilateral/wary/injured/blocked/stale moves,
leader non-reversal, unchanged same-species rules and 97,200 spacing
properties. Fifteen sanitizer groups passed. This cooperation batch qualified
guidance/association only; the later protective preference is described under
Third actor support. Literal attachment and long-distance migration remain future work.

On the production ROM, `--tour cooperation` observes naturally born
Litleo and Pyroar in the first Gold Blooms neighborhood on seed
2928217779. Exact individual generations 4 and 8 progress from calm
0/1 to reciprocal 10/10. Three native separation steps (1→2 tiles) and
two cohesion steps (3→2 tiles) are observed after mutual familiarity.
The player navigates by ordinary keys to terrain/selector-derived
forecasts, not injected residents or relationship state.

The aquatic qualification `--tour cooperation-water-fixture` modifies
only a disposable ROM's habitat tables: land pools disabled, valid
water pools substituted with Remoraid and Mantine. Original actor birth,
movement, relationship observation, terrain, breathing and layer logic
remain native; the fixture is **not evidence of natural marine spawning**.
On seed 1571784640 the pair earns mutual calm and produces two accepted
Remoraid→Mantine cohesion movements underwater (layer 1, 3→2 tiles,
calm 10/10). The first water-only substitution left land actors competing
for the three slots and no pair was seen; suppressing unrelated land
pool admission in the test copy and exercising normal dive/redive
made the controlled encounter observable. No changes to production pools.
A private land-only substitution trial likewise saw no pair and was
retired in favor of the successful natural land tour. Natural marine
co-admission remains unverified: the surveyed inspector shore windows
did not reach the offshore habitat at the required macro depth.


### Shared food and visible reactions

Stage 2 uses one active patch among the three loaded actors. A hungry Pokémon searches up to five Manhattan tiles for a visible flowering plant. Each eligible flower starts with one wild berry. Hunger rises to 1,200 and food seeking starts at 600. Actors have to notice a patch for themselves. A sighting stays relevant for 72 unlocked ticks. Escape from the player takes priority.

A feeding attempt takes 48 active ticks. A visible competitor within two tiles can trigger a 60-tick warning. Timid rivals yield. Steady rivals can stand their ground at high hunger. Bold rivals can stay. At resolution, eligible adjacent eaters compete by hunger tier. Equal tiers use birthplace order with alternating priority. One winner eats. Visible and detached residents share the same supply. This state lives in RAM. There is no bag reward, permanent depletion or persistent rivalry.

#### Cultivating a patch

A harvest starts a 600-tick growth cycle. A calm Pokémon on or beside the plant can tend it once from tick 120 through 449. This saves 150 ticks and yields two meals at tick 450. The first meal leaves one ordinary berry. The second restarts the cycle. The native caretaker can show a heart. Sprouts, buds and ripe red berries appear over the original flower, with up to three crop sprites when sprite space permits. Untended plants return to the ordinary flower at tick 600.

On generation 54+ surface ground, a traveler can help an existing growing
flower, too. Face a visible growing sprout or bud and try ordinary **A** while
settled on foot. The visible growth stage alone does not establish whether
the plant is ready or has already received care from a resident. The same
once-per-regrowth care window and 150-tick reduction apply; growth advances
(and a sprout may become a bud) and can yield the existing bonus wild berry
for residents. This never harvests an item into the bag, creates a
plant/stock entry, or extends the crop's life across cold Continue. A ripe or
untouched flower, too-early/late growth, repeated care, stale or occupied tile,
wet/cave/forced movement, or held-R ride request cannot take the transaction.
NPC greeting, duel/care, native object scripts and transport safety keep
priority. Historical terrain generation and orchard storage are unchanged.

Native comparison used the existing geographic inspection for the initial
forest only, followed by ordinary D-pad walks in Gen54 seed1571784640 (RTC
1744718435000). The same newly harvested ready flower at (5844119,1489526),
with the player on its east and no nearby resident, was witnessed at the first
eligible 480-tick boundary. Old A: 480→478 in two frames, sprout unchanged.
New A: 480→328 and bud OBJ, one tended bonus; repeated A 326→322 across four
normal frames, no second acceleration; real ripe OBJ after 323 more field
frames. The native first attempt uncovered completed player facing still marked
held; the bridge admits that established settled animation like cave/spatial
checks, never unfinished movement. `--case crop_care` exercises the actual
bridge with host mocks and the existing orchard transaction. Native receipt:
`ATLAS_CROP_CARE=after ATLAS_ELEVATED_WATERFALL_RTC=1744718435000 python3 dev_scripts/test_atlas_emulator.py --tour elevated-waterfall-visual`.
The witness is a single naturally harvested plant in an assisted-entry forest,
not a claim that every route yields a care opportunity or persistent farming.

Exact-source requalification of `d36b98cd`: an older private QA object had
retained the discarded tree-foot food trial after the source was restored.
The restored `AtlasStream_LandFoodHabitat` C file was byte-exact, but its
linked text was 684 bytes instead of the verified 236 bytes. All 1,182 nonaudio
source/header/data/rule paths matched the published Git tree, and 70 Atlas and
integration compilation units were explicitly recompiled. The text symbol
name/size multiset changed only for this classifier. The stale link is not
an exact-source build and its initial +872-byte ROM measurement is superseded:
correct silent development ROM **15,907,404 bytes (+416 versus `9e0fc00b`)**,
EWRAM 261,292 bytes and IWRAM 28,840 bytes unchanged (456 ROM bytes removed
including alignment). No runtime source fix or generation change was needed.

The corrected exact `d36b98cd` image reproduced the same native care source,
frame 6,729, 480→328 and one-use/ripe receipts. All three raw crop framebuffer
captures matched byte-for-byte. The separate ordinary A facing a ready
non-flower left the neighboring bed untouched (478→476 ordinary ticks).
Cold forest Continue (22.636s) restored seed, terrain, position and flash
journal, without persisting session-only crop care. Study recognition and
cold Continue (21.950s), native berry meals (two), ordinary alternate food
(one visible, four detached), and `crop_care`, `land_habitat`, `land_food`,
`land_ecology` host contracts passed on the corrected source/build. Corrected
silent QA hashes: GBA `2aed953390e29fb4fa760b73a28a06839be0e4eb0609c1a495216a477bc101e2`,
ELF `463363f3c29f38a087bd70e85106423d92d83c9a844216a684b509d15f048d6c`.
This is emulator/host evidence, not a physical cartridge or audio build test.


#### Readable care receipt

A successful ordinary player care transaction now displays **Tended wild
plant!** in the existing nonblocking field banner whenever its presentation
is available. This receipt follows the actual native TendFlower TENDED result;
it does not infer success from a sprout texture, nearby food, the keypress,
or a creature's separate care. A currently occupied banner, a requested
or visible pin guide, locked controls and cave/mount presentation keep their
existing priority. No queued/repeated caption, extra resource, input block,
inventory or persistent state is added. In particular, suppression of the
caption while navigation owns the display does not undo successful care.

The same gesture may legitimately do nothing on an eligible-looking sprout
or bud. Independent ordinary exploration of corrected d36b98cd world
3090268664 recorded two actual growing plants previously cared for by
wildlife; normal A added no care (304→302 and 226→224 ordinary ticks).
This is not a care bug. The initial success-only version deliberately did
not advertise a reason for these refusals. The later visible-contact
feedback below uses the authoritative orchard result rather than a separate
UI countdown test or failure messages on unrelated A input.


Native qualification on the corrected, current combined source used the same
naturally harvested flower at (5844119,1489526), again at frame 6,729
after GEO-assisted forest entry and ordinary D-pad exploration. Actual
care 480→330 was one 150-tick transaction; the first two display frames
now also draw a popup, so unlike the old 480→328 receipt the normal growth
clock had not advanced those two field ticks yet. The bud appeared next.
Repeated A 328→324 advanced only ordinary ticks, without another reward or
caption restart. The fully visible banner did not lock movement; the
trainer walked away normally while the plant later reached its actual ripe
bonus. Native Save/cold Continue (22.636s) preserved the ordinary world and
did not make care persistent.

A distinct real guide-priority route selected a map destination two tiles
east while adjacent to that flower. Care still succeeded 362→210 under
the existing guide; its visible E2 caption, task and complete guide tracker
were unchanged, no plant caption appeared, and the plant still ripened.
Ordinary A on a ready non-flower remained 478→476 with no success cue.
Actual cave A, wet A/dive/ascent, native Study/greeting and the associated
cold Continues retained their original behavior with no false plant receipt.

    ATLAS_CROP_CARE=after ATLAS_CROP_FEEDBACK=1 ATLAS_CROP_SAVE=1 ATLAS_ELEVATED_WATERFALL_RTC=1744718435000 python3 dev_scripts/test_atlas_emulator.py --tour elevated-waterfall-visual

    ATLAS_CROP_CARE=after ATLAS_CROP_FEEDBACK_PIN=1 ATLAS_ELEVATED_WATERFALL_RTC=1744718435000 python3 dev_scripts/test_atlas_emulator.py --tour elevated-waterfall-visual

    ATLAS_CROP_CARE=after ATLAS_CROP_NEGATIVE=1 ATLAS_ELEVATED_WATERFALL_RTC=1744718435000 python3 dev_scripts/test_atlas_emulator.py --tour elevated-waterfall-visual

The separate ordinary untended-bud and too-early-free-sprout searches did
not produce a valid actionable observation (four and one visible candidate
sprouts over 200 and 100 ordinary steps respectively). No creature, growth
timer, crop, or input result was arranged, and those routes are explicitly
inconclusive rather than successful native bud/early tests. The controlled
host crop_care case invokes the actual bridge and visual-stage selector to
check a 300→150 accepted bud with unchanged stage2 and a refused same-cycle
repeat, complementing the native success and ordinary negatives. The
eight common presentation availability combinations and 96 original
greeting-result combinations also pass.

Exact current silent ARM development qualification: 261,292 EWRAM,
28,840 IWRAM and 15,908,164 ROM bytes (+120 ROM, no static RAM). All 1,165
nonaudio C/header/data paths matched the staged blob hashes; 71 Atlas and
integration objects had been freshly forced to compile and the final
changed dependencies recompiled again. The exact parent's linked text
name/size multiset differs only in the two new/private caption functions
and the two existing changed input/presentation functions; corrected
LandFoodHabitat remains 236 bytes and the two existing care functions
are unchanged in size. No native eligibility, terrain, save ABI or audio
asset was changed. Physical GBA and an untouched native bud success remain
unverified.


#### Understanding a growing plant

When the ordinary adjacent A contact is valid but an existing visible crop
cannot be tended, an idle field banner may explain **Already tended**,
**Let it take root**, or **Leave it to ripen**. These are results of the same
orchard transaction that grants the one care visit, never a duplicate UI
timer or an assertion about which Pokémon helped it. No exact timer or
hidden stock is shown. The ecology's existing boolean transaction remains
true only on TENDED. No bed is allocated, and no denied result alters a
plant. Denial does not consume A: any later existing native action still
wins. A successful transaction remains authoritative even if sprite space
is exhausted.

A denial is presentable only with the actual current growing bed, matching
tile and stage, and a live, nonhidden crop sprite whose callback and last
image match that bed and the actual projected position. Absent, newly
allocated, stale-frame and displaced sprites are silent. Native object,
care/greeting, duel, warp, cave, transport and requested/visible navigation
retain priority. The receipt never queues; an occupied banner is left
untouched. Facing a dry adjacent wild flower on Gen54+ and choosing
**FIELD STUDY**, with no native resident directly in sight, now gives an
optional general lesson about growing flowers. It neither scans orchard
stock nor promises a particular flower is ready. See [Field Study](FIELD_STUDY.md).

**Matched ordinary native evidence.** On the exact `ae9408af` parent and
candidate, fixed RTC 1799204400000 (Gen54 seed3090268664), a fresh game
reached the field at the same time, followed the ordinary keypad route
without a GEO jump, and reached visible bud OBJ29 at (19606799,-5958349)
from the east at frame 3,490. A Pokémon had already tended this source
naturally; the old A was silent (304→294 over ten display frames). The
candidate's exact same A was nonblocking and displayed **Already tended**
(304→296 ordinary ticks; drawing the caption delays two field ticks).
Repeat input did not accelerate care, queue another banner or reset the
existing cue. All 41 pin/destination bytes and the complete transient guide
tracker and flags remained identical. The visible general flower Study
lesson and B dismissal added no sighting/catch, pin, guide or care action;
only ordinary field time advanced (283→251). Exact separation from player
input is important: autonomous residents remain free to tend their plants.

The ordinary active-guide control used the real map to select a destination
two tiles east, then attempted A by the same already-tended bed. The
**Pin E 2 tiles** banner and task survived unchanged (186→176 ordinary
crop ticks). Four explicitly controlled **display-only** prefixes changed
one existing crop sprite's invisible flag, stale image, pending-image
sentinel or projected X position immediately before A at this same natural
bed; no crop or actor field was changed. All four stayed silent, with no
extra care or pin/guide mutation. Separate controlled growth-eligibility
fixtures changed only the actual existing bed's timer and tended flag, let
the native sprite update, and exercised ordinary A on the visible source:
rooting OBJ28 547→539 displayed **Let it take root**; near-ripe OBJ29
137→129 displayed **Leave it to ripen**. These are scoped native boundary
controls, not claims of naturally encountered early/near-ripe plants.

A stronger, completely unassisted success witness was found in the same
natural encounter 13 display frames earlier. At frame 3,477 the trainer
had settled on foot facing the actual untouched sprout OBJ28. The matched
no-A control advanced 467→465 without tending or a receipt; a resident
later tended normally with no player banner. The actual ordinary A on
that same source advanced 467→317 (exactly 150), set its tending flag,
showed **Tended wild plant!**, and the bud appeared. Further A while the
caption was active added no accelerated care or queued caption. The trainer
walked away normally and the actual bed matured. Save/cold Continue
(22.586s) preserved the world, position, terrain and flash journal; care
remained session-only. A separate ordinary A toward verified dry nonflower
terrain left all 192 crop-bed bytes identical and emitted no crop status.
The prior GEO-assisted forest search on the newly optimized parent found
one already-tended sprout after 200 ordinary steps and no actionable care
opportunity; that route is inconclusive on this runtime, not a failing care
transaction. The unassisted matched route above provides the positive
and independent no-A control instead.

The exact integrated runtime also passed ordinary Sobble Study and repeat
recognition (one seen bit, no caught bits, Save/Continue 21.950s), the
actual Crabrawler greeting and no second trust reward (21.715s Continue),
underwater Goldeen Study, ordinary wet A, 19-tile dive/ascent and 21.632s
Continue, and cave A/Remember/exit and 18.534s cold Continue. The wet and
cave A negatives now reject all four possible crop captions, not just
success. These are native emulator observations and not physical-device
performance or human-enjoyment claims.

The host matrix checks every growth timer 0–600 and both tended values
against the legacy ecology boolean, plus both native bridge visibility
outcomes: 3,606 cases, with exact unchanged non-success snapshots. The
renderer gate itself is exercised in the actual native display controls,
not claimed from the host's mocked visibility. The 37 previous geometry,
layer, occupancy and stock refusal snapshots still pass. Seven focused
host suites passed. The exact silent candidate links at 261,292 EWRAM,
28,840 IWRAM and 15,909,164 ROM bytes (+1,000 aligned ROM, zero static
RAM versus `ae9408af`). All 1,165 indexed nonaudio C/header/data paths
matched, and the modified/dependent native objects were explicitly rebuilt;
only the intended crop/Study/input functions differ in text symbol sizes.
The earlier tree-stencil optimization and corrected 236-byte land habitat
classifier are preserved. Physical GBA and full-audio build remain unverified.

    ATLAS_CROP_DENIAL=visible python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1799204400000
    for mode in early-wait early-player nonflower; do ATLAS_CROP_DENIAL=$mode python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1799204400000; done
    for mode in hidden stale pending misplaced rooting ripening guide; do ATLAS_CROP_DENIAL=$mode python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1799204400000; done

[The orchard](../../src/atlas_orchard.c) tracks 16 sites by world coordinate. Two slots are reserved for native harvests. At capacity a ripe bonus can be displaced, but growing sites keep their timers. Resident hunger follows the resident across sprite changes and resets on eviction. World changes clear the orchard. Nothing is saved to flash.

[Detached residents](../../src/atlas_ecology.c) check for food along four clear lanes up to three tiles long on buffered terrain. They can approach on their normal movement turn, eat within one tile and pause for 150 ticks to tend the plant. A native contest reserves its site. Healthy neighbors can gain directed familiarity on each poll without displacing established memories. Injured residents skip farming and introductions. Battles remain native.

Run `python3 dev_scripts/test_atlas.py --case orchard` for shared stock, reservations, growth timing, wrap, capacity and recognition. Run `python3 dev_scripts/test_atlas_emulator.py --tour forage` for a native dispute and all three crop stages.

| Native follower bubble | Trigger |
|---|---|
| Question mark | Investigating a sound |
| Ellipsis | Noticed a potential food source |
| Exclamation | Startled by the player or a warning |
| Angry | Warning a rival over a patch |
| Happy | Finished eating |
| Music note | Greeting a familiar individual |
| Upset | Recognizing a nearby rival after a warning |

Bubbles are temporary and replace each other. Each callback rechecks the owner generation. A missing sprite or palette suppresses the bubble without blocking the action. Run `python3 dev_scripts/test_atlas_emulator.py --tour forage` for a fixed-clock new game that checks the warning, one meal, icon cleanup and site renewal. The wildlife tour now uses seed 2429869691 because food seeking changed the original escape paths. All three actors still have to demonstrate hearing, sight, fear and full-roster decisions.

### Individual recognition

A sees B and B sees A are independent observations. Ten calm sightings within four tiles make the other individual familiar. An observer gets one opportunity every 12 unlocked ticks. Fear, active foraging and blocked sight interrupt learning. Familiar Pokémon can approach within two tiles, greet and return to wandering. Ten missed observations allow a fresh greeting only when the missed episode includes an actual departure beyond the four-tile affiliation range or an aged detached interval. Turning away from a friend still standing nearby (or losing sight behind cover) does not itself re-arm the greeting. The separation marker uses one bit of the existing missed-observation byte; it grants no known destination, bearing or approach permission. After 75 missed observations the memory still fades.

At a flowering patch, an individual tolerates familiar competitors without warning them. Hunger and tie priority still determine the single meal. A warning erases familiarity on both sides. For the next 75 observation turns the recipient remembers the defender. Timid and steady actors back away when they see that individual within two tiles. Bold actors stand their ground. Player danger and noise take priority. A new occupant never inherits its predecessor’s relationship. Nothing is saved to flash.

When one or both residents leave the active roster, the [relationship cache](../../src/atlas_relations.c) keeps up to 16 directed memories in 100 bytes. It stores familiarity, time apart and warning duration by resident ID. Each missing pair ages once per 12 unlocked field ticks. Active pairs return to the regular social table, even if both slots change. A reunion needs a fresh sighting to trigger a greeting. Old emotes and calls do not replay. A full cache replaces entries in rotation. Reusing a resident ID invalidates both directions, and a world change resets the cache.

The `bonds` host case checks independent warning and familiarity timers, slot swaps, genuine detached reunion greetings, fresh detached sightings, calls, eviction and expiry. The `behavior` host case separately checks directional recognition, blocked sight, nearby loss of sight without a repeat greeting, short and sufficiently long physical separations, peaceful feeding, warning memory, expiry and slot reuse.

**Native ordinary reunion regression (Gen54):** run `ATLAS_PEER_REUNION_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1798594501000`. The controller sequence is a recorded excerpt of a normal, unassisted visible-terrain expedition (seed 1736181888); no GEO, fixture or relationship writes. Use the matching ROM/ELF. Tadbulb and Azurill each earn recognition through ten individual +1 observations, while a nearby third individual does not automatically become familiar. On the exact preceding runtime both produce a real same-life music sprite, but Azurill produces another 216 frames later without either ever leaving two tiles. The revised runtime preserves both initial sprites and eliminates the repeat through 280 continuous nearby frames (maximum distance two; twelve missed Azurill observations). A separate ordinary held-out encounter on seed 1571784640 also establishes a Dwebble/Wingull pair from 0/0, with ten qualifying observations and one on-screen music greeting each. These are measured encounters, not an estimate of global friendship frequency.

The archived `--tour social` controlled fixture previously verified greeting/bubble cleanup and a native culling/rebind on seed 10110566 (detached at frame 86, rebound at frame 244). It currently enters a different seed, 2928217779, and fails the initial greeting assertion on both the earlier Gen54 parent and candidate runtime. The current ordinary regression and host detached-reunion controls do not claim that this historical native culling fixture passes.

**Detached visual familiarity:** the actorless ecology still uses its bounded cardinal-adjacent meeting rule. A meeting now also requires the observer's recorded or independently oriented facing, using the same frontal half-plane (including sideways) as native close acquaintance. An unknown facing or a neighbor directly behind is not evidence of a directed visual meeting; previous familiarity, auditory cues, health and layer gates are unchanged. The local farm-view direction occupies existing ARM alignment padding, with no new resident, save or global memory.

Three ordinary controller surveys on seeds 1736181888, 1571784640 and 2928217779 observed 14 stable adjacent directed increments (5 forward, 9 sideways, no spontaneous rear increment); those 14 remain unchanged in the matched route. The counterexample is a **controlled native follow-up** to the first route: at frame 3708 actual detached Roserade and Sobble are adjacent, both stationary and eligible under the existing health gate. The harness changes only Roserade's facing through the existing native API and performs one native offscreen poll. Front-facing calm 3→4 is preserved; rear-facing stationary poll used to grant 3→4 and now remains 3→3. Both real birth identities, positions, reverse calm 4, and wait 130→80 remain matched; no new meeting, actor, or relationship is injected. Reproduce separately with `ATLAS_DETACHED_FACING_PROOF=front` and `ATLAS_DETACHED_FACING_PROOF=rear` using `python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1798594501000`. The `orchard` host case checks all 16 ordered cardinal-facing/neighbor configurations plus four unknown-facing existing-memory cases. This isolates an actual native adapter gap but does not estimate spontaneous rear-encounter frequency.

### Pokémon calls

[Calls](../../include/atlas_calls.h) express intent independently of emotes. The [transport](../../src/atlas_calls.c) handles lifetime and delivery. [Behavior](../../src/atlas_behavior.c) chooses who hears each call and how to respond. Calls use active field ticks, with one current message per speaker and 24 bytes of total working memory on ARM. A newer urgent call replaces an older one; a food cue cannot overwrite an urgent broadcast. Each eligible listener can receive it once. Generation checks protect both ends when actors leave the roster. Changing world seeds clears the calls.

| Call | Meaning | Listener behavior |
| --- | --- | --- |
| ALARM | I spotted danger | For 36 ticks an unaware peer can turn toward the caller. It gains no player coordinates or sight memory and does not rebroadcast. |
| HELP | I am in a dispute | For 96 ticks a potential helper can turn toward a friend after the warning. Joining requires sight and the usual social checks. |
| STRIKE | Release together | The remaining lifetime is the time to impact. A ready helper with at least 24 ticks left can synchronize. Otherwise its own attack takes 36 ticks. Interruption and dodging cancel unread timing calls. |
| RETREAT | I am withdrawing | An active helper can accompany the speaker for 60 ticks on surrender or 120 after injury. |
| FOOD | I discovered food | A familiar hungry land resident can turn toward the caller for 48 active ticks; no hidden patch location, automatic food claim or movement is granted. |
| RIVAL | I observed and evaded a rival | For 36 active ticks, an eligible familiar peer can turn toward the caller. No opponent identity, movement command, attack, or shared sight is granted. |
| RALLY | I am here, familiar companion | A calm Poliwhirl may direct attention toward a familiar nearby Politoed. Any voluntary following still uses ordinary sight, group and native movement checks. |

A RIVAL call originates only from the native rivalry action-permit path after the
caller, opponent, visibility and chosen escape or cornered facing action have
been revalidated. It uses the existing voice, not a new queue. Active urgent
calls take precedence; repeated rivalry actions cannot reset an active warning.
Both individuals must already recognize one another (ten calm observations each),
with no warning memory, live ownership, matching layer and aquatic category,
habitable endpoints and current local range at emission and reception. Aquatic
warnings also require a continuous loaded water ray; land warnings can carry
around cover. Hearing only grants a
non-walking alert toward the caller; ordinary local perception is still required
for any subsequent threat decision. The listener does not echo the message.

A RALLY is a local social cue from eligible Politoed to Poliwhirl, inspired
by the Pokédex gathering call but intentionally bounded to the current
native surface wetland actors. It is considered only in the low-priority
group decision lane every eighth scheduled caller decision, when both
individuals are healthy, safe, stationary, mutually calm, non-wary, within
three to five tiles and the caller can personally see the recipient. It
expires after 36 active ticks, cannot refresh or replace an active message,
and may be displaced by every existing call. Delivery rechecks current
identity, range, layer, habitat, familiarity and availability before
acknowledgment. The listener may turn toward the caller; a listener already
facing the caller acknowledges without consuming its independent movement
decision. The cue never sends a movement command, new relationship, enemy
coordinates or group receipt, and never rebroadcasts. Any cohesion is a
separate visible legal step selected by the existing group system.

Hearing uses Manhattan distance of up to five tiles at emission. A listener must already recognize the caller as familiar. Facing and walls affect vision independently. A call does not compel a response. Food disputes and combat still share local encounter state for collision, aim and safety. These messages are transient and have no text or audio assets. The FOOD cue is host-tested; native presentation and field route verification are pending.

### First meeting experiment

Run `python3 dev_scripts/atlas_meeting.py` and open `build/meeting/First-meeting.html`. This host-only replay compares the same ten strangers with calls enabled and muted. Numbered markers and straight lines show positions and mutual recognition. The single player appearance is placed at (10, 5) in round 28 to make the difference between the runs visible.

The fixture starts five pairs facing one another with empty memories. It assigns temperament, turn and initial rest explicitly. Species labels identify participants, so the results cannot establish species-specific traits. The experiment runs the game's decision, perception, relationship, call and action functions with simple tile occupancy. It omits streaming, native sprite movement, food and fighting. Every actor thinks once per round of 12 ticks. Decisions use fixed slot order, so later actors can hear an earlier actor in the same round.

All ten greet at round 10. This synchronized start is an artifact of placement and the ten-observation familiarity threshold. By the end of the player's arrival round there are 11 mutually familiar pairs out of 45 possible. Four distinct Pokémon hear alarms. Ralts turns toward Azurill and then sees the player. With calls muted it looks away during the same interval.

### Returning wildlife

[Roaming memory](../../src/atlas_roam.c) holds up to 50 residents in 1,212 bytes of EWRAM. Each 24-byte record stores birthplace, species, position, four reverse steps and movement state. Records share the pool’s world seed and terrain version. Returning graphics use the same species-based ID as fresh admissions. This includes the three possible native bindings. Active tracks are protected from eviction. Only a new native admission can evict a detached resident when the pool is full. Changing world seed or generation clears the pool. These records are session-only and never written to flash.

[Field admission](../../src/atlas_wildlife.c) examines up to eight records per return scan, resuming where it left off. Returning actors keep their birth key and graphics. Admission still requires a vacant passable tile within the 15 by 11 window, outside its central 3 by 3 area, and available object and sprite slots. Blocked returns alternate with fresh candidate scans. Combat actions expire with the old binding. Social memories follow the resident while retained by the cache.

When the roster is full or a fresh tile fails the habitat prefilter, the survey checks one buffered tile outside the admission window. Only a vacant candidate with a valid species and matching land or water surface can create a new detached resident. The survey stops at capacity. The field never takes more than one new habitat terrain sample per wildlife tick.

Each unlocked outdoor tick polls one of 50 fixed slots. A detached conscious resident gets one movement attempt per 180 ticks on average, quantized to 50-tick visits. A known trail can cross unloaded tiles. Otherwise the resident picks a deterministic cardinal direction and tries alternatives on loaded, passable ground. It stays within six Manhattan tiles of home or moves closer when already outside. Incompatible surfaces, blocked tiles, slopes, occupied destinations and the current or previous tile of a native object prevent new exploration. Remote residents without a trail wait for terrain to load. Fainting pauses the movement timer.

#### Verification

- Run `python3 dev_scripts/test_atlas.py --case roam --case encounters` for 50-slot rotation, blocked and fainted movement, eviction, wrap, return-scan coverage and position snapshot lifetime.
- Run `python3 dev_scripts/test_atlas_emulator.py --tour wildlife` for native perception, detachment, retracing, exploration and return.
- Run `python3 dev_scripts/test_atlas_emulator.py --tour population` for fixed-clock travel until all 50 records are populated. The probe verifies unique birth keys and checks native sprite bindings. It then measures scheduler advances during travel and after the player stops.

The mGBA travel run reached 50 residents at frame 7,399 of the route. With a full pool the scheduler advanced on 197 of 377 travel frames and 600 of 600 stationary frames. Travel with fewer than ten records had 935 advances in 1,801 frames. These are observations of the polling phase, not CPU cycle measurements. The route crosses streamed maps and may include locked or busy frames. The ARM build used 259,360 of 262,144 EWRAM bytes, leaving 2,784 bytes. Replacing the old depletion list with cultivation and resident hunger cost 216 additional bytes.

### Concurrent encounters

The production roster has three visible actors and **one shared encounter**. Its
reason, not the array position, determines the rules. A berry dispute owns
its patch, meal timers and possible familiar helper. A boundary dispute owns
one short-lived home location and two current lives. It neither awards food,
seeks a third fighter nor targets the player. The old ten-actor host build
can host disjoint pairs; the shipping three-actor game cannot host two fights.

**A move is an action, not a personality or a permanent mode.** A healthy resident may warn an unfamiliar different-species visitor two or
three tiles from home. A bold defender can patrol up to two tiles from its own
birthplace. A steady defender guards the actual home tile at closer range; a
timid one there warns only a recognizable natural rival. At that moment they
have to see one another on a clear, level lane; obstacles and bystanders matter.
Known cooperative species, familiar individuals and residents with more urgent
needs are not selected. Environmental foraging takes priority when there is
a perceived meal; hunger on its own does not lock an animal in or out of combat.

The defender signals anger; the visitor is startled. A non-bold visitor can
take one legal step outward. Even a timid one can finish its last legal step
back to its *own* doorstep rather than yield; a steady visitor can do this
from two steps away. A bold one can continue its own activity. Standing
still, seeing the player, remembering a prior warning, or two Pokémon simply
being close is **not** an attack trigger. The same visitor must actually
approach after the warning, while the same defender still sees it, with room
for both to leave. The pending notice lasts at most 72 unlocked ticks and does
not reserve the slot against food. An open notice cannot be recycled as
permission against a different life. Wary memory delays repeatedly warning
the same stranger even if the slot is reused.

When the conditions hold, the normal combat controller chooses positioning or
a field move (a baseline action or a reviewed learned move), shows its
windup, and rechecks sight, collision, target identity and room to withdraw at
release. A miss is allowed. Fear, injury, losing the target, leaving home,
a changed native identity, player intervention, or a 180-tick territorial
budget ends the exchange. The combat controller releases its intents and
sprite offsets; the normal scheduler can choose the next activity. The
existing six-entry wound ledger and actor budget are unchanged. These are
Atlas design choices, not official Pokémon rules.

**Repeatable verification**

- `python3 dev_scripts/test_atlas.py --case territorial_encounter --case encounters --case behavior`:
  the three-slot field scheduler covers no warning without evidence; warding off
  vs. continuing; intervening food/occlusion; windup, hit, recovery and
  retirement. The ten-slot fixture checks disjoint pair ownership, damage,
  intervention, patch loss, camera rebase, life replacement and reset.
- `python3 dev_scripts/test_atlas_emulator.py --tour territory-fixture`:
  controlled inputs in the actual GBA engine. Two already admitted residents
  are positioned using native movement; their initial temper, rest and
  appetite are set for the test. After an observed warning the visitor is moved
  inward. The test does not inject the warning, combat, animation, target,
  HP change, or outcome. A full pass must observe them through retirement.
- `python3 dev_scripts/test_atlas_emulator.py --tour territory-survey`:
  9,600 normal controller frames and read-only observations per world.
  Optional `--wildlife-rtc` changes the world, and `--territory-site`
  travels via the real GEO menu first. Counts are incidence, not proof that
  every nearby pair is eligible; zero fights is a legitimate negative sample.
  Captures are numbered under `build/atlas-emulator/territory-*`. Neither of
  these checks qualifies detached/offscreen combat, new move art or hardware.

**Qualification of this change.** In the production three-actor build in
mGBA, two admitted residents (Arbok and Zangoose) warned at fixture frame 7,
escalated at 31 after the visitor moved inward, began winding up at 90 and
registered a hit at 138. Both later read 9/12 HP and the encounter retired.
The trainer remained a spectator. This result came from the controlled
setup above, **not** an organically witnessed fight. Eight controller-only
opening/GEO surveys across seeds 2928217779, 1704718496 and 1571784640
observed **no warnings or fights over 76,800 frames** in the candidate:
proximity did not automatically start combat. Next, sample resident pairs
with overlapping ranges over a longer period and record why a natural warning
did or did not lead to an approach before changing balance. Distant wildlife
does not run these detailed combat decisions.

The final build's EWRAM was 261,112/262,144 bytes and IWRAM was
28,752/32,768, both unchanged from the baseline. The same note-free QA
configuration grew from 16,017,176 to 16,021,352 linked ROM bytes (+4,176);
this is not the production soundtrack size or a frame-time measurement.
No save fields, encounter slots, sprites or physical-hardware claims were
added. The 20 focused host contracts passed, including three-actor conflict,
non-aggression, retreat and existing food, signals, bonds, support, movement
and scheduling regressions.

### Field ownership and population tests

The ROM gives up to three native actors full behavior and supports one active dispute, food or territory. Behavior owns the roster decisions and forage state. [Combat](../../src/atlas_combat.c) receives the encounter record explicitly and still reads shared field state and native actor positions. The [field adapter](../../src/atlas_field_native.c) validates native bindings and handles collision, movement and sprite offsets. [Movement requests](../../include/atlas_intent.h) carry priority. Equal priority permits a newer decision to replace an old one, including an escort switching from walking to facing.

[Scheduling](../../include/atlas_schedule.h) gives each slot one decision opportunity per 12 unlocked ticks. Native slots retain phases 0, 4 and 8. Timers advance every tick. Sleeping, busy or missing actors may skip decisions. Social memory keeps every directed pair through ten slots. Larger test populations keep six peers per observer, so encounters can displace earlier memories.

[Social perception](../../src/atlas_social.c) reads a local snapshot with generation, tile, facing and attention flags. The caller supplies terrain collision relative to the observer and clears memories on slot replacement. The field lazily samples bound positions once per tick and refreshes attention separately. A generation change invalidates the snapshot. The host supplies positions directly, so the same rules can recognize neighbors and select listeners without allocating sprites. Roaming memory owns positions across streaming.

Run `python3 dev_scripts/atlas_population.py` for 50 rounds of simultaneous broadcasts to all peers with scheduled reads, duplicate rejection and relationship writes under sanitizers. Run `python3 dev_scripts/test_atlas.py --case schedule` for independent cadence checks.

| Slots | Peak decisions due per tick | Deliveries | Call bytes | Relationship bytes |
|---:|---:|---:|---:|---:|
| 3 | 1 | 300 | 24 | 36 |
| 10 | 1 | 4,500 | 80 | 400 |
| 20 | 2 | 19,000 | 320 | 600 |
| 30 | 3 | 43,500 | 480 | 900 |
| 50 | 5 | 122,500 | 800 | 1,500 |

The same script separately tests paired observers with a removable wall, hearing range and slot replacement. These population tests exclude pathfinding, combat and rendering. All-pairs delivery still scales quadratically.

### Nearby social queries

Call `AtlasSocial_Index` after changing positions or occupancy and before observing or selecting listeners. Reuse the snapshot across queries until positions or occupancy change. Up to ten actors use direct scans. Larger host populations use a [grid](../../include/atlas_nearby.h) of eight-tile cells with one byte per slot and 64 bytes for bucket heads. Cells repeat every 64 tiles. An alias can increase candidate counts, so callers still check exact Manhattan distance and line of sight. Observers also visit remembered peers in slot order to preserve warning expiry and eviction decisions.

The [comparison test](../../tests/atlas/spatial.c) checks indexed observation and hearing against full scans over 240 changing snapshots per indexed population. It also exercises negative coordinates, slot 63 and map edges. With 50 actors in eight columns, one hearing query per actor yields the following totals before exact distance checks.

| Tile spacing | Candidate visits | Full scan |
|---:|---:|---:|
| 1 | 2,450 | 2,450 |
| 3 | 1,231 | 2,450 |
| 6 | 338 | 2,450 |

These counts exclude building the snapshot and clearing listener arrays. Dense crowds can still require every pair. The host-only combined 50-actor test in `dev_scripts/atlas_population.py` links roaming, indexed perception and alarm delivery on open ground. It rebuilds the grid on movement and reuses it for all decisions until another move. On the ROM, offscreen residents only run the lightweight movement model. Their social perception, calls and combat still require a native binding.


### Wild duels in the field

Two adjacent strangers can dispute the same flower. A non-timid defender warns a bold challenger or a steady challenger with at least 900 appetite. Both must have an exit. The defender starts planning after 60 active ticks. A bold challenger responds 12 ticks later, a steady one 24 ticks later. Each fighter independently positions, aims, releases and recovers. Tackle takes 36 ticks to recover, regular ranged attacks take 44 and committed throws take 56. At most one movement reservation starts per tick, with rotating priority on ties. A 900-tick limit breaks stalemates.

A fighter can abandon a slower windup to sidestep but will finish an equally fast or faster counter. After dodging, it waits until the shot passes before returning to the lane. Hits of at least 3 HP interrupt windups with more than 16 ticks left, causing 18 ticks of stagger. Injury ends the exchange. When both strikes land on the same tick, the engine checks room for both wounds before applying either and processes both injuries before ending the duel.

[Position scoring](../../src/atlas_tactics.c) considers staying and the four neighboring tiles. Each attacker can take up to three steps, staying within four tiles of the flower and its opponent. A fighter with only Tackle (3 HP) seeks contact; Water Gun and Rock Throw can fire down clear cardinal lanes at two or three tiles. A healthy shooter can hold either distance instead of pacing toward one ideal square. A currently closing rival, low HP (9 or less) or timid temperament favors the outside of the band. A bold Water Gun user can press a weakened rival at two tiles if it is not advancing. All can Tackle at contact. These are prototype **move repertoires**, not scripts that lock an individual into running away or charging. They are independent of party move lists.

- The aquatic-style fallback plus Azurill, Azumarill, Wingull, Wooper, Quagsire, Pelipper, Corsola and Wailord use Water Gun for 3 HP at two tiles or 2 HP at three.
- Geodude, Aron, Roggenrola, Nosepass and Dwebble throw rocks for 4 HP. A bold thrower at 9 HP or below uses a 72-tick throw for 10 HP only when the rival is not aiming and has more than 38 ticks of dodge cooldown left. This keeps the dodge unavailable through the reaction check. Otherwise the thrower probes with an ordinary rock.
- Without a reviewed learned move, other species use Tackle. The original ordinary attacks wind up for 48 ticks; see the [learned move table](#learned-moves-in-field-encounters) for the new timings.

When a rival has at least 12 ticks of stagger or recovery from a miss left, a fighter with a clear attack lane takes the shot immediately instead of moving toward its preferred range. Ordinary counters wind up for 40 ticks. A committed throw still requires the full 72 ticks.

A steady fighter at 7 or 8 HP facing a rival with at least 3 more HP yields the food claim at its next decision if it can withdraw and the rival has no attack in progress. An upset emote signals withdrawal. It tries to move away for 60 ticks and avoids that food claim for up to 180 ticks, ending early if the patch closes.

A thinking emote signals aim and anger signals a heavy throw. A ring marks the locked aim tile. The projectile travels during the final 16 ticks. A defender that sees the marked shot can take a legal perpendicular step when its 360-tick dodge cooldown has expired. Its observation occurs at a particular point in the windup (25–36 ticks **remaining**), based on the species' base Speed, its temperament and its **current** HP. A defender can miss the cue while facing away, busy or blocked; it does not get another free check on every frame. An already-quicker strike can be worth finishing. The ring is visible evidence, not knowledge of a future enemy move: steady/timid individuals need not jump toward a tile that was marked beside them; an impetuous one can still be baited. When the cooldown is ready at aim time, a shooter can lead by one tile in the direction of the rival’s last dodge. Both parallel lanes must be clear. The shooter remembers only this duel and cannot redirect after aiming. A wrong prediction misses even if the target stays still. Surprise signals the dodge, a question signals a miss, and upset or sad signals damage or fainting. A miss deals no damage or recoil. Walls, grade changes and bystanders can interrupt a shot. Shots never transfer to another target.

A legal firing position inside the chosen band gets a small stay-put bonus. A rival's previous coordinates alone are not a new advance: the native actor must be in the middle of a real closing stride. Unobstructed side exits improve cautious firing positions; every proposed step must still pass terrain, habitat and occupancy checks. A clear counter or a change in pressure can override the current preference. On a voluntary territorial surrender, the loser now walks away even though a boundary is **not** a food patch and has no food-avoid flag.

**Replaying the spacing and evasion checks (standard three-slot build).**

- `python3 dev_scripts/test_atlas.py --case tactical_choices --case behavior --case territorial_encounter`: 363 signed range/geometry layouts plus native-source decisions for stopping, legal retreat, counters, missed cues, predicted shots and a bystander cutting the lane. Host fixtures are not animation proof.
- `python3 dev_scripts/test_atlas_emulator.py --tour tactics-controlled`: a disposable mixed Geodude/Zigzagoon habitat, checked native actor identities, a real flower and one explicit encounter start. After placement there are no debugger writes. Geodude held its firing position for 48 observed frames. Zigzagoon moved one tile perpendicular to the actual Rock Throw, from its marked (28,13) to (28,14); the shot missed and HP stayed 12. It took two real closing steps. The third actor stayed at 12 HP through all 155 active observations and the fight did not restart during 61 further observations. The harness captures three numbered native frames. This proves behavior, not a natural mixed-species encounter rate.
- `--tour duel-controlled`: two Geodude, four windups, two misses, two quick counters and one 12→8 wound. The conscious loser yielded, moved a native tile away and regained 8→9 at frame 2,004, with all five native rest-progress states witnessed. The bounded observer permits up to 3,600 elapsed frames because moving or being busy is **not** restful time. `--tour territory-fixture` independently produced a warning, a strike and retirement without any berry dispute or player attack (controlled initial boundary scene, real decisions and HP).
- Two controller-only generation-54 surveys (19,200 frames) recorded **no** territorial fights: 629 close-pair frame samples in seed 2928217779’s opening area, 61 at Gold Blooms (GEO 38) in a different world, seed 1704718496. Neither route observed different species that close together. The separate `--tour perception` and `--tour land-food` checks did observe a calm look, subsequent independent native movement, a withdrawal, and a naturally spawned Chespin consuming environmental food. Do not use the controlled encounters above to infer how often players will see them. Next: sample real overlapping habitats and identifiable individuals before adjusting incidence; do not provoke every nearby pair.
- The optional `--tour pride-controlled` guard route stopped before combat on both parent 3f371394 and this build: its first trio did not meet the pre-existing reciprocal familiarity / temperament requirements. A bounded controller-only search at the two forecast sites also did not produce a qualifying trio. Do not count it as a pass or grant artificial friendship. The host protection suite passed; the guard comparison is not newly qualified here.
- The compared soundtrack-free ARM QA builds both used 261,112/262,144 bytes EWRAM and 28,752/32,768 IWRAM. Their link-image ROM sizes were 15,846,436→15,846,828 bytes (+392). These are comparable QA images, not music-inclusive shipping-ROM sizes. No actor/session/save fields, projectile physics, animation assets or species moves were added; actual hardware timing has not been measured.

### Third actor support

After the warning, a healthy, unafraid, non-timid third actor within five tiles can join when it sees a familiar combatant. Familiarity with exactly one side determines the friend and the opposing target. A mutual friend stays neutral. The ally uses its own action timer and HP bar. Its generation and allegiance stay locked. Losing eligibility or leaving range cancels support for that exchange. Facing the helper and pressing A also stops the fight.

- A music bubble signals joining. The helper can approach or turn toward its goal, yielding movement priority to either principal. The two principals can use the helper’s position when scoring flanks.
- A friend at 9 HP or below takes priority for protection. A steady helper also prefers protection during an enemy windup. A heart marks a 60-tick guard beside the friend. It reduces one incoming hit by up to 2 HP, leaving at least 1 damage, then recovers for 96 ticks.
- A Pyroar already eligible as a helper can additionally favor guarding a familiar Litleo at healthy HP when it personally sees the Litleo and its opponent winding up an attack at it. This pride-inspired preference is directional and needs mutual calm, no wary memory, exact current ownership and habitable surface tiles. It does not establish kinship, enroll a helper, grant invulnerability or alter generic support eligibility. A shot already aimed at the helper or already missed is not this special protection trigger.
- Otherwise the helper seeks clear contact or a cardinal firing lane. Anger signals a 36-tick attack. If the friend is already aiming with at least 24 ticks left, the helper times its release to coincide. The target can move out of the locked shot. A hit adds 2 damage before injury and gray overflow are evaluated. The helper recovers for 96 ticks after a hit or miss. The old automatic flanking bonus is removed.
- Only one contest runs. The outnumbered fighter may switch to the helper at the start of a new attack. Helpers cannot recruit others.

### Rescue and withdrawal

A helper can hold a side tile while a ranged opponent backs up, then step into a straight shot one tile ahead of its friend. This requires a free helper or a guarding one, a legal perpendicular step, a visible blocking tile and at least 24 ticks before impact. A helper leaves a friend’s own dodge or attack alone. It risks a block when the projected damage would injure the friend, the helper has more HP and can survive the hit at the shorter range. Lead shots and attacks already aimed at the helper cannot trigger this response.

Surprise signals the attempted step. The aim shortens and a heart appears only when the original helper occupies the blocking tile. A failed movement reservation leaves the original aim intact. The helper takes the shot at the actual range, attempts to step back and recovers for 96 ticks. Injury still triggers normal withdrawal.

A helper can accompany a conscious friend for up to 60 ticks after a voluntary retreat or 120 after injury. It follows when it sees the friend, stops alongside and tries to clear the next exit tile. Fear, noise, lost ownership, excessive distance or a new contest ends the escort.

### Choosing a target

A clear ordinary hit that could end the dispute takes priority. Otherwise, the lone fighter can attack an opposing helper that is aiming, guarding, or has at least 40 ticks of recovery left. The helper must be stationary, visible and in reach with a clear lane and an escape route. Melee requires adjacency. A recovery counter takes 40 ticks and other attacks take 48. Aimed helper attacks use ordinary damage and no predictive lead or heavy charge.

The target and tile stay locked. A departing helper, changed generation, intervening obstacle or empty target tile wastes the attack. The other principal does not dodge a shot aimed at the helper. A hit breaks guard and a hit of at least 3 HP can interrupt an early windup. An injured helper drops out and retreats, leaving the original fighters to continue. Simultaneous return fire checks wound capacity for both recipients before applying damage.

### Ending an exchange

Both actor generations and expected positions relative to the flower are checked during the exchange. Unexpected movement, fear or a missing actor cancels it. The target needs an escape route before damage. At 6 HP or less the loser releases its claim. Conscious losers attempt a slow withdrawal. Fainted actors remain stationary and solid.

Face a participant and press A to break up the contest. Foraging pauses for 180 ticks. Facing a stationary wounded Pokémon outside a duel, A offers free first aid once until full recovery (+3 HP or up to 15 seconds off faint recovery). A conscious resident still withdrawing or requesting a flight step is not available merely because its feet pause between steps; it can be helped later. Fainted emergency care remains. A heart and, on a vacant dry field banner, **Gave first aid!** confirm the actual transaction. Existing successful care earns two session-only individual trust points (capped by the existing trust system), not instant ride permission or a reward for a failed offer. No inventory cost, player damage, capture, XP or party changes.

[Session wounds](../../src/atlas_duel.c) use six records keyed by the immutable spawn identity. Crossing the camera boundary does not reset HP. Each unpaused world second advances recovery, with seconds spent moving, afraid or fighting excluded from conscious rest. Unloaded actors are assumed to rest. At capacity a new injury is rejected. Full recovery frees the entry. The records do not survive a restart. The [sprite bars](../../src/atlas_duel_bar.c) use the same generation checks as emotes and disappear at full health outside battle. If sprite or palette space is scarce, behavior proceeds without bars.

**Health image receipts under renderer pressure.** A visible health bar must
reflect the actual current wound, not a frame request dropped because the
native sprite-copy queue is full. Only record a new health image after
`TryRequestSpriteFrameImageCopy` accepts the job. While all 64 native
slots are occupied, retain the previous receipt and retry the desired
frame on subsequent callbacks, even if HP is unchanged. No health,
recovery, AI, shape, palette, image data, lease size, save schema or
allocation changes; existing full-health hiding and lifetime checks remain.

A matched controlled mGBA fixture used genuine Geodude combat (RTC
1744718405000, seed 2928217779, generation 54; disposable legacy habitat
pool only). Both the earlier verified `2917872` parent and integrated
candidate on `aa4ff349` naturally applied HP 12→8→4 by frame 399 and
conscious withdrawal120, same slot0/generation20 and native health tile
186. After restoring the *previous actual HP8 image only*, the fixture
fills 64 valid native image-copy requests; no wounds or hit results are
written.

| Native renderer receipt | `2917872` parent | Candidate |
| --- | ---: | ---: |
| Cached image after full queue | 4 | 8 |
| Actual retry after draining queue | 0 | 1 |
| Published OBJ image after three normal frames | 8 (stale) | 4 (correct) |
| Real HP and lifetime | 4 / 20 | 4 / 20 |

All 144 wound bytes matched before/after the controlled pressure. Separate
candidate-only native actor retirement (after legal pending copies drained)
rejected the stale overlay lifetime, freed exactly its two OBJ tiles, left
wounds unchanged and queued no obsolete image. Earlier `34c2feb` review
witnessed the stale green/yellow bar on-screen in mGBA; immediate-injury
OAM was off-screen in this matched replay. The current result verifies
actual native OBJ VRAM and copy admission, not a new visible-screen
comparison, ordinary queue-full incidence, pending-job retirement safety,
or physical-device performance. Gray countdown and unavailable owner
controls below are host tests, not a fabricated native faint.

Run `python3 dev_scripts/test_atlas.py --case vitals` (includes the new
actual-C-body host regression, 259 transition cases/21,913 assertions,
including HP1–12, all valid gray seconds, full/last-slot admission,
latest desired state, stale owner/generation, healthy hiding, rebind,
visibility and charging placement). For matched native reproduction run
`ATLAS_HEALTH_BAR_QUEUE=candidate ATLAS_DANGER_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --tour duel-controlled`.
Use `ATLAS_HEALTH_BAR_QUEUE=parent` with the verified older matching
ROM/ELF to replay the previous failure. The optional renderer fixture
does not run during ordinary gameplay tests.

Five focused host suites (vitals, first aid, general behavior, tactical
choices, Study motion) and ordinary fresh native Sightings/Study/Save/cold
Continue (seed 1736181888, native species407, 21.866 s cold Continue)
passed on integrated candidate. Exact soundless ARM link rebuilt only
`atlas_duel_bar.c`; full linked text-size delta was solely
`UpdateOverlay` (+4 code bytes). Measured EWRAM 261,292 B and IWRAM
28,848 B unchanged; ROM 15,914,228→15,914,236 B (+8 B).

Run `python3 dev_scripts/test_atlas_emulator.py --tour duel` on a fresh test save. Seed 157809221 exercises a contested patch, two HP bars, two clean dodges, two quick counters, concurrent shots, an interruption, a retry during rival recovery, withdrawal and recovery. The host `behavior` case covers missed strikes, rollback on invalid targets, exhausted wound slots and gray recovery. Ordinary 3 HP exchanges end before fainting. Host tests exercise charge timing, voluntary withdrawal, simultaneous injury, committed counters, blocked lanes, successful and failed predictions, ally positioning, neutral peers, synchronized damage, guard consumption, third-actor shots and slot replacement, heavy throws, intervention and care. Save continuity, partner commands and passable fainted actors remain future work.

## Design targets

The remaining sections describe the plan from e030cd01. Timings, scores and controls are playtest defaults.

## First playable scene

Stand behind a tree near a berry patch. A hungry Zigzagoon sniffs around it. A Poochyena guarding the patch turns toward its rival and warns it. The Zigzagoon backs away. The Poochyena takes the berry and loses interest. This should play out even if you never touch the controls.

Replay the same seed. Run behind the tree. Before the contest starts, both turn toward the noise without identifying you. Step into view and the timid one bolts. Back away and stand still. Once the alarm fades it resumes searching near the last place it saw food. Later, offering a second berry could let both eat without a fight.

**The first success criterion is that a player can predict what will change on the second attempt.** Show facing, pauses, recoil and retreat before adding icons. In a blind test ask what each creature wanted, what startled it and how to avoid a fight. Record the answers before explaining the rules.

## What to borrow from Rain World

| Research | Application to Atlas |
|---|---|
| The community [Behavior reference](https://rainworld.miraheze.org/wiki/Behavior) describes relationships, personality and separate trackers for threats, rivals and injury. | Separate what an individual perceives from how it feels about the subject. A timid Pokémon may trust the player and still fear a nearby rival. |
| The [Scavenger reference](https://rainworld.miraheze.org/wiki/Scavenger) describes gestures, reputation and exchanges that change the safety of an encounter. | Give a warning a visible meaning and an exit. Make retreat and generosity useful. Start with individual trust. A stranger should have no knowledge of a private encounter. |
| David Graham's [An Introduction to Utility Theory](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter09_An_Introduction_to_Utility_Theory.pdf), §9.7, describes inertia in decision making. | Keep the current goal when alternatives are close. This gives players time to read intent and prevents pacing between two goals. |

The wiki describes observed and documented mechanics. The scoring and timing below are our design. Follow [Atlas vision §§8–10](FULL_PLAN.md) for the ecology. Competition over food, safe resting places and territory can produce tension without predation. Avoid starting with global reputation, simulated deaths or a full world of individually ticking creatures.

## Engine boundaries

- [Wildlife admission](../../src/atlas_wildlife.c) scans one candidate per eligible tick and exits when three slots fill. [Species selection](../../src/atlas_pokemon.c) already supplies habitat candidates. The original baseline used native slow wandering. Keep admission independent from decisions. Run existing actors before the full-roster return, after the field safety gates. Newly admitted actors wait until the next tick.
- [Field loop](../../src/overworld.c) calls wildlife after camera update. Sample completed native steps. Give controlled actors a single movement owner through [native object movement](../../src/event_object_movement.c). Disable random wandering for those actors. Issue one legal step only when idle. Never write sprite coordinates to move them.
- Use [runtime bindings](../../src/atlas_actor_runtime.c) and generation-checked handles for live targets. Derive stable temperament from the spawn key. Store current location separately from birthplace. Use shortest wrapped longitude deltas and reject out-of-bounds latitude. Invalidate decisions on cull, native clear, generation change or failed binding. A reused object ID inherits nothing.
- Keep [random encounter suppression](../../src/wild_encounter.c) and [cave interaction priority](../../src/field_control_avatar.c). Preserve ordinary Expansion maps and battles. Start on dry outdoor ground. Water, flying, slopes requiring special traversal and cave navigation need separate locomotion checks.
- The local link report showed 4,868 bytes EWRAM and 4,136 bytes IWRAM unallocated. Target at most 256 additional persistent EWRAM bytes for the first three brains plus scheduler, enforce with compile-time size checks and inspect the linked delta. Keep profiles in ROM. No heap, save expansion or per-frame world search. Measure worst-case frame cost separately from memory.

## A decision loop small enough to inspect

Use pure C rules for perception and choice, then a small state machine for movement and action timing. A scripted sequence per species would duplicate fear, food and interruption rules. A single score for every action could let hunger override safety. Use the following order.

1. **Sense.** Every fourth unlocked field frame, rotate one of three slots. Each gets about five decisions per second. Check the player, two peers and one fixture food source. See up to six Manhattan tiles in the forward half-plane with a conservative tile line check. Trees and solid walls block sight, including diagonal corner gaps. Unknown terrain blocks sight. A completed walk step makes noise within two tiles, running within five. Turn toward a fresh noise once when idle or wandering. Keep the most recent audible location for 36 active frames. Sound gives a place to investigate, never a target lock. Expire unseen last sightings after 120 active frames. Freeze timers with controls locked.
2. **Apply hard rules.** Discard invalid targets. Escape immediate hazards. Use proposed I03 only for a perceived player. A flee response overrides food and rivalry. A hold response forbids closing on the player deliberately. A cornered actor faces the threat and warns, with no automatic hit. An unseen player cannot trigger trust or targeted attacks.
3. **Choose a goal.** For the first fixture, score only eligible goals. Rest 10, wander 20, investigate fresh noise 35, approach a trusted player 45, seek visible food 30 + 20 × hunger (1 or 2), defend a contested patch 80 for a hungry territorial resident within two tiles. Defense requires a visible rival near the patch. Retain a valid current goal unless another exceeds it by at least 10. Break fresh ties in listed order. Drop invalid goals immediately. Safety bypasses inertia.
4. **Act.** Face, pause, step, eat, warn or withdraw. Score four legal cardinal steps by distance to the goal, inverted for flight. Resolve ties by stable spawn order rotated per decision round. Reserve destinations before issuing movement, reject swaps and occupied tiles, recheck collision at execution. After three blocked decisions abandon optional goals for one second. Retry escape whenever a step opens.
5. **Resolve shared events.** A warning lasts 60 active frames. A timid rival yields for 120 frames, a bold rival may remain. Warning alone consumes nothing. For one berry, gather adjacent eligible eaters from the same snapshot, apply I07 once for two contenders and rotate equal-hunger priority after success. For three contenders select the hungriest with rotating ties. Revalidate stock and actor before a single atomic decrement. Clear defense when the rival withdraws or food runs out. Limit warnings to once per continuous contest.

Use an injected patch and fixed actors for the first replay. Production food needs a bounded stock record and renewal policy. A decorative berry tile alone cannot authorize consumption. Learned trust is transient until durable identity and eviction rules are reviewed. A seed can reproduce personality, never a past gift.

| Profile | Visible cue | Counterplay |
|---|---|---|
| Timid Zigzagoon | Turns toward sound, pauses, flees close approach | Stop running and give it room |
| Territorial Poochyena | Faces a rival and holds the patch | Withdraw or offer food elsewhere |
| Highland Geodude, later | Rests by rock, stirs after nearby steps | Walk around its resting place |

Test opposite temperaments within one species too. Species sets defaults, individual variation changes thresholds, and experience changes trust independently.

## Field battles

Prototype real-time movement with a short command menu that freezes **all** encounter clocks and movement while open. This preserves spatial choices and gives the player time to read commands. Compare against a step-based prototype if testers miss warnings. Avoid a dedicated arena transition for this experiment.

- **Before a partner** the player can watch, retreat, distract or offer food. Wild rivals can challenge each other. No forced battle, player damage or required capture. Never block the only exit with a scripted duel. Cancel a challenge if no safe withdrawal exists.
- **With a partner** budget one existing slot for it and two for wild actors. Start with voluntary guard, recall and one directed move. Resolve willingness separately from I05 travel commands. A partner may refuse and signal fear. Wild escalation requires a sustained dispute after the warning and a visible, valid opponent. Withdrawal ends pursuit.
- **First move** uses a Tackle test adapter. Face an adjacent opponent, mark its tile and wind up for 48 active frames. Lock direction, tile and handle. On impact require the original opponent still on that tile, adjacent, visible and reachable. A dodge, replacement, obstacle or recall cancels the hit. Apply one 3 HP hit at most, then recover for 36 frames. Resolve simultaneous impacts from one snapshot before evaluating withdrawals. Follow the injury rules below. No XP, drops or save changes in the fixture.
- **Next moves** test Growl as pressure reduction and Protect as a timed guard. Whitelist adapters against existing move metadata. Review accuracy, type, PP, status, damage and terrain effects before connecting real stats. Do not run turn-based battle scripts from the field tick. Leave unadapted moves unavailable.
- **Interruptions** freeze on menus and script locks. Cancel pending impacts on unload, cave entry or invalid binding. Revalidate world tiles after streaming. End a dispute when either side withdraws, the resource disappears or contact is lost. Require a new conflict before another warning.

## Field health and recovery

[Try the interactive bar](field-health.html). The [isolated rules](../../src/atlas_vitals.c) and preview use playtest numbers. Field damage, timed healing and the overlay are live for wild duels. Basic first aid is live. This revision replaces the three-point stamina placeholder in the duel proposal.

[Full plan §§9–10](FULL_PLAN.md) separates ordinary fainting from exceptional dormancy and calls for recovery and contextual help. Section 12 discusses the player separately. Ordinary field damage cannot cause death or dormancy. Zero HP ends combat and preserves the individual. Revival of a dormant individual stays open.

### Three layers and one wake threshold

The prototype uses 12 HP and a six-segment bar. Each segment has one green HP over one yellow HP over four gray reserve points. Only the top remaining layer is visible. Gray holds 24 points and is used only after all 12 HP are gone. At 9 HP show three green and three yellow. The other three yellow points are underneath the green. In the field, show the bar during a dispute, after damage, throughout injury and fainting, or on inspection. Hide idle full-health bars. Keep reaction bubbles above the bar and avoid using color alone.

| HP | Bar | Field behavior for integration |
|---|---|---|
| 7–12 | Green over a full yellow base | Active. Can forage, travel and defend a patch. |
| 1–6 | Remaining yellow over gray | Injured. Cancel attack windups and release claims. Retreat at half normal step frequency. Keep collision checks. Allow eating and receiving care. |
| 0 | Remaining gray over an empty track with a wake estimate | Fainted. Stop moving, claiming and targeting. Exclude from incoming attacks. End the encounter and keep a route past the resting actor. |

A normal berry dispute should end when one side yields or is injured. Never keep hitting a retreating actor to demonstrate fainting. Test zero via large hits or a controlled fixture. A simultaneous hit can leave both participants down. Cancel uncommitted actions when eligibility changes. Keep the previous dispute closed after recovery.

### Recovery rules

- Only excess damage from the hit that caused fainting depletes gray. Cap the loss at 24 and ignore later hits. An empty gray layer still recovers naturally. It never causes dormancy or death.
- Recover one gray point every ten unpaused simulation seconds, even near danger. A full gray segment takes 40 seconds. After gray fills, spend five more seconds regrowing the first yellow HP. At that instant the Pokémon wakes injured and can withdraw. Exclude menus and script locks. The remaining time encodes reserve and partial recovery in one byte.
- From 1 HP, a hit of 1 leaves all gray intact and takes 5 seconds to recover. A hit of 9 takes eight gray points and requires 85 seconds. At most 245 seconds are needed. Show the remaining time as a projection of gray damage and regeneration.
- While conscious, accumulate one HP per five safe resting seconds. Moving or facing danger pauses partial progress. A damaging hit resets partial progress. From waking, 30 safe seconds restore active status at 7 HP, and 25 more reach full health.
- Once per episode, care advances faint recovery by up to 15 seconds or restores up to 3 HP while conscious. Full health resets eligibility. A conscious active withdrawal or pending FLEE decision is unavailable, even on a stationary interval; fainted emergency care keeps the original rule. The actual successful native care still earns the existing capped session-only individual trust reward. For future item-based care, give a clear prompt for the expected effect. Preview the change on a copy, then revalidate actor generation, adjacency, consent where applicable and item availability. Commit the change and any item cost together. Failed care costs nothing. Any additional reward or persistent trust requires a separate review.
- The bounded session records cover camera unloads. Save and reload continuity still needs an identity and storage review. Rebinding must never transfer wounds to another individual or heal the same one through camera culling. Keep party HP authoritative when party integration is added.

Run `python3 dev_scripts/test_atlas.py --case vitals` for the isolated rule checks. Future mGBA coverage must include double faint, blocked withdrawal, pause, camera rebase, failed care, sprite exhaustion, return after culling and save/Continue. The preview permits repeated test hits to inspect all states.

### Give an injured resident time to recover

The native target opportunity used by both first aid and Field Study now
checks the exact resident binding, unchanged motion/episode eligibility,
and the actual conscious withdrawal or pending FLEE decision. Closing a
menu does not establish acceptance; the ordinary A action rechecks the
same target's current availability. An unavailable hurt individual gives
**It looks hurt. Give it room.** A still available one teaches **If it stays,
try A up close.** The submerged interaction still does not offer first aid.
The actual successful care alone may present **Gave first aid!** through the
existing vacant dry-field banner; the heart and health bar remain the
original fallback. No health arithmetic, gray wake time, trust quantity,
ride/duel routing, location guide, sprite assets or save schema changed.

**Matched natural witness**, exact `0649875` parent and care-only candidate
(Gen54 seed1704718496, RTC1744718479000; ordinary GEO wetland entry followed
by real controller input). The known source produced two Psyduck contesting
food at field frame 9,318 and a severe injury to native birth
`659bf0a0/02637ece/0016ba54/00360036` generation 7 at field frame 9,510
(elapsed 12,745). Its HP was 6 and real withdrawal timer 120. The trainer
stood still while the resident passed directly south, then turned in place.
At elapsed 12,836 both runs saw the same stationary native actor between
withdrawal steps, HP6 and withdrawal29. Parent ordinary A2 healed 6→9,
set aided and awarded two trust points with withdrawal27 still active.
The care-only candidate's same deliberate A gave neither HP nor trust.
That is a specific gameplay autonomy defect, not a claim that every
injured Pokémon must decline or that the trainer should chase one.

The candidate's Field Study during that actual withdrawal supplied the
wait/give-room text. The trainer then waited without pursuing, took one
ordinary west step, faced south, and waited for the settled same resident.
Study taught the safe conditional first-aid gesture and ordinary A applied
HP6→9, aided1 and the original two trust points once. The actual readable
**Gave first aid!** banner did not lock input; repeat did not accelerate
care, add trust or restart the caption. The same native individual then
made its own movement while the trainer stayed still. The trainer could
also walk normally. Cold Continue (21.431s) restored exact world, terrain,
position, discovery and Pokédex flags without persisting/transferring the
session wound or trust. A separate genuine normal map/guide route on the
same care-only candidate displayed **Pin E 2 tiles** instead of the care
banner; the complete tracker, flags, task and 41 pin/destination bytes
were preserved while actual first aid still gave HP6→9/trust0→2 once.
Cold Continue 21.481s passed.

The later independently validated meal-rest LOD correction in `93c9d3ed`
changed the timing of ordinary wetland activity; the same full 10,500-frame
route yielded eight meals and **zero** contests, so the original severe
injury was not naturally reproduced on that exact combined baseline. Do not
restore the old timing to force that fight or confuse a separately staged
native combat test with unassisted incidence. The matching old-scene proof
above isolates the policy change on the actual earlier native world.

    # Historical matched natural scene: only qualifies when that same birth/wound exists.
    ATLAS_FIRST_AID=withdrawal python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1744718479000
    ATLAS_FIRST_AID=study-withdrawal python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1744718479000
    ATLAS_FIRST_AID=guide python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1744718479000

The `first_aid` host case exercises 104 combinations of every HP, conscious
retreat, pending flight and native movement, including real 3-HP/gray first
aid, unchanged refused state, once-per-episode trust, safe later contact,
other face intent, stale generation and other layer rejection, and existing
surface wet care without a dry-field caption. Earlier `vitals`, `behavior`,
`ride_trust`, `study_motion`, `encounters`, `territorial_encounter` and
`greeting_feedback` host cases pass. Matched care-only silent ROM was 15,909,548
(+384 bytes versus `0649875`), EWRAM261292/IWRAM28840 unchanged. Physical GBA,
new natural incidence and full-audio timing remain unverified.

**Exact integrated regression, parent `117df6ac`.** The controlled native
Geodude duel fixture admits actual residents and combat at a flower; it
does not write health or fabricate the attack result. Two native hits
produced HP12→8→4, severe wound at frame399, generation20, retreat120. A
direct call to the old, existing care adapter then gave HP4→7 and trust2
during retreat120 (adapter-level control, not an ordinary player action).
On the exact combined candidate the same native wound and adapter call
left HP4/aided0/trust0 unchanged. The same individual naturally stopped
withdrawing; later care was accepted exactly once. A separate controlled
combat setup followed by an ordinary real-controller approach, facing and
A also gave HP4→7/aided1/trust0→2, readable **Gave first aid!**, no second
reward, and independent resident movement and ordinary trainer movement.
These prove the integrated eligibility and presentation on real native
injury, not spontaneous conflict incidence on the newer ecology.

    ATLAS_FIRST_AID_CONTROLLED=candidate ATLAS_DANGER_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --tour duel-controlled
    ATLAS_FIRST_AID_CONTROLLED=ordinary ATLAS_DANGER_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --tour duel-controlled

Nine focused host suites (including 3,606 crop controls) and the additional
native asset, harness locking and spatial selector checks passed. Exact
integrated normal Study seen-only/save (cold Continue21.950s), ordinary dry
A greeting/repeat/save (21.715s), 19-tile underwater expedition/Study/save
(21.632s), and cave pin/step transitions/save (18.534s) passed. All tests
used the same silent ARM link, with 1,167 exact indexed runtime-source blob
checks and forced recompilation of changed/dependent Atlas units. Linked
ROM15,910,676 bytes (+376 versus `117df6ac`), EWRAM261292 and IWRAM28840
unchanged. Real-cartridge timing and a new spontaneous current-ecology
injury remain unverified.

## Integration order and acceptance gates

[Independent queue](INSTANT_QUEUE.md) owns the pure rule packages. This sequence is for lead integration. Each stage requires a replay and review before expanding scope.

| Stage | Work and dependencies | Exit test |
|---|---|---|
| 1. Awareness | Add include/atlas_behavior.h and src/atlas_behavior.c for snapshot → intent. Wire src/atlas_wildlife.c and native movement. Use I03 and fixed trust. | Three occupied slots all think. Silent hidden player goes unnoticed. Running behind a tree attracts a turn. Stale sight expires. Cornered actors resume flight. |
| 2. Resource encounter | Add src/atlas_encounter.c for reservations and contests. Use I07 and a fixture patch. | Replay the opening scene with no input and with running. Reverse slot order. Exactly one berry is consumed. A warning ends peacefully. |
| 3. Social interaction | Connect I01, I02 and I06 through field interaction and reviewed inventory transactions. | Rejected or interrupted offers consume nothing. One accepted gift changes one relationship once. Repeated approaches differ at the trust threshold. |
| 4. Duel | Wild duels are live. Next add a test partner and command handling. | Dodge, guard, recall, simultaneous hits, slot reuse, pause and map transition cause no ghost or duplicate hits. An unaccompanied player always has a noncombat exit. |
| 5. Continuity | Review persistent IDs, bounded save records and stock ownership. Apply I08 only to aggregate population intent. | Leaving and returning cannot duplicate a companion or refill a consumed resource. Never grant an unseen population knowledge of the player. |

For each stage add host traces of frame, stable identity, observation, goal, chosen step and outcome. Replay identical inputs twice, including a longitude seam and a native reset. On ARM compare link maps and measure frame time on a crowded scrolling route with weather. In mGBA capture the silent, noisy and retreat cases and check ordinary maps, cave entry, climbing and swimming for regressions. Reject missed frame deadlines or input stalls. Keep scheduling, movement ownership, save decisions and integration review with the lead.

### Protection and communication qualification

The guard preference and RIVAL message are host-qualified and now have
controlled native witnesses on the exact production behavior code. Run
`python3 dev_scripts/test_atlas.py --case protection --case signal_native --case calls`
for decision/action contracts. The unassisted real-key `--tour pride-guard`
and `--tour rival-warning` remain distinct strict searches, not passes by
assumption. `--tour rival-warning-response` uses a genuine naturally emitted
Pidgey warning then prepares one idle listener facing direction; the native
message, nonwalking attention intent and stationary facing change are
observed. `--tour pride-controlled` stages legal positions and an incoming
Rock Throw after native mutual familiarity is earned, then compares the same
attack with and without the Pyroar helper: 2 versus 4 damage. Neither test
establishes a natural encounter frequency. No trust, health or outcomes are
injected. The controlled native `--tour duel-controlled` additionally checks
genuine warning, combat decisions, misses and counters, applied wounds,
voluntary surrender, same-life movement and recovery. It is not a replacement
for the historical exact-sequence `duel` route. All use
`dev_scripts/test_atlas_emulator.py` and disposable new-game copies.
See the [architecture audit](ARCHITECTURE_AUDIT.md#controlled-native-qualification-of-protection-and-warnings)
for exact build identity, setup boundaries, measured results and remaining gaps.

## How field attacks should read

**Reference and adaptation.** [Big Kid Nation's Pokémon Arena 2D](https://www.bigkidnation.com/)
describes real-time pixel battles. Its public combat illustrations separate the opponents in
space rather than presenting one frozen sprite opposite another. The
[creator's battle trailer](https://www.youtube.com/watch?v=6lv3O1aGsH4) is a visual
reference, not an asset source or a timing specification. Atlas adapts the *readability*
of a contest on a tiny display: let a spectator see what was aimed at, whether
the defender left in time, and where the attack actually finished. The actors
continue to use their own senses, move options, motives and normal field tiles.
Do not introduce an arena scene, a trainer trigger, invulnerable dodge frames,
fixed species personalities or a second combat clock to achieve that look.

### Authoring contract

1. Give a move a recognisable sequence: warning, preparation, committed
   flight or body movement, resolution, recovery. Sample an **existing**
   `AtlasAction` in `atlas_combat_motion.h`. The projection is pure: it cannot
   start a move, mutate its timer, change collision or write to the target.
2. Distinguish silhouettes without imposing a new VRAM/palette requirement.
   **Tackle** leans away, coils, lunges and settles; **Rock Throw** braces,
   releases and arcs up to 12 pixels before returning to its assigned tile;
   **Water Gun** issues a bead that stretches to a bright jet and rounds
   again near its endpoint. The target ring contracts before either shot.
   X/Y body offsets belong to the sprite, not the object event.
3. A healthy, sufficiently quick animal uses the native fast one-tile gait
   only after accepting a legal *evasion* (base Speed at least 55, HP at least
   10/12). Ordinary approach, slower/injured actors and native
   collision retain their dispatch; a separate reviewed off-combat
   dry-ground escape policy below can use the same stock fast walk, not
   the combat dodge score. A dodge does not
   confer immunity. Tactics can choose to stand, move, counter or yield.
4. Convert the traveling 16×8 OBJ to two brief, ground-anchored stages at
   its resolved location. **Empty locked tile**: stone grit or water splash;
   **confirmed wound**: bright contact spark. A blocked/cancelled release
   is not contact. Attribute combined support damage to its actual source;
   do not stack two sparks at one contact point. Never infer damage from
   screen overlap or from an animation finishing. Exact actor generation
   and layer checks retire stale effects. Under sprite/palette pressure
   drop decoration, not the action; retain four spare OBJ slots.
5. Keep pictures, proofs and collision separate. To extend this vocabulary
   run the sanitized `tactical_choices`, `behavior`, `territorial_encounter`
   and `encounters` cases. Then run native `tactics-controlled`,
   `water-motion-controlled`, `duel-controlled` and `territory-fixture`
   via `dev_scripts/test_atlas_emulator.py --tour NAME`. The native observer
   checks actual OAM and both 4bpp OBJ tile images against VRAM.
   Set `ATLAS_ARENA_FRAMES` to an existing local directory to record silent
   framebuffer PPMs (first 640 display frames, no game-state writes).
   Controlled setup is not natural encounter-frequency evidence.

**Scope.** This is a reusable motion score over the current field roster, not
bespoke action drawings for every species or support choreography for every
move. It adds no save fields, actor slots, affine matrices, permanent
runtime RAM or gameplay sounds. **Next:** author one original species-specific
movement set, compare it to the generic gait at 1×, and verify that the
creature stays responsive when attention, movement or combat interrupts it.


### Arena footwork: move between attacks, not during a locked shot

[Big Kid Nation's Pokémon Arena 2D reference](https://www.bigkidnation.com/)
shows real-time pixel-art encounters and a larger fighter circling a smaller
one. The lesson taken here is readable movement *between* commitments. This
is original controller logic, not a port, art import, compulsory arena or
change to when wildlife chooses to fight.

- A healthy, quick principal that sees the rival can change angle in the
  opening and cut back to a useful lane before the first attack. A stable
  per-individual side preference avoids picking a new direction every frame.
  In recovery both fighters may create space, get an angle or pursue. Heavier
  bodies use fewer openings and stock walking speed. A bold contact fighter
  already pressing at arm's length may hold rather than orbit needlessly.
- Only one new movement reservation per tick. Decisions examine four
  neighbors on explicit beats, not every tile every frame. At least two
  legal alternatives are required for discretionary footwork. Terrain,
  grade, living actor collisions, excursion and encounter bounds still
  apply. Generation, encounter and collision are checked again at the native
  callback. A bystander is never drafted just to make the fight busier.
- Strafe/backstep can face a visible rival while native coordinates and
  animation travel along a different direction. Only the first native step
  update borrows the facing lock; existing script locks are never cleared.
  Healthy actors with base Speed ≥55 and field HP ≥10 can use the existing
  8-update gait to reposition; others use 16. Ordinary roaming, accepting
  a ride and offscreen simulation do not inherit combat pace.
- Tackle after a quick healthy approach commits for 24 ticks (20 into a
  visible counter opening), rather than 48 (40 for a standing counter).
  A planted throw, a heavy charge, stagger and support actions still need
  their body placement. No projectile origin or marked tile follows a
  moving target. Timing values are field updates, not seconds.
- **Native test receipts (seed 2928217779):** in the matched Geodude vs
  Zigzagoon setup, the first 150 display frames showed 3→7 tile reservations
  and 40→53 frames of actual sprite travel. Whole exchanges lasted different
  lengths: 4→14 reserved tiles, 41/154→111/281 consecutive frames with a
  traveling fighter, 1→4 windups. The first rock missed the sidestep; a
  later running counter landed. On nine candidate strides the actor faced
  a different direction than it traveled. The third resident stayed healthy
  across all 282 active observations, and the fight did not restart during
  the next 61. In separate native controlled setups, Pikachu/Zigzagoon took
  nine real steps; two running Tackles connected and the injured individual
  left and recovered. Wingull still produced actual Water Gun jet and landing
  art; the heavy pair and in-world territorial escalation/retirement
  contracts still passed. These controlled starts do not prove how often
  unarranged fights occur. Unarranged native perception/wildlife behavior was
  checked separately. Not tested on a physical GBA.
- Reproduce: run sanitized `behavior`, `tactical_choices`, `encounters`
  and `territorial_encounter` host cases. Native tours:
  `tactics-controlled`, `close-footwork-controlled`,
  `water-motion-controlled`, `duel-controlled`, `territory-fixture` and
  `perception`. Set `ATLAS_FOOTWORK_TRACE=/path/to/motion.csv` on a
  controlled duel. Run `python3 dev_scripts/atlas_footwork_trace.py
  /path/to/motion.csv` (optionally append baseline/candidate paths) for base
  sprite motion versus tile reservations; x2/y2 recoil/art do not count.
  Both matched note-free QA links used 261,112 B EWRAM and 28,752 B IWRAM;
  ROM grew 16,017,208→16,019,464 B (+2,256 B). These absolute ROM sizes
  exclude the soundtrack, not retail asset footprints.
- **Next playtest:** watch a naturally occurring, uneven-terrain encounter
  at 1×. Does a player distinguish a cautious feint from pursuit without
  HUD labels? Tune the cadence only against that observation. There is no
  free-angle 360° flight, sliding through actors or all-species new run art.

### Expressive field poses: Pikachu and Zigzagoon

**Scope.** Real-time Atlas field wildlife only. The two reviewed base appearances
keep their six original neutral/walking cels and gain twelve indexed 32×32
cels each: gather, extend, plant and bank, in front/back/side views. Native
east mirroring, palettes and foot timing remain. Pikachu's ears trail its
forward lean; Zigzagoon compresses and extends its body with its brush acting
as a counterweight. This is not 500 new sheets, an arena minigame or an AI
speed multiplier. Story Pokémon, followers and unreviewed forms retain their
normal graphics.

**When motion shows.** Native tile acceptance, not the AI's requested direction,
drives the pose. A fast step gathers on updates 1–2, extends (or banks when
looking away from travel) on 3–5, and plants on 6–7. The eighth update is the
native landing. An ordinary/injured walk gets a smaller weight transfer.
Tackle's real countdown selects brace and release; its existing recovery
selects the plant. No damage, step, dodge, hurtbox, sprite position, facing,
camera offset or save field is written by the pose system. Rest alone does not
loop a run; an interrupted move never earns a fake release.

**Cost and lifecycle.** Each covered resident opts into Emerald's private
frame-copy sprite path rather than sharing a mutable species sheet. It owns
16 OBJ tiles (512 bytes), no extra OAM object and no palette; equal species
can show different poses. A full VBlank queue retries a changed pose on its
next callback. Native cull/return uses verified actor bindings. A departing
owner drops only its own pending writes; native destroy, or an explicit
switch back to a tagged sheet, releases the old tiles. The helpfully small
ROM budget is not a reason to add bespoke art for the other 498 without
reviewing the existing locomotion and silhouettes.

**Evidence, not a new balance claim.** Matched note-free ARM builds from
`d21d0e82` and this batch: EWRAM 261,112 / 262,144 and IWRAM 28,752 /
32,768 unchanged; linked ROM 16,019,468 → 16,039,716 (+20,248 bytes).
In seed 2928217779's controlled Pikachu–Zigzagoon encounter both versions
made nine real steps and resolved two running Tackles; Zigzagoon went from 12
to 9 to 6 HP. The third animal remained at 12. On the candidate we compared
every 512-byte displayed body with the linked artwork using real OAM plus
character VRAM, 653 observations per combatant. Pikachu displayed 11 new
directional cels and Zigzagoon displayed four; Zigzagoon's own windups were
interrupted. After combat both showed real ordinary off-combat weight
transfers. In a separate post-observation retirement, all 16 of Pikachu's
tiles were released while all 16 of its peer's tiles and their 512 bytes
were unchanged. Camera/terrain transitions and mount refusal, climbing,
release and cold Continue were exercised in the native Stantler ramp tour.
No physical GBA test or spontaneous Pikachu–Zigzagoon duel is claimed.
All 334 active-fight trace rows matched the baseline exactly (phase, timer,
move, reserved tile, base pixel position, HP, aim, facing and travel). This
is one matched start, not a bit-identical-world or natural-frequency claim.

**Reproduce.** Run `python3 dev_scripts/test_atlas.py --case gait_score`
(rebuilds the art in memory, audits all 24 cels and checks 4,096 native
timing/facing combinations). Build the ARM ROM. Run
`dev_scripts/test_atlas_emulator.py --tour close-footwork-controlled` with
`ATLAS_POSE_TRACE=/tmp/body.csv` to verify real OBJ data/retirement;
`ATLAS_ARENA_FRAMES` optionally points to an existing directory for the
unmodified 240×160 framebuffer. Test `tactics-controlled`,
`water-motion-controlled`, `territory-fixture`, `perception` and
`transport-ramp` separately. For independent review, watch the gathering
silhouette and interrupted counter **at 1×**, then compare the magnified
replay. Next candidate: a contrasting heavy plant/throw body or a swimmer,
not the same stretch applied blindly to the rest of the roster.

### Hovering between steps: Yanma

A wild Yanma can stop moving without stopping its wings. Its ordinary 32×32
packed sheet already contains two wing positions for each direction. The
renderer chooses between those two existing cels in place; it does not start
a walking command, shift the body, reserve a tile or advance a step timer.
The initial facing animation uses its existing clock; between steps, the
wings change about every eight VBlanks. The actor's own facing and native
east/west mirror are preserved. A frozen, held, fainted or actively engaged
actor is not given a new idle wing pose. This is an opt-in for a reviewed
hovering body, not a rule that makes every Flying-type flap or every
grounded creature walk in place.

**Replay:** after building the ROM, run
`ATLAS_HOVER_PROOF=verify python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1798508101000`.
The normal New Game patrol finds one Yanma and two Crabrawler without
inserting actors. The opt-in observer reads enabled hardware sprites and
their displayed tile bytes; it excludes steps, turns, held actions and
offscreen/mismatched samples. The same directional cels must visibly
alternate on a settled Yanma while the grounded controls retain their pose.
Use `ATLAS_HOVER_PROOF=observe` to collect the same counts on an older ROM
without requiring the new behavior. Two raw game frames are saved under
`build/atlas-emulator/hover-01.ppm` and `hover-02.ppm`.

One Gen54 seed (1548080719), matched soundless mGBA builds: 0 → 56 actual
wing changes in 470 consecutive settled comparisons, across all four
facings (4 from the initial native facing clock, 52 after pausing a step).
Crabrawler showed 0 changes in 468 equivalent comparisons on both builds.
That is one naturally encountered individual, not proof about other
species or physical hardware. The original and candidate links used
261,232 B EWRAM / 28,840 B IWRAM; this presentation added 304 B ROM and no
new tiles, palette, save field or static RAM.

A separate 3,200-frame matched patrol agreed on all three native actor
generations, occupied slots, tile positions, facing/travel directions,
actions and held/step flags, as well as resident coordinate/identity
signatures. It was not bit-identical: the separate roaming track live mask
differed on 14 isolated single-frame samples. Both ran 51 independent
offscreen steps; the old tour's raw native-return counter (43 vs 33) should
not be read as a ground-truth count of distinct returning individuals.

### Water-treading fin motions: Goldeen and Magikarp

Swimming wildlife already makes contact ripples: the original ordinary
aquatic route found existing native ripple sprites near all 20 inspected
step completions. All 1,447 eligible reflection readings had water-valued
current and previous cells below the actor. No second wake or reflection system was needed. What was missing
was the body itself: the finned fish held exactly one image throughout a
stationary interval, even when conscious and free.

The two reviewed ray-finned swimmer sheets contain visibly different
fin/tail positions in each native orientation. Their settled bodies now
select these existing poses in a brief stroke then longer hold (10 ticks
of a 32-tick cycle, rather than the hovering insect's alternating
eight-tick beat). A fresh FACE uses its own native refresh clock.
This is a separate morphology motion kind in the existing presenter,
not a whole-Water-type animation, a new 32×32 sheet, a step-speed change,
or a new water effect. Buizel and Araquanid remain in their own poses.
The current owned layer and actual published water habitat must be valid.
Held/frozen, fainted, actively engaged and unreviewed sprites do not receive
a new fin pose.

**Matched ordinary native evidence:** same fixed RTC 1744718435000, generation
54, seed 1571784640. No NPC insertion, HP editing or terrain substitutions.

| Route / subject | Existing fin changes / settled comparisons | Candidate |
| --- | ---: | ---: |
| Surface Goldeen | 0 / 145 | 10 / 145 |
| Surface Magikarp | 0 / 221 | 14 / 221 |
| Surface Buizel (control) | 0 / 131 | 0 / 131 |
| Surface Araquanid (control) | 0 / 563 | 0 / 563 |
| Submerged Goldeen | 0 / 502 | 33 / 504 |
| Submerged Magikarp | 0 / 817 | 59 / 820 |

Surface fingerprints over 2,400 emulated frames match on live slots,
generations, native movement state, facing, step age/speed and base/offset
pixel coordinates. The ordinary underwater route also passed same-life
movement of Magikarp, surface/redive identity checks and safe ascent. The underwater
observer consumed three additional samples, so underwater frame timing
is **not** claimed bit-identical. No physical GBA test or entire-roster
motion claim.

Reproduce after building: run
`ATLAS_FINS_PROOF=verify python3 dev_scripts/test_atlas_emulator.py --tour aquatic`
and
`ATLAS_FINS_PROOF=verify python3 dev_scripts/test_atlas_emulator.py --tour underwater`.
The observer uses actual hardware OBJ frames, compares unchanged same-life,
same-cell and same-facing intervals, and requires both reviewed species to
be witnessed. Use `ATLAS_FINS_PROOF=observe` on an older ROM for the
comparative counts without expecting this feature. The optional observer
also records raw visible frames for review under `build/atlas-emulator/`.

Ten focused sanitizer host cases passed, previous native Yanma hover,
controlled contact footwork, ordinary Field Study, Save/cold Continue,
and both ordinary swimming routes passed. The matched soundless ARM links
used 261,240 B EWRAM and 28,840 B IWRAM on both builds; ROM
15,900,740 → 15,900,876 B (+136). No additional OBJ tile lease, palette,
move, or save field.

### Compact grounded stance: Torkoal

A slow, compact shell-supported body should transfer weight rather than
glide uniformly. The natural 0.5 m, 80.4 kg, base-speed-20 Torkoal was the
first suitable ordinary native desert witness after exploratory foothill and
mountain visits produced no qualifying heavy body. This is a **native
presentation interpolation**, not a new behavior or a movement-speed
buff/debuff. The reviewed compact-shell stance combines the actual creature
height, mass and base speed with its native FOOT tracks. Floating bodies,
water residents and other unreviewed shapes do not inherit it just because
they weigh a lot.

An owned, accepted normal dry-land stride has two small support transfers.
The same native 16 updates reserve the same destination, reach the same
eight-pixel midpoint and land at the same sixteen-pixel endpoint. Only
intermediate base-pixel positions differ. Foot cels, terrain effects, turns,
collision, held movement, fast movement, combat and dodge keep their
existing native owners and timing. No vertical bounce, new artwork, graphics
allocation, save data or new AI logic.

**Native evidence:** ordinary GEO-assisted desert visit, Gen54 seed
1571784640 (fixed test RTC 1744718435000). The GEO menu merely finds the
environment; the test then walks using ordinary D-pad input and follows
the naturally born Torkoal, never inserting a species or writing an actor.
On the matched 431af surface-food parent and candidate, 1,685 visible
observations yield 491 compared one-update steps. The parent's native deltas
are 0/491/0 zero/one/two pixels; the weighted stride yields 95/220/176.
Actual enabled hardware OBJ positions, under camera-stable comparisons,
are 5/467/4 → 91/215/169. Both observed 44 starts, 44 midpoints, 43 landings
and 612 unprofiled native movement samples. The 3,600-frame logical
fingerprint agrees, excluding only the deliberately varied intermediate
pixel coordinates and selected score.

The separately labelled held control issues a normal native script movement
to the naturally encountered animal after checking its actual collision lane.
It observes all sixteen aged samples with the original normal step score.
This is not an ordinary gameplay result. The normal surface swimmers,
previous Yanma hover, close-combat footwork, and ordinary Field Study save
and cold Continue remain valid. The short actual native-rate video shows a
subtle plant and shell transfer, not a different AI or faster creature.
No physical hardware or all-heavy-body claim.

Replay after building:
- `ATLAS_HEAVY_STRIDE_PROOF=verify python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1744718435000`
- Use `ATLAS_HEAVY_STRIDE_PROOF=observe` on the parent for uniform-step
  controls and `ATLAS_HEAVY_STRIDE_PROOF=held` for the labelled native control.
- Host: `python3 dev_scripts/test_atlas.py --case ground_stride` plus the
  normal gait, graphics ownership, behavior and swim cases.
- Optional `ATLAS_HEAVY_CAPTURE` is an existing writable output directory
  for the raw matched viewing segment (120 native displays). No audio.

Exact final integrated parent/candidate mechanical fingerprint: frames=3600 hash=5097327a.
Final native samples: visible=1685 pairs=491 native zero/one/two=0/491/0 displayed=5/467/4 start=44 mid=44 end=43 unprofiled controls=612 rebases=0 / visible=1685 pairs=491 native zero/one/two=95/220/176 displayed=91/215/169 start=44 mid=44 end=43 unprofiled controls=612 rebases=0.
The initial 431af matched links used 261,240 B EWRAM / 28,840 B IWRAM on
both builds; ROM 15,901,964 → 15,902,740 B (+776). Final integration
261292 B EWRAM, 28840 B IWRAM, 15904412 B ROM (parent c1a29eb: same EWRAM/IWRAM, 15,903,636 B ROM; +776 B). No additional static RAM, OBJ tiles or palettes.

### Actual frightened withdrawal pace (not simulated fast feet)

A natural field audit on master 87e8f6b found the same 16 native updates
and identical real hardware OBJ pose/command sequences for calm and
frightened northbound Sobble and Wingull of matching generations and
directions. Across 48 complete calm and ten qualifying away-fear strides,
1,004 adjacent update comparisons were all 1 px. Fear exclamations already
worked. This was the intentional original ordinary-walk policy, not a
broken sprite or lack of emotes.

The native field adapter now chooses the existing eight-update FAST_1
walk only after consuming an exact-life, ordinary FLEE walk with current
fear and recognized-threat memory, without changing decision cadence,
rest, fear or sight clocks. Existing ownership, excursion range, terrain
grade, habitat and native collision checks run first. Source and destination
must both be ready dry ground, not submerged or an aquatic resident. An
active encounter, script-held/frozen/inanimate actor, overwritten direction,
low HP (<10/12), insufficient base Speed (<55) or missing/brisk-unqualified
self-mobility profile retains the existing action. No new collision rule,
dodge immunity, arbitrary animation, AI decision clock or detached speed
change is created. Group/rivalry movement, ordinary approach, combat
action dispatch and all save fields remain separate.

Use the existing ROM-only transport self-body profile, not passenger
ability or a new type-based classification. The reviewed Sobble row (native
height 3 dm, mass 40 hg, base Speed 70; authored brisk dry pose pace) has
zero carrying modes and payload. Other reviewed brisk ground bodies may
qualify, but native visual qualification here is Sobble only. Wingull's
unreviewed ground profile is a negative control. This is not an assertion
that every quick creature, bird or water species should run on the ground
or that every large body is slow.

Native matched ordinary New Game RTC 1744718405000 on exact parent
42c5d90: the same natural Sobble birth (10838299,-5958348), slot 2,
generation 2, starts a genuine away stride at frame 1515 in both builds.
HP12, fear36, sight120, the initial tile, remembered threat, destination
and keypad input all match. Release the D-pad after this accepted retreat
and watch the next 36 display frames (no spawning, fear/HP writes or GEO
visit). Measure the last physically completed tile relative to the same
remembered threat, not a destination reserved ahead of the sprite.

| Display window | 12 | 24 | 36 |
|---|---:|---:|---:|
| Parent completed safe steps / away gain | 0 | 1 | 1 |
| Brisk candidate completed safe steps / away gain | 1 | 2 | 3 |

On the candidate two of the three completed strides in that window had
hardware OAM body observations. Exact native step endpoints still travel
16 px; regular walks finish after 16 native updates and the brisk ones
after eight (2 px per update). The first recorded visible frightened step
arrives at frame 1542 (parent) versus 1530 (candidate). Visible body
animation follows the actual dispatched native step, with no new art or
frame clock. The same exact resident resumes a complete normal walk when
fear ends. Display timing need not equal native updates and subsequent
positions/decisions differ naturally; this is a bounded witness, not an
average speed or a claim of physical cartridge timing.

The ordinary held-out Wingull RTC 1744718435000 retained the complete
normal/fear/resume trace and all three window counts. Host native-adapter
tests independently cover allowed reviewed grounded bodies, ordinary
approach and stationary/blocked facing, health, slow/unreviewed/aquatic
profiles, layer, wet source/destination, grade, late collision, excursion,
script/frozen/overridden actors, stale generation, active step and encounter
ownership. The transport-catalog check preserves all passenger counts.
Existing 12-tick roster decision schedule is unchanged. Silent QA ARM:
EWRAM 261,292 / 262,144 bytes and IWRAM 28,840 / 32,768 unchanged; ROM
15,906,916 bytes (+216). No release soundtrack, new art or save changes.

Reproduce on a current silent QA build:
set ATLAS_ESCAPE_PACE=verify and run
python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1744718405000.
For the exact parent pass ATLAS_ESCAPE_PACE=baseline and the matching ROM
and ELF paths. Use ATLAS_ESCAPE_WINGULL=1 and RTC 1744718435000 in either
mode for the ordinary negative. The independent controlled held native
test uses ATLAS_ESCAPE_HELD=1 on the candidate positive route: it waits
for natural fear and a settled actor, then issues only a native legal
normal held movement command. It is a script-ownership control, not an
unmodified encounter. Use test_atlas.py --case flee_native and
--case transport_profile, intent, schedule, vitals and native behavior
regressions. Ordinary fear without recognized threat memory,
peer-only escape and additional bodies have not earned a new cadence
policy through this experiment.

Final exact integration: 70 native-adapter host cases and 13 focused
sanitizer-backed suites passed. In controlled native script ownership,
the naturally frightened Sobble (remaining fear 28) retained every one
of 16 held normal ages (mask ffff) and exact landing; no fast override.
The existing Torkoal weighted route kept the same 3,600-frame logical
hash 5097327a and 491 native update comparisons. Actual surface aquatic
fin strokes/swimming and native close-footwork combat (nine steps, two
running Tackles, two hits, untouched bystander) passed. Ordinary Yanma
Study, seen/caught preservation, Save and cold Continue (21.732 s) restored
seed, position, terrain and flash discovery. These exercise the exact
candidate's existing native interfaces, not all physical bodies or
physical hardware.

### Readable reactive dodge: load, push, plant

An emergency evasion used to look like ordinary circling: a healthy agile
resident moved two pixels on every native step update, even when facing a
rival while sliding sideways. Keep that stock motion for regular footwork.
Only a live exchange's accepted **evade** request latches a new schedule in
the normal step's existing sprite scratch. The same native code reserves the
destination, checks the terrain/actors, selects a direction and releases the
tile at the end. Stairs with a special action keep their native motion.
No new dodge permission, delayed hit, invulnerability, cooldown, movement
decision, camera rule, save field, heap object, sprite or palette was added.

The quick stride travels **0, 1, 3, 4, 4, 2, 1, 1 px** over eight movement
updates. The slower stride loads for two updates, pushes at up to 2 px and
finishes the same tile in sixteen. Both cross 8 px at halfway. The defender
can look at the opponent rather than snapping to face its destination. The
body briefly compresses, lifts and plants; water residents bank by at most
one pixel. Only the existing Pikachu/Zigzagoon art banks have authored body
cels for this sequence; other species use existing art with the physical curve
and body offset. This is deliberately still one cardinal tile, not free-form
diagonal movement. A blocked option is not a dodge, and missing the reaction
window does not generate a retry.

**Native before/after, seed 2928217779.** In the same controlled Rock Throw
exchange, Zigzagoon kept looking west while dodging south from (28,13) to
(28,14). Actual base-pixel travel was 16 px in eight updates; body Y ran
+1 to -3 back to 0. Five real hardware OBJ cels were identified. Both builds
kept Zigzagoon at 12 HP on release, followed with the same Tackle counter and
left the uninvolved actor at 12 HP across 282 active observations. Across
564 paired actor-frame rows, all tiles, phases, timers, aims, facing, travel
direction and HP agreed; only the **in-flight sprite position** differed.
There were two repeated display frames during the step in both builds;
eight movement updates is not a promise of eight display frames. Ember
and Thunder Shock fixtures also captured a slower Bidoof moving the full
16 px across 16 updates with a shallower body arc.

**Negative and integration checks.** An optional disposable corridor closes
the side lanes before combat; nothing sets a hit, timer, target, position
after kickoff, or HP. Mirrored Mareep failed to sidestep, exchanged genuine
Thunder Shocks and suffered three HP drops (two directly witnessed as an
active release); the bystander stayed healthy. In the same narrow geometry
a Zigzagoon could instead close *along* the lane, make a Rock Throw miss
and hit with Tackle, with zero accepted dodges. Not every miss is a dodge.
The host harness also checked a late turn and a late opening: neither saved
an actor that stayed on the target square. All six move-pattern tours passed,
as did the private-OBJ retirement check, ordinary perception and current
Stantler ramp/cliff/save/cold-Continue route (24.997 emulated seconds).
The legacy ground route's second GEO-menu assertion still fails on both the
matched parent and candidate, before mounting. Do not count it as a pass.

**Budget and replay.** Matched *soundtrack-free QA links*, GCC 14.2: EWRAM
261,228/262,144 B (916 free), IWRAM 28,760/32,768 B; both unchanged.
Linked ROM 15,895,132 to 15,891,196 B (compiler code layout changed; not a
production audio-size or performance claim). No extra OBJ tiles. 22 focused
ASan/UBSan host cases passed; leak-scanning was disabled under the tracer.
Actual mGBA results are controlled outcomes, not a claim about spontaneous
fight frequency, physical hardware timing or every species' art. Next:
watch a naturally occurring evasion among foreground scenery at native size
before commissioning further body-specific poses or adjusting the AI.

To reproduce: run the `gait_score` and `tactical_choices` host cases;
run the native `tactics-controlled` tour with `ATLAS_FOOTWORK_TRACE` for
native base coordinates, step age and body offsets. Use `ATLAS_ARENA_FRAMES`
for the unaltered 240×160 framebuffer. Set `ATLAS_DODGE_CORRIDOR=1` on
`tactics-controlled` or `thunder-shock-controlled --field-mirror` for the
negative geometry control. Keep combat outcomes separate from HP fixtures.

### Readable environmental food: a cause visible in the field

The previous native wetland survey found two Psyduck fighting over an
ordinary-looking flower. Their fight was real; its cause was largely invisible.
The field now shows ripe berries on the **one already discovered and stocked**
patch. Its branches dip during the feeding wait or rustle when a second claimant
contests it. Fruit sits to one side at foot level, so tall grass and the claimant
do not cover it. A withdrawal can leave one faint scuff, but only after a
native outward step, not on a threat or a failed attempt to move. Quiet
individuals can still walk away, eat, or ignore others. This does not add a
battle trigger, resource, new relation, or input for the trainer.

Only a **successful, live** resource transaction sends a little morsel from the
environmental site to that individual's mouth. The existing terrestrial
leaf/litter, underwater forage and berry transactions have distinct cues, but
never eat another Pokémon. Stems, buds and ripe berries sit in the world at the
actual bed through recovery; the presence of decorative fruit neither changes
stock nor reserves a site. Detached simulation can still change stock but
does not conjure a visible eater. The visuals are session-only. At most two
ordinary bed sprites, one discovery patch and two short-lived meal/scuff objects
can coexist; they reuse the existing palette, leave at least eight sprite slots
free on admission and can be omitted under pressure. The food transaction and
native collision/movement do not depend on a successful sprite allocation.

**Measured on the same soundtrack-free mGBA build configuration as
`ee1e3f57`:**

- Wetland seed 1704718496, ordinary GEO menu site 15 plus identical keypad
  route on both builds. The same two Psyduck contested the same berry at
  (40074952, 1489493), with no trainer input at onset: parent frame 9314,
  now 9318. A grounded withdrawal scuff was visible at 9527. Slot 1,
  generation 9 harvested that site in both runs. On the new run the trainer
  had walked too far away to see that particular finish, so the meal close-up
  is a separate natural observation, not an invented shot of the winner.
  Rendering changes can alter the exact subsequent timing; this was one
  naturally recurring event, not an encounter-frequency benchmark.
- River seed 2928217779: the same opening Sobble (slot 1, generation 2)
  ate at frame 58 while the player stood still. Both runs recorded appetite
  1200→0 and a 600-tick depleted bed, with no fight. Saving, resetting and
  choosing Continue restored the exact seed, position, visible terrain and
  flash discovery state in 21.732 emulated seconds.
- In a separate wetland watch, stay still after the already witnessed meal at
  (40074954, 1489495). The same bed's visible OBJ frames progress 28 (sprout,
  570 ticks left at frame 5550) → 29 (buds, 300 left at 5670) → 30
  (ripe, zero at 6000). This plant was tended during recovery: not all sites
  should ripen in 450 field ticks. A host case also verified the full untended
  600-tick cycle, stale/invalid/layer rejection and no duplicate focal plant.
- Twenty-one sanitizer-backed host suites covered forage, terrestrial and
  aquatic food, bonds, awareness, territory, tactical movement, state and
  save encoding. Leak scanning was disabled under the tracer. The controlled
  Geodude native duel separately kept its warning, windup, exact-life wound,
  retreat and recovery; do not classify that test as a wild encounter.
- A naturally visible Drapion terrestrial meal and Magikarp underwater meal
  each matched the rendered pickup's exact live generation, resource kind
  and source coordinates. Detached meals did not produce an actor pickup.
  To require these graphics receipts on the matching ample-OBJ routes, set
  `ATLAS_FOOD_RECEIPTS=1` in the land-food or water-food native observer.
- Budget: EWRAM 261,232 / 262,144 (+4 bytes; 912 free), IWRAM 28,760 /
  32,768 (unchanged), linked note-free QA ROM 15,893,636 bytes (+2,440).
  No change to save format, actor capacity, generation version or terrain tilesets. Physical cartridge timing and every species' mouth alignment are
  unverified. Mouth placement is an approximate sprite anchor, not a new
  species-specific eating animation sheet; permanent ecological history is
  still out of scope.

**Reproduce:** use the repo's native wildlife launcher with a clean disposable
save; set `ATLAS_FOOD_STORY=wetland` and `--tour wildlife --wildlife-rtc
1744718479000`, or `ATLAS_FOOD_STORY=river` with RTC 1744718405000. Set
`ATLAS_FOOD_FRAMES=<existing directory>` for unaltered framebuffer captures;
`ATLAS_FOOD_LINGER=1` on the wetland route watches the one bed. Set
`ATLAS_FOOD_CONTINUE=1` on the river route for the cold save check. The
same observer accepts `ATLAS_FOOD_BASELINE=1` for the pre-feature parent
without expecting new sprites. Each visual test uses real controls and
read-only bus observations, with no actor or hunger injection.

**Validation notes:** the fixed perception route on the new build had calm
looks and withdrawals but no completed *independent non-approach* by 7,200
frames; it saw that action at 8,103. The contract now continues the same
natural route within a fixed 18,000-frame maximum if necessary, without
changing the required behaviors. A second seed met the full test in its
original window. The old water-food observer also aborted on the unmodified
parent while sampling a long underwater layer redraw. It now uses the
existing bounded CPU-step publication barrier from the underwater travel
tour; both parent and candidate show the same actual Magikarp meal and
581-frame post-ascent stock recovery. These are observer corrections, not
shortcuts added to the game.
