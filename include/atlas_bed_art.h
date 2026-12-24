#ifndef GUARD_ATLAS_BED_ART_H
#define GUARD_ATLAS_BED_ART_H

/* Gen40 uses exactly the existing 36 dive-only tiles from 914..949.
 * The 512-slot secondary catalogue remains byte-identical; map loading
 * installs this alternate strip once, only for Atlas gen40 onward. */
#define ATLAS_BED40_FIRST_TILE 914
#define ATLAS_BED40_TILE_COUNT 36
extern const u16 gAtlasBedWords40[ATLAS_BED40_TILE_COUNT];
extern const u32 gAtlasBedTiles40[ATLAS_BED40_TILE_COUNT*8];
/* Gen46 replaces these *same* resident slots at map load. The historical
 * Gen40 table and all surface catalogue bytes remain immutable. */
extern const u16 gAtlasBedWords46[ATLAS_BED40_TILE_COUNT];
extern const u32 gAtlasBedTiles46[ATLAS_BED40_TILE_COUNT*8];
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
/* Solid wall quadrants use native orientation, not a mirrored north lip.
 * Four cardinal neighbors (N,E,S,W) determine visible faces. At an outer
 * corner both exposed edges use the corresponding stock corner texture.
 * Diagonal contacts never turn an open cell into an apparent obstacle. */
enum AtlasBedArt46
{
    ATLAS_BED46_SAND=0, ATLAS_BED46_SEDIMENT=2, ATLAS_BED46_ABYSS=4,
    ATLAS_BED46_LOW_RIM=5, ATLAS_BED46_WALL_VERTICAL=8,
    ATLAS_BED46_WALL_SIDE=12, ATLAS_BED46_WALL_CORNER=16,
    ATLAS_BED46_BOULDER=20, ATLAS_BED46_WEED=24, ATLAS_BED46_CORAL=28,
    ATLAS_BED46_WALL_CORE=32
};
static inline unsigned AtlasBed46_Exposure(unsigned walls,unsigned q)
{
    unsigned vertical=(q&2)?2:0, horizontal=(q&1)?1:3;
    return (unsigned)!(walls&(1u<<vertical)) | ((unsigned)!(walls&(1u<<horizontal))<<1);
}
static inline unsigned AtlasBed46_WallGlyph(unsigned walls,unsigned q)
{
    unsigned exposure=AtlasBed46_Exposure(walls,q);
    return (exposure==1?ATLAS_BED46_WALL_VERTICAL:
            exposure==2?ATLAS_BED46_WALL_SIDE:
            exposure==3?ATLAS_BED46_WALL_CORNER:ATLAS_BED46_WALL_CORE)+q;
}
static inline unsigned AtlasBed46_FloorGlyph(unsigned substrate,unsigned q)
{
    return (substrate==0?ATLAS_BED46_SAND:ATLAS_BED46_SEDIMENT)+(q==1||q==2);
}
#endif
