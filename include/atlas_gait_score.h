#ifndef GUARD_ATLAS_GAIT_SCORE_H
#define GUARD_ATLAS_GAIT_SCORE_H

/* Read native stride progress. No new clock or claim on movement/turning.
 * Call only for a proven accepted normal/fast single step. */
enum AtlasGaitPose { NEUTRAL, GATHER, EXTEND, PLANT, BANK, POSE_COUNT };
static inline enum AtlasGaitPose AtlasGait_Stride(unsigned accepted, unsigned fast,
                                                    unsigned facingTravel, unsigned tick)
{
    if (!accepted || !tick || tick >= (fast ? 8u : 16u)) return NEUTRAL;
    if (!fast) return tick >= 9 && tick <= 12 ? PLANT : NEUTRAL;
    if (tick <= 2) return GATHER;
    if (tick <= 5) return facingTravel ? EXTEND : BANK;
    return PLANT;
}
#endif
