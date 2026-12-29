#ifndef GUARD_ATLAS_GROUND_STRIDE_H
#define GUARD_ATLAS_GROUND_STRIDE_H

#include <stdbool.h>

enum AtlasGroundStanceBody { ATLAS_STANCE_UNREVIEWED, ATLAS_STANCE_COMPACT_SHELL };
/* Native sprite.data[4] schedule follows 0..6 ordinary/swim, 7..8 evasion. */
enum { ATLAS_GROUND_WEIGHTED_WALK = 9, ATLAS_GROUND_WEIGHTED_TICKS = 16 };

/* The motion is for reviewed ground-support bodies, not merely heavy
 * species. The existing height/weight units are dm/hg -> kg per metre.
 * The ratio is a compactness proxy, not a physical density estimate. */
static inline bool AtlasGroundStride_Reviewed(enum AtlasGroundStanceBody body,
                                              unsigned massHg, unsigned heightDm,
                                              unsigned baseSpeed, bool footTracks)
{
    return body == ATLAS_STANCE_COMPACT_SHELL && footTracks && heightDm
        && massHg >= 800 && massHg / heightDm >= 100 && baseSpeed <= 50;
}

/* Two support transfers, without a jump or a bob. The first two native
 * updates are the load on planted feet; the push is short and purposeful.
 * Land on the same pixel on update 8 and exactly the same destination on
 * update 16 as the original walking score. Never leave the reserved tile. */
static inline unsigned AtlasGroundStride_Pixels(unsigned tick)
{
    static const unsigned char step[ATLAS_GROUND_WEIGHTED_TICKS] = {
        0,0,1,2,2,1,1,1, 0,1,2,2,1,1,0,1,
    };
    return tick < ATLAS_GROUND_WEIGHTED_TICKS ? step[tick] : 0;
}

#endif
