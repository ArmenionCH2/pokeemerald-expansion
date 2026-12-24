#ifndef GUARD_ATLAS_HYDRAULIC_H
#define GUARD_ATLAS_HYDRAULIC_H
#include "atlas_world.h"
#include "atlas_swim.h"

// Dry cells retain their established relief/pass bits. River cells have no
// mountain relief, so generation 37 stores the hydraulic phase in bits 4..6.
// Old generations never emit these bits in water. Decode without another
// terrain query (including the hot ready-ring perimeter).
enum AtlasHydraulicRole
{
    ATLAS_HYDRAULIC_NONE,
    ATLAS_HYDRAULIC_LIP,
    ATLAS_HYDRAULIC_FACE,
    ATLAS_HYDRAULIC_FOAM,
    ATLAS_HYDRAULIC_RAPID
};

static inline u8 AtlasHydraulic_Role(u16 semantic)
{
    unsigned role = (semantic >> 4) & 15;
    return (semantic & 3) == ATLAS_RIVER && role <= ATLAS_HYDRAULIC_RAPID
        ? role : ATLAS_HYDRAULIC_NONE;
}

static inline u8 AtlasHydraulic_LandformRole(const struct AtlasCell *cell)
{
    if (cell->waterform != ATLAS_RIVER || cell->landform < ATLAS_FALL_LIP
        || cell->landform > ATLAS_RAPID || AtlasWorld_Generation() < 37)
        return ATLAS_HYDRAULIC_NONE;
    return cell->landform - ATLAS_FALL_LIP + ATLAS_HYDRAULIC_LIP;
}

// These native bank IDs may have ordinary-water art. An encoded hydraulic
// role is nevertheless hazardous to swimming and depth calculations. Also
// refuse unknown nonzero reserved river relief bits rather than exposing
// an unclassified hydraulic obstacle.
static inline bool8 AtlasHydraulic_Swimmable(u16 entry, u16 semantic)
{
    return AtlasSwim_Water(entry) &&
        ((semantic & 3) != ATLAS_RIVER || !(semantic & 0xF0));
}

// Ready, current surface binding only. Returns zero for stale/pending
// entries, not permission to enter; callers validate movement separately.
u8 AtlasStream_HydraulicRole(const u16 *map, s32 x, s32 y);
// Conservative while sampled hydraulic frontier cells await rendering.
bool8 AtlasStream_HasHydraulics(void);

#endif
