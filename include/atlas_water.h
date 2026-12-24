#ifndef GUARD_ATLAS_WATER_H
#define GUARD_ATLAS_WATER_H

/* Stable natural waterfall descriptor in world coordinates. A probe reads
 * the already prepared water bucket only; it never warms or mutates it. */
struct AtlasSmallFall
{
    s32 x, y;
    u8 width, rows, top, bottom;
};

unsigned AtlasWater_SmallFallCandidates(s32 x, s32 y);
bool8 AtlasWater_SmallFallProbe(s32 x, s32 y, unsigned index, struct AtlasSmallFall *out);
bool8 AtlasWater_SmallFallSearchProbe(u16 node, u8 attempt, u8 part, s32 *x, s32 *y);

bool8 AtlasWater_OutletSearchProbe(u16 node,u8 attempt,u8 slot,s32 *x,s32 *y);

/* Gen42 terrain-derived incised headwater. x,y is the independently
 * qualified cross-section/ramp site; A is the retained head and B its
 * actual receiver. Ramp side 1 is negative (px*dy-py*dx), 2 positive.
 * These are existing water geometry, never a waterfall recommendation. */
struct AtlasGorge
{
    s32 x,y,ax,ay,bx,by;
    u8 radius,upper,lower,rampSide;
};
bool8 AtlasWater_GorgeProbe(s32 x,s32 y,unsigned index,struct AtlasGorge *out);

#endif
