#ifndef GUARD_ATLAS_DODGE_MOTION_H
#define GUARD_ATLAS_DODGE_MOTION_H

/* Private, step-latched Emerald sprite.data[4] schedules, not AI state.
 * Existing 0..6 are the stock and swim schedules. A terrain veto never
 * creates one. Age here is the post-step movement update, not wall time. */
enum { ATLAS_DODGE_WEIGHTED = 7, ATLAS_DODGE_QUICK };
static inline unsigned AtlasDodge_Duration(unsigned schedule)
{
    return schedule == ATLAS_DODGE_QUICK ? 8 : schedule == ATLAS_DODGE_WEIGHTED ? 16 : 0;
}

/* Physical push across one native 16px tile. Ends and halfway point land
 * on the original ticks. No displacement into the threatened/behind tile. */
static inline unsigned AtlasDodge_Pixels(unsigned schedule, unsigned tick)
{
    static const unsigned char quick[8] = {0,1,3,4,4,2,1,1};
    static const unsigned char weighted[16] = {0,0,1,1,1,1,2,2,2,2,1,1,1,1,0,0};
    if (schedule == ATLAS_DODGE_QUICK && tick < 8) return quick[tick];
    if (schedule == ATLAS_DODGE_WEIGHTED && tick < 16) return weighted[tick];
    return 0;
}

/* Positive = crouch, negative = airborne. Water residents bank close
 * to their waterline instead of repeatedly bouncing out of the water. */
static inline int AtlasDodge_Body(unsigned schedule, unsigned age, unsigned water)
{
    static const signed char quick[8] = {1,0,-2,-3,-3,-2,-1,0};
    static const signed char weighted[16] = {1,1,0,-1,-1,-1,-2,-2,-2,-2,-1,-1,0,1,1,0};
    if (!age || age > AtlasDodge_Duration(schedule)) return 0;
    int y = schedule == ATLAS_DODGE_QUICK ? quick[age-1] : weighted[age-1];
    return water ? (y > 0) - (y < 0) : y;
}

#endif
