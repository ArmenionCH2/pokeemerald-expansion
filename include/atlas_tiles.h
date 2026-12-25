#ifndef GUARD_ATLAS_TILES_H
#define GUARD_ATLAS_TILES_H
#define ATLAS_FALL_FIRST 288
#define ATLAS_RAPID_TILE 291
#define ATLAS_LOW_SAND_CLIFF_FIRST 128
#define ATLAS_LOW_SAND_CLIFF_COUNT 47
#define ATLAS_ROCK_NOTCH_FIRST 192
#define ATLAS_SNOW_NOTCH_FIRST 224
#define ATLAS_GROUND_NOTCH_COUNT 31
#define ATLAS_SAND_NOTCH_FIRST 256
#define ATLAS_SAND_NOTCH_COUNT 31
#define ATLAS_SNOW_SAND_EDGE_FIRST 322
#define ATLAS_ROCK_SNOW_EDGE_FIRST 337
#define ATLAS_ROCK_SAND_EDGE_FIRST 352
#define ATLAS_UNDERGROWTH_FIRST 367
#define ATLAS_UNDERGROWTH_COUNT 2
#define ATLAS_ALT_TREE_FIRST 369
#define ATLAS_WARM_FLOWER_FIRST 378
#define ATLAS_WARM_FLOWER_COUNT 4
#define ATLAS_BLOOM_TILE_FIRST 616
#define ATLAS_ICE_LAKE 382
#define ATLAS_ICE_SEA 383
extern const u32 gAtlasBloomAnimFrames[96]; /* Three frames, four 4bpp tiles each. */
#define ATLAS_ROCK_CLIFF_FIRST 384
#define ATLAS_ROCK_FLOOR_FIRST 431
#define ATLAS_DUNE_EDGE_FIRST 435
#define ATLAS_DUNE_EDGE_COUNT 47
#define ATLAS_ROCK_GROUND_EDGE_FIRST 482
#define ATLAS_SNOW_GROUND_EDGE_FIRST 497
#define ATLAS_MATERIAL_GROUND_EDGE_COUNT 15
#define ATLAS_NATURE_WATER_FIRST 0x200
#define ATLAS_NATURE_WATER_COUNT 375
#define ATLAS_NATURE_GRASS_FIRST 888
#define ATLAS_NATURE_SAND_FIRST 892
#define ATLAS_NATURE_SNOW_FIRST 896
#define ATLAS_NATURE_SAND_EDGE_FIRST 901
#define ATLAS_NATURE_SAND_EDGE_COUNT 14
#define ATLAS_NATURE_SAND_EDGE_NORTH 887
#define ATLAS_NATURE_MARSH_GRASS 900
#define ATLAS_MARSH_ROOT 223
#define ATLAS_NATURE_TREE_FIRST 915
#define ATLAS_NATURE_OPTION_COUNT 512
#define ATLAS_NATURE_MOUNTAIN_FIRST 924
#define ATLAS_NATURE_PASS_FIRST 1018
#define ATLAS_NATURE_PASS_COUNT 4
#define ATLAS_NATURE_FLOWER_FIRST 1022
#define ATLAS_NATURE_FLOWER_COUNT 2
struct AtlasCell;
/* Material borders read the prepared neighbor stencil. Water continues the
 * dry material rather than introducing a false green fringe. */
static inline bool8 AtlasTiles_SandEdge(u16 floor, u16 semantic)
{
    u16 id = floor & 1023;
    return !(semantic & 3) && ((semantic >> 2) & 3) == 1
        && id >= ATLAS_NATURE_SAND_FIRST && id < ATLAS_NATURE_SAND_FIRST + 4;
}
static inline bool8 AtlasTiles_GroundEdge(u16 floor,u16 semantic)
{
    u16 id=floor&1023,material=(semantic>>2)&3;
    return AtlasTiles_SandEdge(floor,semantic) || (!(semantic&3)
        && ((material==2 && id>=ATLAS_ROCK_FLOOR_FIRST && id<ATLAS_ROCK_FLOOR_FIRST+4)
         || (material==3 && id>=ATLAS_NATURE_SNOW_FIRST && id<ATLAS_NATURE_SNOW_FIRST+4)));
}
static inline bool8 AtlasTiles_IsMaterialBorder(u16 id, bool8 snow)
{
    unsigned first=snow?ATLAS_SNOW_GROUND_EDGE_FIRST:ATLAS_ROCK_GROUND_EDGE_FIRST;
    unsigned notch=snow?ATLAS_SNOW_NOTCH_FIRST:ATLAS_ROCK_NOTCH_FIRST;
    return (id>=first && id<first+ATLAS_MATERIAL_GROUND_EDGE_COUNT)
        || (id>=notch && id<notch+ATLAS_GROUND_NOTCH_COUNT);
}
static inline bool8 AtlasTiles_IsSandBorder(u16 id)
{
    return id==ATLAS_NATURE_SAND_EDGE_NORTH
        || (id>=ATLAS_NATURE_SAND_EDGE_FIRST && id<ATLAS_NATURE_SAND_EDGE_FIRST+ATLAS_NATURE_SAND_EDGE_COUNT)
        || (id>=ATLAS_SAND_NOTCH_FIRST && id<ATLAS_SAND_NOTCH_FIRST+ATLAS_SAND_NOTCH_COUNT);
}
static inline bool8 AtlasTiles_IsCliff(u16 id)
{
    return (id>=ATLAS_LOW_SAND_CLIFF_FIRST && id<ATLAS_LOW_SAND_CLIFF_FIRST+ATLAS_LOW_SAND_CLIFF_COUNT)
        || (id>=ATLAS_NATURE_MOUNTAIN_FIRST && id<ATLAS_NATURE_MOUNTAIN_FIRST+94)
        || (id>=ATLAS_ROCK_CLIFF_FIRST && id<ATLAS_ROCK_CLIFF_FIRST+47);
}
extern const u16 gAtlasPrimaryMetatiles[4096],gAtlasPrimaryAttributes[512];
extern const u32 gAtlasNatureTiles[4096];
extern const u16 gAtlasNaturePalettes[16][16];
extern const u16 gAtlasNatureMetatiles[4096], gAtlasNatureAttributes[512];
extern const u8 gAtlasNatureMaskIndex[256],gAtlasGroundNotchIndex[256],gAtlasPairNotch[93];
u16 AtlasTiles_Water(u8 mask, u8 material, u8 waterform);
u16 AtlasTiles_At(s32 x, s32 y, const struct AtlasCell *center);
u16 AtlasTerrain_BaseTile(s32 x, s32 y, const struct AtlasCell *cell, bool8 clearCover);
u16 AtlasTerrain_BaseTileMaterial49(s32 x,s32 y,const struct AtlasCell *cell,bool8 clearCover,u8 material);
void AtlasTiles_Reset(void);
void AtlasTiles_FillRow(u16 *dest, s32 x, s32 y, u16 width);
#endif
