#ifndef GUARD_ATLAS_ROAM_H
#define GUARD_ATLAS_ROAM_H
#include "atlas_actor_identity.h"

enum { ATLAS_TRACKS = 50, ATLAS_RETRACE_TICKS = 180, ATLAS_EXCURSION_ANCHORS = 4,
       ATLAS_NATIVE_MEAL_REST = 144, ATLAS_DETACHED_MEAL_REST = 150 };
struct AtlasTrack
{
    s32 homeX, homeY;
    s32 x, y;
    u16 species;
    u8 trail;
    u8 steps:3;
    u8 layer:2;
    u8 mealRest:1; // only a real meal, not ordinary detached waiting
    u8 wait, age;
    bool8 live;
    u8 turn;
};

// Four session-only relocated territories. A retained resident is not an
// ordinary eviction candidate, even when no native actor represents it.
enum AtlasExcursionState
{
    ATLAS_EXCURSION_EMPTY,
    ATLAS_EXCURSION_RETAINED,
    ATLAS_EXCURSION_RESERVED_NEW,
    ATLAS_EXCURSION_RESERVED_REUSE,
    ATLAS_EXCURSION_RIDING,
};

struct AtlasExcursionAnchor
{
    s32 x, y;
    u8 resident; // one-based index in the same pool, zero is absent
    u8 state; // enum AtlasExcursionState
};

struct AtlasRoam
{
    struct AtlasTrack tracks[ATLAS_TRACKS];
    u8 cursor, count, phase;
    u32 seed;
    u16 version;
    struct AtlasExcursionAnchor excursions[ATLAS_EXCURSION_ANCHORS];
};

_Static_assert(sizeof(struct AtlasTrack)==24, "Resident layout used by emulator");
_Static_assert(__builtin_offsetof(struct AtlasTrack, wait)==20, "Trail/layer ABI");
_Static_assert(__builtin_offsetof(struct AtlasRoam, excursions)==1212, "Existing population ABI");
_Static_assert(sizeof(struct AtlasExcursionAnchor)==12, "Bounded session-only anchor");
_Static_assert(sizeof(struct AtlasRoam)==1260, "Shared population + four relocation anchors");
struct AtlasActorSpawnKey AtlasRoam_Key(const struct AtlasRoam *pool, const struct AtlasTrack *t);
s32 AtlasRoam_X(s32 x);
s32 AtlasRoam_Delta(s32 x, s32 origin);
struct AtlasTrack *AtlasRoam_Find(struct AtlasRoam *pool, const struct AtlasActorSpawnKey *key);
bool8 AtlasRoam_CanAttach(const struct AtlasRoam *pool, const struct AtlasActorSpawnKey *key, s32 x, s32 y);
struct AtlasTrack *AtlasRoam_Attach(struct AtlasRoam *pool, const struct AtlasActorSpawnKey *key, s32 x, s32 y);
void AtlasRoam_Record(struct AtlasTrack *track, s32 x, s32 y);
/* The fixed 50-slot phase is the common active-field clock. Meal rest uses
 * wait anchored to that resident's nominal poll boundary, so a native
 * return restores the remaining pause without allocating another timer.
 * Native sync is before Next; detached meals occur on the current poll. */
u8 AtlasRoam_MealRemaining(const struct AtlasRoam *,const struct AtlasTrack *);
void AtlasRoam_NativeMealRest(struct AtlasRoam *,struct AtlasTrack *,u8 rest);
void AtlasRoam_DetachedMealRest(struct AtlasTrack *);
void AtlasRoam_EndMealRest(struct AtlasTrack *);
// Called for each proposed step. Only a verified trail can cross unloaded tiles.
typedef bool8 (*AtlasRoamPermit)(const struct AtlasTrack *, s32 x, s32 y, bool8 trail, void *context);
bool8 AtlasRoam_InRange(const struct AtlasRoam *pool, const struct AtlasTrack *t, s32 x, s32 y);
// Begin before native retirement; cancel only before moving. Mount movement
// and release require a valid same/cardinal step. The caller verifies the
// actual native collision/ownership before committing either operation.
bool8 AtlasRoam_ExcursionAvailable(const struct AtlasRoam *pool, const struct AtlasTrack *t);
bool8 AtlasRoam_ExcursionTracked(const struct AtlasRoam *pool, const struct AtlasTrack *t);
bool8 AtlasRoam_ExcursionWithin(s32 originX,s32 originY,s32 x,s32 y,unsigned maxDistance);
bool8 AtlasRoam_ExcursionActive(const struct AtlasRoam *pool, const struct AtlasTrack *t);
bool8 AtlasRoam_ExcursionBegin(struct AtlasRoam *pool, struct AtlasTrack *t);
bool8 AtlasRoam_ExcursionCancel(struct AtlasRoam *pool, struct AtlasTrack *t);
bool8 AtlasRoam_ExcursionMove(struct AtlasRoam *pool, struct AtlasTrack *t, s32 x, s32 y);
bool8 AtlasRoam_ExcursionRelease(struct AtlasRoam *pool, struct AtlasTrack *t, s32 x, s32 y);
/* Distinct non-cardinal receipt after verified spatial consent, exact memory,
 * safe arrival and native retirement. Never records an inferred trail.
 * Arrival reservation stays retained until native re-admission succeeds. */
#define ATLAS_SPATIAL_LOCAL_RADIUS 24
bool8 AtlasRoam_SpatialCommit(struct AtlasRoam *pool,struct AtlasTrack *track,s32 x,s32 y);
void AtlasRoam_SpatialArrived(struct AtlasRoam *pool,struct AtlasTrack *track);
void AtlasRoam_Step(struct AtlasRoam *pool, struct AtlasTrack *track, bool8 awake,
                    unsigned elapsed, AtlasRoamPermit permit, void *context);
struct AtlasTrack *AtlasRoam_Next(struct AtlasRoam *pool);
bool8 AtlasRoam_Occupied(const struct AtlasRoam *pool, s32 x, s32 y);
struct AtlasTrack *AtlasRoam_Near(struct AtlasRoam *pool, s32 x, s32 y);
// Invalid layer is conservatively occupied; a return scan refuses it.
bool8 AtlasRoam_OccupiedLayer(const struct AtlasRoam *pool, s32 x, s32 y, unsigned layer);
struct AtlasTrack *AtlasRoam_NearLayer(struct AtlasRoam *pool, s32 x, s32 y, unsigned layer);
#endif
