#ifndef GUARD_ATLAS_MOUNTAIN_ART48_H
#define GUARD_ATLAS_MOUNTAIN_ART48_H

#include "atlas_world.h"
#include "atlas_tiles.h"

/* The existing two-bit stream accent is a biome tag only on flat
 * ground. AtlasFoliage_Biome explicitly requires every low semantic
 * byte to be material << 2; no relief or pass bit. A dry, ordinary,
 * raised semantic (including real passes) can safely reuse the tag as a sampled
 * owner bit. No new stream RAM, entry bits, metatile IDs or VRAM. */
static inline bool8 AtlasMountainArt48_TagContext(u16 semantic)
{
    unsigned tier=(semantic>>4)&7;
    return !(semantic&3) && tier>=1 && tier<=3;
}
static inline u8 AtlasMountainArt48_Accent(u16 semantic,u8 biome,bool8 ordinary)
{
    if(AtlasWorld_Generation()>=48 && AtlasMountainArt48_TagContext(semantic))
        return ordinary?1:0;
    return biome==ATLAS_JUNGLE?1:biome==ATLAS_SAVANNA?2:biome==ATLAS_WETLAND?3:0;
}

enum AtlasMountainNative48
{
    ATLAS_MOUNTAIN_NW48=0x068, ATLAS_MOUNTAIN_N48=0x069, ATLAS_MOUNTAIN_NE48=0x06A,
    ATLAS_MOUNTAIN_W48=0x070, ATLAS_MOUNTAIN_TOP48=0x071, ATLAS_MOUNTAIN_E48=0x072,
    ATLAS_MOUNTAIN_WHEEL48=0x078, ATLAS_MOUNTAIN_SINGLE48=0x079, ATLAS_MOUNTAIN_EHEEL48=0x07A,
    ATLAS_MOUNTAIN_WTURN48=0x07B, ATLAS_MOUNTAIN_CREST48=0x07C, ATLAS_MOUNTAIN_ETURN48=0x07D,
    ATLAS_MOUNTAIN_FOOT48=0x091, ATLAS_MOUNTAIN_BODY48=0x0A9,
    ATLAS_MOUNTAIN_NATIVE_FLOOR48=255
};
struct AtlasMountainNeighbor48
{
    u16 entry,semantic;
    bool8 ordinary;
};
struct AtlasMountainArt48
{
    u16 native;
    u8 faceMaterial,floorMaterial;
};
bool8 AtlasStream_MountainArt48(const u16 *map,s32 x,s32 y,u16 id,struct AtlasMountainArt48 *art);
bool8 AtlasStream_MountainCrown48(const u16 *map,s32 x,s32 y,u16 id,struct AtlasMountainArt48 *art);


static inline bool8 AtlasMountainArt48_Wall(struct AtlasMountainNeighbor48 a)
{
    return a.ordinary && AtlasMountainArt48_TagContext(a.semantic) && !(a.semantic&0x80)
        && (a.entry&0xFC00)==0x3400 && AtlasTiles_IsCliff(a.entry&1023);
}
static inline bool8 AtlasMountainArt48_Connected(struct AtlasMountainNeighbor48 a,
                                                struct AtlasMountainNeighbor48 b)
{
    if(!AtlasMountainArt48_Wall(a) || !AtlasMountainArt48_Wall(b))return FALSE;
    // Adjacent terraces can continue the same exposed face, but a large
    // height jump or two-tier gap does not prove a single connected wall.
    int difference=(a.semantic>>8)-(b.semantic>>8);
    unsigned ta=(a.semantic>>4)&7,tb=(b.semantic>>4)&7;
    return difference>=-6 && difference<=6 && ta<=tb+1 && tb<=ta+1;
}
static inline bool8 AtlasMountainArt48_Lower(struct AtlasMountainNeighbor48 a,
                                            struct AtlasMountainNeighbor48 b)
{
    // A lower surface is real and walkable. A reserved pass can be the
    // lower approach, but never create art on that pass itself.
    return !(b.semantic&3) && !(b.entry&0xC00)
        && (b.semantic>>8)<(a.semantic>>8)
        && ((b.semantic>>4)&7)<((a.semantic>>4)&7);
}
static inline u8 AtlasMountainArt48_Material(struct AtlasMountainNeighbor48 a)
{
    return (a.semantic>>2)&3;
}

/* N,E,S,W order. A south terminal is the actual lower, open cell reached
 * down a bounded uninterrupted ray of physically solid mountain face.
 * If it is not found, do not synthesize a large vertical front. Native
 * north crown and side transitions have stock shape/lighting. */
static inline bool8 AtlasMountainArt48_Select(struct AtlasMountainNeighbor48 center,
                                               const struct AtlasMountainNeighbor48 near[4],
                                               bool8 southTerminal,
                                               struct AtlasMountainArt48 *art)
{
    if(!art || !AtlasMountainArt48_Wall(center))return FALSE;
    bool8 lowerN=AtlasMountainArt48_Lower(center,near[0]);
    bool8 lowerE=AtlasMountainArt48_Lower(center,near[1]);
    bool8 lowerS=AtlasMountainArt48_Lower(center,near[2]);
    bool8 lowerW=AtlasMountainArt48_Lower(center,near[3]);
    bool8 north=AtlasMountainArt48_Connected(center,near[0]);
    bool8 east=AtlasMountainArt48_Connected(center,near[1]);
    bool8 west=AtlasMountainArt48_Connected(center,near[3]);
    art->faceMaterial=AtlasMountainArt48_Material(center);
    art->floorMaterial=ATLAS_MOUNTAIN_NATIVE_FLOOR48;

    // A real end of a south face uses the authored asymmetric bottom
    // terminals or solid front. A short two-row wall can be crest+foot;
    // longer connected faces include stock A9 bodies.
    if(lowerS || southTerminal)
    {
        if(lowerW && !lowerE && east)
        {
            art->floorMaterial=AtlasMountainArt48_Material(near[3]);
            art->native=lowerS?ATLAS_MOUNTAIN_WHEEL48:ATLAS_MOUNTAIN_W48;
        }
        else if(lowerE && !lowerW && west)
        {
            art->floorMaterial=AtlasMountainArt48_Material(near[1]);
            art->native=lowerS?ATLAS_MOUNTAIN_EHEEL48:ATLAS_MOUNTAIN_E48;
        }
        else if(lowerS)
            art->native=north?ATLAS_MOUNTAIN_FOOT48:ATLAS_MOUNTAIN_SINGLE48;
        else
            art->native=north?ATLAS_MOUNTAIN_BODY48:ATLAS_MOUNTAIN_CREST48;
        return TRUE;
    }
    if(lowerN)
    {
        art->floorMaterial=AtlasMountainArt48_Material(near[0]);
        art->native=(lowerW&&!lowerE)?ATLAS_MOUNTAIN_NW48:
                    (lowerE&&!lowerW)?ATLAS_MOUNTAIN_NE48:ATLAS_MOUNTAIN_N48;
        return TRUE;
    }
    // Lateral return must have the opposite real wall connection.
    if(lowerW && !lowerE && east)
    {
        art->floorMaterial=AtlasMountainArt48_Material(near[3]);
        art->native=ATLAS_MOUNTAIN_W48;
        return TRUE;
    }
    if(lowerE && !lowerW && west)
    {
        art->floorMaterial=AtlasMountainArt48_Material(near[1]);
        art->native=ATLAS_MOUNTAIN_E48;
        return TRUE;
    }
    return FALSE;
}

/* Stock MtPyre's bright 071 is a flat rock-top texture (the authored
 * maps also contain actual collision-0 071 cells). Use it as a crown
 * ONLY on real open ordinary high rock/snow with adjacent established
 * plateau support. A genuine reserved route on the same high platform
 * may retain the same crown; its normal grade overlay remains visible.
 * This changes the actual floor color, not collision
 * or any signed grade/vegetation overlay. */
static inline bool8 AtlasMountainArt48_CrownId(u16 id)
{
    return (id>=ATLAS_ROCK_FLOOR_FIRST && id<ATLAS_ROCK_FLOOR_FIRST+4)
        || (id>=ATLAS_NATURE_SNOW_FIRST && id<ATLAS_NATURE_SNOW_FIRST+4);
}
static inline bool8 AtlasMountainArt48_Crown(struct AtlasMountainNeighbor48 center,
                                             const struct AtlasMountainNeighbor48 near[4],
                                             struct AtlasMountainArt48 *art)
{
    unsigned id=center.entry&1023,tier=(center.semantic>>4)&7;
    unsigned material=AtlasMountainArt48_Material(center),support=0;
    if(!art || !center.ordinary || !AtlasMountainArt48_TagContext(center.semantic)
       || tier<2 || (center.entry&0xC00) || !AtlasMountainArt48_CrownId(id)
       || material!=(id<512?2:3))return FALSE;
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

/* Reuse the loaded native General faces and existing Atlas rock/snow
 * palette ramps. Stock opaque role uses both native planes as-is.
 * Transparent source side/heel/crown roles retain exact foreground
 * glyphs, but the lower plane tracks the actual adjacent dry material. */
static inline void AtlasMountainArt48_Words(const struct AtlasMountainArt48 *art,
                                             const u16 *general,const u16 *primary,
                                             const u16 *nature,u16 out[8])
{
    const u16 *native=general+art->native*8;
    unsigned bank=art->faceMaterial==2?8:art->faceMaterial==3?9:3;
    const u16 *lower=native;
    if(art->floorMaterial<4)
    {
        unsigned id=art->floorMaterial==0?ATLAS_NATURE_GRASS_FIRST:
                    art->floorMaterial==1?ATLAS_NATURE_SAND_FIRST:
                    art->floorMaterial==2?ATLAS_ROCK_FLOOR_FIRST:ATLAS_NATURE_SNOW_FIRST;
        lower=id<512?primary+id*8:nature+(id-512)*8;
    }
    for(unsigned q=0;q<8;q++)
    {
        u16 w=q<4?lower[q]:native[q];
        // Only native stone words use the material face palette; actual
        // lower grass/sand/snow words already have their own palette.
        if((q>=4 || lower==native) && (w>>12)==3)
            w=(w&0x0FFF)|(bank<<12);
        out[q]=w;
    }
}
#endif
