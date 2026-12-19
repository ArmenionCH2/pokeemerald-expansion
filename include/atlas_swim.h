#ifndef GUARD_ATLAS_SWIM_H
#define GUARD_ATLAS_SWIM_H
#include "atlas_tiles.h"

// Only ordinary water and its bank masks. Ice and cascade roles are
// separate IDs, even when the underlying hydrology is a lake or river.
static inline bool8 AtlasSwim_Water(u16 entry)
{
    unsigned id = entry & 1023;
    return id >= ATLAS_NATURE_WATER_FIRST && id < ATLAS_NATURE_WATER_FIRST + ATLAS_NATURE_WATER_COUNT;
}

bool8 AtlasStream_Swimmable(const u16 *map, s32 x, s32 y);
bool8 AtlasSwim_CanEnter(s16 x, s16 y);
void AtlasSwim_Update(void);
#endif
