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

#endif
