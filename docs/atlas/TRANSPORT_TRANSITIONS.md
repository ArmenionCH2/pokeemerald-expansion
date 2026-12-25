# Transportation transitions: native ramps, water carrying and next domains

Historical design baseline: master 7b02196c. The shared property-driven
transport and extended ground excursions are in [TRANSPORTATION.md](TRANSPORTATION.md).
The ramp, surface-water and submerged implementations extend those
excursions without changing world generation or saves. Local outdoor sky travel has its own airspace and dry landing adapter.
Amphibious boarding, cross-layer migration, self-locomotion and
long-distance spatial travel remain separate.

## Climb first: ordinary native walkable ramps

At the design baseline, `src/atlas_mount.c:GroundResult` rejected every nonzero known
grade even though `AtlasTransport_Evaluate` already distinguishes
traction failure and incline strain. `src/atlas_transport_terrain.c`
requires a ready, exact loaded tile and reads actual native grade;
`include/atlas_climb.h` currently produces only -1, 0, +1, not a
physical slope angle. Unknown and blocked cliffs are not ramps.
The native unmounted path `src/field_player_avatar.c:PlayerNotOnBikeMoving`
dispatches nonzero grade to `PlayerWalkSlowStairs` after collision.
`src/event_object_movement.c:UpdateWalkSlowStairs` moves uphill 16 pixels
over 27 updates, downhill over 16, and modifies the player's sprite Y2
as a function of travel distance. The current mount update overwrites Y2
with -12 each update, so simply allowing graded tiles would lose the
native stride offset. Dismount currently also insists on level adjacent
dry terrain (`src/atlas_wildlife.c:AtlasWildlife_EndMount`).

Generation 36 extends the native readout for unmounted traversal. The
two endpoints of a dune step must have the real dune/trough or crest
semantic tier (4/5), dry sand ownership, passable elevation-3 flags and
either a plain sand floor or a native sand ridge (435–481). The direction
is determined from the full packed geographic height, not the crest
tier or its artwork. A level verified dune step remains grade zero.
Dune fringes outside this exact two-cell domain are not verified ramps.

Ordinary tier-0–3 ground also recognizes cross-material steps on exact
native floors or material-owned borders, including the compiler-assigned
mixed-material notches. The existing four-height-unit quantization,
southern-ramp and pass gates remain authoritative; visible edges do not
authorize crossing a blocked face. Other unsupported art (including
the separate pass-floor detail IDs) keeps its existing behavior. Saved
world generations 35 and earlier retain their original grade contract.

Before the mounted-ramp increment, both mounted and wildlife movement
adapters refused nonzero native grades. Autonomous wildlife still uses that
conservative policy.
Consequently some newly classified dune paths are now conservatively
avoided by wildlife. Flat traversable regions are not proof of universal
animal or mounted mobility.

Original integration plan:

1. Retain the existing side-effect-free native collision check;
   distinguish known +/-1 ramp from verified level model. Reject unknown,
   blocked, wet and ice tiles. Pass the actual grade to the shared
   physical policy. Do not interpret traction 2 or 3 as wall traversal.
2. Use a shared native movement action receipt (e.g. grade + pace, not
   extra species conditionals) to choose the real stair stride. Initially
   use the existing 27/16 uphill/downhill action for every permitted
   ramp, preserving native frame pacing and collision. Policy pace is a
   preferred flat pace, not a measured uphill speed. Only later tune
   individual uphill cadence using verified native movement.
3. Compose the mount rider height with native climb offset using the
   current action and travelled pixels; avoid overwriting or repeatedly
   accumulating Y2. Carrier and rider remain at the same native position.
   Restore normal Y2 on dismount, interruption, and field transition.
4. Preserve the validated flat dismount transaction. Never release on
   blocked/unverified ground; allow return to a level landing first.
   Test start/stop mid-ramp, direction reversal after settlement, refused
   dismount, long streaming, and map/menu/save lifecycle.
5. Test actual controlled ramp geometry and a natural slope under one
   familiar carrier. Record accepted and denied steps, tile transitions,
   per-step completion frames, identity and collision, rider/carrier
   alignment, and restoration. Test both directions and a neighbouring
   solid cliff (must stay blocked).

Current ROM profile candidates (45kg authored rider, solid support,
open height/length, three-tile lateral clearance):

| Species | Width | Carry | Traction | Ground pace | +/-1 policy |
|---|---:|---:|---:|---:|---|
| Cyclizar | 7dm | 110kg | 1 | 4 | strain, pace 3 |
| Stantler | 7dm | 85kg | 1 | 2 | strain, pace 1 |
| Mudsdale | 13dm | 180kg | 2 | 2 | comfortable, pace 2 |
| Ursaluna | 14dm | 120kg | 2 | 2 | comfortable, pace 2 |

Cyclizar is a narrow direct-lore human carrier; Stantler is an existing
small carrier and useful native witness if already admitted. Mudsdale's
strong traction is a reviewed estimate and gives a stronger-traction
comparison; requires at least two contiguous dry tiles of lateral
clearance. Ursaluna is similar. Source
`data/atlas/transport_profiles.csv`; existing native availability is not
a guarantee of natural co-location with a particular ramp. Sneasler
traction 3 is self mobility only, not a passenger-carry profile.

## Surface-water carrying, not automatic amphibious riding

`src/atlas_swim.c:AtlasSwim_CanEnter` and
`src/event_object_movement.c:GetVanillaCollision` already allow native
player swimming on exact ready water entries; all remaining native
range/direction/camera/elevation/actor tests still apply.
`AtlasTransportTerrain_Sample` reports SWIM and DEPTH_KNOWN, but a water
tile legitimately retains its dry collision bit. That bit must not be
globally cleared; only the verified existing swimming exception applies.
Fords are a separate class (including no measured depth), not deep
water. `AtlasStream_Depth` estimates near-shore bank distance then
macro water depth; metres are gameplay proxies. Existing terrain readout
does **not** produce a water lateral corridor. Before water mounting,
extend the same bounded perpendicular stencil to verified/swimmable
water, with each cell deep enough for the carrier's draft. Reject unknown
or obstructed cells. Never claim a shore or ford has verified deep-water
clearance merely because its destination is swimmable.

The current three water carrying rows: Floatzel (8dm wide, 1m minimum
draft, 110kg capacity, pace3); Lapras (15dm, 2m, 150kg, pace2);
Mantine (22dm, 2m, 110kg, pace2). Floatzel has direct raft/rescue lore
and needs only one sufficiently clear water tile, so is the preferred
first witness. Lapras/Mantine need wider clear routes; Mantine has no
ground self ability. Floatzel and Lapras have GROUND self ability but
**neither has GROUND passenger support**. There is currently no reviewed
dual-domain GROUND+WATER carrier.

First implement boarded water-to-water motion in surface swimming
state; ordinary swimmer approaches adjacent calm aquatic carrier, earns
exact identity consent, and boards only if both rider and carrier are
settled in verified water. Preserve ordinary swim collision; do not
call a general collision-bypass. Block a carrier from entering dry land,
ford, ice, cave, dive, or unknown depth. Keep the player able to swim
after dismount. Aquatic dismount must use original resident identity,
same-layer admitted aquatic native position, vacant adjacent verified
water, resource reservation and no partial release on failure. Player
swim art currently overwrites the rider's sprite tiles independent of
mount state (`AtlasSwim_Update`); explicitly own mounted presentation,
restore ordinary swim art and stroke/dive bookkeeping after unmount,
and prohibit diving while mounted. Do not merely substitute a faster
animation and label it mounted swimming.

Shore transition comes after water-to-water proof: allow an ordinary
swimmer to approach a raft-like carrier from shore through existing
swim movement, then board, travel, dismount into safe water and walk
ashore. An explicit future beach-side boarding or disembarking
transaction may shift the player by one normal checked cardinal step;
it must preserve orientation, occupancy and exact identity and refuse
invalid terrain without repositioning either participant. No automatic
land-to-water carrier switch from current reviewed data.

### Surface-water integration audit (Gen54)

The existing pin/excursion ownership is surface-layer and medium-agnostic.
It can retain the exact same individual across streaming. Do not create a
second aquatic ownership system. Floatzel has an authored 8dm body width,
1m draft, 110kg passenger capacity and pace 3, with a native 32x32
overworld sprite. Prior presentation receipts prove a compatible actor
sheet, not a natural water ride.

* Read both wet endpoints and the perpendicular ready-water stencil.
  Keep side depths as measurements rather than counts independent of
  carrier draft. Ordinary water retains its raw walk-collision bit; the
  exact native swim exception is required, not general collision bypass.
* The existing mount session has padding before its origin coordinates
  that may hold a mode without increasing its 28-byte budget. The same
  mode-aware feasibility policy should govern boarding, movement and
  release. Exact surface habitat and vacancy checks still apply.
* Ordinary A greeting on water must not steal the existing dive action
  when no eligible adjacent aquatic individual is present. R+A can
  explicitly request boarding. Preserve consent for the exact resident.
* Swim presentation runs before the mount update, after native animation.
  On entering water riding, restore the native trainer frame once and
  relinquish swim-frame ownership; on leaving, ordinary swim graphics
  and stroke state must resume. An active water rider cannot dive.
* Preserve the original safety contract: failed dismount retains the
  individual, sprite and rider; menu/save opens only after safe release.
  Natural Floatzel board, wet strides, forbidden dry/ford/rapids,
  identity-preserving release, normal swimming, return ashore, and cold
  Continue are the next acceptance route.

## Organically weak self locomotion

`EvaluateSelf` correctly does not require passenger capacity.
However Magikarp and Wailmer have GROUND self ability, pace1 and
traction0, and therefore currently return COMFORTABLE on dry flat open
terrain if the caller requests GROUND. This is not a validated flail:
pace1 represents a normal 16-update walk. Conversely Lapras ground
self is not evidence of passenger support. Species selection and
`AtlasBehavior_WaterStep` still enforce the native aquatic medium;
profile differences alone do not change live wildlife movement.

When a real self-motion adapter is ready, add a reviewed per-domain
efficiency/strain property (reserved byte could hold a self-only
marginal-mode bitmask, retaining the 18-byte packed ABI; leave it zero
until that integration). Avoid inferring strain from slow pace alone:
normal slow walking and awkward flailing differ. Initial candidates:
Magikarp and Wailmer dry GROUND as marginal self, not passenger eligible;
leave ordinary ground/water profiles unchanged. Physical reasons already
use all 16 bits, so document a distinct reaction/state or widen reason
storage deliberately rather than aliasing an unrelated failure. No
unreviewed 500-species mobility guesses. Keep native habitat, survival,
identity and collision authoritative. Measure a bounded flail motion
and energy/condition effects in actual native play before calling it
implemented.

Amphibious and cross-layer mount migration, autonomous self locomotion
and long-distance spatial travel remain design-only. The local
remembered [spatial carrying adapter](TRANSPORTATION.md#local-remembered-spatial-carrying-gen54-transport-increment) is separate. See [local sky carrying](TRANSPORTATION.md#local-sky-carrying-gen54-transport-increment). [Surface-water carrying](TRANSPORTATION.md#surface-water-carrying-gen54-transport-increment) and [submerged carrying](TRANSPORTATION.md#submerged-carrying-gen54-transport-increment) qualify only their own existing layer, not automatic migration.
