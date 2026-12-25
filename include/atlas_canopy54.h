#ifndef GUARD_ATLAS_CANOPY54_H
#define GUARD_ATLAS_CANOPY54_H
#include "atlas_grove53.h"
#include "atlas_tiles.h"

/* Gen54 plain woodland owns eight-tile blocks, with rows and columns 0/7
 * always open. The interior can hold four adjacent, complete native crowns
 * in a 6x6 arrangement. No new tiles, allocations or geography queries. */
static inline s32 AtlasCanopy54_Div(s32 n,s32 d)
{
    return n/d-(n%d<0);
}
static inline u32 AtlasCanopy54_Hash(u32 seed,s32 bx,s32 by)
{
    u32 h=seed ^ 0x43414E50u ^ (u32)bx*0x9E3779B1u ^ (u32)by*0x85EBCA77u;
    h^=h>>16;h*=0x7FEB352Du;h^=h>>15;h*=0x846CA68Bu;
    return h^(h>>16);
}

/* Exact historical hash of the 10-tile boulder nomination. The ordinary
 * renderer can share this helper without changing any released generation. */
static inline u32 AtlasCanopy54_BoulderHash(u32 seed,s32 bx,s32 by)
{
    u32 h=(u32)bx*0x9E3779B1u ^ (u32)by*0x85EBCA77u ^ seed ^ 0x424F554Cu;
    h=(h^(h>>16))*0x7FEB352Du;h^=h>>15;
    return h;
}

/* Mirror the existing meadow boulder nomination, not its expensive terrain
 * acceptance. Every potential meadow boulder (even in a different biome)
 * retains the original exclusion clearance. No change to GroveClearance or
 * BoulderProposal is needed. The candidate's 5x5 halo lies wholly within
 * one longitudinal 8-tile block, so normalized x never crosses the seam. */
static inline bool8 AtlasCanopy54_BoulderClear(u32 seed,s32 ax,s32 ay)
{
    s32 x0=(ax-1)/10,x1=(ax+3)/10;
    s32 y0=AtlasCanopy54_Div(ay-1,10),y1=AtlasCanopy54_Div(ay+3,10);
    for(s32 by=y0;by<=y1;by++)for(s32 bx=x0;bx<=x1;bx++)
    {
        u32 h=AtlasCanopy54_BoulderHash(seed,bx,by);
        if(((h>>24)&7)>=4)continue;
        s32 x=bx*10+2+(s32)(h%6),y=by*10+2+(s32)((h>>8)%6);
        if(x>=ax-1 && x<=ax+3 && y>=ay-1 && y<=ay+3)return FALSE;
    }
    return TRUE;
}
static inline unsigned AtlasCanopy54_Mask(u32 seed,s32 bx,s32 by,unsigned base,u32 h)
{
    static const u8 pair[]={3,12,5,10};
    s32 cx=(bx*8+4)/5,cy=AtlasCanopy54_Div(by*8+4,5);
    unsigned density=AtlasGrove53_Density(seed,cx,cy,base,75);
    unsigned roll=h%100,orient=(h>>8)&3;
    /* Sparse clearings keep isolated trees or no crown. Dense fields favor
     * adjoining pairs, L-shaped triads and complete four-crown stands. */
    if(density>=64)return roll<density?15:pair[orient];
    if(density>=40)return roll<density?15^(1u<<orient):1u<<orient;
    return roll<density?pair[orient]:0;
}
static inline u16 AtlasCanopy54_At(u32 seed,s32 x,s32 y,unsigned base)
{
    /* Caller supplies longitude normalized into [0, WORLD_WIDTH). */
    unsigned ox=(unsigned)x&7,oy=(unsigned)y&7;
    if(ox==0 || ox==7 || oy==0 || oy==7)return 0;
    s32 bx=x/8,by=AtlasCanopy54_Div(y,8);
    unsigned q=(ox>=4)+2*(oy>=4);
    u32 h=AtlasCanopy54_Hash(seed,bx,by);
    if(!(AtlasCanopy54_Mask(seed,bx,by,base,h)&(1u<<q)))return 0;
    unsigned px=(ox-1)%3,py=(oy-1)%3;
    if(!AtlasCanopy54_BoulderClear(seed,x-(s32)px,y-(s32)py))return 0;
    unsigned first=(h>>(16+q))&1?ATLAS_ALT_TREE_FIRST:ATLAS_NATURE_TREE_FIRST;
    return PACK_METATILE(first+py*3+px)|PACK_ELEVATION(3);
}
#endif
