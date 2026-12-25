#ifndef GUARD_ATLAS_COAST_SHAPE51_H
#define GUARD_ATLAS_COAST_SHAPE51_H
#include "atlas_world.h"

/* A pair of bounded integer shears, not additive two-dimensional threshold
 * noise. A formerly continuous coastline remains a continuous, gently
 * varying ribbon. The seed controls each alternating crest/cove amplitude;
 * no isolated noise stamp can turn a broad flat datum into a sea pond.
 *
 * Fifty divides the exact world circumference and yields an even knot
 * count. Periodic X and signed Y intervals use the same rounding. Each
 * knot lies within +/-16 tiles and the cubic interval slope is <1 tile per
 * tile, keeping neighboring shear offsets at most one tile apart. */
#define ATLAS_COAST51_INTERVAL 50
#define ATLAS_COAST51_DISPLACEMENT 16
_Static_assert(ATLAS_WORLD_WIDTH % (2*ATLAS_COAST51_INTERVAL)==0,
    "Coast longitudinal wave must be periodic");

static inline u32 AtlasCoast51_Hash(u32 seed,s32 knot,u32 salt)
{
    u32 h=seed ^ salt ^ (u32)knot*0x9E3779B1u;
    h^=h>>16;h*=0x7FEB352Du;h^=h>>15;h*=0x846CA68Bu;
    return h^(h>>16);
}

static inline s32 AtlasCoast51_Knot(u32 seed,s32 knot,u32 salt,bool8 periodic)
{
    if(periodic)
    {
        knot%=ATLAS_WORLD_WIDTH/ATLAS_COAST51_INTERVAL;
        if(knot<0)knot+=ATLAS_WORLD_WIDTH/ATLAS_COAST51_INTERVAL;
    }
    u32 h=AtlasCoast51_Hash(seed,knot,salt);
    s32 amplitude=8+(h%6);
    s32 bias=(s32)((h>>8)%7)-3;
    return ((knot&1)?-amplitude:amplitude)+bias;
}

static inline s32 AtlasCoast51_Wave(u32 seed,s32 axis,u32 salt,bool8 periodic)
{
    const s32 interval=ATLAS_COAST51_INTERVAL;
    const s32 total=interval*interval*interval;
    axis+=(s32)(AtlasCoast51_Hash(seed,0,salt^0x6C617474u)%interval);
    s32 knot=axis/interval;
    s32 t=axis%interval;
    if(t<0){--knot;t+=interval;}
    s32 a=AtlasCoast51_Knot(seed,knot,salt,periodic);
    s32 b=AtlasCoast51_Knot(seed,knot+1,salt,periodic);
    s32 smooth=t*t*(3*interval-2*t);
    s32 numerator=a*(total-smooth)+b*smooth;
    return (numerator+(numerator<0?-total/2:total/2))/total;
}

static inline s32 AtlasCoast51_Weighted(s32 shift,u8 weight)
{
    s32 product=shift*weight;
    return (product+(product<0?-8:8))/16;
}

/* Within the hydraulic apron, scale the two shears back toward the
 * original datum. Weight is derived from the actual ready channel geometry
 * at the unwarped point. Recompute the second shear at the weighted X. */
static inline void AtlasCoast51_WarpWeighted(u32 seed,s32 x,s32 y,u8 weight,
                                             s32 *wx,s32 *wy)
{
    x%=ATLAS_WORLD_WIDTH;
    if(x<0)x+=ATLAS_WORLD_WIDTH;
    x+=AtlasCoast51_Weighted(AtlasCoast51_Wave(seed,y,0x434F5645u,FALSE),weight);
    if(x<0)x+=ATLAS_WORLD_WIDTH;
    if(x>=ATLAS_WORLD_WIDTH)x-=ATLAS_WORLD_WIDTH;
    *wx=x;
    *wy=y+AtlasCoast51_Weighted(AtlasCoast51_Wave(seed,x,0x48454144u,TRUE),weight);
}
static inline void AtlasCoast51_Warp(u32 seed,s32 x,s32 y,s32 *wx,s32 *wy)
{
    AtlasCoast51_WarpWeighted(seed,x,y,16,wx,wy);
}
#endif
