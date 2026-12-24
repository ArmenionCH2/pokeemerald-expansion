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
    ATLAS_HYDRAULIC_RAPID,
    ATLAS_HYDRAULIC_SMALL_LIP,
    ATLAS_HYDRAULIC_SMALL_FACE,
    ATLAS_HYDRAULIC_SMALL_FOOT,
    ATLAS_HYDRAULIC_PLUNGE_POOL /* Gen44, ordinary receiving water, never a ford. */
};

static inline u8 AtlasHydraulic_Code(u16 semantic)
{
    unsigned role = (semantic >> 4) & 15;
    return (semantic & 3) == ATLAS_RIVER
        && (role <= ATLAS_HYDRAULIC_RAPID
            || (role <= ATLAS_HYDRAULIC_SMALL_FOOT && AtlasWorld_Generation() >= 41)
            || (role == ATLAS_HYDRAULIC_PLUNGE_POOL && AtlasWorld_Generation() >= 44))
        ? role : ATLAS_HYDRAULIC_NONE;
}

static inline u8 AtlasHydraulic_Role(u16 semantic)
{
    u8 code=AtlasHydraulic_Code(semantic);
    return code==ATLAS_HYDRAULIC_SMALL_FOOT || code==ATLAS_HYDRAULIC_PLUNGE_POOL
        ? ATLAS_HYDRAULIC_NONE : code;
}

static inline u8 AtlasHydraulic_LandformCode(const struct AtlasCell *cell)
{
    if (cell->waterform != ATLAS_RIVER) return ATLAS_HYDRAULIC_NONE;
    if(cell->landform>=ATLAS_FALL_LIP && cell->landform<=ATLAS_RAPID
        && AtlasWorld_Generation()>=37)
        return cell->landform - ATLAS_FALL_LIP + ATLAS_HYDRAULIC_LIP;
    if(cell->landform>=ATLAS_SMALL_FALL_LIP && cell->landform<=ATLAS_SMALL_FALL_FOOT
        && AtlasWorld_Generation()>=41)
        return cell->landform - ATLAS_SMALL_FALL_LIP + ATLAS_HYDRAULIC_SMALL_LIP;
    if (cell->landform==ATLAS_PLUNGE_POOL && AtlasWorld_Generation()>=44)
        return ATLAS_HYDRAULIC_PLUNGE_POOL;
    return ATLAS_HYDRAULIC_NONE;
}

static inline u8 AtlasHydraulic_LandformRole(const struct AtlasCell *cell)
{
    u8 code=AtlasHydraulic_LandformCode(cell);
    return code==ATLAS_HYDRAULIC_SMALL_FOOT || code==ATLAS_HYDRAULIC_PLUNGE_POOL
        ? ATLAS_HYDRAULIC_NONE : code;
}

/* The compact fall's first receiving row is ordinary water. Its code
 * carries presentation, not a falling or hazardous state. Keep unknown
 * nonzero relief reserved, including in historical generation replays. */
static inline bool8 AtlasHydraulic_Hazard(u16 semantic)
{
    if ((semantic&3)!=ATLAS_RIVER || !(semantic&0xF0)) return FALSE;
    u8 code=AtlasHydraulic_Code(semantic);
    return code!=ATLAS_HYDRAULIC_SMALL_FOOT && code!=ATLAS_HYDRAULIC_PLUNGE_POOL;
}

// These native bank IDs may have ordinary-water art. An encoded hydraulic
// role is nevertheless hazardous to swimming and depth calculations. Also
// refuse unknown nonzero reserved river relief bits rather than exposing
// an unclassified hydraulic obstacle.
static inline bool8 AtlasHydraulic_Swimmable(u16 entry, u16 semantic)
{
    return AtlasSwim_Water(entry) && !AtlasHydraulic_Hazard(semantic);
}

// Ready, current surface binding only. Returns zero for stale/pending
// entries, not permission to enter; callers validate movement separately.
u8 AtlasStream_HydraulicRole(const u16 *map, s32 x, s32 y);
// Conservative while sampled hydraulic frontier cells await rendering.
bool8 AtlasStream_HasHydraulics(void);

#endif
