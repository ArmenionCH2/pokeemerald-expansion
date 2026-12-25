#ifndef GUARD_ATLAS_GROVE53_H
#define GUARD_ATLAS_GROVE53_H

#include "atlas_world.h"

/* Density belongs to the staggered five-tile owner, not its individual
 * crown pieces. Interpolate independent seed-derived knots every eight
 * owners (40 tiles), preserving the exact periodic longitudinal seam.
 * Integer arithmetic only; no cache, geographical sampling or state. */
#define ATLAS_GROVE53_SPAN 8
#define ATLAS_GROVE53_PERIOD (ATLAS_WORLD_WIDTH / 5 / ATLAS_GROVE53_SPAN)
static inline unsigned AtlasGrove53_Knot(u32 seed, s32 x, s32 y)
{
    u32 h=seed ^ 0x5354414Eu ^ (u32)x*0x9E3779B1u ^ (u32)y*0x85EBCA77u;
    h ^= h >> 16; h *= 0x7FEB352Du;
    h ^= h >> 15; h *= 0x846CA68Bu;
    return (h ^ (h >> 16)) >> 24;
}

static inline unsigned AtlasGrove53_Field(u32 seed, s32 cx, s32 cy)
{
    /* Caller supplies an already-wrapped longitudinal owner. Signed
     * latitude needs floor division to remain continuous through zero. */
    s32 gx=cx / ATLAS_GROVE53_SPAN;
    s32 gy=cy / ATLAS_GROVE53_SPAN;
    unsigned fx=(unsigned)cx & 7, fy=(unsigned)cy & 7;
    if (cy<0 && fy) --gy;
    s32 nx=gx+1;
    if (nx==ATLAS_GROVE53_PERIOD) nx=0;
    unsigned a=AtlasGrove53_Knot(seed,gx,gy),b=AtlasGrove53_Knot(seed,nx,gy);
    unsigned c=AtlasGrove53_Knot(seed,gx,gy+1),d=AtlasGrove53_Knot(seed,nx,gy+1);
    return ((a*(8-fx)+b*fx)*(8-fy)+(c*(8-fx)+d*fx)*fy)>>6;
}

static inline unsigned AtlasGrove53_Density(u32 seed, s32 cx, s32 cy, unsigned base, unsigned cap)
{
    /* Broad stands contain both dense interiors and empty glades.
     * Habitat/terrain eligibility and native crown validation still
     * decide whether an individual proposed tree can actually exist. */
    s32 density=(s32)base+((s32)AtlasGrove53_Field(seed,cx,cy)-128)*3/2;
    if (density<=0) return 0;
    return (unsigned)density>cap?cap:(unsigned)density;
}
#endif
