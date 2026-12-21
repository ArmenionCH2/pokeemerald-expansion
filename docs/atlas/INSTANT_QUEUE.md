# AtlasGBA independent implementation queue

See the [overworld wildlife plan](WILDLIFE_PLAN.md) for how these rules fit into encounters and field battles.

**Start with I01, trust.** It is useful for several future actions, has a small
exhaustive test space and needs no live actor or map access. For a second
concurrent assignment use I02. These are proposed gameplay defaults for review,
not existing balance, live features or changes to the save format.

## Dispatch and ownership

This table is the single queue. Order within priority is top to bottom.
The lead updates it at assignment and review. Instant reports results in the
handoff and never edits this file. No row is assigned automatically.

| Rank | ID | Slug | Deliverable | State | Owner | Evidence |
|---|---|---|---|---|---|---|
| P0 | I01 | trust | Bond score after one event | READY | — | — |
| P0 | I02 | food | Offer preference | READY | — | — |
| P0 | I03 | response | Approach and fear | INTEGRATED | response | b24ec6dc, 720878 cases, Thumb 76 B. d8c46c98, mGBA --tour wildlife, original seed 117940177, current seed 2429869691, three actors at zero trust |
| P1 | I04 | remember | Individual destination memory | READY | — | — |
| P1 | I05 | command | Cooperation eligibility | READY | — | — |
| P1 | I06 | recovery | Renewable food stock | READY | — | — |
| P2 | I07 | claim | Two actors sharing one food source | INTEGRATED | response | dbd153c9, 72 valid and 1266 invalid cases, Thumb 84 B. b5acbc48, mGBA --tour forage, seed 3833228140 |
| P2 | I08 | travel | Offscreen population intent | READY | — | — |

Pick the first READY row without overlapping dirty files. Before dispatch,
record CLAIMED, a unique owner and base SHA in Evidence. One writer per slug.
Use the same master checkout and stage only named paths. No worker pushes,
branch changes, resets or shared build runs. On handoff the lead records REVIEW
and replaces Evidence with the patch or commit and test log reference. A
failed gate goes to BLOCKED with reason and owner, then READY after resolution.
Only the lead marks ACCEPTED with reviewed SHA and verification. ACCEPTED
means isolated code. Mark INTEGRATED only after the lead records the separate
engine change and emulator evidence. Recheck priorities and stale claims at
every handoff. Never silently reclaim an active assignment.

**Copyable dispatch** — Implement only I01 from docs/atlas/INSTANT_QUEUE.md.
Read the common rules and the trust specification. Return the two files,
test command and results, resource report, base SHA and open risks. Leave
the queue, shared contracts and engine untouched. Substitute the assigned ID
and slug for other rows.

## Architecture and gaps

Baseline is ArmenionCH2/pokeemerald-expansion at 1bffae1e, generation 30.
The gameplay goals are in [FULL_PLAN.md](FULL_PLAN.md), sections 2, 6 and
8–12. Findings are scoped to the live Atlas path.

| Existing boundary and evidence | Missing capability | Responsibility |
|---|---|---|
| src/atlas_creation.c starts atlas_plan.c. atlas_terrain.c samples cells. atlas_tiles.c and atlas_stream.c resolve and cache visuals. | Complete mixed terrain, traversal reachability, camera scale, persistent edits | Lead only, active work |
| src/atlas_cave.c carves one 20×20 area. atlas_water.c and atlas_climate.c provide geographic context. | Linked cave layers, underwater travel, terrain-aware routing | Lead only |
| src/atlas_pokemon.c selects candidates. AtlasWildlife_Tick in src/atlas_wildlife.c admits transient actors through the admission, spawn and runtime modules. | Per-individual attitude, food preference and cooperation | I01–I03, I05 |
| include/atlas_actor_identity.h separates birthplace keys from reusable handles. | A creature's own visited destinations | I04, lead owns key binding |
| src/atlas_state.c tracks exploration and a saturating simulation clock. include/atlas_state.h allocates a 1,440-byte journal. atlas_weather.c models regional weather. | Persistent resources, competing for berries, population responses, full seasons | I06–I08 for decisions only. Storage, seasons and simulation cadence stay with lead |
| tools/atlas-core/sandbox.h demonstrates an offer, recall and hunger outside the game. Expansion has friendship, berries and follower infrastructure. | A transaction connecting these to Atlas actors, party and inventory | Lead only. Do not fork the sandbox or replace Expansion friendship |

Longer-term gaps including growth, reproduction, legendary identity, dormant
recovery, move effects and shared worlds stay outside this queue. They need
identity, storage or multiplayer decisions before delegation. The subsystem
catalog is a cross-fork planning aid, not a runtime registry.

## Contract applying to every package

- Create exactly `tools/atlas-rules/<slug>/rule.c` and
  `tools/atlas-rules/<slug>/test.c`. Modify no existing file. The slug comes
  from the queue. The Makefile discovers new C files under src automatically,
  so all candidates stay outside src. No edits to global headers, tests/atlas,
  tiles, actor code, save, scripts, Makefiles, other packages or either fork's
  shared subsystem catalog.
- The sole production dependency is [rules.h](../../tools/atlas-rules/rules.h).
  Include it with double quotes. Export exactly the listed function for your
  slug. Enum values start at zero in declaration order. All uint8_t parameters
  accept 0–255 unless narrowed below. Validate **all** inputs before any
  shortcut. Invalid inputs return AR_INVALID without writes. No other errors.
  Use literal fixtures for inputs that may eventually come from another rule.
  No sibling imports, callbacks, globals or assumed execution order.
- GBA target for every row is little-endian ARM7TDMI Thumb, C99, 32-bit
  integers and pointers on target. Fixed-width unsigned intermediates for
  arithmetic, signed 32-bit for negative deltas. No floating point, 64-bit
  math, RNG, clock reads, allocation, recursion, I/O, registers, DMA, IRQ,
  packed casts or writable static storage. No ABI-dependent serialization.
  O(1) bounded calls, no loops except I04. Provisional per-rule budgets
  are 1 KiB text including constants, zero data/BSS and 64 bytes maximum
  combined local stack. Keep helpers static. I06 alone may require unsigned
  32-bit division support. Report compiler helpers to the lead.
- Run from repository root with host cc and ARM GCC/binutils on PATH,
  `sh tools/atlas-rules/check.sh trust` substituting your slug. It runs a
  standalone assert-based test main with ASan/UBSan, then compiles the rule
  for Thumb and prints size, symbols and stack usage. Logs and binaries belong
  under build/atlas-rules/<slug>/. Missing tools mean unverified, never pass.
  Report numeric results and inspect the printed budgets manually. No cycle,
  frame-rate or hardware claim follows from this check.
- **Done for each row** means all listed vectors and properties pass, every
  invalid domain has a test including a conflicting early exit, repeat calls
  agree on identical inputs, the resource limits hold, git diff --check passes
  and only the two allowed files are delivered. Report the number of checks.
  The lead owns final diff review, native build, actual RAM/linker and timing
  checks, regression tests, hardware or emulator evidence and merge decisions.

## Implementation specifications

### I01 · trust

Compute one relationship update only. `ar_trust(score,event,temper)` returns
a score in 0–255. Events KIND, FEED, FAVORITE, PROTECT, HARM, WITNESS use
deltas +1,+3,+5,+8,−16,−6. STEADY uses those values. TIMID subtracts one
from positive and doubles negative deltas. BOLD adds one to positive and
halves negative deltas. Clamp after addition. No friendship writes or timers.

Test all 4,608 valid combinations against an independent signed delta table.
Check KIND at 0 TIMID → 0, HARM at 31 TIMID → 0, FAVORITE at 253 BOLD → 255,
WITNESS at 11 BOLD → 8, event 6 and temper 3 invalid. Require monotonicity
in initial score for fixed event and temperament.

### I02 · food

Classify an offer without consuming it. `ar_food(edible,favorites,kind,hunger)`
uses eight abstract food classes 0–7, bit n for class n. Favorites must be
a subset of edible. Hunger 0/1/2 means fed/hungry/starving. Refuse inedible
or fed, otherwise prefer favorites and accept other edible food. Return the
ArFood value. No item IDs, species table, bag operations or trust updates.

Test (5,4,2,1) → PREFER, (5,4,0,2) → ACCEPT, (5,4,1,2) and (5,4,2,0) →
REFUSE. Test bit 7 and empty masks. Reject kind 8, hunger 3 and (0,1,0,0).
Sweep all 256 edible masks with zero and identical favorite masks at all
eight kinds and three hunger levels. Verify starvation never overrides diet.

### I03 · response

`ar_response(trust,temper,threat,distance)` returns ArResponse for a
perceived player. Distance is already computed in Manhattan tiles, saturated
at 255. Threat 0/1/2 means calm/warning/danger. Danger always flees. Beyond
six tiles otherwise hold. For TIMID, STEADY, BOLD use approach thresholds
160,112,64 and flee radii 3,2,1 respectively. Warning adds two to the radius
and disables approach. When calm and trusted, hold at distance 0–1 and
approach at 2–6. Otherwise flee within the inclusive radius and hold outside.

Test thresholds ±1 and equality, all three radii and adjacent distances,
danger at 255, warning with max trust at distance 2, calm adjacency at
max trust, threat 3 and temper 3. Prove no warning returns APPROACH over
all trust values and distances 0–7. No movement or perception code.

### I04 · remember

Maintain a caller-owned four-place list for one individual.
`ar_remember(places,placeId)` returns the resulting count. IDs 1 through
UINT32_MAX are opaque lead-issued tokens. Zero means empty. Reject null,
zero input, count above four, zero or duplicate active entries and nonzero
unused entries. Order is most recent first. Move an existing ID to front,
otherwise prepend and discard only the oldest on overflow. Keep unused slots
zero. No timestamps, padding comparisons, byte codecs or save writes.

Use an all-zero initial record. Visits 1,2,3,4,2,5 must end [5,2,4,3].
Revisit 5 twice, insert UINT32_MAX, exercise every invalid record including
count 255, and verify fields unchanged on failure. Check guard words around
the record. Every loop bound must be at most four even for malformed input.

### I05 · command

`ar_command(trust,capabilities,command,threatened,knownDestination)` returns
1 for eligible and 0 for denied. Bits 0–3 authorize STAY, FOLLOW, RIDE,
RETURN in ArCommand order. Reject other bits, unknown commands or nonbinary
flags. Require the corresponding bit and minimum trust 32,96,160,192
respectively. Threat blocks all commands. RETURN additionally requires
knownDestination=1. Other commands ignore this flag after validation.
No destination search, follower control or ride graphics.

Test every command at threshold −1, equality and +1 with and without its bit.
Sweep the 16 masks with both flags at max trust. Verify (255,8,3,0,0) → 0,
(192,8,3,0,1) → 1, invalid command 4, mask 16 and each flag 2.

### I06 · recovery

`ar_recovery(stock,capacity,last,now,period)` projects available plant units
from a fixed snapshot in simulation seconds. Reject zero capacity, stock
above capacity, zero period or now below last. Return stock plus completed
periods capped at capacity. Compare periods with remaining space **before**
adding to avoid overflow. No mutation, incremental ticks or calendar access.
The lead owns the anchor and fractional carry between transactions.

Test (2,5,10,19,10) → 2, now 20 → 3, now 40 → 5, same-time queries,
(1,255,0,UINT32_MAX,1) → 255 and period UINT32_MAX at that endpoint → 2.
Test all four invalid cases including full stock with zero period. Sweep
now 0–1000 with last 0 and period 17 for monotonicity and saturation.

### I07 · claim

`ar_claim(eligible,firstHunger,secondHunger,tieWinner)` allocates priority
for one available berry. Bits 0 and 1 identify eligible claimants. Return
0 for none, 1 for first, 2 for second. Reject higher bits, either hunger
outside 0–2 or tieWinner outside 1–2. Exclude fed actors (0), then choose
the hungrier eligible actor, breaking equal hunger with the supplied winner.
The lead supplies stable ordering and fairness. No RNG, fights or inventory.

Exhaust all 72 valid combinations. Check (3,2,1,2) → 1, (3,2,2,2) → 2,
(1,0,2,1) → 0 and (2,2,1,1) → 2. Swap actors, mask bits and tie winner
and verify mirrored results. Test mask 4, each hunger 3 and tie 0/3.

### I08 · travel

`ar_travel(food,population,capacity,hazard,blocked)` returns a single
ArTravel intent for one offscreen population. Food is available servings,
population and capacity are counts. Reject capacity zero or flags outside
0–1. In priority order, empty or blocked → REMAIN, hazard → SEEK_SHELTER,
food below population → SEEK_FOOD, population above capacity → DISPERSE,
otherwise REMAIN. No spawning, pathfinding, relocation, deaths or time steps.

Test simultaneous hazard, scarcity and crowding with and without blocking.
Check empty population under hazard, (4,4,4,0,0) → REMAIN,
(4,5,4,0,0) → SEEK_FOOD, (5,5,4,0,0) → DISPERSE, all counts 255,
capacity 0 and each flag 2. Sweep all flag combinations over counts 0–8.

## Lead integration sequence

1. Review each rule against its own fixtures. Confirm engine headers, tags
   and numeric domains at the adapter boundary. No code is linked automatically.
2. First vertical slice is a read-only preview for an eligible visible actor.
   Validate the generation-tagged handle and spawn key before and after any
   menu. The lead supplies temperament, eligibility masks and item mapping.
   A refusal has no side effects. Map accepted/preferred to FEED/FAVORITE
   exactly once only after a successful transaction. Never write native
   friendship as a substitute for trust.
3. Before persistent effects, design and review bounded storage, versioning,
   identity and rollback. Never store sprite handles, reuse the exploration
   journal or consume flash sectors in a candidate. A known destination must
   belong to that creature. The lead validates the actual travel target.
4. Review stock competition and offscreen intent separately. The lead decides
   ownership, scheduling, replay and conflict resolution, then budgets ARM
   stack, EWRAM, ROM and frame cost. Require emulator evidence for rejection,
   success, despawn, chunk transitions and save/Continue before publishing.
