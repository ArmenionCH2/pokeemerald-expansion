# Evolutionary families and geographic range calibration

## Source of family identity

The active Atlas catalogue has **428 land species / 216 families** and
**500 total species / 251 families** (186 families represented by more than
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

The generated [500-row family table](../../include/atlas_range_families.def)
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

## Original priorities for family overlap calibration

First qualify shared woodland/open margins for the seven non-divergent
land-only groups above (Pichu, Rattata, Poochyena, Sentret, Skwovet, Patrat,
Pineco) using broad wood/grass boundaries. Author explicit optional
memberships with relative weights rather than automatically mirroring
all families. Next examine freshwater land/water group splits and actual
native amphibious movement, and revisit Feebas and Clauncher placement.
Retain Crabominable's snowy-mountain ecology, Eevee branch specialization
and Finneon/Lumineon vertical divergence. Re-test candidate coverage and
real native natural encounters on multiple seeds. A family hash alone
cannot solve the previously documented [habitat accuracy gaps](HABITAT_ACCURACY.md).

## Earlier same-tier supplemental membership pilot

The first ecology calibration added four explicitly reviewed memberships without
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
rarity span, and the later weighted land overlay retains these memberships. The separate
[reviewed CSV](../../data/atlas/habitat_supplements.csv) and
[generated ROM arrays](../../src/data/atlas_habitat_supplements.h) leave
the original ordered primary symbols intact. Run
`python3 dev_scripts/atlas_habitat_supplements.py --check` to audit
freshness; the validator rejects non-active IDs, duplicate memberships,
medium/tier changes and water salinity/layer/cold-policy bypasses.
The pilot membership count was 355 land + 49 water = 404, but the
distinct roster remained **352 land + 48 water = 400** at that milestone. Historical
fixtures keep their exact ordered primary tables and ignore all extras.

## Weighted land membership calibration

The active ecology policy now accepts reviewed land-only overlay files
`data/atlas/land_calibration*.csv`:

```csv
species,habitat,weight,reason,source
PACHIRISU,TUNDRA,0,Remove treeless tundra placement because berry storage uses tree holes,src/data/pokemon/species_info/gen_4_families.h:2542-2546
```

Each immutable primary or earlier supplemental membership starts at weight 2.
One overlay row per canonical numeric species/pool replaces that membership's
weight, or adds a positive membership to a new pool. The allowed vocabulary
is **0 remove, 1 marginal, 2 ordinary, 4 preferred**. Rarity is inherited from
the primary catalogue; nothing promotes a rarer species into a common tier.
A removal of a nonexistent membership is an error. Each row requires cited
source evidence and a design rationale, including when the interpretation is
an authored approximation rather than canonical ecology.

The [calibration generator](../../dev_scripts/atlas_land_calibration.py)
validates numeric IDs, aliases, land-only membership, unique pairs across all
files, weight vocabulary, non-empty active tiers, the full then-352-species land
union, and combined physical span length at most 32. It emits separate ROM
arrays for sparse species/weight overrides, per-pool offsets and appended
members grouped by inherited rarity. The original primary and previous
supplement arrays retain exact contents and order; only new IDs are sorted
numerically within their pool/tier and appended. The historical fixture path
ignores the new overlay, preserving released catalogue fingerprints.

The active selector chooses the same rarity and same regional dominance
draw as before. It filters candidates by positive weight, hard local
suitability and deterministic family range, then uses that draw to select
over cumulative eligible weights. If all eligible weights are equal, rank
selection is identical to the previous uniform method. No cross-rarity
fallback, new RAM allocation, whole-Dex search or terrain generation changes.
A zero-weight row remains in the immutable primary array but is excluded from
active selection. Empty eligibility produces no birth, rather than silently
violating ecological constraints. Weights alter the chance given a selected
pool/tier, not the overall spawn rate, global abundance or guaranteed presence.

The linked ROM verifier independently checks the five new array contents
against authored records, retained the then-primary 352/48 roster and historical
fixture-mode checks, and reports active membership counts separately from
distinct species counts.

### Reviewed policy files

- [Specialist calibration](../../data/atlas/land_calibration_specialists.csv):
  Pachirisu removes treeless TUNDRA and prefers FOREST, with TAIGA ordinary;
  Ursaluna favors WETLAND and retains marginal TAIGA only where the moisture
  and lowland/backswamp hard gate permits it. Both employ source-backed
  habitat proxies, not blocked tree tiles or an invented peat substrate.
  Frigibax, Arctibax and Baxcalibur gain ordinary TAIGA and marginal
  FOREST/UPLAND while retaining cold primary membership; the woodland
  temperature threshold is bounded and crags still require cold conditions.
  Klawf gains ordinary inland UPLAND under its existing crag predicate.
- [Seven family-overlap groups](../../data/atlas/land_calibration_families.csv):
  Pichu/Pikachu/Raichu, Rattata/Raticate, Poochyena/Mightyena, Sentret/Furret,
  Skwovet/Greedent, Patrat/Watchog and Pineco/Forretress gain explicit woodland
  or open-country overlap. Historical evolved-stage taiga bias is retained
  at low relative weight where evidence does not support outright exclusion;
  see per-row native encounter and species-description citations.
- [Freshwater bank affinities](../../data/atlas/land_calibration_banks.csv):
  Corphish, Crawdaunt and Ducklett favor WETLAND with marginal historical
  COAST; Swanna favors WETLAND while retaining ordinary COAST. Bibarel and
  Lombre favor WETLAND. These are relative land pool affinities, not new
  swimming abilities or strict salinity claims.

Preserve genuinely distinct Crabominable mountain, Eevee branch, and
Finneon/Lumineon vertical roles. Do not transfer freshwater amphibians between
land and water without verified native movement/admission support. No new
Pokémon dietary or hostility interpretation follows from a habitat weight.

### Reproduction and acceptance

```sh
python3 dev_scripts/atlas_land_calibration.py
python3 dev_scripts/atlas_land_calibration.py --check
python3 tests/atlas/test_land_calibration.py
python3 dev_scripts/verify_atlas_roster.py
```

The first three operate on source; the last requires a freshly linked
production ROM and ELF. Check historical 88/150/200/250/300/324/400
fingerprints alongside weighted active selection and independent generated
terrain surveys. For narrowed or added habitat memberships, distinguish
compatible terrain and actual selector birth witnesses from natural native
encounters. See [current weighted implementation and verification](HABITAT_REFINEMENT.md)
for measured performance, coverage, native evidence and outstanding limits.
