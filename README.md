# AtlasGBA

AtlasGBA is a procedural exploration game built on Pokémon Emerald Expansion.
New worlds use broad continental cores and an Earth-like macro land/ocean balance;
Generation 6 adds latitude wind belts, cold-ocean vapor supply and rain shadows;
Generation 7 adds complete forest groves on suitable dry, flat ground;
Generation 8 adds lower continental interiors and curved uplift belts tied to
continental margins, with sea-level atmospheric exposure at coasts.
Generation 9 shapes dry riverbank floors and supplies local soil moisture from
rivers and lake-relative shorelines; inland low ground no longer implies a beach.
Generation 10 applies bounded runoff-driven regional erosion, then rebuilds
climate and drainage from the eroded heights.
Generation 11 shapes continental shelves, ocean slopes, abyssal basins and broad
submerged ridge belts, with coastal river erosion referenced to sea level.
Generation 12 warps continental outlines and their uplift frames together, and
reserves part of the same land budget for sparse oceanic islands and chains.
Generation 13 adds rare dormant volcanic cones, raised crater rims and lower
caldera floors, with native cliff terraces and a walkable radial gap.
Generation 14 adds exposed native rock ground in volcanic interiors and high
uplands, with matching cliff material and snow priority.
Generation 15 flares selected lowland river outlets toward their fitted sea
intersection, with a dedicated estuary bank inspection target.
Generation 16 exposes connected small-channel drainage down to coastal outlets,
with safe small-river inspection and corresponding atlas overlays.
Generation 17 scales dry floodplain incision and river-fed soil moisture with
channel width, with named floodplain inspection and a close soil-moisture atlas.
Generation 18 refines suitable inland reaches with deterministic, terrain-checked
local tributary creeks, creekbank names and developer inspection.
Generation 19 adds warm, dry dune fields with shared height sampling, walkable
native sand ridges, physical naming and developer inspection.
Generation 20 adds rare dry-country mesas with flat caps, warped shoulders,
native rock contours, walkable approaches and developer inspection.
Generation 21 adds smaller terrain-checked headwater tributaries feeding local
creeks, with stable joins, physical naming and developer inspection.
Generation 22 adds raised coastal uplands and seaward cliff faces, with smooth
ocean influence, native rock/snow walls and climate-appropriate ground cover.
Generation 23 adds rare wet-upland karst depressions, shared lowered floors,
native inward-facing contours and walkable approaches.
Generation 24 adds lake-safe channel incision and connected bedrock canyons,
with subdued floors, steep walls and yielding geographic inspection.
Generation 25 shapes humid lowland riverbanks into raised natural levees and
lower, wetter backswamps, with native marsh cover and geographic inspection.
Generation 26 adds terrain-checked coastal distributary channels beside suitable
lowland river mouths, retaining their parent channel and flared estuary.
Generation 27 adds screen-scale lowland hills, shared physical height variation,
native slopes with southern ramps, and complete trees on safe raised hilltops.
New games from Generation 27 onward look for a walkable riverbank with water in view,
a clear 9×9 starting area and a 25-tile path east. If the bounded search
finds no such bank, the original spawn search takes over. Existing saves
keep their positions and terrain.
Generation 28 adds animated waterfalls and rapids on downhill stretches of
south-flowing rivers and tributaries. Their locations depend on the seed.
Generation 29 opens three-tile-wide crossings through some mountain cliffs.
On page eight of the terrain inspector, choose **Mountain crossing** to find
a walkable stretch between two terraces with cliffs on both sides.
Generation 30 adds caves in south-facing mountain cliffs. Each entrance
leads to a single 20×20 underground level with connected chambers. Walk
north into the opening to enter, and into the ladder from below to exit.
Release Up after either transition before attempting to return. Saving
underground preserves your position and the return point on the surface.
Generation 31 groups tall grass into patches, staggers tree rows and favors
river starts beside a continuous stretch of water. Ground transitions and
riverbanks now favor the materials touching their visible edges.
Generation 32 adds rolling lowlands. Walk across shaded slopes in grass,
sand, rock and snow in either direction. Hold the D-pad on foot to cross a
slope. The player automatically takes a slower step uphill and dips on
landing downhill. The sharper cliff faces still block movement. Open **GEO TP** on page eight to visit lowland or wooded hills.
New games also favor riverbanks with a clear 40-tile walk east to a
3×3 clearing. When the search finds only shorter routes, it keeps the
first safe bank. Existing saves keep their positions.

Generation 33 changes the geography of new worlds. Continental margins and
uplift belts move together at quarter-node precision. The ocean floor has
more varied outer shelves and split ridge crests. Wet latitude bands retain
more moisture, while the runoff model accounts for local climate and elevation.
See [the planetary survey](docs/atlas/DEVELOPMENT.md#planetary-biome-survey)
to compare the same seed across generations.

Generation 34 gives dry uplands a local grade between the existing cliff
tiers. Exposed shoulders use rock floors and cliffs. High tundra crests
retain snow. To try a crossing in a development build, select **GEO TP**
and choose **Mountain crossing** on page eight.

Generation 35 reshapes ordinary dry uplands with a winding local relief field
for terrain tiers and continuous movement grades. Protected landforms and
macro drainage retain their original relationships. Material-matched cave
mouths use surrounding cliff art, and directed walking enters and leaves
caves without an A press.

Generation 36 refines local ground cover at climate and upper-beach
margins while retaining the geographic heights and water network. Native
ground-edge masks connect neighboring soil materials, and ordinary terrain
can contain complete, collision-bearing boulders. Dune grades use the
local ground-height difference rather than a decorative ridge tile.

Generation 37 gives south-flowing waterfall reaches a connected lip,
three descending face rows and foam below. Rapids use three smaller
descending rows. Native animated flow occupies the water underneath
its exact shoreline; hydraulic roles, not the bank texture, determine
whether water can be entered. Falls and rapids remain unsafe to swim
through.

Generation 38 gives waterfalls and rapids real rocky banks. Solid
cliff ledges flank the descending water, taper into walkable rock
shoulders, and leave the lower pool accessible. Cave entrances have
a shaded stone arch and matching surrounding rock faces, with the
existing walk-in/cave-return contract retained.

Generation 39 joins waterfalls and rapids to continuous, collision-bearing
cliff escarpments instead of isolated stone formations. Waterfall water uses
the original Emerald blue palette and live native horizontal foam animation.
Cave openings are cut into the connected rock face; isolated decorative
caps are no longer generated in new worlds.

Generation 40 gives the submerged layer coherent sandy, silty and rocky
seabeds with real formations, large eelgrass and kelp beds, warm-water coral,
and the original Emerald underwater depth palettes and cliff artwork.
Raised reef and rock cores obstruct
submerged movement while leaving open swimming corridors; surface swimming
and the ability to surface safely are unchanged.

Generation 41 adds compact, naturally narrow headwater waterfalls inspired by
the original Route 119 and Route 114 layouts. True connected rock walls frame a
short descending river, with the native animated lip, face and dark receiving
water. The receiving pool is swimmable; the fall itself blocks swimming.
The waterfall inspector prioritizes these compact sites where suitable
geography exists. Broad waterfalls and rapids retain their existing geography.
See [waterfall design and validation](docs/atlas/WATERFALL_NATIVE_DESIGN.md).
The surrounding shallow-water transition and broader hillside still need
visual refinement.

Generation 42 introduces terrain-first elevated river gorges. A shared,
bounded foothill height field precedes water fitting; narrow natural
headwaters can retain their surrounding raised land, instead of flattening
the whole valley. Long connected rock walls, lower walkable shelves and
real graded ramps form the landscape independently of a waterfall.
Try **Elevated river gorge** on page nine of GEO TP. It verifies a safe
lower landing and actual accessible uphill path. Compact waterfall
stamps on unsupported lowland terrain are no longer created in new
worlds; the broad waterfall inspection remains. Terrain-defined compact
fall outlets are the next step, not a feature of this release.
See [terrain-first design and validation](docs/atlas/TERRAIN_FIRST_WATERFALL_DESIGN.md).

Generation 43 adds actual terrain-defined elevated waterfall outlets. An
independent bedrock ledge supports the drop; a short aligned river throat
joins its natural upstream and receiving channels. The surrounding cliffs,
walkable shelves and graded ramp are physical terrain. Try **Elevated
waterfall** on page ten of GEO TP (or press Up at the first entry).
This rare feature can be absent in a world or a bounded search. Existing
waterfall and gorge inspection entries remain available.

Generation 44 refines those outlets with asymmetric rock returns,
a widened swimmable receiving basin, no stepping-stone ford in the
plunge pool, and connected native Emerald cliff and water edges.
The same **Elevated waterfall** inspection finds qualified terrain,
with a safe viewing shelf and a real walkable uphill ramp.

Generation 45 refines cave placement and cliff framing. A new cave
requires connected real rock jambs and a raised backing surface. Where
the plateau supports an independently verified walking detour, a
single connected solid rock crown enables the taller native cave arch
with rounded corners. Otherwise the compact doorway remains. Select
**Cave** in GEO TP; walk into it normally without pressing A.

Generation 46 expands the underwater layer with physically connected
reef and rock ridges, natural sediment and seaweed clearings, and
native Emerald directional cliff faces, bright plateaux and deep-sea
colors. The diver keeps a readable avatar and its existing breath
gauge; native underwater bubbles replace surface weather while
submerged. Surface weather, swimming, existing save behavior and
separate wildlife layers remain intact.

Generation 47 refines deep marine ridge shoulders and abyssal channels
using the existing native underwater artwork. In a development build, choose
**Deep ocean trench** on page ten of GEO TP to visit actual deep offshore
water, then press A to dive. GEO Return retraces the previous inspection
location. This is a terrain inspector destination, not ordinary travel.

Generation 48 reshapes ordinary dry highlands into broader, winding
mountain ridges with connected native rock crowns, visible cliff faces and
real graded trails. Macro geography, waterways and dedicated landforms retain
their existing terrain rules. Try **Mountain** or **Mountain crossing** in
GEO TP to inspect and climb the new terrain.

Generation 49 gives ordinary mountain slopes and terraces climate-dependent
green vegetation, exposed rock and alpine snow. Complete native trees grow
only where their footprints fit actual safe terraces; rock and snow lines
retain their native transitions and physical cliffs. The previous mountain
geography and climbing routes remain intact.

Generation 50 improves surface water presentation without changing water
depth, flow or walkability: genuine rapids use native blue southward-current
animation with softened contact rows; simple sandy marine banks use animated
Emerald edges, mixed banks match their actual adjacent terrain, and lake/sea
depth boundaries use supported native corner and edge motifs.

Generation 51 curves ordinary low marine shores into real beaches, coves
and headlands with locally varying sand-to-green transitions. These are
deterministic physical coastlines, not water or cliff decorations. Existing
river mouths, lakes, high rock coasts and special terrain retain their
established geography.

Generation 52 narrows ordinary moist sandy beaches and grows connected
inland grassy patches with native meadow detail. A bounded transient cache
reuses exact quantized terrain samples and coast shears, avoiding the
expensive repeated terrain probes that exceeded hardware timing in Gen51.
Dry deserts, wetland margins, cold and protected coasts retain their
existing rules; the actual land, water and traversal geometry is unchanged.

Generation 53 adds naturally clustered stands and clearings on ordinary
woodland flats, sparse complete trees on sufficiently moist green inland
beaches, and richer native shrubs and woodland-floor details. Whole
native crowns remain physically solid, with clear lattice passages and
validated local coastal bypasses. Older raised/cliff terrain and existing
boulder placement retain their released rules.

Generation 54 connects complete native tree crowns into woodland stands,
with open two-cell lanes between stand blocks and a protected meadow
boulder envelope. Climate-driven ground vegetation blends eligible
ordinary forest, grassland and savanna floors without reclassifying
habitats. Selected rounded sand shoreline corners use stock animated
native shapes, and mixed-material mountain corners use actual adjacent
lower ground beneath the native cliff foreground.

Existing generation-3 through generation-53 worlds keep their original
geography and walkability. They also show the new slope shading and the
latitude-dependent mix of warm and cool foliage.
On the Atlas surface, walk into ordinary river, lake or sea water to swim.
Use the D-pad to paddle, hold **B** to swim faster and release the D-pad
to tread water. Entering or leaving water takes a walking step. Step onto a clear
bank to walk again. Ice, rapids and waterfalls remain blocked. You can
save while swimming and Continue in the water.

Press **A** in open water at least three meters deep to dive. Press **A**
again to surface. On current worlds, paddle normally underwater to stretch
your air supply. Hold **B** and a direction for a harder kick: you move faster
and leave a bigger bubble trail, but cover less distance on one breath.
Holding B while still costs nothing extra. Watch the air gauge and check depth
in **Start → GEO TP**.
Try **Coast** or **Lake shore** to compare regional swimmers. Offshore
and deep ocean basins have distinct wildlife; there are cold-sea specialists
without treating cold freshwater as seawater.
The active [regional roster](docs/atlas/REGIONAL_SPECIES.md) contains 500 default
species (428 land and 72 aquatic). See [500-species expansion](docs/atlas/ROSTER_500.md). The [habitat accuracy audit](docs/atlas/HABITAT_ACCURACY.md)
distinguishes broad habitat rules from individual ecological fidelity.
The [ecological range calibration](docs/atlas/ECOLOGICAL_RANGES.md) constrains
families to overlapping seed-dependent regions, separates freshwater and marine
births, and refines reviewed shoreline and mountain habitats. Travel to different
regions to find different Pokémon; a map zoom never changes wildlife selection.
[Weighted habitat refinement](docs/atlas/HABITAT_REFINEMENT.md) adds source-reviewed
individual preferences and shared family habitats without increasing the roster or RAM.
[Specialized habitats](docs/atlas/SPECIALIZED_HABITATS.md) add actual volcanic
slopes and craters as local wildlife preferences while retaining wider ranges.
The runtime retains at most three native wildlife actors and
50 resident records; the roster count is not a simultaneous sprite count.
Surface and underwater residents have separate identities in this shared
budget. The river dive/surface/re-dive native tour verifies actual
underwater wildlife and retained resident identities. Submerged wildlife
can now eat renewable algae, plankton and benthic resources according
to its species diet; this shares the bounded resident simulation. Land
wildlife retains its berry fallback and can also seek compatible leaf/seed
and ambient invertebrate food on verified vegetation. Pokémon are never
food for other Pokémon; species hostility follows separate lore-informed
relationships, territoriality and individual behavior.
A visible resident can recognize a quiet trainer yet continue its own meal,
social interaction or wandering. [Field perception](docs/atlas/WILDLIFE_PLAN.md#playable-now)
separates a true sighting from a muffled footstep that only hints at a direction.

This repository is the development home: **ArmenionCH2/pokeemerald-expansion**.
The full game vision is [FULL_PLAN.md](docs/atlas/FULL_PLAN.md). It includes goals
beyond the current implementation; a successful build does not mean that vision
is complete.

Start with [AGENTS.md](AGENTS.md) and the [development guide](docs/atlas/DEVELOPMENT.md).
The live Atlas implementation is `src/atlas_*.c` and `include/atlas_*.h`, with small
integration hooks in Expansion's existing files. [Recovery provenance](migration/atlas/README.md)
preserves the exact original work without a second engine checkout in this repo.

```sh
python3 dev_scripts/atlas.py setup
python3 dev_scripts/atlas.py verify
python3 dev_scripts/test_atlas.py
make -j4
```

See [INSTALL.md](INSTALL.md) for native compiler dependencies and platform setup.
Build tools are compiled by Make. Use this fork when cloning, regardless of URLs
in inherited engine documentation. `make release -j4` omits Atlas developer map
access and geographic teleport tools. Neither target produces an official game.

In Atlas, face a nearby visible Pokémon and choose **START → FIELD STUDY**.
A first sighting records the species as *seen*, not caught. Returning to an
already seen species gives recognition instead. In caves, face a direction
and choose FIELD STUDY to chart only a little more of the genuinely visible
terrain; existing map notes are kept if the optional survey cannot fit. Studying empty ground shows
your species count. The count and sightings use the existing Pokédex flags
and persist when you **SAVE**. **START → SIGHTINGS** lets you revisit the
recorded species names, without unknown species, locations, or a collection
target. Select a recorded name with D-pad, L/R to page and A to open its
optional Field Notes, which offer general habitat and food clues; B returns. See [Field Study controls and verification](docs/atlas/FIELD_STUDY.md).

In Atlas: START opens the menu; WORLD MAP uses D-pad to pan, L/R to zoom,
A for pin actions, SELECT to switch discovery layers, START to center on the player
and B to return. Eight zoom scales group into World/Continent/Region/Local detail.
Unexplored terrain stays black, with coarse coastline outlines only at broad zoom.
Gray history marks indicate approximate prior exploration; four persistent pins
provide compass direction and straight-line tile distance. With an outside
destination selected, **WORLD MAP** or **SELECT** on foot (no registered item)
points back to your cave's ladder if you still remember its approach. At the
ladder, walk north; your original pin stays selected. This is a bearing,
not a path through walls. See the
[map design and verification](docs/atlas/MAP_REVAMP.md). Development
builds allow L+SELECT to toggle the admin map and START to cycle terrain, elevation,
temperature, humidity, soil moisture, drainage, weather-front, regional-relief and local-relief layers. GEO TP
in the start menu can find landforms, waters and forest/desert/tundra/wetland
locations, plus regional plateaus. Its fourth page also finds a sand/grass boundary
for inspecting native ground edges, islands for checking small landmasses, and
dunes for checking actual sand relief. The fifth page locates rounded rock/grass
and snow/grass ground borders, mesas, headwater creeks, sea cliffs and rounded rock/sand boundaries. The border artwork preserves terrain
heights and walking collision. Mesas require generation 20 or newer; headwaters require 21 and sea cliffs 22. A sixth page finds karst sinkholes in generation 23 and rounded rock/snow boundaries. Its River canyon entry requires generation 24; Backswamp and Natural levee entries require generation 25.
The sixth page also finds Coastal distributary channels in generation 26 or later worlds.
A seventh page finds flowering clearings, including separate purple/gold targets, cold sea ice and diagonal sand/grass and rock/grass inner corners. Page eight finds snow/grass inner corners, lowland hills and wooded hills. Hills require generation 27 or later. Page eight also finds safe riverbank views of waterfalls and rapids from generation 28 onward. L/R jumps between inspector pages.
In a Generation 30 or later world, open **GEO TP** and press **L** from the
first entry to reach **Cave mouth** on page nine. The inspector leaves
you two tiles south of the opening. Walk north into the cave mouth.
World Map is available underground with its own discovery layer; GEO TP becomes available again after climbing out.

For a bank-to-bank swim, open **GEO TP**, press **L** from the first
entry and move down twice to swim west or three times to swim north.
The search checks both banks and can finish without a match. While on
the route, open **World Map** to see the tile distance to each clearing.
Gold dots mark the route at the three closest zoom levels. Another
search or a restart clears the guide.

Generation 32 adds stepping stones across some narrow rivers. Walk along
the stones to stay on foot, or step into ordinary water to swim. To find
a crossing, open **GEO TP**, press **L** from the first entry, then move
down four times to **Stepping stones - walk west**. The search can finish
without a suitable crossing.

Generation 32 also adds patches of flowers on grassy riverbanks. Their
color depends on the local climate. They leave walking and climbing intact.
Look for green lily pads and gold or lavender blooms on warm rivers and
lakes near grassy banks. Swim straight through them at normal swim speed.
Look for cattails and purple irises in wetland clearings, and swimmable
kelp and coral off warm sandy coasts.
Generation 32 also scatters shells across low sand, agaves on higher sand,
blue crystals on rock and frosted sprigs on snow. These are walkable scenery.
On flat grass, look for red mushrooms and fallen twigs beside trees and
small white daisies in open clearings. All three leave walking unchanged.

To visit **Taiga grove**, press **L** from the first GEO TP entry and then
**Down** once. This search works from generation 7 onward and looks for a
clear landing with a complete pine in view. It can finish without a match.

The volcano entry finds dormant cones in generation 13 worlds. Physical location breadcrumbs name the landmass,
catchment and terrain. Rivers follow stable mainstem/tributary identities from the drainage graph.
Connected equal-level lakes, individual mesas, sinkholes and volcanic cone/caldera complexes
have seed-stable landmark names; regional plateau/valley/ridge descriptors use surrounding relief.
Groves mix two native broadleaf crowns while retaining their tree footprints.
Warm, moist forest clearings also contain walkable native leafy undergrowth.
Warm clearings also vary flower colors with soil moisture: humid sites can have
purple blossoms and moderately dry sites gold. The color variants animate with native
flower frames; mirrored plants move half a cycle apart. These visual updates work on existing saves without regenerating terrain.
Exploration uses a fixed save budget: permanent coarse history plus adaptive exact detail; older fine records can compact. Keep important destinations with pins. Unknown save formats remain rejected.
Use a fresh save for this port; back up saves from other engines/versions.

Engine documentation remains in `docs/`, [FEATURES.md](FEATURES.md),
[INSTALL.md](INSTALL.md) and [CREDITS.md](CREDITS.md). Expansion is based on
[pret/pokeemerald](https://github.com/pret/pokeemerald) and
[rh-hideout/pokeemerald-expansion](https://github.com/rh-hideout/pokeemerald-expansion).
Both are read-only sources for this project. Atlas terrain art is compiled from the original Emerald assets already present in this
Expansion checkout. See [native asset provenance](assets/atlas-native/SOURCE.md).
Original Pokémon artwork is not open-source art; existing engine/game credits apply.
