#ifndef GUARD_ATLAS_WATER_SUITABILITY_H
#define GUARD_ATLAS_WATER_SUITABILITY_H

#include "atlas_world.h"
#include "atlas_actor_identity.h"
#include "atlas_plan.h"

// The first three pools retain the AtlasWaterform ordinals. Keep the
// historical fourth through sixth water pool indices for fixed ROM spans.
enum AtlasWaterBirthPool
{
    ATLAS_OFFSHORE_SEA = ATLAS_LAKE + 1,
    ATLAS_DEEP_SEA,
    ATLAS_COLD_SEA,
    ATLAS_COLD_LAKE = ATLAS_COLD_SEA // historical source fixtures only
};

#define ATLAS_WATER_COLD_THRESHOLD 135
#define ATLAS_WATER_OFFSHORE_DROP 10
#define ATLAS_WATER_DEEP_DROP 32

// Isolated historical source/native fixtures use their original pool
// classification. The production selector does not call this branch.
static inline unsigned AtlasWaterSuitability_LegacyPool(const struct AtlasCell *cell,
                                                          u8 basinHeight, unsigned layer)
{
    if (cell == NULL || !AtlasActor_LayerValid(layer) || cell->waterform > ATLAS_LAKE)
        return ATLAS_DRY;
    if (cell->waterform == ATLAS_SEA)
    {
        int drop = ATLAS_PLAN_SEA - basinHeight;
        if (drop >= ATLAS_WATER_DEEP_DROP) return ATLAS_DEEP_SEA;
        if (drop >= ATLAS_WATER_OFFSHORE_DROP) return ATLAS_OFFSHORE_SEA;
    }
    if (cell->waterform == ATLAS_LAKE && cell->temperature < ATLAS_WATER_COLD_THRESHOLD)
        return ATLAS_COLD_LAKE;
    return cell->waterform;
}

// Birth suitability, not a swimming capability or a continuous residence
// constraint. Sea versus fresh water uses the real terrain waterform.
// The planner elevation is a basin proxy, not a real measurement of depth;
// temperature is the existing climate index, not degrees Celsius.
static inline unsigned AtlasWaterSuitability_Pool(const struct AtlasCell *cell,
                                                    u8 basinHeight, unsigned layer)
{
#ifdef ATLAS_HABITAT_LEGACY
    return AtlasWaterSuitability_LegacyPool(cell,basinHeight,layer);
#else
    if (cell == NULL || !AtlasActor_LayerValid(layer) || cell->waterform > ATLAS_LAKE)
        return ATLAS_DRY;
    if (cell->waterform == ATLAS_SEA)
    {
        int drop = ATLAS_PLAN_SEA - basinHeight;
        // A player swimming above an abyss is still on the surface. Only
        // submerged births use the authored deep-sea resident roster.
        if (layer == ATLAS_LAYER_UNDERWATER && drop >= ATLAS_WATER_DEEP_DROP)
            return ATLAS_DEEP_SEA;
        if (cell->temperature < ATLAS_WATER_COLD_THRESHOLD)
            return ATLAS_COLD_SEA;
        if (drop >= ATLAS_WATER_OFFSHORE_DROP) return ATLAS_OFFSHORE_SEA;
    }
    // No marine species pool merely because a freshwater lake is cold.
    return cell->waterform;
#endif
}

#endif
