# Field behavior: when a Pokémon can actually know and act

Tested against parent `693872aa` and the source accompanying this note.
These are changes in ordinary gameplay. No new combat mode, generic panic
radius, permanent injury data, attack, or artificial encounter rate.

See also [giving room at a blocked exit](#giving-room-at-a-blocked-exit)
for the subsequent comparison with `2cbd2bdc`.

## Five small decisions, with the counterexamples that motivated them

| Context | Previous result | Required and observed result |
|---|---|---|
| Stationary, fainted target, eight tiles ahead in tall grass | A serious injury counted as motion: witness identified the victim and sent a warning. | No identification, cry, or relay on that evidence. A *conscious* injured resident on a real stride can break concealment. A real cry is still possible without identification. |
| Unknown observer tile, source tile, or segment between them | Ordinary eyes could see from an unready origin. Running could carry sound from an unready source at ranges 1–4. Even the separate short-range introduction could learn through an unready tile. | Use loaded evidence for every new sighting and sound. A known wall still attenuates sound; an unknown tile is not a wall with a small cost. No new close-range friendship or greeting through unloaded terrain. Previous memory isn't itself a sighting. |
| A steady friend who knows the casualty but is presently wary | Native witness watched; the same detached witness gave room. | Current wariness wins over past familiarity when the witness has personally recognized the victim. A voice or relayed bearing cannot supply the victim's identity. |
| Adjacent newcomer, fainted or at 1 HP | A healthy stranger earned ordinary familiarity and gave a cheerful greeting. | Both must be healthy enough and free of a current fight/retreat before a normal introduction or reunion. Injury does not erase an earned bond, disable sensing or prevent separate care/escape policies. A healthy nearby rival isn't automatically a friend either. |
| Wounded resident walking outside the native actor slots | A walking second could count as rest; cycling the camera could change healing. | An actual change of tile, whether from ordinary ecology or giving room, consumes the resting opportunity. A turn, denied move or stationary watch does not. No new work is allocated for healthy actors. |

Implementation: `src/atlas_behavior.c`, `src/atlas_peer_attention.inc`, and
`src/atlas_danger.inc`. It uses the existing streamed tile optics, wound
records, bounded scheduling and 3-native/50-resident limits. There are no
new evidence grids, sprites, save fields or species-specific social rules.

## Repeatable checks

- `python3 dev_scripts/test_atlas.py --case context_reactions --case danger_response`
  runs the checked-in native-field host mocks. These include 2,496 comparisons across
  facings, cover and distance, narrow-corner/path evidence, ordinary social eligibility,
  a known friend versus a fresh stranger, movement vs. bracing on an injury alarm,
  and a 20-second resting/walking recovery comparison. An explicit real native
  step must carry changed coordinates, not merely a set animation flag.
- Independent replay of the original **7,384** sensory, alarm and witness comparisons:
  **981 disagreements before; zero after** (956 false stationary sightings, 4 footstep
  leaks, 20 origin checks and 1 live/detached mismatch; not 981 distinct defects).
  Weather, occlusion, 30/31 sight boundary, direction-only cries, finite one-hop
  relay, self/partner exclusion and expiry retained their controls.
- Independent field-tick social replay: **324 combinations**, with healthy/1-HP/0-HP
  on either side, ranges 2/4/5, blocked or open, frozen or available, and all
  three temperaments. Twelve combinations failed before; all 324 now matched.
  The extra close-range test first reproduced a greeting with an unready observer,
  intervening tile or target: all three now produce zero new calm and no greeting.
- With an initial 5 HP, the stationary detached resident recovered first at
  frame 360 and finished at 8 HP. With six accepted steps, six distinct moving
  seconds yielded **zero** resting progress; first gain was frame 480 and final HP
  was 7. The old moving and stationary paths had both finished at 8. Actual
  danger-induced steps and blocked responses have an independent test.
- The matched ARM link measured **261,232/262,144 B EWRAM** (912 B free),
  **28,840/32,768 B IWRAM**, and **15,897,756 B allocated QA ROM** (+240 B over
  the matched parent). The soundtrack-free QA ROM was padded to 16 MiB. This
  is not a release-ROM size or a physical hardware timing claim.

## Actual mGBA outcomes

**Same scene, different health.** The test placed independently generated
Arbok/Zangoose two tiles apart, fixed the *starting* health and quiet starting
pose, then let the native loop run. It did not award a bond, issue a greeting
or change combat outcomes. At both 0 and 1 HP the parent reached familiarity
10 at frame 119 and gave the music-note greeting at 131. On the candidate,
both spent all 190 monitored frames within range, with **zero** new familiarity
and no greeting. The healthy rival pairing did not greet on **either** build:
that's a neutral rivalry control, not the positive friendship test.

**Positive and negative controls outside the staged pair.**

- In an ordinary wetland, two Psyduck contested a renewable food patch at
  frame 9,318. A real blow at 9,510 started a serious-injury incident. One
  detached resident saw it, three heard the original call, and two heard a
  relay. A third *rendered* Psyduck heard the cry at 9,534, then recognized the
  victim visually at 9,546. The incident expired at 9,671. No trainer attack,
  species substitution, damage write or universal panic. On the quiet river
  route **no** serious injury started. Cold Continue on that route took 21.732
  emulated seconds and preserved the terrain, position, seed and flash.
- In the controlled Geodude encounter a genuine hit reduced 8→4 HP at
  frame 395. A bystander reacted at 414 and completed a normal 16-pixel stride
  by 430. The incident expired at 545; the wounded identity recovered to 5 HP
  at 865. This case stages the encounter start; it is not a natural encounter rate.
- Real Litleo/Pyroar gradually earned mutual 10/10 familiarity, then took
  four accepted group steps. A Houndour pair took three accepted social steps.
  The earlier ice-site replay had **no qualifying pair**, not a witnessed
  group reaction. In the ordinary perception route the trainer was recognized
  without forcing an approach: five independent steps after recognition,
  182 hearing frames and seven withdrawals in 7,560 frames.
- Three additional ordinary routes (marsh, wetland, river; 39,200 observed frames)
  recorded 63 meals and 368 peer notices, including repeated notices. A native
  fish also ate renewable underwater food without losing its identity. A dive
  carrier trip returned safely to dry ground; cold Continue took 21.648s.
  These observations demonstrate behavior remains reachable, not regional
  frequency estimates or a count of distinct Pokémon.
- Controlled tours exercised all six current moves (Tackle, Rock Throw, Water Gun,
  Thunder Shock, Ember, Razor Leaf), a blocked dodge, a territorial warning
  escalating only after inward movement, and a familiar Politoed/Poliwhirl rally.

The ordinary wetland and river replay commands are in [LOCAL_DANGER.md](LOCAL_DANGER.md).
Other useful native tours are `--tour perception`, `--tour territory-fixture`,
`--tour water-food`, and `--tour transport-dive`. Controlled tours may edit
the *harness copy* of habitat selection or stage actors; never present these
as unmodified natural encounters.

**Limits / next queue.** The old ground-mount tour reached its historical
location but failed to re-open the GEO menu on both the parent and candidate;
it is inconclusive here, not a passing ride test. Physical GBA frame cost,
rare-event frequency, end-to-end species reactions in every habitat, a separate
night sense, and environmental disaster sources are **not verified**. Next
use this matrix on a physically constrained device and qualify the historic
ground-mount route with current real controls; don't increase aggression to
make a test easier.


## Giving room at a blocked exit

**From parent `2cbd2bdc`.** A firsthand witness that wanted more space
tried one cardinal direction. If it was closed, the witness braced even
when moving sideways would put another tile between it and the injury.
Both the live and detached paths did this. Recognition, access to a route
and choosing to fight are separate questions: this change fixes the
second, without raising any Pokémon's aggression.

- Prefer the original direct retreat. If that fails after direct sight,
  consider only legal flanks that **increase** distance to the observable
  casualty. On a diagonal there is only one safe flank. Axial sight may
  have two; the individual has a stable birth-key tie breaker.
- A witness that only hears a cry knows a bearing, not the hidden source's
  second coordinate. A timid listener can back away on that bearing but
  cannot choose a lateral exit from information it does not have. A
  relayed warning remains watch-only. Bonds, present worry, personal
  retreat, injury, combat and unready terrain keep their existing rules.
- Use the existing actor movement callback or detached movement permit:
  no warp, diagonal move, movement through a busy tile, extended leash or
  new target. No safe exit means brace. Each evidence grade gets one
  response; this is a local step, not corridor pathfinding or repeated
  flight until the area empties. A later opening alone does not restart it.

### Controlled coverage

`python3 dev_scripts/test_atlas.py --case danger_exits --case danger_response --case context_reactions`
runs 32 casualty offsets against all 16 combinations of closed cardinal
exits in **each** tier. The oracle checks strictly increasing Manhattan
distance and does not call the chooser. Parent: 144 missed steps out of
512 in each tier. Candidate: 0 missed or unsafe steps, 0 live/detached
direction disagreements. Distinct controls cover current/previous object
reservations, two schedules competing for one cell, a retained return
trail, dry versus wet terrain, elevation, a constrained leash, a blocked
cry, late collision, participant priority, and expiry. These are host
checks, not 512 native playthroughs.

For the native comparison use `ATLAS_DANGER_PROOF=1` and
`ATLAS_DANGER_EXIT=flank` or `pocket` with the existing
`dev_scripts/test_atlas_emulator.py --tour duel-controlled` ROM/ELF
arguments. With the same observer, `parent` expects the old refusal on
the parent binary. The disposable fixture admits native Geodude, stages
one fight over a flower and adds a stock solid tile at the onset of an
actual injury. It does not prescribe a move, temperament or hit result.
The optional `ATLAS_DANGER_FRAME_PAN=1` moves only the camera for photos.

| Same seed, same real injury at frame 395 | Observation |
| --- | --- |
| Old build, north blocked, east open | Geodude saw the injury at 414; remained at (28,13) at 430. |
| New build, north blocked, east open | Saw at 414, reserved (29,13) at 415; base sprite traversed the full 16 pixels by 430, 12/12 HP. |
| New build, north and east blocked | Saw at 414; remained at (28,13) at 430. West or south would move closer. |
| New build, unchanged open surroundings | Original straight north escape still completed, (28,13) → (28,12). |

The three edge fixtures expired at frame 545; the injured fighter
withdrew and recovered from 4 to 5 HP by frame 865. The new bystander is
not promoted to a fighter. Independent native tours retained all six
field attacks (Tackle, Rock Throw, Water Gun, Thunder Shock, Ember,
Razor Leaf), blocked dodge outcomes, territorial warning/withdrawal,
and the Politoed/Poliwhirl call with earned familiarity.

**Not staged:** On the ordinary wetland route (seed 1704718496), two
Psyduck contested environmental food. Eight meals and one contest;
the real injury at frame 9510 produced, at peak, one detached eyewitness,
three cry listeners and two relay listeners. A separate river route had
four meals, zero alarms and a cold Continue in 21.732 emulated seconds
with position, terrain, seed and flash restored. At the generated marsh
(seed 1902609726, site 33), 13,200 observed frames yielded 12 meals,
774 nearby-pair samples and no injury alarm. Neither survey establishes
the natural frequency of blocked-flank escapes. Do not generate fights
just to increase that count.

**Hardware budget:** No additional persistent or live record. Matched
ARM link: EWRAM 261,232/262,144 B (912 free), IWRAM 28,840/32,768 B,
soundtrack-free allocated QA ROM 15,897,988 B (+232 B). At most three
candidate steps, only for a witness that needs space; occupancy checks
remain bounded by existing actor/track limits. In 26 unpanned native
frames sampled per edge fixture, the matching event's complete field
behavior tick measured 40,864 emulated CPU cycles on parent (braced),
49,629 on candidate (took an open side) and 43,380 on candidate (both
exits blocked). The preceding tick was 8,242 / 8,238 / 8,238 cycles.
The successful response cost 8,765 more cycles on that one tick, about
3.1% of one 280,896-cycle GBA display frame. This is not a whole-frame
budget, worst-case bound or physical GBA measurement.

Next meaningful proof: observe a natural blocked escape without arranging
the terrain or encounter, and trace longer-term crowd dispersal versus
return to routine after an alert. Multi-step navigation and hardware
frame pacing are not established here.

## Familiar voices need an audible path

A Pokémon that knows a caller can hear it behind its back. It should not
receive a food or alarm signal across a gap the field hasn't loaded, or
through solid cover at the outer limit of hearing. Previously the normal
voice audience checked only familiarity and a five-tile Manhattan radius.

Familiar broadcasts now use the existing footstep sound rule: no facing
cone, at most five tiles, each touched solid cell costs an extra tile,
and an unknown origin, crossing or destination disqualifies the path.
Nearby sound can still cross some cover. Recognition, priority, expiry,
one-shot delivery and the listener's own decision are unchanged. Rival
warnings and gathering calls keep their additional eligibility rules;
aquatic special calls still require continuous water. Ordinary calls take
their audience at emission: opening a path later does not replay a missed call.
This does not give listeners the caller's private target or summon new actors.

- **Sanitized host field adapter:** five ordinary call kinds × six
  distances × four listener facings × five terrain cases = 600.
  Before: 500 audiences, including 300 across unknown terrain and 20
  beyond the sound budget through a solid cell. After: all 180 expected
  positives and all 420 negatives correct. The numbers are scenario
  comparisons, not 320 distinct bugs. Reproduction:
  `python3 dev_scripts/test_atlas.py --case context_reactions`.
- **Controlled mGBA:** use `ATLAS_VOICE_PATH_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --tour rally-fixture`.
  A temporary habitat fixture supplies native Politoed and Poliwhirl;
  both learn recognition normally (10/10). The harness positions them
  two tiles apart and invokes the actual ARM alarm path three times,
  changing/restoring only the intervening map word. Verified terrain
  readings were open → unknown → open. The old audience bit was
  **1 → 1 → 1**; the repaired result was **1 → 0 → 1**.
  This establishes native message eligibility, not a spontaneous
  occurrence of a terrain-streaming race in ordinary gameplay.
  The three native alarm sends took 3,828 / 3,846 / 3,828 emulator CPU
  cycles on the exact parent and 5,991 / 5,894 / 5,991 on the fix.
  At that two-tile spacing the added cost was 2,048–2,163 cycles per
  broadcast (under 0.8% of one display frame), not a per-frame cost or a
  worst-case bound.
- **Ordinary mGBA field route:** `--tour perception`, seed 2928217779,
  7,560 frames. Before and after: 20 calm looks, five independent steps
  after recognition and seven withdrawals. The normal rally fixture also
  retained the listener's stationary turn and independent following. A
  separate ordinary land route produced one visible meal and five
  detached meals; the integrated Field Study route recognized a wild
  Yanma, preserved caught state and cold-continued in 21.732 s.
- **Private silent ARM build on parent `f1ac9f91`:** EWRAM 261,232 /
  262,144 B; IWRAM 28,840 / 32,768 B; linked ROM 15,899,740 /
  33,554,432 B (+496 B ROM, unchanged static RAM). This is not the
  soundtrack release size or a hardware timing result.

Scope: this fixes native familiar calls, not worldwide broadcasting.


## Delayed voices remember the direction that was heard

Ordinary familiar voices and a combat help call previously selected an
audience at emission, but their attention response calculated a direction
from the speaker's **current** coordinates. A single real legal tile
change at a diagonal can change that direction before the listener's
next scheduled decision. The listener could therefore turn to an unseen
position it had no evidence for. This is independent of the prior
audibility-path correction.

The field adapter retains only one cardinal emission bearing per eligible
recipient (two per byte), not an exact world position or a target ID.
Payload updates only after an accepted send, so a denied food cue cannot
rewrite the direction of a pending warning. Generation, one-shot delivery,
lifetime and direct-visual support recruitment remain the old contracts.
An ordinary remembered cue may briefly outlive the speaker's earshot range,
but a new distant cue cannot be acquired. Rival/gathering advisories still
require their stricter current eligibility. No pursuit or shared combat
target comes from this memory.

- Host comparison: 20 one-step changes (five ordinary kinds and four
  facings), with two listeners whose original bearings differ. All 20
  cases oriented incorrectly before; all 20 correctly after. Additional
  controls cover priority rejection, fresh emission, expiry, both actor
  generations and distance after transmission. The separate combat-help
  consumer also retains the old bearing; only actual sight allows support
  recruitment. Generic host population tests passed from 3 to 64 actors,
  with their existing call-record sizes unchanged. See
  `python3 dev_scripts/test_atlas.py --case context_reactions`.
- Matched native mGBA fixture:
  `ATLAS_VOICE_BEARING_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --tour rally-fixture`.
  The genuinely familiar Politoed/Poliwhirl pair (calm 10/10) has its
  caller at (15,28), listener at (16,29). One alarm is sent, then the
  harness moves the caller to (14,28) with the native relocation routine
  after validating legal adjacency. The actual ARM hearing function
  consumed the same audience bit once in both trials. Old: requested a west
  turn toward the new caller position. Fixed: requested north, the original
  perceived bearing. No walk or additional call. The observer reads the
  emitted decision, not a subsequent rendered turn. This is a controlled
  state-order result rather than naturally observed movement timing.
- On the silent comparison build at baseline `21a119df`, aligned EWRAM
  grew from 261,232 to 261,240 bytes (+8; actual payload 6); IWRAM stayed
  28,840; linked ROM grew from 15,900,044 to 15,900,420 bytes (+376).
  Reintegrated against `f7575b04` (world-pool, diving and menu repairs):
  261,240 EWRAM / 28,840 IWRAM / 15,900,740 ROM bytes; compared with the
  same silent parent, +8 / +0 / +376 bytes. Remaining EWRAM: 904 bytes.
  Twelve focused sanitized host suites passed, including receiving-water
  habitat and swimming. Five actual mGBA scenarios also passed: delayed
  bearing, prior acoustic path gate, familiar gathering and following,
  ordinary perception (7,560 field frames, 20 calm looks, 5 independent
  post-recognition steps, 7 withdrawals), and Field Study with save/Continue.
  These are not a full-audio ROM size or physical hardware measurement.

Next useful observation: see whether several independently moving familiar
creatures can react and return to their own routines during an ordinary
encounter. The controlled test does not establish natural frequency or
whole-frame cost.

## A hungry witness near a genuine warning

A resident can already see a warning without joining the encounter. Its
short notice memory prevents incessant reactions. Previously Think recorded
a fresh visible clash, then a successful food search returned before the
existing timid close-clash response. The animal took a step toward the food
and fight, and that same notice was suppressed for 150 field frames.

The existing single give-room beat now takes precedence over foraging for
a healthy-enough timid observer with fresh direct clash sight at distance 1–5.
More urgent fear, injury, familiar alarms and rivalry avoidance still own
their existing priorities. Auditory-only, distant, calm and unknown views
do not get this exception, and steady/bold observers retain food priority.
The reaction checks the existing native legal step, signals surprise and
clears the current berry interest, not stock, appetite, relationships or
other goals. A blocked observer watches instead of forcing a move. No
continuous fearing/chasing state or new save/RAM record is allocated.

For the reproducible native comparison:

    ATLAS_CLASH_FEED_PROOF=hungry python3 dev_scripts/test_atlas_emulator.py --tour duel-controlled
    ATLAS_CLASH_FEED_PROOF=sated python3 dev_scripts/test_atlas_emulator.py --tour duel-controlled

This is a **controlled native** comparison, not a field survey of spontaneous
argument frequency or active species ranges. The disposable legacy habitat
fixture admits three actual Geodude. Their original lifetimes, personalities
and HP are retained; native relocation arranges a real flower and a genuine
two-participant warning. One starting appetite is set to 900 or 0 (the
witness's arriving appetite was 95). No reaction, damage, relationship,
movement intent, stock or subsequent outcome is injected.

| Matched seed 2928217779, witness slot 1 generation 18, timid, HP 12 | Completed first native step |
| --- | --- |
| Original 5307aa31, hungry | Reserved west at frame 10, moved 16 pixels toward the fight to (26,18) at frame 25. |
| Original, sated | Moved 16 pixels east to (28,18) at frame 25. |
| Fixed, hungry | Reserved east at frame 10, moved 16 pixels away to (28,18) at frame 25. |
| Fixed, sated | Same established east step to (28,18) at frame 25. |

All four saw the warning at frame 9 (range 4, west bearing, TTL 150).
The matched hungry runs retained the same flower stock (1→1), appetite 925
and HP 12, without player fear or joining/helping the fighters. The two
fixed runs later completed a new uncommanded south stride at frames
106–121, after the warning, with no player fear, support or active injury
cue. This is a bounded return to independent motion, not proof of
spontaneous fights or universal foraging resumption.

The peer_attention host contract covers 18 combinations of three temperaments
and six ordinary, close-at-4, close-at-5, distant, heard-only and unknown cues.
Only the two close timid cases must give room; the other 16 retain the food choice. In a separate blocked native-adapter
mock, the observer does not consume a real leaf site on the alert decision,
then eats once after the simulated encounter ends; the depletion stays
exactly 600, with no duplicate receipt. Existing injury/relay, terrain exit,
mutual familiarity and food-layer tests remain distinct.

The final private silent ARM link against the exact 27a67ebc parent
(the two behavior sources are unchanged since 5307aa31) is 261,292 B EWRAM,
28,840 B IWRAM and 15,908,164 B ROM: all three linked totals unchanged in
this configuration. 1,535 exact Git source blobs and 10 forced relevant
object rebuild timestamps checked; the text-size comparison changed only
the behavior tick, notice action and compiler inlining of water/land forage.
Eleven exact-parent sanitized host suites passed, including crop care and
previous directed perception/food/schedule contracts. Ordinary native
Study saved and cold Continued in 21.950 s with the same seen/caught bits,
terrain, position and seed. The existing two real berry meals retained the
same native identities and consumed a site just once per receipt.
Physical GBA and spontaneous frequency remain unverified.

## A meal pause belongs to the resident, not the camera

An ordinary return to native detail used to initialize every creature's
idle pause to 24 frames, even for an individual that had completed a
real off-screen meal seconds earlier. That could make an untroubled
creature resume wandering merely because the traveler walked into range.

The resident track now uses one previously unused bit for an explicitly
earned meal pause. Other detached wait values, including 150, are not
proof of a meal. Its existing wait byte holds the remaining interval
anchored to that resident's nominal 50-slot poll boundary. The fixed
pool phase points at the *next* slot, so elapsed since the previous
nominal poll is (phase minus (resident index + 1)) modulo 50.
A detached meal retains its 150-tick pause. A real native meal retains
its original 144-tick pause, recording the phase for the completed tick
before Next advances. Re-admission subtracts the elapsed phase (with
zero saturation), then the existing native tick advances normally.
The same representation carries the remaining native pause off screen,
where the existing 50-tick poll and unused-fraction rules still apply.

Only a matching live full birth key and native generation may transfer
a pause. Replacement, expiry, committed world motion and actual
transport/spatial relocation clear the phase. Actual changes of goal,
injury or danger, including an observed detached clash, may interrupt it.
A genuine care/alert action still precedes ordinary idle; this is not
sleep, a hard lock or a change to feeding or depletion. Locked field
updates do not advance the shared phase. No new static storage, global
timer, saved field or full-population per-frame scan was added.

    ATLAS_MEAL_REST_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1744718435000

The same ordinary controller-only outing in seed 1571784640 preserves
every natural birth and uses no habitat substitutions, teleport calls,
appetite assignments, terrain edits or synthetic movement. On 1d251346
the actual returning Wingull, birth (22114243,-5532751), made a detached
meal at frame 6298 (hunger 1201→1) and re-entered detail at 6343.
Only 38 active-field ticks had elapsed (45 display frames). The old
admission overwrote raw wait 150 with 180; the new life 10 had rest 23
at 6345 and committed an ordinary cardinal stride at 6375–6398, from
(22114245,-5532754) to (22114245,-5532753). No player noise, sight/fear,
support or active injury cue justified the early idle.

The corrected native replay on exact 0649875 retained raw 150 and the
112-tick remainder on admission. Life 10 initialized with rest 111,
held the exact phase/rest correspondence for 86 coherent native
samples, and did not take that premature walk. At frame 6449 an actual
adjacent plant became tended (150-tick acceleration), legitimately
interrupting the pause into the existing 36-tick tending behavior.
The same outing also observed an actual native Dwebble meal and cull:
native rest 111 at departure, remaining detached 110 at frame 6208.
Native→detached and detached→native both retain individual timing.

The host roam contract covers 10,000 slot/phase/native-to-detached
timelines and 201 detached return ages, including wrap, expiry,
pause, movement and eviction. The orchard adapter reproduces a real
detached berry meal, remainder 112→111 on native return, a second
cull/return 86→85 across a poll, an urgent interruption and refusal
to inherit an unrelated birth's timer. Native leaf and both water/land
ecology controls retain food and stock behavior. Thirteen exact-parent sanitized host suites passed. Ordinary native
Study, Save and cold Continue (21.950 s) retained the exact seen/caught
bits, terrain, seed, and position. The exact merged silent ARM link is 261,292 B EWRAM, 28,840 B IWRAM, 15,909,892 B ROM
(+0 / +0 / +728 versus 0649875), with all 26 affected recovered
object builds and 1,539 nonaudio source blobs verified. Physical GBA
and frequency of naturally qualifying returns remain unverified.

## Reviewed day/night activity preferences

The existing renderer's cached native time-of-day phase is now also an
optional routine preference for two reviewed surface species, in Gen54+
worlds. The bundled Combee species description (gen_4_families.h) describes
nighttime settling in a hive; the Oddish description (gen_1_families.h)
describes daytime concealment and moonlight. These justify a quieter
routine, **not** simulated sleep, hiding, a hive, new senses or changing
where the species is born. Fomantis and other species remain neutral.
Morning and evening are neutral for both reviewed profiles.

The behavior adapter may skip an otherwise legal optional idle stride
only after urgent reactions, real encounters, food, tending, group/social
actions and investigation have declined to act, and only when appetite
is below 600. Immutable birth identity and the existing local decision
turn select a quiet beat, with the same normal 72-tick idle pause already
used for optional walking. There is no independent RTC request in each
actor's Think, no extra resident timer, hard sleep, hunger suppression,
new food, spawning changes or saved state. Actorless residents use the
same phase and identity preference at the ordinary roaming fallback:
their established wait/elapsed fraction and turn advance normally,
recorded reverse trails and actual goals are not blocked. The 52-byte
transient FarmView uses its existing alignment byte at offset 11.

Two real naturally selected forest individuals were observed without
changing the habitat selector, actor, terrain, appetite, stock, movement
or save RAM. The existing GEO Forest destination staged the area, then
ordinary foot inputs walked to the lookout; the cartridge RTC was changed
externally only after selecting the same world seed. The first native
Combee life 5, birth (23794479,1063873), seed 1704718496, was reached after
35 settled foot steps. Each arm watched 1,800 zero-input display frames.
The exact 30a74af parent and candidate daytime arm had the same full
sample digest (06cbd3f5).

| Actual Combee arm | Committed sated idle strides | Committed hungry idle strides | Sated quiet beats (visible) | Appetite resets |
| --- | ---: | ---: | ---: | ---: |
| Parent night | 5 | 5 | 0 | 2 |
| Candidate day | 5 | 5 | 0 | 2 |
| Candidate night | 1 | 6 | 6 (5) | 2 |

Native sprite and parent ownership were matched by exact birth and
generation, and queued ordinary idle walk intents had the expected
completed directional displacement. No ambiguous or pending moves
remained in any arm. The candidate's first two quiet beats began at
display samples 832 and 904, both at (23794481,1063870), with appetite
164 and 236. A genuinely sated committed westward step still occurred
at sample 976. The phase change is not immobility or universal avoidance;
the nighttime animal remained hardware-visible for 1,219 samples,
versus 688 in the parent/active-day arm. The separate live external RTC
offset changed the actual cached native phase after 58 display frames,
with the same world identity.

The complementary actual Oddish, seed 2928217779, birth
(18785086,1063929), native life 6, was reached in 33 ordinary foot steps
from the first Forest landing. It remained hungry through the observed
daytime route. Parent 291787 and candidate both completed the same 25
hungry idle strides, zero sated offers, and identical logical digest
7ae7605b over 1,800 samples (1,048 hardware-visible). The actual RTC
phase refreshed after 16 display frames. This is a strong naturally
hungry negative, not a claim of naturally observed Oddish concealment.

The host contract checks 20,480 exact profile/phase/threshold cases
and the same number of underwater controls, 384 individual normal
six-turn schedules, and the actual field adapter: 192 quiet / 64 normal
Combee and Oddish decisions in the tested quiet-phase host cycle,
ordinary preferred/neutral phases, hunger boundary, legacy generations,
blocked facing, fear, auditory and food priorities. Actorless host
controls verify actual wait/turn progression, hungry/actual-food and
injury controls, preserved reverse trails and meal-rest phase/stock.
Seven exact merged sanitized suites passed (activity, danger_response,
context_reactions, orchard, water_ecology, land_ecology, roam).

Reproduce with the native emulator on a fresh Gen54 world:

    ATLAS_ACTIVITY_WITNESS=night ATLAS_ACTIVITY_EXPECT=new python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1744718479000
    ATLAS_ACTIVITY_WITNESS=day python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1744718479000
    ATLAS_ACTIVITY_WITNESS=day python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1744718405000

The exact silent ARM link is 261,292 B EWRAM, 28,848 B IWRAM and
15,915,076 B ROM (+0/+0/+840 versus exact 30a74af); 1,556 nonaudio
tracked source/test blobs matched and all 24 affected linked units
rebuilt. Actorless activity behavior has deterministic host-adapter
coverage; natural detached sleep and frequency across the world's
other populations are not established. No physical GBA or human-fun
claim is made.

The ordinary native Field Study, Save and cold Continue also passed:
Sobble was recorded seen-only, repeat recognition did not add ownership,
and cold Continue restored the same world, terrain, position and exact
seen/caught bits in 21.950 emulated seconds.
