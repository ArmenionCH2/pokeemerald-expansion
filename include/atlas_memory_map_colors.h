#ifndef GUARD_ATLAS_MEMORY_MAP_COLORS_H
#define GUARD_ATLAS_MEMORY_MAP_COLORS_H

#include "atlas_tile_rules.h"
#include "atlas_spatial_footprint.h"
#include "constants/rgb.h"

/* Compact observed terrain classes; water is reserved but not collected by
 * this dry, surface-only individual Xatu footprint. The classification is
 * material/physical-art evidence, not a remotely sampled biome label. */
enum AtlasMemoryMapTerrain
{
    ATLAS_MEMORY_MAP_UNKNOWN=ATLAS_FOOTPRINT_UNKNOWN,
    ATLAS_MEMORY_MAP_WATER=ATLAS_FOOTPRINT_WATER,
    ATLAS_MEMORY_MAP_GREEN=ATLAS_FOOTPRINT_GREEN,
    ATLAS_MEMORY_MAP_SAND=ATLAS_FOOTPRINT_SAND,
    ATLAS_MEMORY_MAP_SNOW=ATLAS_FOOTPRINT_SNOW,
    ATLAS_MEMORY_MAP_ROCK=ATLAS_FOOTPRINT_ROCK,
    ATLAS_MEMORY_MAP_WOODLAND=ATLAS_FOOTPRINT_WOODED,
};

enum AtlasMemoryMapPhase
{
    ATLAS_MEMORY_MAP_FORGOTTEN=0,
    ATLAS_MEMORY_MAP_GRAY=1,
    ATLAS_MEMORY_MAP_FADED=2,
    ATLAS_MEMORY_MAP_FULL=3,
};

enum AtlasMemoryMapIndex
{
    ATLAS_MEMORY_MAP_TRANSPARENT=0,
    ATLAS_MEMORY_MAP_BLACK=1,
    ATLAS_MEMORY_MAP_TEXT=2,
    ATLAS_MEMORY_MAP_FULL_FIRST=3,
    ATLAS_MEMORY_MAP_FADED_FIRST=8,
    ATLAS_MEMORY_MAP_GRAY_INDEX=13,
    ATLAS_MEMORY_MAP_ACTOR=14,
    ATLAS_MEMORY_MAP_PIN=15,
};

/* BG index zero is transparent in the live-field window. Forgotten tiles
 * always use the opaque black index one; never show underlying world art.
 * Full classes reuse the existing player atlas's exact terrain RGB values
 * (green, sand, snow, rock, woodland), without changing its palette.
 * Faded classes retain recognizable muted colors at reduced luminance. */
static const u16 AtlasMemoryMap_Palette[16]={
    RGB_BLACK, RGB_BLACK, RGB_WHITE,
    RGB(13,20,8), RGB(24,21,10), RGB(23,26,28), RGB(17,16,13), RGB(6,14,7),
    RGB(9,13,7), RGB(15,13,8), RGB(14,15,16), RGB(11,10,9), RGB(6,9,6),
    RGB(8,8,8), RGB(4,22,25), RGB(31,18,3),
};

/* Caller MUST already have a successful, exact ready native surface
 * AtlasStream_ReadLocalSemantics receipt for the actual individual's
 * settled position. No terrain generation, sampling or remote lookup.
 * Reject non-walkable cells, unidentified art, portals, cave-only art,
 * and any water/ice: these are not dry surface footprints.
 * Wooded/reeds identifies actual foliage or marsh art; unmarked forest
 * floor indistinguishable from open ground is conservatively green. */
static inline u8 AtlasMemoryMap_Classify(u16 entry,u16 semantic)
{
    if ((entry&0xFC00)!=PACK_ELEVATION(3) || (semantic&3))
        return ATLAS_MEMORY_MAP_UNKNOWN;
    unsigned role=AtlasRules_Placement(entry);
    if (role==ATLAS_UNASSIGNED || role==ATLAS_CAVE_ONLY || role==ATLAS_PORTAL
        || role==ATLAS_WATER_SURFACE)
        return ATLAS_MEMORY_MAP_UNKNOWN;
    unsigned material=(semantic>>2)&3,id=entry&1023;
    if (material==ATLAS_SNOW) return ATLAS_MEMORY_MAP_SNOW;
    if (material==ATLAS_SAND) return ATLAS_MEMORY_MAP_SAND;
    if (material==ATLAS_ROCK || AtlasTiles_IsCliff(id)) return ATLAS_MEMORY_MAP_ROCK;
    if (role==ATLAS_CROWN || role==ATLAS_REED || role==ATLAS_ROOT ||
        (id>=ATLAS_UNDERGROWTH_FIRST&&id<ATLAS_UNDERGROWTH_FIRST+ATLAS_UNDERGROWTH_COUNT))
        return ATLAS_MEMORY_MAP_WOODLAND;
    return ATLAS_MEMORY_MAP_GREEN;
}

/* A malformed class or phase is never drawn using the UI marker colors. */
static inline u8 AtlasMemoryMap_Color(u8 terrain,u8 phase)
{
    if (terrain<ATLAS_MEMORY_MAP_GREEN || terrain>ATLAS_MEMORY_MAP_WOODLAND)
        return ATLAS_MEMORY_MAP_BLACK;
    switch(phase)
    {
    case ATLAS_MEMORY_MAP_GRAY: return ATLAS_MEMORY_MAP_GRAY_INDEX;
    case ATLAS_MEMORY_MAP_FADED: return ATLAS_MEMORY_MAP_FADED_FIRST+terrain-ATLAS_MEMORY_MAP_GREEN;
    case ATLAS_MEMORY_MAP_FULL: return ATLAS_MEMORY_MAP_FULL_FIRST+terrain-ATLAS_MEMORY_MAP_GREEN;
    default: return ATLAS_MEMORY_MAP_BLACK;
    }
}

/* Strength decays 4+: full, 3: faded, 2: faded/gray dither, 1: gray,
 * 0: remembered location absent. For a multi-pixel panel, set alternate
 * from map-pixel parity, not frame parity (no temporal flicker). */
static inline u8 AtlasMemoryMap_ColorStrength(u8 terrain,u8 strength,bool8 alternate)
{
    switch(AtlasSpatialFootprint_Phase(strength))
    {
    case ATLAS_FOOTPRINT_PHASE_FULL: return AtlasMemoryMap_Color(terrain,ATLAS_MEMORY_MAP_FULL);
    case ATLAS_FOOTPRINT_PHASE_FADED: return AtlasMemoryMap_Color(terrain,ATLAS_MEMORY_MAP_FADED);
    case ATLAS_FOOTPRINT_PHASE_DIM: return AtlasMemoryMap_Color(terrain,alternate?ATLAS_MEMORY_MAP_GRAY:ATLAS_MEMORY_MAP_FADED);
    case ATLAS_FOOTPRINT_PHASE_GRAY: return AtlasMemoryMap_Color(terrain,ATLAS_MEMORY_MAP_GRAY);
    default: return ATLAS_MEMORY_MAP_BLACK;
    }
}

#endif // GUARD_ATLAS_MEMORY_MAP_COLORS_H
