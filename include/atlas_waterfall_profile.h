#ifndef GUARD_ATLAS_WATERFALL_PROFILE_H
#define GUARD_ATLAS_WATERFALL_PROFILE_H

#include "atlas_world.h"
#include "atlas_water.h"

/* Dry geometry only. The prepared hydraulic descriptor has an exact
 * cardinal wet cross-section through every falling row, and separately
 * verified feeder/pool rows. The water sampler MUST settle all wet owners
 * and receiving planes before publishing any answer from this helper.
 * Coordinates are world tiles, not clipped cache-local coordinates. */
static inline u8 AtlasSmallFall_Bank(const struct AtlasSmallFall *fall,
                                    s32 worldX, s32 worldY, u8 *height)
{
    if (!fall || !height || fall->width < 2 || fall->width > 5
        || fall->rows < 3 || fall->rows > 4 || fall->top <= fall->bottom
        || fall->top - fall->bottom != fall->rows - 1)
        return FALSE;

    int row = worldY - fall->y;
    if (row < -3 || row >= fall->rows + 3)
        return FALSE;

    s32 dx = worldX - fall->x;
    /* Canonical input and the neighboring wrapped copy are accepted.
     * The profile fits within ten cells of the canonical center. */
    if (dx > ATLAS_WORLD_WIDTH / 2) dx -= ATLAS_WORLD_WIDTH;
    else if (dx < -ATLAS_WORLD_WIDTH / 2) dx += ATLAS_WORLD_WIDTH;
    int left = -fall->width / 2;
    int right = left + fall->width - 1;
    if (dx >= left && dx <= right)
        return FALSE; // Never manufacture a cliff in the curtain.
    bool8 east = dx > right;
    unsigned distance = east ? dx - right : left - dx;
    /* Stable mild asymmetry gives the wall distinct left/right returns
     * while keeping each side cardinally attached to the wet curtain. */
    unsigned extra = east == (((u32)fall->x ^ (u32)fall->y) & 1);
    unsigned level, extent;
    u8 landform = ATLAS_HYDRAULIC_SHOULDER;
    if (row < 0)
    {
        extent = 7 + extra + row; // Broadening grass-covered upper terrace.
        level = fall->top + 1;
    }
    else if (row >= fall->rows)
    {
        extent = 6 + extra - (row - fall->rows) / 2;
        level = fall->bottom + 1; // Flat dry lower shelf for safe approaches.
    }
    else
    {
        // At least one side offers a close lower shoulder two solid
        // cells from the curtain. A standard narrow fall can be seen
        // entirely from that reachable shoulder, not just in a crop.
        unsigned wall = (row < 2 ? 4 - row : 2) + extra;
        extent = wall + 2;
        if (distance <= wall)
        {
            landform = ATLAS_HYDRAULIC_WALL;
            level = fall->top + 1;
        }
        else
            level = fall->top + 1 - row; // Descending lateral terrace.
    }
    if (distance > extent)
        return FALSE;
    *height = level > 255 ? 255 : level;
    return landform;
}

#endif
