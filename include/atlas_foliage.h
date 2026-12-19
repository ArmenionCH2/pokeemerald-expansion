#ifndef GUARD_ATLAS_FOLIAGE_H
#define GUARD_ATLAS_FOLIAGE_H

// Tree art replaces only the four foreground words. Zero is transparent.
extern const u16 gAtlasPineWords[36];
bool8 AtlasFoliage_Pine(u16 id, s32 centerY, u8 elevation, u16 out[4]);
bool8 AtlasStream_Pine(const u16 *map, s32 x, s32 y, u16 id, u16 out[4]);

// The camera and host preview share the same world-coordinate decision.
bool8 AtlasTerrain_WarmFoliage(s32 x, s32 y, u16 id);
bool8 AtlasStream_WarmFoliage(const u16 *map, s32 x, s32 y, u16 id);

static inline u16 AtlasFoliage_WarmWord(u16 word)
{
    // Bank zero is the Atlas-only copy of General's vegetation bank.
    return (word >> 12) == 2 ? word & 0xFFF : word;
}

#endif
