#ifndef GUARD_ATLAS_SPATIAL_WILDLIFE_H
#define GUARD_ATLAS_SPATIAL_WILDLIFE_H

#include "atlas_spatial_memory.h"
#include "atlas_spatial_footprint.h"

// Exact native same-world companion memory. The player lands beside the
// personally visited companion tile, never at an arbitrary map pin.
const struct AtlasSpatialMemory *AtlasWildlife_SpatialMemory(void);
const struct AtlasSpatialFootprint *AtlasWildlife_SpatialFootprint(void);
bool8 AtlasWildlife_SpatialSpecies(u16 species);
void AtlasWildlife_ResetSpatial(void);
bool8 AtlasBehavior_SpatialWilling(struct AtlasActorHandle handle,const struct AtlasActorSpawnKey *key);
bool8 AtlasWildlife_SpatialCanRelocate(struct AtlasActorHandle handle,const struct AtlasActorSpawnKey *key,
                                      s32 x,s32 y,s32 companionX,s32 companionY);
bool8 AtlasWildlife_SpatialRelocate(struct AtlasActorHandle handle,const struct AtlasActorSpawnKey *key,
                                   s32 x,s32 y,s32 companionX,s32 companionY);
#endif
