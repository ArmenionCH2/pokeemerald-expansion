#ifndef GUARD_ATLAS_CAVE_ART_H
#define GUARD_ATLAS_CAVE_ART_H
#include "atlas_tiles.h"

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

/* Camera-only, bounded read of ready ring/authoritative matching mouth.
 * No resource ownership, synchronous terrain sampling or map mutation. */
bool8 AtlasStream_CaveArt(const u16 *map, s32 x, s32 y, u16 *base);
extern const u16 gAtlasCaveMouthWords[4];

#endif
