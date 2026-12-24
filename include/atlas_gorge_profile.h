#ifndef GUARD_ATLAS_GORGE_PROFILE_H
#define GUARD_ATLAS_GORGE_PROFILE_H

#include "atlas_world.h"

/* Reuse the existing hydraulic bank envelope. The dry gorge cross section
 * is independent of whether a waterfall ever occupies this stream. The
 * caller has already qualified a naturally elevated headwater and verified
 * a bounded ramp corridor against real terrain. No water width/bed, extra
 * elevation, animation, or random rock stamp is introduced here. */
#define ATLAS_GORGE_BANK_REACH 80
#define ATLAS_GORGE_BENCH_WIDTH 3
#define ATLAS_GORGE_WALL_WIDTH 2
#define ATLAS_GORGE_WALL_RISE 8
#define ATLAS_GORGE_RAMP_GRADE 3
#define ATLAS_GORGE_RAMP_SIDE_RISE 5

/* edgeDistance is the first enclosing capsule shell outside the true wet
 * width (1 = closest dry bank). Do not use a rounded center-line coordinate
 * or classify wet ownership here. ramp is a deterministic per-bank passage
 * admitted independently along the prepared headwater. All returned
 * heights are in the same physical ordinal units as rawGround and bed. */
static inline u8 AtlasGorge_BankSized(u8 rawGround, u8 bed, unsigned edgeDistance,
                                     unsigned benchWidth,unsigned wallWidth,
                                     bool8 ramp, u8 *height)
{
    if (!height || !edgeDistance || edgeDistance > ATLAS_GORGE_BANK_REACH
        || rawGround <= bed)
        return 0;

    const unsigned shelf = bed + 1;
    const unsigned rise = rawGround - shelf;

    if (edgeDistance <= benchWidth)
    {
        *height = shelf;
        return ATLAS_GORGE_BENCH; // Continuous, traversable receiving/valley shelf.
    }

    /* A truly raised rock flank creates a solid, longitudinal return.
     * Preserve the pre-existing upper mass at its actual ground height.
     * No cliff is invented when the available land is too low. Instead a
     * small natural height difference keeps its gradual graded opening. */
    if (!ramp && rise + 1 >= ATLAS_GORGE_WALL_RISE)
    {
        *height = rawGround;
        return edgeDistance <= benchWidth + wallWidth
            ? ATLAS_GORGE_WALL : ATLAS_GORGE_FLANK;
    }

    unsigned run = (rise + ATLAS_GORGE_RAMP_GRADE - 1) / ATLAS_GORGE_RAMP_GRADE;
    unsigned offset = edgeDistance - benchWidth;
    unsigned target = shelf + offset * ATLAS_GORGE_RAMP_GRADE;
    *height = target < rawGround ? target : rawGround;
    /* A two-cell continuation on the already reached high plateau keeps
     * the destination of the existing grade/pass open and avoids pinning
     * a ramp's final tile against an unrelated native contour. Beyond
     * this, ordinary terrain owns relief and vegetation again. */
    return offset <= run + 2 ? ATLAS_GORGE_RAMP : ATLAS_GORGE_FLANK;
}

/* Historical straight cross section, including all gen42/43 banks. */
static inline u8 AtlasGorge_Bank(u8 rawGround,u8 bed,unsigned edgeDistance,
                                bool8 ramp,u8 *height)
{
    return AtlasGorge_BankSized(rawGround,bed,edgeDistance,ATLAS_GORGE_BENCH_WIDTH,
                               ATLAS_GORGE_WALL_WIDTH,ramp,height);
}

/* One smoothly stepped lateral cross section per bank: erosion bowls,
 * rounded rock shoulders and unequal valley returns. No wall is added
 * by this shape alone; AtlasGorge_BankSized still checks real raw-ground
 * height on every cell. The ramp and its two border strips keep the old
 * qualified width, so their movement contract is independent of the
 * organic variation on surrounding rows. */
static inline unsigned AtlasGorge_Tent44(int at,int center,int radius,unsigned peak)
{
    int d=at-center;if(d<0)d=-d;
    return d>=radius?0:(radius-d)*peak/radius;
}
static inline void AtlasGorge_Section44(int row,unsigned rows,int along,
                                       bool8 east,bool8 rampSide,unsigned pattern,
                                       unsigned *bench,unsigned *wall)
{
    unsigned phase=(pattern>>(east?2:0))&3;
    int after=row-(int)rows;
    int distance=along<0?-along:along;
    *bench=3;*wall=2;
    if(rampSide && distance<=4)return;
    if(row<0)
    {
        /* Broad upper shoulders meet the naturally elevated ledge. Each
         * side has its own curved contour, rather than two rail lines. */
        *bench=3+AtlasGorge_Tent44(row,-8-(int)phase,10,4);
    }
    else if(row<(int)rows)
    {
        /* The actual curtain edges have separate raw-supported contact
         * walls. One wider shoulder behind a descending side is useful
         * in the other bank's lower viewing pocket. */
        *bench=3+(row>=2 && (phase&1));
    }
    else
    {
        *bench=3+AtlasGorge_Tent44(after,5+(int)phase,8,3);
        /* Keep one connected lower viewing/landing fan outside the
         * expanding water, not a landing cell wedged into a rock wall.
         * This widens the ramp side's actual dry shelf while the basin
         * grows, and naturally meets the original uphill route. */
        if(rampSide && after>=0 && after<=2 && *bench<5u-(unsigned)after)
            *bench=5u-(unsigned)after;
        if(after>=10)
            *bench=3+AtlasGorge_Tent44(after,22+(int)phase,10,4);
    }
    /* Taper the wall bands into the outlying high ground, not to two
     * square block ends. At the full exposed sill use slightly thicker
     * returns on only one side. */
    if(row>=0 && row<(int)rows && ((phase&1)!=east))*wall=3;
    else if(distance>=29)*wall=1;
}

/* The two side returns of the cut ramp follow its existing high raw
 * ground. The caller proves this dry upper cell lies immediately OUTSIDE
 * the admitted ramp strip and supplies the actual cardinal ramp-side
 * neighbor's bed and enclosing capsule shell. Its ramp height cannot
 * exceed the fitted mathematical cap even if its own raw ground varies.
 * Separate solid contour only where this real high flank is at least
 * five ordinal units above that cap; never close an equal-height exit. */
static inline u8 AtlasGorge_RampBorder(u8 rawGround, u8 adjacentBed,
                                      unsigned adjacentDistance, u8 *height)
{
    if (!height || !adjacentDistance
        || adjacentDistance > ATLAS_GORGE_BANK_REACH || rawGround <= adjacentBed)
        return 0;
    unsigned neighborOffset = adjacentDistance > ATLAS_GORGE_BENCH_WIDTH
        ? adjacentDistance - ATLAS_GORGE_BENCH_WIDTH : 0;
    unsigned rampLevel = adjacentBed + 1 + neighborOffset * ATLAS_GORGE_RAMP_GRADE;
    if (rawGround < rampLevel + ATLAS_GORGE_RAMP_SIDE_RISE)
        return 0;
    *height = rawGround;
    return ATLAS_GORGE_WALL;
}

#endif
