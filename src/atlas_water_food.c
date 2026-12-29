#include "global.h"
#include "atlas_water_food.h"
#include "atlas_plan.h"
#include "atlas_swim.h"

static s32 CanonicalX(s32 x)
{
    x%=ATLAS_WORLD_WIDTH;
    return x<0 ? x+ATLAS_WORLD_WIDTH : x;
}

// World identity and a separate random stream keep resource coordinates
// independent of camera decorations and the deterministic wildlife births.
static u32 Hash(const struct AtlasWaterFood *pool, s32 x, s32 y, unsigned layer)
{
    u32 h=pool->seed ^ (u32)CanonicalX(x)*0x9E3779B1u ^ (u32)y*0x85EBCA77u
        ^ (u32)pool->version*0xC2B2AE35u ^ 0x3D1AD8CFu;
    // The underwater hash and its historical receipts remain unchanged.
    if (layer==ATLAS_LAYER_SURFACE) h^=0xB53D1FE9u;
    h=(h^(h>>16))*0x7FEB352Du;
    h=(h^(h>>15))*0x846CA68Bu;
    return h^(h>>16);
}

void AtlasWaterFood_SetWorld(struct AtlasWaterFood *pool, u32 seed, u16 version)
{
    if (pool->seed==seed && pool->version==version) return;
    memset(pool,0,sizeof(*pool));
    pool->seed=seed;
    pool->version=version;
}

void AtlasWaterFood_Tick(struct AtlasWaterFood *pool, unsigned elapsed)
{
    for (unsigned i=0; i<ATLAS_WATER_FOOD_SITES; i++)
    {
        u16 remaining=pool->sites[i].remaining;
        pool->sites[i].remaining=elapsed>=remaining ? 0 : remaining-elapsed;
    }
}

bool8 AtlasWaterFood_Candidate(const struct AtlasWaterFood *pool, s32 x, s32 y, unsigned layer)
{
    return pool && pool->version
        && (layer==ATLAS_LAYER_UNDERWATER || (layer==ATLAS_LAYER_SURFACE && pool->version>=54))
        && y>=-ATLAS_WORLD_HALF_HEIGHT && y<ATLAS_WORLD_HALF_HEIGHT
        && !(Hash(pool,x,y,layer)&15u);
}

u8 AtlasWaterFood_Kind(const struct AtlasWaterFood *pool, s32 x, s32 y, unsigned layer, unsigned depth)
{
    // Bound gameplay depth using AtlasStream_Depth's deepest ocean basin.
    // The lake and river formulas produce smaller maximum values.
    enum { MAX_DEPTH = 6 + ATLAS_PLAN_SEA*ATLAS_PLAN_SEA/2 };
    if (!depth || depth>MAX_DEPTH || !AtlasWaterFood_Candidate(pool,x,y,layer))
        return 0;
    if (layer==ATLAS_LAYER_UNDERWATER && depth<ATLAS_DIVE_MIN_METERS)
        return 0;
    unsigned roll=(Hash(pool,x,y,layer)>>4)&7u;
    // Floating algae and plankton do not require an inferred seabed.
    // A deep/unknown bank-distance probe must never authorize benthos
    // at the surface. Benthic-only diets remain a distinct limitation.
    if (layer==ATLAS_LAYER_SURFACE)
        return roll<4 ? ATLAS_WATER_FOOD_ALGAE : ATLAS_WATER_FOOD_PLANKTON;
    if (depth<=8)
        return roll<4 ? ATLAS_WATER_FOOD_ALGAE : roll<6 ? ATLAS_WATER_FOOD_PLANKTON : ATLAS_WATER_FOOD_INVERTEBRATES;
    if (depth<=30)
        return roll<2 ? ATLAS_WATER_FOOD_ALGAE : roll<5 ? ATLAS_WATER_FOOD_PLANKTON : ATLAS_WATER_FOOD_INVERTEBRATES;
    return roll<3 ? ATLAS_WATER_FOOD_PLANKTON : ATLAS_WATER_FOOD_INVERTEBRATES;
}

// Only a depleted site's countdown requires storage. Never discard a live
// countdown to make a harvested tile edible, even if its depth band changes.
// Reserve two slots for fully simulated visible creatures.
static unsigned FreeSite(const struct AtlasWaterFood *pool, s32 x, s32 y, unsigned layer, bool8 remote)
{
    unsigned limit=ATLAS_WATER_FOOD_SITES-(remote ? 2 : 0);
    unsigned free=ATLAS_WATER_FOOD_SITES;
    x=CanonicalX(x);
    for (unsigned i=0; i<ATLAS_WATER_FOOD_SITES; i++)
    {
        const struct AtlasWaterFoodSite *site=&pool->sites[i];
        if (site->remaining && site->x==x && site->y==y && site->layer==layer)
            return ATLAS_WATER_FOOD_SITES;
        if (!site->remaining && i<limit && free==ATLAS_WATER_FOOD_SITES)
            free=i;
    }
    return free;
}

bool8 AtlasWaterFood_Available(const struct AtlasWaterFood *pool, s32 x, s32 y,
                               unsigned layer, unsigned depth, u8 diet, bool8 remote)
{
    return (AtlasWaterFood_Kind(pool,x,y,layer,depth)&diet)
        && FreeSite(pool,x,y,layer,remote)<ATLAS_WATER_FOOD_SITES;
}

bool8 AtlasWaterFood_Pick(struct AtlasWaterFood *pool, s32 x, s32 y,
                          unsigned layer, unsigned depth, u8 diet, bool8 remote)
{
    unsigned kind=AtlasWaterFood_Kind(pool,x,y,layer,depth);
    if (!(kind&diet)) return FALSE;
    unsigned i=FreeSite(pool,x,y,layer,remote);
    if (i>=ATLAS_WATER_FOOD_SITES) return FALSE;
    pool->sites[i]=(struct AtlasWaterFoodSite){
        .x=CanonicalX(x), .y=y, .layer=layer,
        .remaining=kind==ATLAS_WATER_FOOD_ALGAE ? 600 : kind==ATLAS_WATER_FOOD_PLANKTON ? 300 : 900,
    };
    return TRUE;
}
