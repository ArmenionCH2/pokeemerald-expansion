# Field Study: identifying a free-roaming Pokémon

Face a resident within **three tiles directly ahead**, then open **START → FIELD STUDY**.
A clear, visible subject is named. A first sighting records its National Dex **seen** flag. Returning to the same species produces recognition, not another reward. Choose Study without a qualifying resident to see the number of species already seen, unless the immediate dry flower observation below supplies a relevant lesson. A or B dismisses the observation and returns to the field.

Study is optional. It has no passive scan, does not reveal a biome's roster, and does not capture, heal, recruit or change how an individual feels about the trainer. A short cue can point toward movement, an encounter, visible injury or ordinary care. Actually caring for a resident is still a **separate** field action. Save normally to retain sightings.

## Implementation and limits

- `src/atlas_study.c` inspects at most the three bound native slots on explicit input, never the tracked or distant populations. It considers the nearest visible resident directly ahead, verifies the sprite, world/generation, current layer, collision/grade and clear lane, then checks its species and National Dex entry. A blocked subject is not replaced with a guessed subject behind it. Caves currently have no studyable residents; the explicit cave Study instead surveys the genuinely visible terrain, as described below.
- `src/start_menu.c` adds an entry to the normal Atlas field menu without changing the world map and save positions, ordinary field controls, original non-Atlas menus or developer teleport function.
- Progress reuses the original Pokédex flags and includes any species already seen by other means. There is no new save allocation or generation change. The separate SIGHTINGS view can recall those recorded names and optional general ecological clues; this is **not** a diary of individuals, dates, locations or behaviors.
- The interaction is deliberately close-range. It does **not** change the distance at which Pokémon can see or react to one another.

## Reproduce the native regression

From an authorized local build, use the existing mGBA runner. It copies the ROM and uses its own test save. Do not point the test at a personal save.

```sh
ATLAS_STUDY_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --rom ./pokeemerald.gba --elf ./pokeemerald.elf --tour wildlife --wildlife-rtc 1798508101000
ATLAS_STUDY_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --rom ./pokeemerald.gba --elf ./pokeemerald.elf --tour wildlife --wildlife-rtc 1798594501000
```

The normal-input observer compares the displayed name with the live species table, the actual added bit with its National Dex number, and both complete seen/caught arrays before and after repeat and cold Continue. No injected species, coordinates, damage, or dex flags. The diagnostic uses established fixed RTC seeds after first identifying the issue in ordinary field play.

| Gen 54 world | Observed first sighting | New Game to field | Cold Continue to field |
|---|---|---:|---:|
| 1548080719 | Yanma, #193 | 23.189 emulated seconds | 21.732 emulated seconds |
| 1736181888 | Sobble, #816 | 23.004 emulated seconds | 21.950 emulated seconds |

Both routes showed an empty-view hint, one new seen bit, no caught change, repeat recognition, normal A/B dismissal, and an identical restored position/terrain/seed and Pokédex state. These are surface observations. Underwater, injury and encounter-specific text were not independently witnessed in these runs; a real cartridge has not been tested. These routes verify the interaction, not a long-term increase in player engagement. Next useful playtest: follow a naturally injured resident, study it, and see whether a player can discover the separate care action without debug text.

The matching locally built **silent QA configuration** linked at 261,232 / 262,144 bytes EWRAM, 28,840 / 32,768 bytes IWRAM and 15,899,244 / 33,554,432 bytes ROM. Compared with the same configuration before Study: +0 / +0 / +1,256 bytes. This is not the full soundtrack release footprint.

## Pause menu legibility

The initial field-study menu inherited a seven-tile window. Its eight-pixel
cursor gutter left only 48 pixels for the longest labels; WORLD MAP and FIELD
STUDY were visibly clipped. Its six-action tile allocation could also reach
past the fixed dialogue window's first tile. The Atlas-only menu now uses ten
tiles (80 pixels), keeps the same right edge, and uses BG0 tiles 8–147 for six
entries or 8–127 for five. The full buffer costs 1,344 additional transient
heap bytes at six entries (1,152 at five). Save info may reuse base tile 8
only after the pause menu has been removed. Original non-Atlas menu geometry
and placement are unchanged.

`python3 tests/atlas/test_start_menu_layout.py` compiles the actual allocation
function with a recording host stub: nine ordinary counts and two Atlas counts,
including repeat use without reallocation. The Study mGBA regression also
checks actual live BG0 allocations for intersections and verifies the painted
rightmost pixels of both long labels (58 and 70). The ordinary six-entry menu
and five-entry menu (QA-only build with the start-menu translation unit's
`RELEASE` flag, not a whole release build) both completed real study, A/B
dismissal, save and cold Continue. See the same RTC routes above.

## Observable context cues

Field Study remains a close-range sighting, not an interaction command.
The empty prompt now explicitly requires a head-on view one to three tiles
away, which also explains why an otherwise visible diagonal fish is not a
valid target. When a qualifying uninjured resident is not in an encounter,
the hint follows its actual native movement state:

- **It's still. Wait quietly.** No active displacement is visible.
- **Let it finish moving.** An ordinary movement is in progress.
- **Moving away. Give it room.** A real cardinal step increases its distance
  from the trainer's current position.

The text does not read fear or temperament counters, assign motive to a
departure, promise a greeting, or override encounter and injury guidance.
A wild animal may simply be going about its own business. A coordinate jump
or other noncardinal displacement cannot be classified as retreat. The same
motion rules apply to visible surface and submerged residents; no new field
A action or targeting range is introduced.

Controlled host rule check (245 stationary observations, 196 ordinary
cardinal steps in all directions, 98 anomalous jumps; 112 outward steps and
84 other steps):

    cc -std=c99 -Wall -Wextra -Werror -Iinclude tests/atlas/test_study_motion.c -o /tmp/test_study_motion
    /tmp/test_study_motion

Native ordinary input observation (unmodified habitat and actor states):

    ATLAS_STUDY_CONTEXT=1 ATLAS_STUDY_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --rom ./pokeemerald.gba --elf ./pokeemerald.elf --tour wildlife --wildlife-rtc 1798508101000

In Gen54 world 1548080719, the actual native Yanma at distance three
and two tiles yielded the stationary cue. A visible active step from
relative coordinates (2,0) to (3,0) yielded the moving-away cue, with no
change to the caught flags. All three complete rendered guidance strings
were inspected. This is genuine observed movement, not proof of its private
motive or a general social bond. Other cardinal steps are covered by the
host rule checks; the natural injury-to-care route and physical GBA remain
unverified.

## Discovering a greeting without chasing

A healthy, settled, mutually facing native Pokémon one tile away on dry
surface terrain can now show **If it stays, press A to greet.** in Field
Study. The hint merely describes the ordinary **A offer**, not permission
to ride, friendship, or guaranteed acceptance. It is suppressed for visible
movement, a greater distance, a wet/submerged or mounted player, a stale
native brain binding, an agitated/busy brain, and visible injury/encounter
conditions. Normal still/moving/away, care and encounter cues retain their
priority. The game does not show internal mood or trust values.

The player no longer has to reach that unusually narrow moment just to
learn the gesture. A quiet, settled, healthy, visible dry-surface resident
one to three head-on tiles away can instead show **Wait. Up close, try A
to greet.** when the immediate offer is not available (e.g. distance or
the resident faces elsewhere). This teaches a later attempt, not
instant interaction at that distance, an instruction to chase, or consent.
Moving, leaving, wary/busy, injured, engaged, swimming, submerged and
mounted contexts never receive this general dry-land instruction; their
existing applicable advice is retained.

Study itself never performs that A action. When the player returns to the
field, the existing interaction code independently rechecks the living
individual, current medium, pursuit/retreat/feeding state, consent and
cooldown. The resident can still decline or leave: no prompt freezes it,
supplies trust, or bypasses a refusal. This intentionally narrow tutorial
does not teach the other, more specialized underwater or distant-carrier
greeting paths.

The existing four-entry keyed visit memory remains session-local. Repeat
input in the same visit does not automatically earn new trust; deliberate
separate greetings and eventual transportation remain governed by
[the transport consent rules](TRANSPORTATION.md).

Host regression: 960 greeting-view combinations independently enumerate
1–4 tiles or zero distance, the three motion classes, and all six boolean
view gates. Exactly one all-valid combination still supplies the immediate
offer, five additional combinations supply only general education, and
954 retain the original contextual cues. The previous 539 movement
observations still pass.

A matched ordinary before/after native witness used a different fresh
world, 1122498960 (RTC 1798990200000), including 14 Study observations,
three empty views and a genuine away step. The exact same Simipour
birth (42e7f990/025cf8fb/002d7550/00360204), settled three tiles
north on native ready dry terrain, previously displayed only "It's still.
Wait quietly." Now it displays the complete general instruction without
a false immediate offer or earned trust. All preceding still and outward
observations remained the same. No actor, terrain, trust or save inputs
were injected, and no caught flags changed. This proves the teachable
opportunity, not that the player actually greeted this Simipour or that
the resident would have accepted.

    ATLAS_STUDY_EDUCATION=1 ATLAS_STUDY_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --rom ./pokeemerald.gba --elf ./pokeemerald.elf --tour wildlife --wildlife-rtc 1798990200000

The same observer on the preceding 72ba8a1 ROM uses
ATLAS_STUDY_EDUCATION_BASELINE=1 instead, to independently require the old
still-only message on an actual ready, quiet, dry nonadjacent resident.
Both variants also require an ordinary still-only control and a real
away-step control.

Native regression using only ordinary inputs in generation 54:

    ATLAS_STUDY_GREETING=1 ATLAS_STUDY_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --rom ./pokeemerald.gba --elf ./pokeemerald.elf --tour wildlife --wildlife-rtc 1798508101000

On world 1548080719 the actual adjacent Crabrawler supplied the visible
instruction. Study changed no trust. Closing it and making one deliberate
ordinary A offer produced a native receipt for that exact birth identity:
0→1 trust point, cooldown 84 at the observation. Repeating A in the same
visit did not grant another point. Normal Save and cold Continue retained
the existing seen/caught bitmaps and cleared the old session-only consent.
One other nearby observation did not display the instruction. This proves
a successful learnable interaction path; it does not imply that all
apparently calm residents accept every offer. Natural injured-care
discoverability remains unverified.

The earlier ordinary Yanma motion witness observed stationary motion
at three/two tiles, then moving away. The baseline case predates
the general greeting instruction; the motion policy itself is unchanged. The existing natural Goldeen
underwater expedition exercised Study twice while wet: the native observer
rejects any appearance of either dry-land greeting instruction in either
view. It still recorded a sighting, recognized the repeat, resurfaced after
19 underwater steps and preserved the sighting through wet Save/Continue.
This is a scoped Study compatibility check rather than expanded aquatic
greeting behavior.

### Readable responses to ordinary greetings

The same existing trust/consent decision now supplies a brief, nonblocking
field caption for an actual dry-land adjacent greeting: acceptance says
"Greeted! Visit later", refusal says "Give it some room", and a completed
same-visit response says "Visit another time". Immediate cooldown waits,
ride requests, wet/distant interactions, unknown results and unavailable
field presentation do not generate a new caption. None changes how the
resident senses, decides, moves, gains trust or accepts transportation.

The caption borrows the existing location banner only when idle. An active
or requested navigation cue, an existing location popup, hidden map-name
flag, mount, cave, unready terrain or locked field controls take precedence.
There is no waiting queue: if unavailable, the original native expression
still communicates the response. No extra static memory or save data.

The original ordinary scene on seed 1548080719 (RTC 1798508101000) gave
three accepted greetings and then a fourth, distinct Crabrawler refusal:
the exact birth receipt had zero trust and cooldown 84, pensive emote 5,
unchanged Dex; the old build had no explicit caption. An unmodified
ordinary candidate acceptance showed the caption, an actual 0→1 receipt
and happy emote 8; immediate repeating A added no point and did not restart
the caption, normal movement remained unlocked, and Save/cold Continue
preserved Dex and dropped session-only trust.

The recorded baseline refusal experiment is reproducible with the
following **presentation-prefix control**. The first three actual A
offers temporarily suppress location banners through the existing
volatile hide-popup flag, restoring the original bit at each receipt;
the fourth A has no such control. This avoids normal popup-render timing
differences from the preceding accepted greetings changing the later
encounter. No creature, geometry, trust, encounter decision or save data
is injected. The fourth actual candidate A again produced zero trust for
the exact original birth, the original pensive response, fully visible
"Give it some room", unlocked controls and successful give-room movement.
The unmodified full candidate replay diverged earlier; the matched
controlled prefix is not proof of that ordinary full route. Neither
manually forcing refusal nor repeatedly pressing A to farm trust is part
of this experiment.

    ATLAS_STUDY_RESPONSE_FEEDBACK=1 ATLAS_STUDY_GREETING=1 ATLAS_STUDY_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --rom ./pokeemerald.gba --elf ./pokeemerald.elf --tour wildlife --wildlife-rtc 1798508101000

    ATLAS_STUDY_RESPONSE_PREFIX_CONTROL=1 ATLAS_STUDY_RESPONSE_REPLAY=tests/atlas/greeting_refusal_route.txt ATLAS_STUDY_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --rom ./pokeemerald.gba --elf ./pokeemerald.elf --tour wildlife --wildlife-rtc 1798508101000

The compact recorded K instructions are ordinary keypad/frame sequences;
R instructions only observe the four expected birth receipts. The host
test independently enumerates 96 result/presentation combinations. This
is native emulator evidence, not a physical GBA test. Natural opportunity
to learn the A gesture earlier in an encounter and broader care
discoverability remain distinct future work. This caption does not widen
the introductory Study greeting offer or promise eventual consent.


## Optional flower observation

A Gen54+ trainer on dry surface ground can face an adjacent wild flower
and choose Field Study. If there is no visible native resident directly
ahead, the lesson **Wild flowers feed Pokémon. / A can tend a growing
flower.** explains the existing optional care gesture. It teaches an
attempt, not current readiness or a claim on the plant. It is based only on
the actual adjacent flower terrain and valid dry field contact, never a
hidden crop record, timer, appetite or future resident. An occupied tile,
unknown or wet terrain, a cave, mounted player and historical terrain are
not substitutes for the observation. Pokémon sighting and behavioral
context remain the priority. A/B closes the lesson with no new Pokédex bit, care transaction,
pin or guide change. Ordinary field time still advances where controls are unlocked. The actual A action takes place separately in the
field; see [crop care](WILDLIFE_PLAN.md#understanding-a-growing-plant).


## Let an injured resident accept help at its own pace

The field-health prototype already permitted ordinary A first aid. On the
actual natural Psyduck withdrawal route, the original prompt encouraged
approach even during its between-stride pause, when A could previously
heal it and grant session trust despite an active withdrawal. Field Study
now shares the native availability check: an individual still withdrawing,
currently stepping, or already aided says **It looks hurt. Give it room.**
An available still resident teaches **If it stays, try A up close.** This
teaches only the possibility of a separate ordinary A offer after closing
Study, not a guarantee or a readout of any private timer. Fainted emergency
care remains available when its native body is still. Successful actual
first aid may display **Gave first aid!**, without replacing the pin guide,
while the existing heart/bar and independent behavior remain. See the
matched natural evidence and latest-runtime boundary in [field health and
recovery](WILDLIFE_PLAN.md#give-an-injured-resident-time-to-recover).

## Revisit observed species: SIGHTINGS

**START → SIGHTINGS** is a read-only record of species already seen. It
is always available, including before the first observation. The initial
view teaches the head-on 1–3-tile FIELD STUDY gesture. Once a sighting is
recorded, the list shows its canonical National Dex species name. Browse
up to ten names per page; D-pad selects a recorded name, L/R changes
pages, A opens its optional FIELD NOTES, B returns to the same list
selection or from the list to the ordinary Start menu. A on an empty
list has no action. There is no catalogue completion denominator,
unseen placeholder, known-area map, location prediction, auto-tracking,
capture requirement or time/date/individual/form history. All stored seen
bits, including those earned via another valid action, are respected; a
canonical species identity is all the existing save actually records.
Save normally to keep discoveries. The list never sets or clears Dex bits.

The Atlas Start branch previously omitted the ordinary Pokédex. Exact
`34c2feb` native ordinary menu had six rows and no sightings browse action
(readback via the original native smoke). Opening stock Pokédex would
also inherit Hoenn/National unlock and unknown numerical gaps/fixed-area
assumptions. A small separate read-only view uses the existing Atlas map's
28×20 BG0 modal window and return lifecycle, no new assets or permanent
storage. Page enumeration calls the existing seen-flag accessor on
entry or redraw; the list never reads live wildlife or hidden locations.
Only a deliberate Notes selection consults broad authored ecology data.
No new permanent EWRAM; two local u16 screen values are included in the
8-byte aligned IWRAM growth. The same menu width gives seven debug surface
rows, six rows without GEO TP (including cave), and tiles 8–167/8–147,
respectively, below the map popup and dialogue reservations. An extra pause
menu row costs 640 transient pixel-buffer bytes; full Sightings uses the
existing map-sized 17,920-byte pixel buffer plus BG tilemap allocation.

**Original sightings-only native result** (before the optional Notes action), Gen54 seed1736181888, RTC1798594501000:
empty Sightings displayed observed0 and real Study instructions. Normal
head-on Field Study then identified Roserade (National #407); the exact
seen bit changed once, all caught bytes unchanged. Sightings displayed
**Roserade** alone, observed1. A and next/previous beyond the sole page
were no-ops. B returned to Start, ordinary field controls resumed, both
complete Dex bitmaps, player position, seed and the entire 1,456-byte Atlas
state were unchanged by browsing. Repeat Study did not add another entry.
Normal Save/cold Continue21.866s restored terrain/position/flash and the
same visible one-species list; this is not an injected collection.

**Actual layers.** On the ordinary free-dive route, native Goldeen (#118)
first and repeat Study were then visible as the sole Sightings entry under
water. Breath unchanged while the modal and returned Start menu owned input,
underwater position/layer and complete save journal preserved; after closing,
ordinary 18-tile route/ascent proceeded with 90 air remaining at red gauge,
and surface Save/cold Continue21.632s retained the actual seen bit only.
The separate existing no-list 19-tile route still passed. On the native
cave-entry/exit/Remember route, empty Sightings opened and cancelled with
exact cave position/Dex/Atlas journal unchanged; cave pins and step exit,
Save/cold Continue18.534s passed. Ordinary greeting/repeat/save also passed
(21.715s). These are real controller/emulator observations, not physical
cartridge timing or a claim of increased human enjoyment.

**Original controlled pagination only (before Notes).** In a distinct disposable fresh native save,
the observer temporarily set twelve specified seen bits, never any caught,
actor, terrain, trust or position data. Actual screen page1 contained ten
names (Bulbasaur, Squirtle, Pikachu, Psyduck, Magikarp, Yanma, Exploud,
Rayquaza, Emboar, Volcanion); page2 exactly Sobble and Pecharunt. Count12,
page1/2→2/2→1/2, identical first/last raster when revisiting and attempts
past either edge, A no-op, B return and no world or Dex change from the UI.
All originally zero seen/caught bytes were restored and no save action
performed. This verifies real rendering and paging, **not** naturally
finding twelve species. Deterministic host selector passed 2,563 sparse,
singleton, cumulative-full, empty and irregular bitmaps (80,184 rank pages),
no unseen/duplicate identities, invalid count/limit/page and clamped
navigation; actual menu-allocation host stub passed 9 ordinary and 3 Atlas
layouts. Six focused host suites plus native spatial/asset/locking checks
passed. Exact owner-source silent QA link at `34c2feb` + this change:
EWRAM261292 (unchanged), IWRAM28848 (+8), ROM15912116 (+1440 bytes),
source/forced-object provenance and only intended menu/Sightings text
symbol sizes changed. Save/generation schema unchanged.

    python3 dev_scripts/test_atlas.py --case sightings
    python3 tests/atlas/test_start_menu_layout.py
    ATLAS_SIGHTINGS_PROOF=1 ATLAS_STUDY_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1798594501000
    ATLAS_SIGHTINGS_CONTROLLED=1 ATLAS_STUDY_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1798594501000
    ATLAS_SIGHTINGS_LAYER_PROOF=1 ATLAS_EXPEDITION=study python3 dev_scripts/test_atlas_emulator.py --tour underwater --underwater-rtc 1744718435000
    ATLAS_SIGHTINGS_LAYER_PROOF=1 ATLAS_CROP_FEEDBACK_NEGATIVE=1 python3 dev_scripts/test_atlas_emulator.py --tour caves

Use only the launcher’s private disposable save for controlled fixtures.
The original list is species recall; optional general Field Notes below
extend it, not a location-linked observation diary. There are no
artificial exploration targets or claims of where an individual is now.

## Optional Field Notes: a reason to choose another habitat

SIGHTINGS remains observed species only. Select a recorded name in the
two-column grid (D-pad; L/R pages) and press A for the optional FIELD
NOTES panel. B returns to exactly the selected list cell. Empty A and
missing final-page cells are no-ops. General authored habitat examples,
environmental food preferences, and explicitly reviewed group tendencies
offer a voluntary destination, not a checklist. No new observations,
navigation targets, exact locations, regional roster reveal, automatic
tracking, collection denominator, guaranteed encounters or rewards.
No new save bytes, world sampling, actor states, pins, caught or seen
writes. Unreviewed observed species say "No reviewed field notes yet.
Your sighting is still recorded."

Read-only clues reuse actual generated primary, supplemental and
calibrated positive-weight pool spans, not another species table.
Zero-weight memberships excluded; existing narrower birth-suitability
rules are broad constraints, not claims all nearby tiles qualify.
Slowpoke inland-bank overlay only from Gen54 and volcanic preferences
from13. Historical isolated pool policy uses actual old primary spans
(cold lakes rather than current cold seas) and no inferred diet/social
clue for substituted rosters. Current deep-sea birth pool requires
submerged layer; ordinary sea/offshore/cold/freshwater remain distinct.
Existing reviewed diet functions and explicit group definition file
supply food and company hints. No hidden geographic sampling. Positive
membership never proves a particular world or nearby region has a
particular species.

Actual rendered observed Roserade notes wetlands and small invertebrates;
natural underwater Goldeen river water, bottom-dwelling food, may swim
with others. Controlled seen-only notes show Passimian jungle regions
and berry plants (no invented pack), Pachirisu woodland rather than
zero-weight tundra, Slowpoke coasts and inland riverbanks in Gen54;
deep sea (dive) and cold seas distinct; recorded Pecharunt honest
unreviewed fallback. General authored ecology, not canon biology or
historical behaviors of a particular observed individual.

**Exact current requalification on b716ad4.** An earlier d0 notes
candidate passed surface/wet/controlled gates but lost pending cave
proof in a cloud rollback. Its archived source-only recipe was applied
to actual latest source, the Sightings-specific observer functions were
byte-identical and later trust hooks kept. All following results are
fresh current evidence, not old lost artifacts:

- Host all 500 reviewed and 1,072 unknown active species; legacy 400 and
  1,172. Independent transposed pool-mask oracle, zero-weight/special-rule/
  old-generation/diet/group/unknown cases, 3,900 grid cases per policy.
  Eight focused host suites plus native asset/lock/selector checks.
- Actual fresh world1736181888 RTC1798594501000: empty list, ordinary
  Roserade407 first/repeat Study, its sole Notes and B returns. Empty A,
  D-pad/L/R edges, repeat and closing preserve Dex/caught, position,
  layer, seed and complete 1,456-byte Atlas journal. Normal Save/cold
  Continue21.866s reopens actual one-species Notes.
- Controlled disposable 12 seen flags only: IDs 1,7,79,118,170,193,363,
  417,766,816,1000,1025. Native ten then two rows, six reviewed note
  views and one unreviewed, edge/missing-cell rejection, B retains
  selection, exact page raster roundtrip. Restored all original
  seen/caught bytes, never saved. Not twelve natural sightings.
- Actual underwater Goldeen118 after ordinary first/repeat Study,
  readable Notes, B return, breath paused, layer/position/Dex/journal
  unchanged; 18-tile dive, ascent with reserve91, cold Continue21.632s
  retains seen only.
- Previously missing actual cave gate passes: real GEO-assisted cave
  entry seed2928217779 RTC1744718405000, empty Sightings opens/cancels
  exact cave pose/Dex/journal unchanged, no spurious A care. Current
  survey only 3 visible cells, repeat and blocked no writes, cold
  Continue map raster48 exact changed pixels and ladder/player marker
  unchanged. Later visible solid-face survey, 22-step route with129
  reachable floors, 33 writes without eviction, ordinary Remember/pins,
  cave Save/cold Continue18.534s, step exit and separate archive pass.

Exact staged nonaudio sources, definitions and tests matched QA; four
forced AtlasPokemon/FieldNotes/Sightings/StartMenu TUs only. Linked text
size changes only two read-only note functions and Sightings modal
functions. Prior trust functions and 236-byte land-food classifier
unchanged. EWRAM261292 unchanged, IWRAM28856 (+8), logical ROM15919340
(+4176 versus b716). No new save/generation ABI. Emulator/host evidence,
not physical hardware or measured human enjoyment.

    python3 dev_scripts/test_atlas.py --case field_notes --case field_notes_legacy --case sightings --case land_suitability --case water_suitability --case habitat_weight --case study_motion --case cave_survey
    ATLAS_SIGHTINGS_PROOF=1 ATLAS_STUDY_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1798594501000
    ATLAS_SIGHTINGS_CONTROLLED=1 ATLAS_STUDY_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1798594501000
    ATLAS_SIGHTINGS_LAYER_PROOF=1 ATLAS_EXPEDITION=study python3 dev_scripts/test_atlas_emulator.py --tour underwater --underwater-rtc 1744718435000
    ATLAS_SIGHTINGS_LAYER_PROOF=1 ATLAS_CAVE_SURVEY_PROOF=1 ATLAS_CROP_FEEDBACK_NEGATIVE=1 python3 dev_scripts/test_atlas_emulator.py --tour caves
    python3 tests/atlas/test_cave_survey_raster.py

Use private disposable saves for explicitly controlled fixtures.

## Deliberate cave survey: a reason to stop and look

While standing still underground, face a direction and choose **START →
FIELD STUDY**. Instead of the former generic no-wildlife message, this
can chart a little more of the cave you can actually see. Ordinary passive
cave discovery remains a Manhattan radius of two. The deliberate survey
checks only three possible cells on the next ring: three tiles straight
ahead, and two ahead with one lateral tile on either side. Each must be
inside the actual native viewport, loaded current cave and clear physical
line of sight (the existing supercover ray; no peeking through rock or
around blocked corners). A first visible rock face can be recorded, not
anything beyond it. No invented ceiling height, ore, clues, rewards or
inhabitants. The player chooses whether and in which direction to survey,
then may use ordinary WORLD MAP, Remember and Guide as before.

- **Mapped the view ahead. / Check WORLD MAP.** At least one genuinely
  uncharted visible tile was added to this same cave's existing exact
  record, in one transaction.
- **This view is already mapped. / Try another direction.** No new write.
- **Can't see farther this way. / Try another direction.** Actual visible
  ring is unavailable due to occlusion or viewport; nothing is revealed.
- Unsettled/invalid/pending views fail closed. If the optional new cells
  cannot fit, **Couldn't add to the map. / Existing notes kept.** Existing
  detail is not evicted to pay for this action.

The capacity preview examines only the existing cave record and bounded
headers, with the same decoder/encoder as ordinary AtlasState merging;
no full journal stack copy and no second write path. It refuses a missing
anchor or insufficient available bytes before calling the authoritative
single `AtlasState_MarkChunk` transaction. No new saved fields, pin creation,
location/seed/geometry change, Dex admission, automatic scanning or
surface/water behavior. The existing passive compaction policy is untouched.
The cave-only state API lives in `atlas_cave_survey.h`, not the widely
included `atlas_state.h`, which is byte-identical to the parent.

**Actual baseline and candidate native proof.** On exact `291787` parent,
Gen54 world2928217779 RTC1744718405000 after real GEO-assisted cave-mouth
entry (surface anchor2087175,3191961), ordinary one-frame south-facing
turn at local(10,2) kept the player settled, sprite centre(120,72). Actual
live floor metatiles113/111/183 at (10,5),(9,4),(11,4) were clear and
on-screen yet all three exact unknown after ordinary radius2 settled.
Old actual FIELD STUDY displayed `No wildlife in sight here.` and did not
chart them. The matched candidate real menu input added exactly those
three exact bits in the same cave record, no other exact record, history,
41 pin/destination bytes, Dex or player position change. Repeating the
same direction gave already-mapped with identical journal, and ordinary
west-facing inspection of the blocked wall gave no view/no writes.

Actual native map captures before/after show these three 4×4 cells change
from black fog to cave floor palette6 (exactly 48 map pixels change, no
other map-region pixels), with the current return-ladder rail
and player marker pixels identical. Normal Save and cold Continue18.534s
**before walking over the surveyed cells** restored those exact three
raster cells and complete journal. Two ordinary south steps to local(10,4)
then yielded three real visible, unknown ring cells, including one solid
near face; the actual survey recorded only that independent exact mask.
The full existing 22-step cave route (129 reachable floor tiles), ordinary
A no spurious receipt, Remember/step exit/separate archive and second
Save/cold Continue18.534s passed. Ordinary surface Roserade Study/Sightings
and Save21.866s and natural submerged Goldeen Study/Sightings, 18-step dive/
ascent and surface Save21.632s passed unchanged. These are real native
controller tests, not evidence of every cave or physical cartridge timing.

Host actual selector enumerates 65,536 occupancy/occlusion/visibility
matrices across all four directions, viewport/invalid/pending controls,
using the same production supercover ray. Existing adaptive journal host
capacity case fills 957/967 bytes: the 12-byte expansion is refused
byte-identically; with one less spare record, exactly the three marks fit,
all other exact records/history/pins preserved, repeat unchanged, wrong
anchor/layer/corrupt input rejected. The no-room outcome was tested in this
host production-state fixture, not by injecting an artificially full
native player save. Nine focused host suites plus native ladder-marker
source/raster/projection, spatial/asset/lock and cave tile tests passed.
Exact source audit and forced-object receipts are retained locally; the
silent QA link versus `291787` stayed EWRAM261292 and IWRAM28848, ROM15914228
(+1752 bytes). Interrupted compile of the same unchanged original Dodrio
TU was recovered by rebuilding that exact source; the three native
symbols were verified, no unrelated original source, sound or stubs changed.
The two same-source symbol size changes in touched TUs were existing pin
validation inlined through `DecodePin` and NewGame alignment/call sequence;
actual state/Guide, creation and cold restore tests passed.

    python3 dev_scripts/test_atlas.py --case cave_survey --case state_codec --case discovery
    ATLAS_CAVE_SURVEY_PROOF=1 ATLAS_CROP_FEEDBACK_NEGATIVE=1 python3 dev_scripts/test_atlas_emulator.py --tour caves
    python3 tests/atlas/test_cave_survey_raster.py

The optional `ATLAS_CAVE_SURVEY_BASELINE=1` observer is for the old parent
ROM only (it explicitly expects the old generic text and no mark). Use
only disposable launcher saves. The point is voluntary, careful local
mapping, not a collection checklist or fog-removal cheat.

## Keep earned relationships through harmless rejected offers

The four temporary exact-birth-key consent records are a finite session
cache, not a persistent friendship ledger. Previously a rejected
unfamiliar greeting or travel request allocated and aged a cache slot
before testing consent: four such rejected contacts could erase all four
earned relationships. The same exact tracked individual's cooldown,
separate visits, recency and consent decisions are unchanged. A new key
uses the first empty slot, then the oldest zero-point receipt. Only a
genuinely accepted new calm greeting or actual successful first aid may
replace the least recently touched earned record when all four have
earned points. An unfamiliar refused offer at full earned capacity
returns a separate quiet, untracked refusal, consumes the input without
altering any of the 88 memory bytes, and creates no artificial cooldown,
points, new intent, quiet reset, response emote, caption, mount or spatial
action. Ordinary wildlife reactions continue independently. A previously
untracked declined individual can genuinely accept a later greeting
immediately (no fictional prior cooldown is stored). Genuine new
relationships can still replace old ones; cold Continue remains
session-only, never a persistent bond or guaranteed transport system.

**Evidence on exact d0becbe parent and this candidate.** The original
host source reproduces losing all four earned keys from four refused
unknown greetings. Candidate whole 88-byte identity preserved all four.
Independent priority/recency oracle: 20,736 combinations of occupied,
zero-point and earned slots and ages 0/1/254/255, 103,680 new-key and
276,480 exact-key actions, all bytes match. A 128-refusal chain remains
byte-identical; true new greet/care can replace oldest when necessary;
exact cooldown, separate visit and world/layer/birth identity controls
pass. Current actual care adapter full-cache host test confirmed successful
aid earns +2 once, only oldest replaced; repeating aid no action/points.
112 current feedback combinations, exactly three safe captions; new
untracked refusal and existing cooldown waits produce none.

Actual mGBA Gen54 seed1548080719, RTC1798508101000, ordinary input first
established a real moving Binacle688 declined greeting, after eight
actual accepted interactions. Replayed the same 7,509 recorded input/
receipt prefix events to frame10394 and genuine adjacent unknown key.
**Controlled cache-only fixture**: four logically valid distinct distant
birth keys, points1/2/3/1, elapsed cooldown0, apart1, ages3/2/1/0; only
existing 88 trust bytes set, no actor/HP/geometry/world/Dex changes.
Parent ordinary A actually replaced oldest with zero-point Binacle
receipt, cooldown86 and response popup. Candidate identical target and
A preserved all 88 bytes, no stranger receipt, no response popup or
transport commitment. Matching separate no-input run at frame10400
produced byte-identical observed target brain/forager state, position,
native emote mask, popup and whole-world fingerprint; one naturally
updated world byte and all pin bytes unchanged. Actual native R+A on
calm adjacent Crabrawler739 at frame3523 similarly replaced oldest
in parent (points0 cooldown84, response emote); candidate at3529
preserved all88 while matching no-input target and full-world
fingerprints exactly, no mount/spatial commitment. Two naturally
updated world bytes and all pin bytes unchanged. Dex unchanged in both
cases. These are genuine player contacts in actual native gameplay,
not naturally earning the four preloaded fixture relationships.

Separate actual accepted Crabrawler A with the same full cache fixture
legitimately replaced oldest only, point1 cooldown86, other three
earned keys retained. Real immediate A repeat no additional point;
normal Save/cold Continue21.715s restored visible terrain, position,
seed, local discovery and Dex, cleared transient consent. Ordinary
no-fixture native Study→A repeated the existing curious response and
Greeted! Visit later banner, no repeated reward, ordinary movement,
Save/cold Continue21.715s. No persistent trust claim. Three focused
current host suites plus native asset, locking and selector contracts
passed. Exact indexed nonaudio source audit1527 paths; verified forced
trust/behavior/location translation units only; EWRAM261292,
IWRAM28848 unchanged, logical ROM15915164 (+88). Only four trust
function sizes changed; the actual same-size RideInteract ARM
instructions now recognize both quiet results before action/presentation.

Reproduction on private disposable saves: --case ride_trust,
--case greeting_feedback, --case first_aid. On exact original d0becbe
ROM run ATLAS_STUDY_PROOF=1 ATLAS_STUDY_REFUSAL=1
ATLAS_STUDY_RESPONSE_RECORD=<private trace> with --tour wildlife
--wildlife-rtc 1798508101000 to obtain the actual ordinary receipt
prefix. Parent and candidate then use the current explicit test
observer with ATLAS_TRUST_TRACE=<trace> and ATLAS_TRUST_CACHE=parent-refuse,
control-refuse or candidate-refuse respectively. Similarly
ATLAS_TRUST_CACHE=parent-request, control-request or candidate-request
with ATLAS_STUDY_GREETING=1; candidate-accept exercises legitimate
new earning and Save/Continue. All use ATLAS_STUDY_PROOF=1. Compare
TRUST_SCENE_BEFORE/AFTER and TRUST_WORLD fingerprints from matched
control/candidate. Parent baseline expects real pre-fix eviction;
candidate expects protection. No physical hardware claim.
