#ifndef GUARD_ATLAS_FOLIAGE_H
#define GUARD_ATLAS_FOLIAGE_H

// The camera and host preview share the same world-coordinate decision.
bool8 AtlasTerrain_WarmFoliage(s32 x, s32 y, u16 id);
bool8 AtlasStream_WarmFoliage(const u16 *map, s32 x, s32 y, u16 id);

static inline u16 AtlasFoliage_WarmWord(u16 word)
{
    // Bank zero is the Atlas-only copy of General's vegetation bank.
    return (word >> 12) == 2 ? word & 0xFFF : word;
}

#endif
