#include "global.h"
#include "atlas_orchard.h"

// Only callers that verified an existing, accessible flower may use a
// site. Unmodified wild flowers need no storage. Longitudes wrap.
static unsigned FindBed(const struct AtlasOrchard *farm, s32 x, s32 y)
{
    x=AtlasRoam_X(x);
    for (unsigned i=0; i<ATLAS_BEDS; i++)
    {
        const struct AtlasBerryBed *bed=&farm->beds[i];
        if ((bed->remaining || bed->tended) && bed->x==x && bed->y==y) return i;
    }
    return ATLAS_BEDS;
}

void AtlasOrchard_Tick(struct AtlasOrchard *farm)
{
    for (unsigned i=0; i<ATLAS_BEDS; i++)
        if (farm->beds[i].remaining && !--farm->beds[i].remaining)
            farm->beds[i].wildRipe=TRUE;
}

unsigned AtlasOrchard_Stock(const struct AtlasOrchard *farm, s32 x, s32 y)
{
    unsigned i=FindBed(farm,x,y);
    if (i==ATLAS_BEDS) return 1;
    return farm->beds[i].remaining ? 0 : 2;
}

bool8 AtlasOrchard_Pick(struct AtlasOrchard *farm, s32 x, s32 y, bool8 remote)
{
    unsigned i=FindBed(farm,x,y);
    if (i!=ATLAS_BEDS)
    {
        if (farm->beds[i].remaining) return FALSE;
        // Taking the bonus fruit leaves the ordinary wild berry.
        farm->beds[i].tended=FALSE;
        return TRUE;
    }
    // Keep two slots available for visible contests. Never discard an
    // active regrowth timer to make a previously harvested site edible.
    unsigned limit=remote ? ATLAS_BEDS-2 : ATLAS_BEDS;
    unsigned spare=ATLAS_BEDS;
    for (i=0; i<limit; i++)
    {
        if (farm->beds[i].remaining) continue;
        spare=i;
        if (!farm->beds[i].tended) break;
    }
    if (spare==ATLAS_BEDS) return FALSE;
    // A harmless mature visual can be evicted. Never show a stale fruit
    // if this site is harvested again into a different available bed.
    for (unsigned n=0;n<ATLAS_BEDS;n++)
        if (farm->beds[n].wildRipe && farm->beds[n].x==AtlasRoam_X(x) && farm->beds[n].y==y)
            farm->beds[n].wildRipe=FALSE;
    farm->beds[spare]=(struct AtlasBerryBed){.x=AtlasRoam_X(x),.y=y,.remaining=BERRY_GROWTH};
    return TRUE;
}

enum AtlasCropCareResult AtlasOrchard_TendResult(struct AtlasOrchard *farm, s32 x, s32 y, unsigned *bedIndex)
{
    unsigned i=FindBed(farm,x,y);
    if (bedIndex) *bedIndex=i;
    if (i==ATLAS_BEDS || !farm->beds[i].remaining) return ATLAS_CROP_CARE_NONE;
    struct AtlasBerryBed *bed=&farm->beds[i];
    // Let the seed take root for 120 ticks. One visit during the growing
    // window saves 150 ticks and produces an extra berry at maturity.
    if (bed->tended) return ATLAS_CROP_CARE_ALREADY;
    if (bed->remaining>480) return ATLAS_CROP_CARE_ROOTING;
    if (bed->remaining<=150) return ATLAS_CROP_CARE_RIPENING;
    bed->tended=TRUE;
    bed->remaining-=150;
    return ATLAS_CROP_CARE_TENDED;
}

bool8 AtlasOrchard_Tend(struct AtlasOrchard *farm, s32 x, s32 y)
{
    return AtlasOrchard_TendResult(farm,x,y,NULL)==ATLAS_CROP_CARE_TENDED;
}

u16 AtlasOrchard_Appetite(struct AtlasOrchard *farm, u8 id, const struct AtlasActorSpawnKey *key, unsigned elapsed)
{
    unsigned value;
    if (id && id<=ATLAS_TRACKS && farm->hunger[id-1]) value=farm->hunger[id-1]-1;
    else
    {
        u32 hash=key->worldSeed ^ (u32)key->worldX*2654435761u ^ (u32)key->worldY*2246822519u ^ key->species ^ (u32)key->layer*0x9E3779B1u;
        value=540+((hash>>12)%661);
    }
    value=elapsed>=BERRY_FULL_HUNGER-value ? BERRY_FULL_HUNGER : value+elapsed;
    if (id && id<=ATLAS_TRACKS) farm->hunger[id-1]=value+1;
    return value;
}
