#ifndef GUARD_ATLAS_ORCHARD_H
#define GUARD_ATLAS_ORCHARD_H
#include "atlas_roam.h"

enum { ATLAS_BEDS=16, BERRY_GROWTH=600, BERRY_HUNGRY=600, BERRY_FULL_HUNGER=1200 };
struct AtlasBerryBed
{
    s32 x, y;
    u16 remaining;
    bool8 tended, wildRipe; // visual only; uses previous padding, never reserves a bed
};

struct AtlasOrchard
{
    struct AtlasBerryBed beds[ATLAS_BEDS];
    // One-based appetite so zero means an unknown resident, not a full stomach.
    u16 hunger[ATLAS_TRACKS];
};

void AtlasOrchard_Tick(struct AtlasOrchard *farm);
unsigned AtlasOrchard_Stock(const struct AtlasOrchard *farm, s32 x, s32 y);
bool8 AtlasOrchard_Pick(struct AtlasOrchard *farm, s32 x, s32 y, bool8 remote);
// The stock transaction is the sole authority on the result. The optional
// bed index belongs to this synchronous lookup, not a persistent identity.
enum AtlasCropCareResult
{
    ATLAS_CROP_CARE_NONE,
    ATLAS_CROP_CARE_TENDED,
    ATLAS_CROP_CARE_ALREADY,
    ATLAS_CROP_CARE_ROOTING,
    ATLAS_CROP_CARE_RIPENING,
};
enum AtlasCropCareResult AtlasOrchard_TendResult(struct AtlasOrchard *farm, s32 x, s32 y, unsigned *bedIndex);
bool8 AtlasOrchard_Tend(struct AtlasOrchard *farm, s32 x, s32 y);
u16 AtlasOrchard_Appetite(struct AtlasOrchard *farm, u8 id, const struct AtlasActorSpawnKey *key, unsigned elapsed);

struct AtlasBonds;
struct AtlasWaterFood;
struct AtlasLandFood;
struct AtlasFarmView
{
    int x,y;
    bool8 reserved;
    u8 layer;
    u8 facing; // present, independently observed/recorded detached direction
    u8 activityPhase; // same cached native day/night phase; former padding
    s32 patchX,patchY;
    bool8 (*clear)(int x,int y);
    bool8 (*flower)(int x,int y);
    struct AtlasWaterFood *water;
    u16 (*depth)(int x,int y);
    struct AtlasLandFood *land;
    u8 (*landHabitat)(int x,int y);
    AtlasRoamPermit permit;
    void *context;
};
void AtlasEcology_Poll(struct AtlasOrchard *farm, struct AtlasRoam *pool, struct AtlasTrack *t,
                       struct AtlasBonds *history, const struct AtlasFarmView *view);
#endif
