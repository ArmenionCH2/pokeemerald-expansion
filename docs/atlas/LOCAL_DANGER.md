# What a crowd knows when a Pokémon is seriously hurt

A crowd is not a unit with one fear value. Two Psyduck can contest a real
berry patch, a third can watch but not fight, and a fourth can hear a call
without knowing *who* was hurt. These are field-simulation signals; this
change does not add a recorded sound, environmental disaster, or random
panic event.

[Context regression results and current limits](FIELD_CONTEXT_QA.md) distinguish
actual movement, streamed sensory evidence, present wariness, serious injury
and offscreen exertion, with before/after native and host measurements.

## The causal chain

1. The existing combat code successfully applies damage to a principal or
   helper and reads the resulting vitals. Crossing into injured (1–6 of 12
   HP) or fainted (0 HP) starts an incident. Mere proximity, a windup,
   a miss, ordinary rain, and a wound left from some earlier visit do not.
   The existing personal retreat/escort remains authoritative for participants.
2. Another resident can recognize the wounded individual within 12 tiles:
   facing, occlusion, cover, conditions, layer, loaded terrain and exact
   native lifetime are checked. Seeing silhouettes remains possible farther
   away; that is not evidence of a serious injury.
3. A conscious victim is an audible source for 60 unlocked simulation
   ticks, up to 16 Manhattan tiles with intervening walls attenuating sound.
   A fainted Pokémon makes no cry. Unknown terrain cannot transmit evidence.
   A first direct witness can send **one** short warning (52 ticks; at most
   10 tiles). Only firsthand sight can originate this warning, never another
   warning. A listener learns a cardinal bearing *to the speaker*, not an
   attacker, casualty identity, range, exact hidden tile, or a combat target.
4. A cautious observer can give room with a legal step away; a steady
   individual may give room to a nearby stranger but hold position for an
   earned familiar whose injury it actually sees. A bold bystander may watch.
   If the direct way back is blocked after firsthand sight, it tries at
   most two local flanks. It braces if no legal one increases its distance.
   A cry does not identify whether the left or right flank is safe. See
   the [terrain, crowd and native timing comparisons](FIELD_CONTEXT_QA.md#giving-room-at-a-blocked-exit).
   Heard-only relays prompt a look, not indiscriminate flight. Existing
   injury/fainting, mobility, escort and combat priority are respected.
   None of this inflicts damage, admits neutral spectators to combat or
   awards trust. Defensive group behavior is not universally guaranteed.
5. A resident responds once per evidence grade (hearing can upgrade to
   actual sight). The incident expires after **150 unlocked field ticks**.
   Remaining residents do not inherit knowledge simply by entering the map
   or returning from another layer. An alerted resident can resume its own
   routine; hunger still ages for a detached Pokémon that interrupted a poll.

## Cost and bounds

* Three actual GBA native actors and up to 50 tracked residents in total,
  not 50 extra Pokémon sprites. An active track
  represents its own native actor once, never an extra copy.
* Sight/hearing sample on already scheduled native decisions or on the one
  detached resident already chosen by the regular poll. Clear the two spare
  observer-cursor bits at event boundaries; no per-frame all-resident scan.
  Only a confirmed detached eyewitness checks the fixed-size directed bond
  cache. Existing leash, occupied-tile, layer, loaded-terrain and trail
  authorities guard actorless steps. The player is not an event source.
* One brief session event records the actual participants, the emission
  tile and optional first witness. The native victim may move after
  emitting: its cry stays where it was made. At most one local encounter is
  supported by this production build. A new unrelated incident can replace
  the old one; this is not persistent memory or a worldwide disaster model.
* Matched ARM builds with the isolated silent QA assets: EWRAM
  **261,232 / 262,144** (unchanged, 912 free); IWRAM **28,840 / 32,768**
  (+80); linked ROM **15,897,516** (+3,880 vs. 15,893,636). These are not
  the full-soundtrack retail asset sizes. Save layout, terrain, controls
  and generation version are unchanged. Physical GBA timing has not been
  measured.

## Reproducible evidence

**Unmodified ecological roster, mGBA, ordinary inputs only.** Wetland,
seed 1704718496, RTC 1744718479000: the ordinary GEO menu selected the
habitat; no actors, threat, HP, combat outcome or positions were injected.
Two wild Psyduck contested a berry patch at field frame 9318. The first
severe wound started the local incident at 9510. By 9530, six of 23 tracked
residents were responding **without native sprites** at the same moment:
one had seen it, three had heard the injured resident, and two had heard
only the witness. A third active Psyduck chose to watch at 9534 without
joining; its sprite origin was (219, −88), above the viewport. The warning
ended at 9671, and at 9763 a healthy-enough Psyduck ate at the contested
patch. This is one repeatable scene, not a population-wide reaction rate.

**Quiet control**, river seed 2928217779, RTC 1744718405000: four natural
meals, no danger incident or warning. Saving and cold Continue restored
identical terrain, known locations, position and seed (21.732 emulated seconds).

**Separate staged Geodude scene.** The existing harness arranges three
admitted actors at a legal native flower and initializes a duel, then stops
writing. Two ordinary hits (12→8) did not sound an injury warning. A real
third hit (8→4, frame 395) did. A nonparticipant perceived it at frame 414
and began a normal step from (28,13) to (28,12) at 415. Its sprite
traversed every intermediate distance and reached 16 pixels north at frame
430. The visible witness (sprite origin 216,8 at frame 414) did not join or
take damage. The incident ended at 545 and the injured individual
later recovered from 4 to 5 HP. The staged flower had no detached listeners;
the separately reported natural wetland did.

**Sanitized host controls.** Fixed 11 healthy actorless observers: five saw
the injury, five heard the cry, one had no evidence; three gave room. A
separate listener between caller and casualty faced the caller in the
opposite direction from the casualty. Wrong layer, blocked/stale terrain,
faint without a cry, reused native slot, blocked escape, detached and native
familiarity, former-helper exclusion, quiet/expiry and lack of neutral damage
are exercised independently. Fifteen focused ASan/UBSan host suites and nine
native mGBA scenarios passed, including close footwork, mixed ranged tactics,
Water Gun, Thunder Shock, Ember and Razor Leaf. mGBA is not a physical GBA.

Run the following with the regular project host/compiler and mGBA setup:

```sh
python3 dev_scripts/test_atlas.py --case danger_response --case peer_attention --case tactical_choices --case encounters --case protection
ATLAS_DANGER_PROOF=1 python3 dev_scripts/test_atlas_emulator.py --tour duel-controlled
ATLAS_DANGER_SURVEY=1 ATLAS_DANGER_EXPECT=1 ATLAS_FOOD_STORY=wetland python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1744718479000
ATLAS_DANGER_SURVEY=1 ATLAS_DANGER_EXPECT=1 ATLAS_FOOD_STORY=river ATLAS_FOOD_CONTINUE=1 python3 dev_scripts/test_atlas_emulator.py --tour wildlife --wildlife-rtc 1744718405000
```

Next: compare player-legible reactions in a second naturally contentious
habitat and on hardware. Weather, fire/flood zones and scent need an actual
local harmful world mechanism before they can be claimed as danger sources.
