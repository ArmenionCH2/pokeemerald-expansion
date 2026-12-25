#ifndef GUARD_ATLAS_CAVE_ART_H
#define GUARD_ATLAS_CAVE_ART_H
#include "atlas_tiles.h"
#include "atlas_cave.h"
#include "atlas_world.h"
#include "atlas_vegetation.h"
#include "atlas_plan.h"
#include "constants/metatile_labels.h"

/* A real south-facing mouth substitutes a blocking cliff tile. Reconstruct
 * that cliff's material and mask for camera art only. Neither this selector
 * nor the renderer creates, relocates or opens a portal. */
static inline bool8 AtlasCaveArt_Cliff(const u16 cells[9], u16 *out)
{
    if (!cells || !out) return FALSE;
    unsigned center = cells[4], tier = (center >> 4) & 7;
    if (!tier || tier > 3 || (center & 0x80)
        || (cells[1] & 0x70) < (center & 0x70)
        || (cells[7] & 0x70) >= (center & 0x70)
        || (cells[7] & 0x70) > (cells[6] & 0x70)
        || (cells[7] & 0x70) > (cells[8] & 0x70))
        return FALSE;
    static const u8 neighbors[8] = {1,5,7,3,2,8,6,0};
    unsigned mask = 0;
    for (unsigned i = 0; i < 9; i++)
        if (cells[i] & 3) return FALSE;
    for (unsigned i = 0; i < 8; i++)
        if (((cells[neighbors[i]] >> 4) & 7) >= tier) mask |= 1 << i;
    unsigned material = (center >> 2) & 3;
    /* Same native mountain family as the surrounding cliff selector:
     * rock, snow, otherwise grass-covered stone. */
    unsigned first = material == 2 ? ATLAS_ROCK_CLIFF_FIRST
        : ATLAS_NATURE_MOUNTAIN_FIRST + (material == 3 ? 47 : 0);
    *out = first + gAtlasNatureMaskIndex[mask];
    return TRUE;
}

/* Generation38 uses the same rock mask, not an independently painted
 * obstacle. Only existing ordinary blocking mountain faces qualify. */
static inline u16 AtlasCaveArt_RockBase(u16 id)
{
    if (id >= ATLAS_NATURE_MOUNTAIN_FIRST && id < ATLAS_NATURE_MOUNTAIN_FIRST + 94)
        return ATLAS_ROCK_CLIFF_FIRST + (id - ATLAS_NATURE_MOUNTAIN_FIRST) % 47;
    return id;
}
static inline bool8 AtlasCaveArt_Shoulder(u16 entry, u16 center)
{
    unsigned tier = (center >> 4) & 7;
    unsigned id = entry & 1023;
    return tier && tier <= 3 && !(center & 0x83)
        && (entry & 0x3C00) == (PACK_ELEVATION(3) | PACK_COLLISION(1))
        && AtlasCaveArt_RockBase(id) != id;
}
static inline bool8 AtlasCaveArt_Proposal(u16 entry)
{
    entry &= 0x3FFF;
    return entry == (ATLAS_CAVE_MOUTH | PACK_ELEVATION(3) | PACK_COLLISION(1))
        || ((entry & PACK_COLLISION(2)) && !AtlasVegetation_IsTree(entry)
            && !AtlasVegetation_IsMarsh(entry) && !AtlasVegetation_IsBoulder(entry));
}
static inline bool8 AtlasCaveArt_Mouth(u16 entry, const u16 cells[9])
{
    u16 base;
    return AtlasCaveArt_Proposal(entry) && AtlasCaveArt_Cliff(cells, &base);
}
static inline u16 AtlasCaveArt_RockShoulder(u16 entry)
{
    return (entry & ~1023) | AtlasCaveArt_RockBase(entry & 1023);
}

/* Gen39's native cliff face is continuous, not an added boulder. A
 * nearby mouth column is sparse (at most one within this five-cell range).
 * Longitude is canonicalized exactly like the original proposal owner. */
static inline s32 AtlasCaveArt_ColumnOffset(s32 x)
{
    for (s32 dx=-2;dx<=2;dx++)
    {
        s32 nx=(x+dx)%ATLAS_WORLD_WIDTH;
        if (nx<0) nx+=ATLAS_WORLD_WIDTH;
        if (AtlasCave_Column(nx,gAtlasWorldSeed)==nx) return dx;
    }
    return 3;
}
static inline bool8 AtlasCaveArt_Face(u16 entry,u16 center)
{
    unsigned tier=(center>>4)&7,id=entry&1023;
    return tier && tier<=3 && !(center&0x83)
        && (entry&0x3C00)==(PACK_ELEVATION(3)|PACK_COLLISION(1))
        && ((id>=ATLAS_ROCK_CLIFF_FIRST && id<ATLAS_ROCK_CLIFF_FIRST+47)
            || (id>=ATLAS_NATURE_MOUNTAIN_FIRST && id<ATLAS_NATURE_MOUNTAIN_FIRST+94));
}
static inline bool8 AtlasCaveArt_RawFace(u16 floor,const u16 cells[9])
{
    if (AtlasVegetation_IsTree(floor))
    {
        if (!AtlasVegetation_HighlandHaloRequired49(cells[4])) return FALSE;
        // A raised crown cannot pass its same-tier 5x5 halo when this
        // very 3x3 stencil owns a real cliff. Resolve that rejected raw
        // proposal exactly as READY terrain does; a valid flat crown
        // still cannot satisfy the native solid-face predicate below.
        floor=AtlasVegetation_RejectRaised49(floor);
    }
    if (AtlasVegetation_IsMarsh(floor) || AtlasVegetation_IsBoulder(floor))
        return FALSE;
    return AtlasCaveArt_Face(AtlasTiles_Render(floor,cells),cells[4]);
}
/* Cardinal path in the span rectangle from existing blocked face (0,0)
 * to existing mouth (w-1,h-1). Only original solid cliff cells count. */
static inline bool8 AtlasCaveArt_LinkedFace(unsigned w,unsigned h,unsigned solids)
{
    if (!w || w>3 || !h || h>2) return FALSE;
    unsigned connected=solids&1;
    for (unsigned y=0;y<h;y++)
        for (unsigned x=0;x<w;x++)
        {
            unsigned at=y*w+x,bit=1u<<at;
            if (!(solids&bit)) continue;
            if ((x && (connected&(bit>>1))) || (y && (connected&(bit>>w))))
                connected|=bit;
        }
    return !!(connected&(1u<<(w*h-1)));
}

/* Reserve the same stateless lattice used by ordinary boulders. A raw
 * rejected proposal and a READY flat cell must not disagree on cap admission. */
static inline bool8 AtlasCaveArt_BoulderSlot(s32 x,s32 y)
{
    x %= ATLAS_WORLD_WIDTH;
    if (x < 0) x += ATLAS_WORLD_WIDTH;
    s32 row = AtlasTerrain_FloorDiv(y,10);
    u32 h = (u32)(x/10)*0x9E3779B1u ^ (u32)row*0x85EBCA77u ^ gAtlasWorldSeed ^ 0x424F554Cu;
    h = (h ^ (h >> 16))*0x7FEB352Du;
    h ^= h >> 15;
    return x % 10 == 2 + (s32)(h % 6) && y-row*10 == 2 + (s32)((h>>8)%6);
}
/* Gen45: a real mouth is an opening between two existing blocked cliff
 * jambs, backed by continuous raised ground. The loaded five-by-five
 * semantic halo is immutable during rendering. Raw side proposals and
 * finalized READY sides must yield the same answer; reject independent
 * boulder-lattice sites even if the ordinary boulder proposal would be
 * discarded after qualification. No new obstacle or terrain stamp. */
static inline void AtlasCaveArt_Nine45(const u16 halo[25],unsigned center,u16 cells[9])
{
    for(unsigned i=0;i<9;i++)cells[i]=halo[center-6+(i/3)*5+i%3];
}
static inline bool8 AtlasCaveArt_Jamb45(s32 x,s32 y,const u16 halo[25],
                                        unsigned at,u16 entry,bool8 ready)
{
    if(AtlasCaveArt_BoulderSlot(x,y) || (halo[at]>>8)<=164)return FALSE;
    if(ready)return AtlasCaveArt_Face(entry,halo[at]);
    u16 cells[9];AtlasCaveArt_Nine45(halo,at,cells);
    return AtlasCaveArt_RawFace(entry,cells);
}
static inline bool8 AtlasCaveArt_Frame45(s32 x,s32 y,const u16 halo[25],
                                         const u16 jambs[2],unsigned jambReadyMask)
{
    unsigned center=halo[12],tier=(center>>4)&7;
    if(!tier || tier>3 || (center&0x83) || (center>>8)<=164)return FALSE;
    u16 cells[9],base;AtlasCaveArt_Nine45(halo,12,cells);
    if(!AtlasCaveArt_Cliff(cells,&base))return FALSE;
    for(unsigned n=6;n<=8;n++)
    {
        unsigned s=halo[n];
        if((s&0x83) || ((s>>4)&7)<tier || ((s>>4)&7)>3
            || (s>>8)+3<(center>>8))return FALSE;
    }
    for(unsigned side=0;side<2;side++)
    {
        unsigned at=11+side*2,sem=halo[at];
        if(((sem>>4)&7)<tier || (sem>>8)+4<(center>>8)
            || !AtlasCaveArt_Jamb45(x+(side?1:-1),y,halo,at,jambs[side],jambReadyMask&(1u<<side)))
            return FALSE;
    }
    /* The actual southern approach remains the ordinary lower floor.
     * Reject a second descending cliff directly in front of the portal.
     * Never use vegetation art or a random boulder to form the arch.
     * At positive tier and >164 no tree can survive the native footprint
     * check; at tier zero the original pure grove clearance is conservative.
     * A second dry same-tier row gives a credible straight approach;
     * actual GEO landing separately verifies its whole walking patch. */
    unsigned first=halo[17],second=halo[22];
    if(((first|second)&3) || (first>>8)<=164 || (second>>8)<=164
        || ((first>>4)&7)!=((second>>4)&7)
        || ((first>>8)>(second>>8)+4) || ((second>>8)>(first>>8)+4)
        || AtlasCaveArt_BoulderSlot(x,y+1))
        return FALSE;
    if(!(first&0x70) && !AtlasTerrain_GroveClearance(x,y+1))return FALSE;
    AtlasCaveArt_Nine45(halo,17,cells);
    return !(AtlasTiles_Render(PACK_ELEVATION(3)|ATLAS_ROCK_FLOOR_FIRST,cells)&0xC00);
}
/* Actual optional roof: use only an existing blocked northern contour, not
 * a walkable highland. Another potential south-facing cave above the mouth
 * is excluded before either raw/READY tile resolution, keeping a stable
 * decision even on a shared streamed frontier. */
static inline bool8 AtlasCaveArt_Roof45(s32 x,s32 y,const u16 halo[25],u16 north,bool8 ready)
{
    u16 cells[9],base;AtlasCaveArt_Nine45(halo,7,cells);
    if(AtlasCaveArt_Cliff(cells,&base))return FALSE;
    return AtlasCaveArt_Jamb45(x,y-1,halo,7,north,ready);
}

static inline bool8 AtlasCaveArt_CapCandidate(u16 entry,u16 center)
{
    unsigned tier=(center>>4)&7,id=entry&1023;
    return tier && tier<=3 && !(center&0x83) && (center>>8)>164
        && (entry&0x3c00)==PACK_ELEVATION(3)
        && !AtlasVegetation_IsTree(entry) && !AtlasVegetation_IsMarsh(entry)
        && !AtlasVegetation_IsBoulder(entry) && id!=METATILE_General_TallGrass
        && !(id>=ATLAS_NATURE_PASS_FIRST && id<ATLAS_NATURE_PASS_FIRST+4)
        && !(id>=ATLAS_UNDERGROWTH_FIRST && id<ATLAS_UNDERGROWTH_FIRST+2);
}
/* Optional solid cap directly north of a genuine mouth. Evaluate the
 * unchanged semantic geometry, not nearby READY artwork. A ring of actual
 * ordinary walking cells connects every original cardinal route around
 * the cap, and excludes potential independent obstacle-lattice members.
 * Trees cannot own any of these raised >164 cells (see HillFootprint). */
static inline bool8 AtlasCaveArt_Cap(s32 x,s32 y,const u16 halo[25])
{
    const u8 around[]={7,8,13,18,17,16,11,6};
    unsigned tier=(halo[12]>>4)&7,open=0;
    if (!tier || tier>3 || (halo[12]&0x83) || (halo[12]>>8)<=164) return FALSE;
    for (unsigned i=0;i<25;i++)
        if ((halo[i]&3) || (halo[i]>>8)<=164) return FALSE;
    for (unsigned i=0;i<8;i++)
    {
        unsigned p=around[i],t=(halo[p]>>4)&7;
        if (AtlasCaveArt_BoulderSlot(x+(s32)(p%5)-2,y+(s32)(p/5)-2)) return FALSE;
        u16 cells[9];
        for (unsigned k=0;k<9;k++) cells[k]=halo[p-6+(k/3)*5+k%3];
        // The south position is the existing blocked mouth.
        if (i==4) continue;
        // Pass reservations are never obstructed. A nonordinary neighbor
        // could connect to a different traversal mode, so refuse it.
        if (!t || t>3 || (halo[p]&0x80)) return FALSE;
        u16 base=AtlasTiles_Render(PACK_ELEVATION(3)|ATLAS_ROCK_FLOOR_FIRST,cells);
        if (base&0xC00) continue;
        if (t!=tier) return FALSE;
        open|=1<<i;
    }
    if (AtlasCaveArt_BoulderSlot(x,y)) return FALSE;
    unsigned routes=open&0x45; // north/east/west; south already blocked
    if (!(routes&1) || !(routes&(routes-1))) return FALSE;
    unsigned connected=1;
    for (unsigned i=0;i<8;i++)
        connected|=((connected<<1)|(connected>>1)|(connected>>7)|(connected<<7))&open;
    return (connected&routes)==routes;
}

/* Gen45 promoted crown: a native blocked rock face, not the old
 * standalone boulder. The backing land was already raised and exposed
 * stone; no new height, material semantic, or saved state is manufactured. */
static inline u16 AtlasCaveArt_CrownEntry45(void)
{
    return PACK_METATILE(ATLAS_ROCK_CLIFF_FIRST+gAtlasNatureMaskIndex[4])
        | PACK_COLLISION(1) | PACK_ELEVATION(3);
}
/* Reuse the original cap's bypass certificate, then independently require
 * every original cardinal route to be connected by actual neighboring
 * same-grade cells. A four-unit bound is the native ordinary walking
 * contour limit used by the corresponding terrain acceptance contracts. */
static inline bool8 AtlasCaveArt_Crown45(s32 x,s32 y,const u16 halo[25],
                                         u16 entry,bool8 ready)
{
    if((halo[12]&12)!=8 || !AtlasCaveArt_Cap(x,y,halo))return FALSE;
    u16 cells[9];AtlasCaveArt_Nine45(halo,12,cells);
    if(AtlasTiles_Render(PACK_ELEVATION(3)|ATLAS_ROCK_FLOOR_FIRST,cells)&0xc00)
        return FALSE; // A natural solid roof is a separate, unchanged role.
    if(!ready)
    {
        if(AtlasVegetation_IsTree(entry) || AtlasVegetation_IsMarsh(entry)
            || AtlasVegetation_IsBoulder(entry))return FALSE;
        entry=AtlasTiles_Render(entry&~PACK_COLLISION(2),cells);
    }
    if(entry!=AtlasCaveArt_CrownEntry45() && !AtlasCaveArt_CapCandidate(entry,halo[12]))
        return FALSE;
    const u8 ring[]={7,8,13,18,17,16,11,6};
    unsigned open=0;
    for(unsigned i=0;i<8;i++)
    {
        if(i==4)continue; // Southern portal already physically blocked.
        AtlasCaveArt_Nine45(halo,ring[i],cells);
        if(!(AtlasTiles_Render(PACK_ELEVATION(3)|ATLAS_ROCK_FLOOR_FIRST,cells)&0xc00))
            open|=1u<<i;
    }
    unsigned routes=open&0x45,connected=1;
    if(!(routes&1) || !(routes&(routes-1)))return FALSE;
    for(unsigned sweep=0;sweep<8;sweep++)
        for(unsigned i=0;i<8;i++)
        {
            unsigned j=(i+1)&7,a=halo[ring[i]]>>8,b=halo[ring[j]]>>8;
            if(!(open&(1u<<i)) || !(open&(1u<<j)) || a>b+4 || b>a+4)continue;
            if(connected&(1u<<i))connected|=1u<<j;
            if(connected&(1u<<j))connected|=1u<<i;
        }
    return (connected&routes)==routes;
}

/* Camera-only, bounded read of ready ring/authoritative matching mouth.
 * No resource ownership, synchronous terrain sampling or map mutation. */
bool8 AtlasStream_CaveArt(const u16 *map, s32 x, s32 y, u16 *base);
extern const u16 gAtlasCaveMouthWords[4];
extern const u16 gAtlasCaveFrameWords[4];
extern const u16 gAtlasCaveWallRimWords[4];
extern const u16 gAtlasCaveCapWords[4];
bool8 AtlasStream_CaveCapArt(const u16 *map,s32 x,s32 y);
bool8 AtlasStream_CaveRoof45(const u16 *map,s32 mouthX,s32 mouthY);

#endif
