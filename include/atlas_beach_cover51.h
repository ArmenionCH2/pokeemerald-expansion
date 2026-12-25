#ifndef GUARD_ATLAS_BEACH_COVER51_H
#define GUARD_ATLAS_BEACH_COVER51_H

#include "atlas_world.h"

/* A material policy, never a second coastline classifier. Coast geometry,
 * elevation, biome and wetness must have already been sampled. Keep the
 * lowest genuine dry beach bare and let coherent soil-cover tongues meet
 * grassier upper beaches. Cold snow, desert, wetlands, special rock coasts
 * and channel-connected land retain the prior rules. */
static inline bool8 AtlasBeachCover51_Eligible(const struct AtlasCell *c)
{
    return c->waterform==ATLAS_DRY && c->landform==ATLAS_COAST
        && c->valley==255 && c->elevation>=121 && c->elevation<128
        && c->moisture>=80 && c->biome!=ATLAS_TUNDRA
        && c->biome!=ATLAS_DESERT && c->biome!=ATLAS_WETLAND
        && c->biome!=ATLAS_OCEAN;
}

static inline u8 AtlasBeachCover51_Material(const struct AtlasCell *c,
    u8 broadCover,u8 localCover)
{
    if (!AtlasBeachCover51_Eligible(c)) return 4;
    if (c->elevation<=122) return 1;
    /* Real elevation and moisture govern the gradient. Broad and local
     * interpolation are the existing 96/20 tile fields (not per-tile rolls).
     * Large contiguous grass shoulders emerge inland, with modest fingers
     * at the sand edge. Morning/evening weather does not shift this cover. */
    int margin=((int)c->elevation-125)*64
        + ((int)c->moisture-104)*3
        + ((int)broadCover-128)/2 + (int)localCover-128;
    return margin>0 ? 0 : 1;
}

#endif
