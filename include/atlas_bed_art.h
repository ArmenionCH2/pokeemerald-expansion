#ifndef GUARD_ATLAS_BED_ART_H
#define GUARD_ATLAS_BED_ART_H

/* Gen40 uses exactly the existing 36 dive-only tiles from 914..949.
 * The 512-slot secondary catalogue remains byte-identical; map loading
 * installs this alternate strip once, only for Atlas gen40 onward. */
#define ATLAS_BED40_FIRST_TILE 914
#define ATLAS_BED40_TILE_COUNT 36
extern const u16 gAtlasBedWords40[ATLAS_BED40_TILE_COUNT];
extern const u32 gAtlasBedTiles40[ATLAS_BED40_TILE_COUNT*8];
/* Exact original Underwater BG palettes 6..11. Never active on surface. */
#define ATLAS_BED40_FIRST_PALETTE 6
#define ATLAS_BED40_PALETTE_COUNT 6
extern const u16 gAtlasUnderwaterPalettes40[ATLAS_BED40_PALETTE_COUNT*16];

enum AtlasBedArt40
{
    ATLAS_BED40_SAND=0,
    ATLAS_BED40_SILT=4,
    ATLAS_BED40_STONE=8,
    ATLAS_BED40_SHELF=12,
    ATLAS_BED40_REEF_EDGE=16,
    ATLAS_BED40_BOULDER=20,
    ATLAS_BED40_KELP=24,
    ATLAS_BED40_CORAL=28,
    ATLAS_BED40_REEF_CORE=32
};
#endif
