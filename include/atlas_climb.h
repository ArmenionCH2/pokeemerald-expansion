#ifndef GUARD_ATLAS_CLIMB_H
#define GUARD_ATLAS_CLIMB_H
#include "atlas_slope.h"

// Signed grade for a single cardinal player step, after engine collision.
s8 AtlasStream_Grade(const u16 *map, s32 x, s32 y, s32 nextX, s32 nextY);

static inline s8 AtlasClimb_Grade(u16 from, u16 to, u16 a, u16 b, int dy)
{
    unsigned material = AtlasSlope_Material(from & 1023);
    if (((from | to) & 0xC00) || ((a | b) & 3) || material >= 4
        || AtlasSlope_Material(to & 1023) != material
        || ((a >> 2) & 3) != material || ((b >> 2) & 3) != material)
        return 0;

    int low = (a >> 4) & 7, high = (b >> 4) & 7;
    if (low == high)
        return (b >> 10) > (a >> 10) ? 1 : (b >> 10) < (a >> 10) ? -1 : 0;
    // Match the southern lowland ramps and pass openings used by the art.
    if ((a | b) & 0x80) return high > low ? 1 : -1;
    if (dy == -1 && low == 0 && high == 1 && (b >> 8) <= 164) return 1;
    if (dy == 1 && low == 1 && high == 0 && (a >> 8) <= 164) return -1;
    return 0;
}

// Move 16 pixels over 27 motion ticks. Start and finish on a moving
// tick and spread the pauses across both halves of the stride.
static inline bool8 AtlasClimb_Advance(unsigned tick)
{
    static const u8 advance[] = {
        1,0,1,0,1,1,0,1,0,
        1,1,0,1,0,1,0,1,1,
        0,1,0,1,1,0,1,0,1,
    };
    return tick < sizeof(advance) && advance[tick];
}

// Pixel displacement relative to the walking sprite, indexed by distance
// travelled. Plant the foot before lifting and settle on the last pixel.
static inline s8 AtlasClimb_Offset(int grade, unsigned distance)
{
    static const s8 rise[17] = {0,0,1,1,0,-1,-2,-3,-4,-4,-4,-3,-2,-1,-1,0,0};
    static const s8 fall[17] = {0,0,-1,-1,-1,0,0,1,2,3,3,2,1,0,-1,0,0};
    if (!grade || distance >= 16) return 0;
    return grade > 0 ? rise[distance] : fall[distance];
}
#endif
