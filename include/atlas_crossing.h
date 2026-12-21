#ifndef GUARD_ATLAS_CROSSING_H
#define GUARD_ATLAS_CROSSING_H
#include "atlas_geo.h"
#include "atlas_world.h"

// Project the player onto a verified straight swim, measured from the
// eastern or southern landing. Off-route players get the normal map.
static inline int AtlasCrossing_Progress(const struct AtlasGeoResult *route, s32 x, s32 y)
{
    if (!route->distance || route->distance > 194) return -1;
    int steps;
    if ((route->type == ATLAS_GEO_SWIM || route->type == ATLAS_GEO_FORD) && y == route->y)
    {
        steps = route->x - x;
        if (steps < 0) steps += ATLAS_WORLD_WIDTH;
    }
    else if (route->type == ATLAS_GEO_SWIM_NS && x == route->x)
        steps = route->y - y;
    else
        return -1;
    return steps >= 0 && steps <= route->distance ? steps : -1;
}
#endif
