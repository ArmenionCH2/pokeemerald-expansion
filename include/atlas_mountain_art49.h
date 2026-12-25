#ifndef GUARD_ATLAS_MOUNTAIN_ART49_H
#define GUARD_ATLAS_MOUNTAIN_ART49_H

#include "atlas_mountain_art48.h"
#include "atlas_climb.h"

/* Keep the complete native rounded material edge, including its
 * precomposed mixed-color corner quadrants and diagonal notch overlay.
 * Only its genuine, fully interior rock/snow lower quadrants can share
 * the bright native mountain crown. Reuse all current graphic IDs and
 * palette banks; no separate border stencil, no runtime pixel conversion. */
enum { ATLAS_MOUNTAIN_CROWN_FLOOR49=0x80 };

static inline bool8 AtlasMountainArt49_CrownId(u16 id)
{
    if(AtlasMountainArt48_CrownId(id))return TRUE;
    if(id>=512)return FALSE;
    // Existing exact material-border admission, including scattered pair
    // notch IDs. Not a loose range that could accidentally admit a tree,
    // pond, cave doorway, or a collision-bearing prop.
    u16 entry=PACK_ELEVATION(3)|id;
    return AtlasClimb_OrdinaryCell(entry,2<<2) || AtlasClimb_OrdinaryCell(entry,3<<2);
}

static inline const u16 *AtlasMountainArt49_MaterialFloor(unsigned material,
                                                        const u16 *primary,const u16 *nature)
{
    return material==2?primary+ATLAS_ROCK_FLOOR_FIRST*8:
        nature+(ATLAS_NATURE_SNOW_FIRST-512)*8;
}
static inline unsigned AtlasMountainArt49_InteriorMask(u16 id,unsigned material,
                                                        const u16 *primary,const u16 *nature)
{
    if(id>=1024 || (material!=2 && material!=3))return 0;
    if(!AtlasClimb_OrdinaryCell(PACK_ELEVATION(3)|id,material<<2))return 0;
    if(AtlasMountainArt48_CrownId(id))return 15;
    const u16 *base=id<512?primary+id*8:nature+(id-512)*8;
    const u16 *floor=AtlasMountainArt49_MaterialFloor(material,primary,nature);
    unsigned mask=0;
    for(unsigned q=0;q<4;q++)
        if(base[q]==floor[q])mask|=1u<<q;
    return mask;
}

static inline bool8 AtlasMountainArt49_Crown(struct AtlasMountainNeighbor48 center,
                                              const struct AtlasMountainNeighbor48 near[4],
                                              struct AtlasMountainArt48 *art)
{
    unsigned id=center.entry&1023,tier=(center.semantic>>4)&7;
    unsigned material=AtlasMountainArt48_Material(center),support=0;
    if(!art || !center.ordinary || !AtlasMountainArt48_TagContext(center.semantic)
       || tier<2 || !AtlasClimb_OrdinaryCell(center.entry,center.semantic)
       || !AtlasMountainArt49_InteriorMask(id,material,gAtlasPrimaryMetatiles,gAtlasNatureMetatiles))
        return FALSE;
    // Identical genuine plateau support rule to the Gen48 open crown.
    // Cover and material borders themselves do not invent a height.
    for(unsigned i=0;i<4;i++)
    {
        struct AtlasMountainNeighbor48 a=near[i];
        int difference=(a.semantic>>8)-(center.semantic>>8);
        if(a.ordinary && AtlasMountainArt48_TagContext(a.semantic)
           && ((a.semantic>>4)&7)>=tier && difference>=-3 && difference<=6)
            support++;
    }
    if(support<2)return FALSE;
    art->native=ATLAS_MOUNTAIN_TOP48;
    art->faceMaterial=material;
    art->floorMaterial=ATLAS_MOUNTAIN_NATIVE_FLOOR48;
    return TRUE;
}

static inline u16 AtlasMountainArt49_CrownWord(const u16 *general,unsigned material,unsigned q)
{
    u16 w=general[ATLAS_MOUNTAIN_TOP48*8+q];
    if((w>>12)==3)w=(w&0x0FFF)|((material==2?8:9)<<12);
    return w;
}

/* Exactly preserve every mixed boundary word and source upper word,
 * including a diagonal grass/snow/sand notch overlay. A bright crown
 * may occupy the actual uniform interior of the same material border,
 * instead of leaving a whole dark old-floor hole in the high plateau. */
static inline bool8 AtlasMountainArt49_GroundWords(const struct AtlasMountainArt48 *art,u16 id,
                                                   const u16 *base,const u16 *general,
                                                   const u16 *primary,const u16 *nature,u16 out[8])
{
    unsigned material=art->faceMaterial;
    unsigned mask=AtlasMountainArt49_InteriorMask(id,material,primary,nature);
    if(!mask)return FALSE;
    for(unsigned q=0;q<8;q++)
        out[q]=q<4 && (mask&(1u<<q))?AtlasMountainArt49_CrownWord(general,material,q):base[q];
    return TRUE;
}

/* The native transparent face draws on the actual lower neighbor's
 * material. If that specific lower pure rock/snow floor also owns the
 * high connected crown, preserve its bright top beneath the existing
 * stock cliff transparency. No green/snow material is inferred. */
static inline unsigned AtlasMountainArt49_LowerDirection(u16 native)
{
    if(native==ATLAS_MOUNTAIN_W48 || native==ATLAS_MOUNTAIN_WHEEL48)return 3;
    if(native==ATLAS_MOUNTAIN_E48 || native==ATLAS_MOUNTAIN_EHEEL48)return 1;
    if(native==ATLAS_MOUNTAIN_N48 || native==ATLAS_MOUNTAIN_NW48 || native==ATLAS_MOUNTAIN_NE48)return 0;
    return 4;
}
static inline void AtlasMountainArt49_CliffWords(const struct AtlasMountainArt48 *art,
                                                 const u16 *general,const u16 *primary,
                                                 const u16 *nature,u16 out[8])
{
    if(art->floorMaterial!=(ATLAS_MOUNTAIN_CROWN_FLOOR49|2)
       && art->floorMaterial!=(ATLAS_MOUNTAIN_CROWN_FLOOR49|3))
    {
        AtlasMountainArt48_Words(art,general,primary,nature,out);
        return;
    }
    struct AtlasMountainArt48 plain=*art;
    plain.floorMaterial&=3;
    AtlasMountainArt48_Words(&plain,general,primary,nature,out);
    for(unsigned q=0;q<4;q++)
        out[q]=AtlasMountainArt49_CrownWord(general,plain.floorMaterial,q);
}
#endif
