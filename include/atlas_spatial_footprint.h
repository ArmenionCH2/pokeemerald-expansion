#ifndef GUARD_ATLAS_SPATIAL_FOOTPRINT_H
#define GUARD_ATLAS_SPATIAL_FOOTPRINT_H

#include "atlas_actor_identity.h"

/* Independently observed personal atlas; not the player's exploration
 * journal and not a list of authorized teleport destinations. */
enum {
    ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS = 4,
    ATLAS_SPATIAL_FOOTPRINT_CELLS = 48,
    ATLAS_SPATIAL_FOOTPRINT_OFFSET = 127,
    ATLAS_SPATIAL_FOOTPRINT_DEPART_RADIUS = 1,
    ATLAS_SPATIAL_FOOTPRINT_DECAY_TICKS = 3600,
    ATLAS_SPATIAL_FOOTPRINT_INITIAL_STRENGTH = 4,
    ATLAS_SPATIAL_FOOTPRINT_REINFORCEMENT = 4,
    ATLAS_SPATIAL_FOOTPRINT_MAX_STRENGTH = 15,
    ATLAS_SPATIAL_FOOTPRINT_MAX_VISITS = 15,
    ATLAS_SPATIAL_FOOTPRINT_MIN_SELECT = 2,
};

enum AtlasSpatialFootprintTerrain
{
    ATLAS_FOOTPRINT_UNKNOWN,
    ATLAS_FOOTPRINT_WATER,
    ATLAS_FOOTPRINT_GREEN,
    ATLAS_FOOTPRINT_SAND,
    ATLAS_FOOTPRINT_SNOW,
    ATLAS_FOOTPRINT_ROCK,
    ATLAS_FOOTPRINT_WOODED,
    ATLAS_FOOTPRINT_TERRAIN_COUNT,
};

enum AtlasSpatialFootprintPhase
{
    ATLAS_FOOTPRINT_PHASE_BLACK,
    ATLAS_FOOTPRINT_PHASE_GRAY,
    ATLAS_FOOTPRINT_PHASE_DIM,
    ATLAS_FOOTPRINT_PHASE_FADED,
    ATLAS_FOOTPRINT_PHASE_FULL,
};

/* Read-only decoded snapshot for UI. An absent index has no coordinates,
 * terrain class or visible color. Iterate bounded indices rather than
 * sampling a procedural terrain pixel at an unobserved address. */
struct AtlasSpatialFootprintCell
{
    s32 x,y;
    u8 terrain,strength,visits,age;
};

/* Signed offsets describe exact cells relative to this immutable birth
 * key. No mutable anchor shifts or coordinates of unobserved neighbors.
 * Nibbles: terrain low, strength high; second byte visits low, departure
 * bit4, saturating relative recency age high3. */
struct AtlasSpatialFootprintRecord
{
    s8 dx,dy;
    u8 terrainStrength,visitsDepartureAge;
};

struct AtlasSpatialFootprintIndividual
{
    struct AtlasActorSpawnKey key;
    struct AtlasSpatialFootprintRecord cells[ATLAS_SPATIAL_FOOTPRINT_CELLS];
    // Refuse repeated stationary frames, including after expiration.
    s8 lastDx,lastDy;
    u8 age;
    bool8 observed;
};

/* Packed byte fields are intentional: ARM APCS otherwise rounds record
 * sizes to multiples of four. The geographic records contain no terrain. */
enum { ATLAS_AREA_LOCAL, ATLAS_AREA_NEIGHBORHOOD, ATLAS_AREA_REGION, ATLAS_AREA_TIERS };
enum { ATLAS_AREA_SLOTS=6 };
struct AtlasAreaRecord { u8 col[3], row[3], strengthVisits; } __attribute__((packed));
struct AtlasAreaOwner {
    struct AtlasAreaRecord records[ATLAS_AREA_TIERS][ATLAS_AREA_SLOTS];
    u8 departed[ATLAS_AREA_TIERS],observed;
    s32 lastX,lastY;
};
struct AtlasSpatialArea {
    s32 x,y;
    u16 side;
    u8 strength,visits;
};
struct AtlasSpatialFootprint
{
    struct AtlasSpatialFootprintIndividual individuals[ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS];
    u32 seed;
    u16 version,decayClock;
    struct AtlasAreaOwner area[ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS];
    u16 areaClocks[ATLAS_AREA_TIERS];
};

_Static_assert(sizeof(struct AtlasSpatialFootprintCell)==12,"Footprint query ABI");
_Static_assert(sizeof(struct AtlasSpatialFootprintRecord)==4,"Footprint compact cell ABI");
_Static_assert(__builtin_offsetof(struct AtlasSpatialFootprintRecord,terrainStrength)==2,"Footprint strength/class offset");
_Static_assert(sizeof(struct AtlasSpatialFootprintIndividual)==212,"Footprint individual ABI");
_Static_assert(__builtin_offsetof(struct AtlasSpatialFootprintIndividual,cells)==16,"Footprint cell offset");
_Static_assert(__builtin_offsetof(struct AtlasSpatialFootprintIndividual,lastDx)==208,"Footprint latest observation offset");
_Static_assert(sizeof(struct AtlasAreaRecord)==7,"Packed global area address");
_Static_assert(sizeof(struct AtlasAreaOwner)==140,"Area owner budget");
_Static_assert(__builtin_offsetof(struct AtlasSpatialFootprint,area)==856,"Preserve exact footprint prefix");
_Static_assert(__builtin_offsetof(struct AtlasSpatialFootprint,areaClocks)==1416,"Area clock offset");
_Static_assert(sizeof(struct AtlasSpatialFootprint)==1424,"Hierarchical footprint budget");
_Static_assert(__builtin_offsetof(struct AtlasSpatialFootprint,seed)==848,"Footprint seed offset");
_Static_assert(__builtin_offsetof(struct AtlasSpatialFootprint,version)==852,"Footprint version offset");

void AtlasSpatialFootprint_Reset(struct AtlasSpatialFootprint *pool,u32 seed,u16 version);
void AtlasSpatialFootprint_Advance(struct AtlasSpatialFootprint *pool,unsigned activeTicks);
/* Caller MUST observe a living settled surface actor's exact current
 * position and actual verified tile class. No inferred habitat, birthplace,
 * camera rectangle, missing terrain or unobserved coordinates. A location
 * outside the fixed birth-relative bounds can still update its areas. TRUE
 * means a cell was recorded/reinforced; departure metadata may change
 * for another actually observed position even on FALSE. */
bool8 AtlasSpatialFootprint_Observe(struct AtlasSpatialFootprint *pool,
                                    const struct AtlasActorSpawnKey *key,s32 x,s32 y,u8 terrain);
/* Exact identity + index, fail closed and clear output on absence.
 * Destination eligibility belongs to the separate spatial place memory. */
bool8 AtlasSpatialFootprint_Get(const struct AtlasSpatialFootprint *pool,
                                const struct AtlasActorSpawnKey *key,unsigned index,
                                struct AtlasSpatialFootprintCell *out);
/* Same exact-key query by coordinate, independently of record slot.
 * Used to cross-check destination memory without inferring any new cell. */
bool8 AtlasSpatialFootprint_Find(const struct AtlasSpatialFootprint *pool,
                                 const struct AtlasActorSpawnKey *key,s32 x,s32 y,
                                 struct AtlasSpatialFootprintCell *out);
/* An aligned area means an actual visit somewhere inside, never detailed
 * terrain, discovery or a valid landing. Partial world-edge bins clip. */
bool8 AtlasSpatialFootprint_GetArea(const struct AtlasSpatialFootprint *pool,
    const struct AtlasActorSpawnKey *key,unsigned tier,unsigned slot,struct AtlasSpatialArea *out);
static inline unsigned AtlasSpatialFootprint_Phase(unsigned strength)
{
    if(!strength || strength>ATLAS_SPATIAL_FOOTPRINT_MAX_STRENGTH)return ATLAS_FOOTPRINT_PHASE_BLACK;
    return strength>=4?ATLAS_FOOTPRINT_PHASE_FULL:strength;
}

#endif
