#ifndef GUARD_ATLAS_SPATIAL_MEMORY_H
#define GUARD_ATLAS_SPATIAL_MEMORY_H

#include "atlas_actor_identity.h"

/* Session-only individual place memory. One cell is a tile, not metres of
 * travel. Nearby observations are deliberately not four independent
 * destinations, nor do idle observations manufacture additional visits. */
enum {
    ATLAS_SPATIAL_INDIVIDUALS = 4,
    ATLAS_SPATIAL_PLACES = 4,
    ATLAS_SPATIAL_DEPART_RADIUS = 2,
    ATLAS_SPATIAL_PLACE_SPACING = 4,
    ATLAS_SPATIAL_DECAY_TICKS = 3600,
    ATLAS_SPATIAL_INITIAL_STRENGTH = 4,
    ATLAS_SPATIAL_REINFORCEMENT = 4,
    ATLAS_SPATIAL_MAX_STRENGTH = 15,
    ATLAS_SPATIAL_MAX_VISITS = 15,
    ATLAS_SPATIAL_MIN_DESTINATION_STRENGTH = 2, // 1 is visible gray, not precise enough to travel
};

struct AtlasSpatialPlace
{
    s32 x,y;
    u8 strength,visits;
};

/* Internal fixed records are exposed for direct allocation by the field
 * owner, not for writing assumed places. Zero strength means empty. */
struct AtlasSpatialRecord
{
    s32 x,y;
    u32 stamp;
    u8 strength,visits;
    bool8 departed;
};

struct AtlasSpatialIndividual
{
    struct AtlasActorSpawnKey key;
    struct AtlasSpatialRecord places[ATLAS_SPATIAL_PLACES];
    // Even if every remembered place expires during one prolonged visit,
    // do not immediately re-learn it without observing real departure.
    s32 anchorX,anchorY;
    u32 lastUse;
    bool8 anchorAway;
};

struct AtlasSpatialMemory
{
    struct AtlasSpatialIndividual individuals[ATLAS_SPATIAL_INDIVIDUALS];
    u32 seed,serial;
    u16 version,decayClock;
};

_Static_assert(sizeof(struct AtlasSpatialPlace)==12,"Spatial place query ABI");
_Static_assert(sizeof(struct AtlasSpatialRecord)==16,"Spatial record ABI");
_Static_assert(__builtin_offsetof(struct AtlasSpatialRecord,strength)==12,"Spatial record strength offset");
_Static_assert(__builtin_offsetof(struct AtlasSpatialRecord,departed)==14,"Spatial record departure offset");
_Static_assert(sizeof(struct AtlasSpatialIndividual)==96,"Spatial individual ABI");
_Static_assert(__builtin_offsetof(struct AtlasSpatialIndividual,places)==16,"Spatial individual place offset");
_Static_assert(__builtin_offsetof(struct AtlasSpatialIndividual,anchorX)==80,"Spatial individual anchor offset");
_Static_assert(__builtin_offsetof(struct AtlasSpatialIndividual,anchorAway)==92,"Spatial anchor departure offset");
_Static_assert(sizeof(struct AtlasSpatialMemory)==396,"Spatial session budget/observer ABI");
_Static_assert(__builtin_offsetof(struct AtlasSpatialMemory,seed)==384,"Spatial session seed offset");
_Static_assert(__builtin_offsetof(struct AtlasSpatialMemory,version)==392,"Spatial session version offset");

/* World lifecycle owner resets when entering a new world or cold session.
 * No save data, permanent exploration or pins are affected. */
void AtlasSpatialMemory_Reset(struct AtlasSpatialMemory *memory,u32 seed,u16 version);
/* Call for unlocked, actual active field ticks only. Advance is bounded
 * by pool size regardless of elapsed ticks and forgets fully expired places. */
void AtlasSpatialMemory_Advance(struct AtlasSpatialMemory *memory,unsigned activeTicks);
/* Caller MUST have observed the exact living, settled, dry safe NPC tile
 * under this immutable surface-layer key. No unobserved home, predicted
 * or player-visited point may be supplied. Coordinates wrap longitude;
 * latitude and mismatched keys fail closed. TRUE means a destination
 * was created or reinforced (departure tracking may change on FALSE). */
bool8 AtlasSpatialMemory_Observe(struct AtlasSpatialMemory *memory,
                                const struct AtlasActorSpawnKey *key,s32 x,s32 y);
/* Slot indices do not shift, but decay and bounded eviction can leave
 * holes or replace entries. A selector must re-read the chosen key/index
 * and exact coordinates at confirmation; never cache authorization. */
bool8 AtlasSpatialMemory_Get(const struct AtlasSpatialMemory *memory,
                            const struct AtlasActorSpawnKey *key,unsigned index,
                            struct AtlasSpatialPlace *out);
#endif
