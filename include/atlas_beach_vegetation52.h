#ifndef GUARD_ATLAS_BEACH_VEGETATION52_H
#define GUARD_ATLAS_BEACH_VEGETATION52_H

#include "atlas_beach_cover51.h"

/* The caller has already chosen real green ground through the beach
 * material policy. Use the existing coherent tall-grass sampler for
 * additional moist inland cover; nothing here samples geography, owns
 * a collision bit, or creates a second shore-distance classifier. */
static inline bool8 AtlasBeachVegetation52_LowTallThreshold(const struct AtlasCell *c,
                                                           s32 *threshold)
{
    if (!c || !threshold || !AtlasBeachCover51_Eligible(c)
        || c->elevation>=125 || c->moisture<116 || c->temperature<70)
        return FALSE;
    // Keep the new lower meadow a little sparser than the existing upper
    // beach. Wetter ground admits more cover; the established TallCover
    // smooth fields preserve clear openings and cohesive patches.
    *threshold=158 + (145-(s32)c->moisture)/4 + (125-(s32)c->elevation)*2;
    return TRUE;
}

#endif
