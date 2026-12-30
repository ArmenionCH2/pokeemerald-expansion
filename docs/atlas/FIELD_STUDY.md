# Field Study: identifying a free-roaming Pokémon

Face a resident within **three tiles directly ahead**, then open **START → FIELD STUDY**.
A clear, visible subject is named. A first sighting records its National Dex **seen** flag. Returning to the same species produces recognition, not another reward. Choose Study without a qualifying resident to see the number of species already seen, unless the immediate dry flower observation below supplies a relevant lesson. A or B dismisses the observation and returns to the field.

Study is optional. It has no passive scan, does not reveal a biome's roster, and does not capture, heal, recruit or change how an individual feels about the trainer. A short cue can point toward movement, an encounter, visible injury or ordinary care. Actually caring for a resident is still a **separate** field action. Save normally to retain sightings.

## Implementation and limits

- `src/atlas_study.c` inspects at most the three bound native slots on explicit input, never the tracked or distant populations. It considers the nearest visible resident directly ahead, verifies the sprite, world/generation, current layer, collision/grade and clear lane, then checks its species and National Dex entry. A blocked subject is not replaced with a guessed subject behind it. Caves currently have no studyable residents.
- `src/start_menu.c` adds an entry to the normal Atlas field menu without changing the world map and save positions, ordinary field controls, original non-Atlas menus or developer teleport function.
- Progress reuses the original Pokédex flags and includes any species already seen by other means. There is no new save allocation or generation change. This is **not** a diary of individuals, dates, locations or behaviors.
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
