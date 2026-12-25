#ifndef GUARD_ATLAS_LANDFORM_POLISH54_H
#define GUARD_ATLAS_LANDFORM_POLISH54_H

#include "atlas_mountain_art49.h"

/* Gen54: a native north-west/east cliff corner exposes two different
 * lower surfaces, not just the northern surface selected by Gen48.
 * Source General 068/06A has a fully transparent outside upper quarter
 * and an independently transparent outer lower quarter. Keep the actual
 * native stone foreground and the inside northern floor; use the ready
 * outer neighbor's material under the latter, and the ready diagonal
 * lower ground beneath the entirely transparent outside quarter.
 * Never sample generation, change physical entries, or infer terrain
 * from graphics. Unknown/missing/blocked/wet diagonal keeps old words. */
static inline bool8 AtlasLandformPolish54_LowerQuarter(
    struct AtlasMountainNeighbor48 center,
    struct AtlasMountainNeighbor48 lower, bool8 crown,
    unsigned q, const u16 *general,const u16 *primary,const u16 *nature,
    u16 out[8])
{
    if (q>=4 || !AtlasMountainArt48_Lower(center,lower)) return FALSE;
    unsigned material=AtlasMountainArt48_Material(lower);
    if (crown && (material==2 || material==3)
        && AtlasMountainArt48_CrownId(lower.entry&1023))
    {
        out[q]=AtlasMountainArt49_CrownWord(general,material,q);
        return TRUE;
    }
    unsigned id=material==0?ATLAS_NATURE_GRASS_FIRST:
                material==1?ATLAS_NATURE_SAND_FIRST:
                material==2?ATLAS_ROCK_FLOOR_FIRST:ATLAS_NATURE_SNOW_FIRST;
    const u16 *floor=id<512?primary+id*8:nature+(id-512)*8;
    out[q]=floor[q];
    return TRUE;
}

/* Called only after existing owner-aware MountainArt48/49 selection.
 * A valid same-cell READY observation is still required; only the two
 * documented native corner roles are admitted. */
static inline bool8 AtlasLandformPolish54_Apply(
    const u16 *map,s32 x,s32 y,const struct AtlasMountainArt48 *art,
    const u16 *general,const u16 *primary,const u16 *nature,u16 out[8])
{
    if (AtlasWorld_Generation()<54 || !art || !map || !out
        || (art->native!=ATLAS_MOUNTAIN_NW48 && art->native!=ATLAS_MOUNTAIN_NE48)
        || (art->floorMaterial>3 && art->floorMaterial!=(ATLAS_MOUNTAIN_CROWN_FLOOR49|2)
            && art->floorMaterial!=(ATLAS_MOUNTAIN_CROWN_FLOOR49|3)))
        return FALSE;
    const bool8 west=art->native==ATLAS_MOUNTAIN_NW48;
    const s32 dx=west?-1:1;
    struct AtlasMountainNeighbor48 center={0},north={0},side={0},corner={0};
    if (!AtlasStream_ReadLocalSemantics(map,x,y,&center.entry,&center.semantic)
        || !AtlasStream_ReadLocalSemantics(map,x,y-1,&north.entry,&north.semantic)
        || !AtlasStream_ReadLocalSemantics(map,x+dx,y,&side.entry,&side.semantic))
        return FALSE;
    /* Existing selection established ownership. Explicitly check exact
     * cliff role and collision again before composing. */
    center.ordinary=TRUE;
    if (!AtlasMountainArt48_Wall(center)
        || AtlasMountainArt48_Material(center)!=art->faceMaterial
        || !AtlasMountainArt48_Lower(center,north)
        || !AtlasMountainArt48_Lower(center,side)
        || AtlasMountainArt48_Material(north)!=(art->floorMaterial&3))
        return FALSE;
    struct AtlasMountainArt48 sideArt;
    bool8 bright=(AtlasMountainArt48_CrownId(side.entry&1023)
        && AtlasStream_MountainCrown48(map,x+dx,y,side.entry&1023,&sideArt));
    AtlasLandformPolish54_LowerQuarter(center,side,bright,west?2:3,
        general,primary,nature,out);
    if (AtlasStream_ReadLocalSemantics(map,x+dx,y-1,&corner.entry,&corner.semantic)
        && AtlasMountainArt48_Lower(center,corner))
    {
        bright=AtlasMountainArt48_CrownId(corner.entry&1023)
            && AtlasStream_MountainCrown48(map,x+dx,y-1,corner.entry&1023,&sideArt);
        AtlasLandformPolish54_LowerQuarter(center,corner,bright,west?0:1,
            general,primary,nature,out);
    }
    return TRUE;
}

#endif
