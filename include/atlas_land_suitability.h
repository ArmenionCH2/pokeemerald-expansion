#ifndef GUARD_ATLAS_LAND_SUITABILITY_H
#define GUARD_ATLAS_LAND_SUITABILITY_H

#include "atlas_world.h"
#include "atlas_plan.h"
#include "atlas_tiles.h"
#include "constants/species.h"

/* Sparse, ROM-only suitability constraints. The selector has already
 * determined that these are dry-land candidate species. A missing rule
 * preserves its existing pool's behavior. These approximate birth habitat,
 * not a continuous travel restriction or proof of an actual wild sighting. */
enum AtlasLandSuitabilityRule
{
    ATLAS_LAND_RULE_NONE,
    ATLAS_LAND_RULE_SANDY_SHORE,
    ATLAS_LAND_RULE_COOL_SHORE,
    ATLAS_LAND_RULE_CRAG,
    ATLAS_LAND_RULE_SNOWY_HIGHLAND,
    ATLAS_LAND_RULE_COOL_FOREST_OR_CRAG,
    ATLAS_LAND_RULE_WOODLAND,
    ATLAS_LAND_RULE_PEAT_WETLAND,
    ATLAS_LAND_RULE_RIVER_MARGIN
};

static inline enum AtlasLandSuitabilityRule AtlasLandSuitability_Rule(u16 species)
{
    switch(species)
    {
#define ATLAS_LAND_RULE(name,rule) case SPECIES_##name:return ATLAS_LAND_RULE_##rule;
#include "atlas_land_suitability.def"
#undef ATLAS_LAND_RULE
    default:return ATLAS_LAND_RULE_NONE;
    }
}

static inline bool8 AtlasLandSuitability_Shore(const struct AtlasCell *cell)
{
    return cell->landform==ATLAS_COAST || cell->landform==ATLAS_ROCK_COAST;
}

static inline bool8 AtlasLandSuitability_Crag(const struct AtlasCell *cell)
{
    return cell->landform==ATLAS_ROCK_COAST || cell->landform==ATLAS_CANYON
        || cell->landform==ATLAS_MESA || AtlasLandform_IsOpenHydraulicShoulder(cell->landform) || (cell->landform==ATLAS_MOUNTAIN && cell->elevation>185);
}

/* The same major biome/relief gates as native grove generation. This is
 * woodland habitat, not a demand to spawn on the tree's blocked metatiles.
 * Individual groves, ground cover and volcanic overrides are resolved
 * later by the existing native collision/medium checks. */
static inline bool8 AtlasLandSuitability_Woodland(const struct AtlasCell *cell)
{
    return (cell->biome==ATLAS_FOREST || cell->biome==ATLAS_TAIGA)
        && cell->elevation<186 && !AtlasLandSuitability_Shore(cell)
        && cell->landform!=ATLAS_SINKHOLE && cell->landform!=ATLAS_CANYON
        && cell->landform!=ATLAS_BACKSWAMP && cell->landform!=ATLAS_LEVEE
        && !AtlasLandform_IsOpenHydraulicShoulder(cell->landform);
}

static inline bool8 AtlasLandSuitability_PeatWetland(const struct AtlasCell *cell)
{
    // The native climate classifier selects TAIGA before WETLAND.
    // Saturated inland cool lowland is a proxy for a cool wetland;
    // BACKSWAMP directly describes river floodplain relief. This does
    // not assert that the coarse world generator has a peat soil tile.
    return !AtlasLandSuitability_Shore(cell)
        && (cell->landform==ATLAS_BACKSWAMP
         || (cell->moisture>160 && (cell->biome==ATLAS_WETLAND
          || (cell->biome==ATLAS_TAIGA && cell->elevation<132))));
}

/* Native dry floodplain relief or a moist incised-river corridor.
 * Neither the valley byte nor these landforms prove freshwater salinity,
 * exact water adjacency or all possible lake shores. */
static inline bool8 AtlasLandSuitability_RiverMargin(const struct AtlasCell *cell)
{
    return !AtlasLandSuitability_Shore(cell)
        && (cell->landform==ATLAS_BACKSWAMP || cell->landform==ATLAS_LEVEE
         || (cell->valley!=255 && cell->moisture>160));
}

static inline bool8 AtlasLandSuitability_Allows(u16 species,const struct AtlasCell *cell)
{
    if(!cell || species==SPECIES_NONE || cell->waterform!=ATLAS_DRY
        || cell->biome==ATLAS_OCEAN || cell->biome>ATLAS_WETLAND || (cell->landform>ATLAS_KNOLL && !AtlasLandform_IsOpenHydraulicShoulder(cell->landform)))
        return FALSE;
    switch(AtlasLandSuitability_Rule(species))
    {
    case ATLAS_LAND_RULE_SANDY_SHORE:
        // AtlasTerrain_BaseTile ordinarily maps these flat coastal cells
        // to sand. Exclude wetland grass and tundra snow, rather than
        // calling landform alone "sand". A rare geographic volcanic rock
        // override is not represented by AtlasCell; actual tile checks are
        // reserved for native admission/survey, not whole-world generation.
        return cell->landform==ATLAS_COAST && cell->elevation>=ATLAS_PLAN_SEA && cell->elevation<128
            && cell->biome!=ATLAS_TUNDRA && cell->biome!=ATLAS_WETLAND;
    case ATLAS_LAND_RULE_COOL_SHORE:
        // Internal climate scale, not Celsius. Includes cold and cool
        // coastal landforms; existing tundra memberships are colder still.
        return cell->temperature<85 && AtlasLandSuitability_Shore(cell);
    case ATLAS_LAND_RULE_CRAG:
        return AtlasLandSuitability_Crag(cell);
    case ATLAS_LAND_RULE_SNOWY_HIGHLAND:
        return cell->temperature<45 && cell->biome==ATLAS_TUNDRA
            && cell->landform==ATLAS_MOUNTAIN && cell->elevation>185;
    case ATLAS_LAND_RULE_COOL_FOREST_OR_CRAG:
        // Atlas assigns ordinary FOREST only at temperature>=85.
        // Allow the cooler portion of that woodland, not a logically
        // unreachable forest branch; crags retain the previous cold gate.
        return (cell->temperature<125 && AtlasLandSuitability_Woodland(cell))
            || (cell->temperature<85 && AtlasLandSuitability_Crag(cell));
    case ATLAS_LAND_RULE_WOODLAND:
        return AtlasLandSuitability_Woodland(cell);
    case ATLAS_LAND_RULE_PEAT_WETLAND:
        return AtlasLandSuitability_PeatWetland(cell);
    case ATLAS_LAND_RULE_RIVER_MARGIN:
        return AtlasLandSuitability_RiverMargin(cell);
    default:
        return TRUE;
    }
}

/* Optional exact native tile validation for the sandy-shore family. It
 * must not trigger terrain generation in the broad selector. Admission
 * still separately checks real collision, medium and object ownership.
 * The dry sand edge and notch artwork retain sand as their center material. */
static inline bool8 AtlasLandSuitability_AllowsTile(u16 species,u16 nativeTile)
{
    if(AtlasLandSuitability_Rule(species)!=ATLAS_LAND_RULE_SANDY_SHORE)
        return TRUE;
    unsigned id=nativeTile&1023;
    return !(nativeTile&0xC00) && ((id>=ATLAS_NATURE_SAND_FIRST && id<ATLAS_NATURE_SAND_FIRST+4)
        || AtlasTiles_IsSandBorder(id));
}

#endif
