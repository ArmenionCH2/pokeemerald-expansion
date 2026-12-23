# Architecture and hardware audit

This guide describes the implementation boundaries and repeatable acceptance
checks. Start with DEVELOPMENT.md, FULL_PLAN.md and REGIONAL_SPECIES.md;
the latest handoff sets milestone order. The game remains a real GBA program,
not an emulator-RAM expansion. This audit is based on master b044cd8e and
the subsequent candidate changes; it is not a second implementation queue.

## Budgets and ownership

| Resource | Baseline measured on ARM | Candidate |
| --- | ---: | --- |
| EWRAM | 259,372 / 262,144 B | 257,644 B (4,500 B free) |
| IWRAM | 28,648 / 32,768 B | 28,648 B |
| ROM | 26,944,840 / 33,554,432 B | 26,945,384 B |
| Scene-owned native heap | 115,968 B | unchanged |
| Reserved macro plan | 55,296 B (4,608 × 12) | unchanged |
| Resident wildlife | 50 × 24 B plus 12 B metadata | unchanged |
| Native wildlife bindings | 3 | unchanged |
| SaveBlock3 | 1,460 B / 1,624 B capacity | unchanged |

The recovered 88-species implementation linked at 257,644 B EWRAM,
28,648 B IWRAM, 26,945,264 B ROM. The final 150-species ROM has exactly the
same static memory usage and only 120 additional ROM bytes. The planner uses
4,608 B less peak temporary allocation. These savings are separate; do not
add scratch capacity to linked EWRAM.

The macro flood graph needs only 13 bits per parent. Store lake links in the
remaining three bits of the same 16-bit field. Maintain the 12-byte node with
a layout assertion and distinct transient sentinel values. During erosion the
flood level is no longer used; reuse that temporary array for original
heights. Rebuild fills every level before the final pass; lake labels take
ownership only after all final water planes are read. A regression fingerprints
all old generations 3–34 on two seeds against original b044cd8e (64 comparisons).
Tests also prove all 4,608 parent IDs survive lake-link writes. No geography
version, serialized save format or permanent terrain changed.

The 49×49 terrain ring occupies 10,205 bytes before alignment; 2,401 cold
samples and up to eight new samples per warm tick. Never shrink it purely
from byte estimates; validate visible margins, seam/prewarm, slope/shore
stencils, caves and diving. The original metatile role catalogue is full
(512/512); new roles need reuse or bank planning. Tile count, role count and
OBJ graphics budgets are distinct.

A second static candidate is the map-backup array (20,480 B). All 786 authored
layouts including both game families fit 9,400 padded metatiles; the largest
is FRLG DiglettsCave. Audit covered 940 map headers, 256 cardinal connections,
and generated Atlas (1,190), Pyramid (2,162) and Trainer Hill (1,085) layouts.
A 9,408-u16 buffer rounded to the 32-byte BIOS fill boundary would recover
1,664 B. This is a source-derived estimate, not an implemented saving.
Prefer generating the maximum from the layout compiler, assert dynamic
dimensions and verify all fill/copy paths before ARM linking and native tests.
Do not hard-code a smaller buffer that future authored maps could overrun.

## Wildlife scalability and presentation

Three native actors have staggered 12-tick decisions (phases 0/4/8), one
detached track per unlocked tick, movement attempts at roughly 180 ticks.
Fifty resident records are not fifty visible creatures. Return scans examine
up to eight tracks, at most one fresh habitat sample per tick. Six wound
records and 16 detached directed relationship memories are separate limits.
The orchard avoids the seed hash if a resident's hunger is already cached.

GBA capacity: 16 object events, 64 sprites, 16 OBJ palettes and 1024 OBJ
tiles. Native admission preserves two object-event slots and four sprites
for other systems. New sheets require valid contiguous free tiles, palettes
and tags. Shared sheets can avoid additional allocations. Field restoration
after menu return does not repeat precisely the initial admission check;
qualify both routes before expanding visible actors.

All 62 additions are now native-qualified and active in the 150-species
ROM. The individual admission, animation and field restoration receipts and
strict terrain surveys are summarized in REGIONAL_SPECIES.md. Never enable
a roster just because the files and IDs exist.

## Next independent underwater slice

The current dive uses the same surface map and resident simulation. A
separate 50-record pool would consume ~1,212 extra bytes and is unnecessary.
Instead retain one 50-resident / three-native budget, with explicit layer
on the spawn identity and resident. A candidate layout uses the 27-bit
world X domain (valid X below 40,075,000) and two layer bits; use a validating
constructor before packing and retain full species and generation version.
Three reverse-trail step bits and two layer bits can share the existing
track byte. Assert ARM sizes (spawn key 16, track 24, pool 1212, slot 28);
update raw host/emulator layout reads and positional initializers. Surface
identity remains layer zero and its selector must be byte-for-byte equivalent.

Domain-separate underwater encounter selection from surface using stable
layer-specific hashing. Only ordinary diveable fresh/sea water and aquatic
species qualify initially. Occupancy, lookup, return, roaming, wounds,
relationships, feeding, combat and communication must filter by layer.
Keep exact world coordinates without simulating distant individuals.
When switching layer, use native binding ownership and existing retirement
rather than an alternate object system; commit track position before
detachment; invalidate transient intents/encounters and synchronize bonds.
Do not clear wounds or unrelated history. Failed retirement must never
authorize repeated stale writes. Gate old-layer behavior and interaction
before rendering/use. Air expiry, shallow water, teleport and explicit
surfacing must remain available even on failure. Continue retains the current
surface recovery behavior; no flash change.

Required proof: same XY/species two distinct resident identities; wrap and
invalid layer checks; no cross-layer collision/claims/social/combat; 50 total
resident capacity with old surface histories protected to a bounded extent;
native move/retire/admit with no stale bindings; real dive/surface/re-dive at
known qualifying sites with retained underwater resident IDs; breath expiry,
shallows and cold Continue. The existing dive and population tours are
baseline only. Do not report independent underwater populations before this
vertical slice passes.

## Ecology and communication

The new food cue uses the existing one-current-voice transport. The cue
expires after 48 ticks and only turns a hungry familiar listener toward
the speaker. It cannot disclose unseen resource coordinates or override
urgent calls. Host test confirms sight, audience, urgency, one-shot delivery,
expiry and no implicit claim. Native behavior coverage required before release.

The user's latest handoff expands the historical plant competition design
toward diets and predator/prey. Establish ROM-only species ecology data
first; distinguish actual diet/resource need from visual species type.
Implement foraging and hunting as bounded intents with perception and
reachable resource checks, without assuming omniscience. Start with
nonlethal contests/withdrawal consistent with the existing health and
recovery model; permanent population loss rules need explicit design and
persistence. Keep identity and full simulation for visible actors; nearby
tracks only coarse decisions, distant regions statistical populations.
Test food compatibility, resource depletion, group coordination, knowledge
limits and ten-stranger replay separately from native GBA capacity.

## Regression and release gates

Earlier native population, large sprite, aquatic, dive, swim/Continue and
opening tours passed. Three prior failures also reproduced on original
b044cd8e: large-duel (seed 1902609726, combined combat sequence), large-forage
(seed 1704718496, crop mask/tending), and default smoke seed 1783850192
(no initial-slot movement). These are not proven engine faults or fixed.

Default smoke uses unfixed RTC and only tests the initial actor generation;
new bindings may move but not satisfy it. Track continuous same-life motion
and report seed, bindings, movement and eligibility. A replacement alone
must never count as movement. Fixed RTC alone does not guarantee identical
game seed because RNG and VBlank count participate. Requalify known seeds
and routes using an isolated test-only seed input before accepting combat
or berry outcomes. Compare ordinary and Wailord test-roster duels at the
same seed; preserve damage, timing, dodge, interruption, recovery and crop
assertions. Do not weaken them solely to obtain green CI.

The earlier wildlife route at seed 1571784640 missed the third slot on both
recovered 88 and expanded 150 builds (identical masks 3/3/3/7/1/3). The
new deterministic wildlife test RTC 1744718405000, seed 2928217779 on the
150 ROM, passes unchanged masks 7/7/7/7/5/7 in two runs; another clock
1744718479000 also passed. The old route remains reproducible with
`--tour wildlife --wildlife-rtc 1744718435000`. Six other native tours passed:
population, aquatic, opening, dive, swim/cold Continue, large sheet pressure.
The ten-stranger host test produced ten greetings and four listeners; 64-slot
call/spatial tests passed. These do not raise native actor capacity.

Every significant change needs host sanitizer tests, actual ARM linker
totals and relevant mGBA tests. Capture exact ROM/ELF/commit identifiers
and preserve test evidence. A source audit, host simulation, native render,
and real hardware performance are distinct claims.

Remaining design phases after the above: geography/tile refinement (preserve
legacy seeds); durable player/creature relationships; species-assisted
transport; compact deterministic persistence within SRAM; civilization
and progression only after core ecology is stable.
