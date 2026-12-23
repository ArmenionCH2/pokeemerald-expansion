#include "global.h"
#include "atlas_land_food.h"
#include "atlas_orchard.h"

static s32 CanonicalX(s32 x)
{
    if ((u32)x<ATLAS_WORLD_WIDTH) return x;
    x%=ATLAS_WORLD_WIDTH;
    return x<0 ? x+ATLAS_WORLD_WIDTH : x;
}
static u32 Hash(const struct AtlasLandFood *pool,s32 x,s32 y)
{
    u32 h=pool->seed ^ (u32)CanonicalX(x)*0x9E3779B1u ^ (u32)y*0x85EBCA77u
        ^ (u32)pool->version*0xC2B2AE35u ^ 0xE524A7B9u;
    h=(h^(h>>16))*0x7FEB352Du;
    h=(h^(h>>15))*0x846CA68Bu;
    return h^(h>>16);
}
void AtlasLandFood_SetWorld(struct AtlasLandFood *pool,u32 seed,u16 version)
{
    if (!pool || (pool->seed==seed && pool->version==version)) return;
    memset(pool,0,sizeof(*pool));
    pool->seed=seed;
    pool->version=version;
}
void AtlasLandFood_Tick(struct AtlasLandFood *pool,unsigned elapsed)
{
    if (!pool) return;
    for (unsigned i=0;i<ATLAS_LAND_FOOD_SITES;i++)
    {
        u16 remaining=pool->sites[i].remaining;
        pool->sites[i].remaining=elapsed>=remaining ? 0 : remaining-elapsed;
    }
}
bool8 AtlasLandFood_Candidate(const struct AtlasLandFood *pool,s32 x,s32 y,unsigned layer)
{
    return pool && pool->version && layer==ATLAS_LAYER_SURFACE
        && y>=-ATLAS_WORLD_HALF_HEIGHT && y<ATLAS_WORLD_HALF_HEIGHT
        && !(Hash(pool,x,y)&15u);
}
u8 AtlasLandFood_Kind(const struct AtlasLandFood *pool,s32 x,s32 y,unsigned layer,unsigned habitat)
{
    if (!habitat || (habitat&~ATLAS_LAND_FOOD_ALL) || !AtlasLandFood_Candidate(pool,x,y,layer)) return 0;
    if (habitat!=ATLAS_LAND_FOOD_ALL) return habitat;
    return ((Hash(pool,x,y)>>4)&1u) ? ATLAS_LAND_FOOD_LEAF : ATLAS_LAND_FOOD_INVERTEBRATES;
}
static unsigned FreeSite(const struct AtlasLandFood *pool,s32 x,s32 y,bool8 remote)
{
    unsigned limit=ATLAS_LAND_FOOD_SITES-(remote ? 2 : 0);
    unsigned free=ATLAS_LAND_FOOD_SITES;
    x=CanonicalX(x);
    for (unsigned i=0;i<ATLAS_LAND_FOOD_SITES;i++)
    {
        const struct AtlasLandFoodSite *site=&pool->sites[i];
        if (site->remaining && site->x==x && site->y==y) return ATLAS_LAND_FOOD_SITES;
        if (!site->remaining && i<limit && free==ATLAS_LAND_FOOD_SITES) free=i;
    }
    return free;
}
static enum AtlasFoodOffer Offer(u8 kind,u16 species,unsigned appetite)
{
    if (!kind || appetite<BERRY_HUNGRY || appetite>BERRY_FULL_HUNGER) return ATLAS_FOOD_REFUSE;
    if (!(AtlasDiet_LandResourceMask(species)&kind)) return ATLAS_FOOD_REFUSE;
    return (AtlasDiet_LandFavorites(species)&kind) ? ATLAS_FOOD_PREFER : ATLAS_FOOD_ACCEPT;
}
enum AtlasFoodOffer AtlasLandFood_Offer(const struct AtlasLandFood *pool,s32 x,s32 y,unsigned layer,
    unsigned habitat,u16 species,unsigned appetite,bool8 remote)
{
    enum AtlasFoodOffer offer=Offer(AtlasLandFood_Kind(pool,x,y,layer,habitat),species,appetite);
    return offer && FreeSite(pool,x,y,remote)<ATLAS_LAND_FOOD_SITES ? offer : ATLAS_FOOD_REFUSE;
}
bool8 AtlasLandFood_Pick(struct AtlasLandFood *pool,s32 x,s32 y,unsigned layer,
    unsigned habitat,u16 species,unsigned appetite,bool8 remote)
{
    u8 kind=AtlasLandFood_Kind(pool,x,y,layer,habitat);
    if (!Offer(kind,species,appetite)) return FALSE;
    unsigned i=FreeSite(pool,x,y,remote);
    if (i>=ATLAS_LAND_FOOD_SITES) return FALSE;
    pool->sites[i]=(struct AtlasLandFoodSite){.x=CanonicalX(x),.y=y,
        .remaining=kind==ATLAS_LAND_FOOD_LEAF ? ATLAS_LAND_LEAF_GROWTH : ATLAS_LAND_INVERTEBRATE_GROWTH};
    return TRUE;
}
