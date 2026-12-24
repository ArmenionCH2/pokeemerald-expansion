# Evolutionary families and geographic range calibration

## Source of family identity

The active Atlas catalogue has **352 land species / 184 families** and
**400 total species / 211 families** (145 families represented by more than
one active species). These numbers are derived from the actual catalogue and
[Expansion's species-info family guards](../../src/data/pokemon/species_info/),
not an invented genus list.

`dev_scripts/atlas_range_families.py` walks the complete source
`P_FAMILY_*` guard structure at generation time, resolves default-form aliases
by numeric species ID, and assigns each active species the key of the first
declared species in its complete source family. This is a stable key for range
sharing, not an assertion that this is the earliest ancestral species in a
phylogenetic or geographic sense. It remains stable when the roster expands
unless the underlying family guard/source order changes. Examples:

- Pichu, Pikachu and Raichu use PICHU.
- The Nidoran female/male branches share the source Nidoran family guard
  (NIDORAN_F key).
- DEERLING resolves to the identical numeric ID of DEERLING_SPRING.
- A key can be an inactive roster member; Leafeon and Glaceon use EEVEE.

The generated [400-row family table](../../include/atlas_range_families.def)
rejects missing family assignments, ambiguous guards and duplicate active
numeric IDs. It does not perform a whole-Dex scan at runtime or introduce
resident RAM. Reproduce it with:

```sh
python3 dev_scripts/atlas_range_families.py
python3 dev_scripts/atlas_range_families.py --check --audit
```

## How family range and habitat combine

The initial range model uses twelve cyclic longitude sectors. A stable
world-seed/family hash selects a contiguous five-to-eight-sector arc, with
the same membership mask for all active family members, independent of
layer, arrival order, clock, rarity or the player's discovery journal.
This is Atlas-authored geographic variation. Sector membership does not
come from official Pokédex range maps; procedural continents and ecosystems
are not the regions of the canonical games. Common and rare stages share
the potential arc but retain separate rarity and habitat eligibility.

A shared arc does **not** prove encounter co-occurrence or physically
overlapping suitable habitats. Distinct pool assignments, terrain and
climate may keep relatives apart even within the arc, and large longitudinal
bands can span several landmasses. Farther refinement can make ranges
connectivity- and latitude-aware, use authored stage-specific extensions,
and measure coverage on real generated terrain. Do not weaken terrain
requirements merely to force family overlap or complete a roster count.
The range gate affects transient births, not existing terrain generation
or saved map geometry. It does not change diet, behavior, kinship, mobility,
instant familiarity, or initiate a predator/prey system.

## Cross-pool family audit

The 400-species baseline contained 17 cross-pool families. Nine split
between land pools, three split land from water, and five split across
aquatic pools. The current water calibration leaves sixteen cross-pool
families: **Buizel/Floatzel** now share freshwater river habitat instead of
the latter being exclusive to a cold lake. No original catalogue rows are
rewritten by this family table. The remaining split cases below are explicit
habitat-policy follow-ups, not an assumption that every split is a defect.

### Land-only: nine families

| Family and existing pools | Local source evidence and suggested calibration |
|---|---|
| Pichu (FOREST), Pikachu/Raichu (GRASSLAND) | [Pichu/Pikachu](../../src/data/pokemon/species_info/shared_dex_text.h#L15-L26) describe electrical biology, not disjoint ranges. Prioritize shared forest/open-edge eligibility. Avoid claiming the Dex explicitly mandates forest birth. |
| Rattata (GRASSLAND), Raticate (TAIGA) | [Rattata](../../src/data/pokemon/species_info/gen_1_families.h#L2110-L2191) nests broadly; [Raticate](../../src/data/pokemon/species_info/gen_1_families.h#L2193-L2360) gnaws wood/rocks and houses. Neither text supports a colder mature stage. Offer overlapping generalist grassland and wooded margins rather than exclusive taiga. |
| Poochyena (GRASSLAND), Mightyena (TAIGA) | [Poochyena/Mightyena](../../src/data/pokemon/species_info/gen_3_families.h#L929-L1080) describe pursuit, foes and pack behavior, not stage-specific cold climate. Review shared open woodland/plains; do not implement consumption or automatic parental relationships. |
| Sentret (GRASSLAND), Furret (TAIGA) | [Sentret/Furret](../../src/data/pokemon/species_info/gen_2_families.h#L860-L996) describe vigilance, social distress, hiding and agile movement; no evidence for colder evolved-only habitat. Prefer overlapping grassland/woodland edge. |
| Skwovet (GRASSLAND), Greedent (TAIGA) | [Skwovet/Greedent](../../src/data/pokemon/species_info/gen_8_families.h#L803-L941) explicitly describe berry storage, not taiga exclusivity. Prioritize shared vegetated food habitats. |
| Patrat (GRASSLAND), Watchog (SAVANNA) | [Patrat/Watchog](../../src/data/pokemon/species_info/gen_5_families.h#L864-L1000) describe sentry and nest behaviors; both are authored open-country placements. Add overlapping open habitat rather than requiring tropical specialization of Watchog. |
| Pineco (FOREST), Forretress (TAIGA) | [Pineco/Forretress](../../src/data/pokemon/species_info/gen_2_families.h#L4458-L4600) support arboreal Pineco, not mature-stage climatic isolation. Shared woodland cover is higher confidence than an exclusive cold pool; exact cover requirements need actual tree/vegetation support. |
| Crabrawler (COAST), Crabominable (TUNDRA) | [Crabominable](../../src/data/pokemon/species_info/gen_7_families.h#L1433-L1501) specifically describes evolving on a snow mountain after exposure to cold. This is plausible genuine divergence: prefer coastal/montane continuity through actual snowy highlands rather than requiring flat tundra or making Crabrawler a generic cold specialist. |
| Leafeon (FOREST), Glaceon (TUNDRA) | [Leafeon/Glaceon](../../src/data/pokemon/species_info/gen_1_families.h#L18816-L18948) describe plant-like physiology versus ice generation. Ecologically divergent Eevee evolutions are plausible; maintain separate specialist habitats while sharing a regional potential arc. |

### Land and water: three families

| Family and existing pools | Local source evidence and suggested calibration |
|---|---|
| Lotad (LAKE), Lombre/Ludicolo (WETLAND) | [Lotad/Lombre](../../src/data/pokemon/species_info/gen_3_families.h#L1871-L2011) explicitly use ponds, rivers and aquatic moss. The current surface/underwater versus land-only split is a capability approximation. Prefer joined freshwater/wet-bank geography; qualify amphibious movement before allowing mixed native media. |
| Marill (LAKE), Azurill/Azumarill (WETLAND) | [Azurill/Marill/Azumarill](../../src/data/pokemon/species_info/gen_2_families.h#L2296-L2524) describe water edges, swimming and aquatic camouflage. Azumarill's land-only approximation particularly needs aquatic review; Azurill has stronger explicit shore affinity. |
| Poliwag (LAKE), Poliwhirl/Politoed (WETLAND) | [Poliwag/Poliwhirl/Politoed](../../src/data/pokemon/species_info/gen_1_families.h#L8365-L8657) describe aquatic morphology and Poliwhirl's wet surface, but do not establish exclusive land habitats. Qualify freshwater and wet shoreline adjacency before shared multi-medium roles. |

### Water-only: five families in the previous catalogue

- **Buizel/Floatzel (previously RIVER/COLD_LAKE)** — their
  [source descriptions](../../src/data/pokemon/species_info/gen_4_families.h#L2604-L2760)
  describe competent swimmers and flotation, not an obligatory cold-lake
  adult stage. Current water calibration removes this split; it does not
  establish exact salinity and depth limits beyond the authored freshwater
  policy.
- **Carvanha/Sharpedo (RIVER/OFFSHORE_SEA)** — [Carvanha/Sharpedo](../../src/data/pokemon/species_info/gen_3_families.h#L6388-L6538)
  describe ships and a sea specialist, leaving open a freshwater/coastal
  transition rather than pure mandatory evolution migration. Preserve
  authored roles pending salinity and estuary evidence.
- **Clauncher/Clawitzer (SEA/OFFSHORE_SEA)** — [both descriptions](../../src/data/pokemon/species_info/gen_6_families.h#L4239-L4382)
  emphasize propulsion and water attacks; no specific offshore restriction.
  Shared marine depth ranges are plausible future calibration.
- **Feebas/Milotic (RIVER/LAKE)** — [Feebas/Milotic](../../src/data/pokemon/species_info/gen_3_families.h#L9028-L9176)
  describe weed-infested ponds and large-lake bottoms. Feebas's river-only
  assignment is an authored approximation; investigate pond/lake membership
  before claiming an exclusive running-water trait.
- **Finneon/Lumineon (SEA/DEEP_SEA)** — [Finneon/Lumineon](../../src/data/pokemon/species_info/gen_4_families.h#L5444-L5608)
  contrast surface-of-sea activity with the dark deep sea. This is stronger
  evidence for genuine vertical divergence; share marine geography but
  preserve distinct vertical habitat access where qualified.

## Priority for the next family overlap calibration

First qualify shared woodland/open margins for the seven non-divergent
land-only groups above (Pichu, Rattata, Poochyena, Sentret, Skwovet, Patrat,
Pineco) using broad wood/grass boundaries. Author explicit optional
memberships and habitat-specific rarity rather than automatically mirroring
all families. Next examine freshwater land/water group splits and actual
native amphibious movement, and revisit Feebas and Clauncher placement.
Retain Crabominable's snowy-mountain ecology, Eevee branch specialization
and Finneon/Lumineon vertical divergence. Re-test candidate coverage and
real native natural encounters on multiple seeds. A family hash alone
cannot solve the previously documented [habitat accuracy gaps](HABITAT_ACCURACY.md).

## Current same-tier supplemental membership pilot

The active ecology policy adds four explicitly reviewed memberships without
altering the primary catalogue or historical pool layout:

- Piplup/Prinplup/Empoleon: COAST in their original common/uncommon/rare
  tiers, in addition to TUNDRA. The existing COOL_SHORE hard gate
  (temperature below 85 and coastal/rock-coast landform) and shared
  family range still apply; they remain terrestrial native actors.
- Marill: RIVER uncommon in addition to LAKE uncommon. The
  [source description](../../src/data/pokemon/species_info/gen_2_families.h#L2373-L2445)
  supports effective swimming; [inland water encounters](../../src/data/wild_encounters.json)
  reinforce freshwater flexibility. There is no marine eligibility or
  new amphibious capability.

These are **uniform-weight** secondary members of their existing selected
rarity span, not the future weighted redesign below. The separate
[reviewed CSV](../../data/atlas/habitat_supplements.csv) and
[generated ROM arrays](../../src/data/atlas_habitat_supplements.h) leave
the original ordered primary symbols intact. Run
`python3 dev_scripts/atlas_habitat_supplements.py --check` to audit
freshness; the validator rejects non-active IDs, duplicate memberships,
medium/tier changes and water salinity/layer/cold-policy bypasses.
The active membership count is 355 land + 49 water = 404, but the
distinct roster remains **352 land + 48 water = 400**. Historical
fixtures keep their exact ordered primary tables and ignore all extras.

## Next-stage weighted multi-habitat memberships (proposal only)

Do not rewrite the historical catalogues or the current qualified selector
while this ecological-range batch is being tested. For the next batch,
use a single reviewed active overlay, e.g. `data/atlas/land_memberships.csv`:

```csv
species,habitat,weight,reason,source
PACHIRISU,TUNDRA,0,Replace unsupported treeless occurrence,gen_4_families.h:2543
PACHIRISU,FOREST,4,Tree-hole association translated to woodland,gen_4_families.h:2543
PACHIRISU,TAIGA,2,Optional wooded extension; Atlas authored,gen_4_families.h:2543
```

The examples are **unimplemented proposals**. Start from the existing
one-habitat row with weight 4. Each overlay pair replaces that species'
weight in the named pool (adds membership if absent); weight 0 removes it.
Use a small documented 1/2/4 weight vocabulary (marginal/secondary/primary).
Require one row per numeric species/pool pair, valid habitat/active land
membership, and a reason/source. Keep the current rarity tier unchanged
in this first refinement; allowing per-pool rarity could later be a
separate explicit design decision, not an accidental duplicate or
promotion. Species-level suitability rules remain hard gates, and any
per-membership suitability condition should use named, tested rule IDs
rather than free-form executable expressions.

**Generator and selector:** produce a separate active ecological table
with contiguous species-ID and small integer weight arrays indexed by
pool/tier spans. Retain the existing `sLandPools` and offsets exactly for
the historical/fixture path. In the active path filter the selected span
by geography-family mask and actual suitability first, sum only the
eligible weights, and select by deterministic weighted rank
(`existingPick % eligibleWeightTotal`, then cumulative weights). Preserve
the existing rarity roll, local dominance hash, coordinate wrap, layer
identity and empty-eligible-tier refusal. Do not retry a different rarity
or ignore a terrain gate. ROM-only membership tables and a bounded
selected-span scan are sufficient; no whole-roster scan or per-resident
RAM is needed. Initially cap span size at a reviewed small maximum (e.g.
32 entries) and measure actual ARM work; reconsider only with a measured
larger-roster requirement. With parallel `u16` IDs and `u8` weights, each
additional membership costs three ROM bytes before alignment/offsets.

### Strongest first corrections

Weights below are suggested authored design values, not quantitative
Pokédex ecology. Qualify real climate/terrain and native placement before
activating each group.

| Species/group | Proposed memberships and suitability | Source justification / limit |
|---|---|---|
| Pachirisu | FOREST 4, TAIGA 2, remove plain TUNDRA. | [Source entry](../../src/data/pokemon/species_info/gen_4_families.h#L2517-L2560) describes tree-hole food storage, not a cold-only range. Broad woodland is a safe proxy; verified nearby vegetation may later refine native placement, not spawn the animal on a blocked tree tile. |
| Ursaluna | WETLAND 4, TAIGA 1 only if verified wet/backswamp ground; remove taiga-only occurrence. | [Source entry](../../src/data/pokemon/species_info/gen_2_families.h#L6065-L6102) connects this form to swamp/peat; [evolution](../../src/data/pokemon/species_info/gen_2_families.h#L6059-L6060) also uses a peat item. Atlas has wetland/backswamp and moisture signals, but no actual peat substrate; any cool-moist preference is an authored proxy. Verify a viable wetland tier/family arc before enabling a hard predicate. |
| Pichu/Pikachu/Raichu | Keep existing primary assignments; add FOREST to the latter two and GRASSLAND to Pichu as secondary (2). | The previously cited electrical-biology descriptions do not support exclusive stage separation. Woodland/open-edge overlap is authored. |
| Rattata/Raticate, Poochyena/Mightyena, Sentret/Furret, Skwovet/Greedent | GRASSLAND 4 for all paired stages, preserve existing TAIGA adult assignment as secondary (2) only where plausible; consider FOREST 2 for berry/wood-associated members. | The cited descriptions support generalist nest, pack, woodland-edge or berry behavior, not compulsory adult migration to cold taiga. Do not broadly add tundra or copy every evolutionary stage into every biome. |
| Patrat/Watchog | GRASSLAND 4, SAVANNA 2 for a shared open-country model. | Existing source describes vigilance, not stage-specific tropical affinity. |
| Pineco/Forretress | FOREST 4, TAIGA 2; retain verified tree/woodland preference when a reliable nearby-cover signal exists. | Pineco's described arboreal behavior supports woodland. Forretress cold exclusivity is not established; forest cover is an approximation. |
| Piplup/Prinplup/Empoleon | Keep TUNDRA; evaluate future COAST weight 2 (already present unweighted in the pilot) and appropriate TAIGA shore 1 under the *existing* cool-shore hard gate. | The current pool classifier lets cold override coasts; adding reviewed memberships makes cool shores outside tundra eligible without weakening the landform requirement. See [Prinplup family](../../src/data/pokemon/species_info/gen_4_families.h#L442-L670). No aquatic role or freshwater-shore claim yet. |
| Klawf, Frigibax family | Klawf: COAST 4 + UPLAND 2 under the existing crag gate. Frigibax, Arctibax, Baxcalibur: retain cold primary, add TAIGA/FOREST 2 under current cool-forest-or-crag gate. | [Klawf](../../src/data/pokemon/species_info/gen_9_families.h#L3202-L3266) is cliff-associated; [Frigibax](../../src/data/pokemon/species_info/gen_9_families.h#L6400-L6468) uses forests/crags. Do not loosen the crag/cold predicates merely to increase encounter counts. |

Preserve genuinely distinct Crabominable mountain, Eevee branch, and
Finneon/Lumineon vertical roles. Do not transfer all freshwater
amphibians between land and water until the native movement and
admission model supports that media change.

### Acceptance gates

- Legacy 88/150/200/250/300/324/400 roster fingerprints, original
  `sLandPools` order/spans and historical fixture-mode tests remain exact;
  add a separate *active* ecology-policy fingerprint per approved
  calibration. No terrain generation or save layout bump.
- Validate aliases by numeric ID. The active union must be precisely
  the 352 reviewed terrestrial IDs, disjoint from the 48 aquatic defaults;
  membership count is **not** species count. Require no duplicate ID
  within a pool/tier, no unreasoned tier reassignment, all active species
  reachable through at least one membership, and all intended spans
  present. Update linked-table checks and the independent survey oracle
  to validate a species' permitted pool set, not to accept any dry tile.
- Add weighted-distribution tests over controlled eligible spans,
  zero-weight removal, all-ineligible refusal, rarity parity, coordinate
  seams, and family-mask parity. For each narrowed or new membership,
  record genuine compatible terrain across multiple seeds, compare
  weighted candidate density vs the original policy, and check native
  collision, layer ownership and actual movement. A synthetic membership
  alone is not evidence of natural reachability.
- Report exact ARM ROM/EWRAM/IWRAM and candidate probe/frame costs;
  retain current actor/resource budgets. If a restriction makes a
  species unobserved on all sampled qualified sites, investigate the
  membership or terrain semantics rather than silently bypassing it.
