# Field behavior: when a Pokémon can actually know and act

Tested against parent `693872aa` and the source accompanying this note.
These are changes in ordinary gameplay. No new combat mode, generic panic
radius, permanent injury data, attack, or artificial encounter rate.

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
