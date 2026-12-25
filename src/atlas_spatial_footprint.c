#include "global.h"
#include "atlas_spatial_footprint.h"

enum {
    TERRAIN_MASK=15, STRENGTH_SHIFT=4,
    VISITS_MASK=15, DEPARTED=16, AGE_SHIFT=5, MAX_CELL_AGE=7
};

static unsigned Strength(const struct AtlasSpatialFootprintRecord *r){return r->terrainStrength>>STRENGTH_SHIFT;}
static unsigned Visits(const struct AtlasSpatialFootprintRecord *r){return r->visitsDepartureAge&VISITS_MASK;}
static unsigned Age(const struct AtlasSpatialFootprintRecord *r){return r->visitsDepartureAge>>AGE_SHIFT;}
static bool8 TerrainValid(unsigned t){return t>ATLAS_FOOTPRINT_WATER && t<ATLAS_FOOTPRINT_TERRAIN_COUNT;}

static bool8 KeyMatchesWorld(const struct AtlasSpatialFootprint *pool,const struct AtlasActorSpawnKey *key)
{
    return pool && pool->version && AtlasActor_SpawnKeyValid(key)
        && key->layer==ATLAS_LAYER_SURFACE && key->worldSeed==pool->seed
        && key->generationVersion==pool->version;
}

static s32 Wrap(s32 x)
{
    x%=ATLAS_WORLD_WIDTH;
    return x<0?x+ATLAS_WORLD_WIDTH:x;
}

static bool8 Offsets(const struct AtlasActorSpawnKey *key,s32 x,s32 y,s8 *dx,s8 *dy)
{
    if(y < -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    x=Wrap(x)-key->worldX;
    if(x>ATLAS_WORLD_WIDTH/2)x-=ATLAS_WORLD_WIDTH;
    else if(x < -ATLAS_WORLD_WIDTH/2)x+=ATLAS_WORLD_WIDTH;
    y-=key->worldY;
    if(x < -ATLAS_SPATIAL_FOOTPRINT_OFFSET || x>ATLAS_SPATIAL_FOOTPRINT_OFFSET
     || y < -ATLAS_SPATIAL_FOOTPRINT_OFFSET || y>ATLAS_SPATIAL_FOOTPRINT_OFFSET)return FALSE;
    *dx=x;*dy=y;
    return TRUE;
}

static unsigned Distance(s8 ax,s8 ay,s8 bx,s8 by)
{
    // All offsets are local signed tiles, so differences cannot overflow.
    return (ax>bx?ax-bx:bx-ax)+(ay>by?ay-by:by-ay);
}

void AtlasSpatialFootprint_Reset(struct AtlasSpatialFootprint *pool,u32 seed,u16 version)
{
    if(!pool)return;
    memset(pool,0,sizeof(*pool));pool->seed=seed;pool->version=version;
}

void AtlasSpatialFootprint_Advance(struct AtlasSpatialFootprint *pool,unsigned ticks)
{
    if(!pool || !pool->version || !ticks)return;
    unsigned steps=ticks/ATLAS_SPATIAL_FOOTPRINT_DECAY_TICKS;
    unsigned remainder=pool->decayClock+ticks%ATLAS_SPATIAL_FOOTPRINT_DECAY_TICKS;
    if(remainder>=ATLAS_SPATIAL_FOOTPRINT_DECAY_TICKS){remainder-=ATLAS_SPATIAL_FOOTPRINT_DECAY_TICKS;steps++;}
    pool->decayClock=remainder;
    if(!steps)return;
    for(unsigned i=0;i<ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS;i++)
        for(unsigned p=0;p<ATLAS_SPATIAL_FOOTPRINT_CELLS;p++)
        {
            struct AtlasSpatialFootprintRecord *r=&pool->individuals[i].cells[p];
            unsigned strength=Strength(r);
            if(!strength)continue;
            if(steps>=strength)memset(r,0,sizeof(*r));
            else r->terrainStrength=(r->terrainStrength&TERRAIN_MASK)|((strength-steps)<<STRENGTH_SHIFT);
        }
}

static unsigned TotalStrength(const struct AtlasSpatialFootprintIndividual *i)
{
    unsigned total=0;
    for(unsigned p=0;p<ATLAS_SPATIAL_FOOTPRINT_CELLS;p++)total+=Strength(&i->cells[p]);
    return total;
}

static struct AtlasSpatialFootprintIndividual *FindOrAllocate(struct AtlasSpatialFootprint *pool,
                                                const struct AtlasActorSpawnKey *key)
{
    struct AtlasSpatialFootprintIndividual *free=NULL,*weak=NULL;
    unsigned lowest=0;
    for(unsigned n=0;n<ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS;n++)
    {
        struct AtlasSpatialFootprintIndividual *i=&pool->individuals[n];
        if(AtlasActor_SpawnKeyEquals(&i->key,key))return i;
        if(!i->key.species){if(!free)free=i;continue;}
        // No 48-entry scans for ordinary, already-known owners: defer
        // aggregate eviction comparisons until no identity matched.
    }
    if(!free)
        for(unsigned n=0;n<ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS;n++)
        {
            struct AtlasSpatialFootprintIndividual *i=&pool->individuals[n];
            unsigned sum=TotalStrength(i);
            if(!weak || sum<lowest || (sum==lowest && i->age>weak->age))
                {weak=i;lowest=sum;}
        }
    struct AtlasSpatialFootprintIndividual *i=free?free:weak;
    if(!i)return NULL;
    memset(i,0,sizeof(*i));i->key=*key;
    return i;
}

static void Touch(struct AtlasSpatialFootprint *pool,struct AtlasSpatialFootprintIndividual *owner,
                  struct AtlasSpatialFootprintRecord *record)
{
    // Bounded relative ages, not a wrapping clock saved in every cell.
    // Once saturated, equal recency ties deterministically by slot index.
    for(unsigned n=0;n<ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS;n++)
    {
        struct AtlasSpatialFootprintIndividual *i=&pool->individuals[n];
        if(i!=owner && i->key.species && i->age<255)i->age++;
    }
    owner->age=0;
    for(unsigned p=0;p<ATLAS_SPATIAL_FOOTPRINT_CELLS;p++)
    {
        struct AtlasSpatialFootprintRecord *r=&owner->cells[p];
        if(r!=record && Strength(r) && Age(r)<MAX_CELL_AGE)
            r->visitsDepartureAge+=1u<<AGE_SHIFT;
    }
    // Preserve visit count, clear departure and age only on now-recorded visit.
    record->visitsDepartureAge&=VISITS_MASK;
}

static bool8 Weaker(const struct AtlasSpatialFootprintRecord *a,const struct AtlasSpatialFootprintRecord *b)
{
    return Strength(a)<Strength(b)
        || (Strength(a)==Strength(b) &&
            (Visits(a)<Visits(b) || (Visits(a)==Visits(b) && Age(a)>Age(b))));
}

bool8 AtlasSpatialFootprint_Observe(struct AtlasSpatialFootprint *pool,const struct AtlasActorSpawnKey *key,
                                    s32 x,s32 y,u8 terrain)
{
    s8 dx,dy;
    if(!KeyMatchesWorld(pool,key) || !TerrainValid(terrain) || !Offsets(key,x,y,&dx,&dy))return FALSE;
    struct AtlasSpatialFootprintIndividual *owner=FindOrAllocate(pool,key);
    if(!owner)return FALSE;
    // Only a distinct settled position needs the footprint stencil/eviction
    // scan. Idle field frames neither give recency credit nor refresh decay.
    if(owner->observed && owner->lastDx==dx && owner->lastDy==dy)return FALSE;
    owner->observed=TRUE;owner->lastDx=dx;owner->lastDy=dy;
    struct AtlasSpatialFootprintRecord *same=NULL,*free=NULL,*weak=NULL;
    for(unsigned p=0;p<ATLAS_SPATIAL_FOOTPRINT_CELLS;p++)
    {
        struct AtlasSpatialFootprintRecord *r=&owner->cells[p];
        if(!Strength(r)){if(!free)free=r;continue;}
        unsigned distance=Distance(dx,dy,r->dx,r->dy);
        if(!distance)same=r;
        if(distance>ATLAS_SPATIAL_FOOTPRINT_DEPART_RADIUS)r->visitsDepartureAge|=DEPARTED;
        if(!weak || Weaker(r,weak))weak=r;
    }
    if(same)
    {
        if(!(same->visitsDepartureAge&DEPARTED))return FALSE;
        unsigned strength=Strength(same)+ATLAS_SPATIAL_FOOTPRINT_REINFORCEMENT,visits=Visits(same)+1;
        if(strength>ATLAS_SPATIAL_FOOTPRINT_MAX_STRENGTH)strength=ATLAS_SPATIAL_FOOTPRINT_MAX_STRENGTH;
        if(visits>ATLAS_SPATIAL_FOOTPRINT_MAX_VISITS)visits=ATLAS_SPATIAL_FOOTPRINT_MAX_VISITS;
        same->terrainStrength=terrain|(strength<<STRENGTH_SHIFT);
        same->visitsDepartureAge=visits;
        Touch(pool,owner,same);
        return TRUE;
    }
    struct AtlasSpatialFootprintRecord *r=free?free:weak;
    if(!r || (!free && Strength(r)>ATLAS_SPATIAL_FOOTPRINT_INITIAL_STRENGTH))return FALSE;
    r->dx=dx;r->dy=dy;
    r->terrainStrength=terrain|(ATLAS_SPATIAL_FOOTPRINT_INITIAL_STRENGTH<<STRENGTH_SHIFT);
    r->visitsDepartureAge=1;
    Touch(pool,owner,r);
    return TRUE;
}

static const struct AtlasSpatialFootprintIndividual *FindOwner(const struct AtlasSpatialFootprint *pool,
                                                               const struct AtlasActorSpawnKey *key)
{
    for(unsigned i=0;i<ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS;i++)
        if(AtlasActor_SpawnKeyEquals(&pool->individuals[i].key,key))return &pool->individuals[i];
    return NULL;
}

static bool8 Decode(const struct AtlasSpatialFootprintRecord *r,const struct AtlasActorSpawnKey *key,
                    struct AtlasSpatialFootprintCell *out)
{
    if(!Strength(r) || !TerrainValid(r->terrainStrength&TERRAIN_MASK)|| !Visits(r)
     || r->dx < -ATLAS_SPATIAL_FOOTPRINT_OFFSET || r->dy < -ATLAS_SPATIAL_FOOTPRINT_OFFSET)return FALSE;
    s32 y=key->worldY+r->dy;
    if(y < -ATLAS_WORLD_HALF_HEIGHT || y>=ATLAS_WORLD_HALF_HEIGHT)return FALSE;
    out->x=Wrap(key->worldX+r->dx);out->y=y;
    out->terrain=r->terrainStrength&TERRAIN_MASK;
    out->strength=Strength(r);out->visits=Visits(r);out->age=Age(r);
    return TRUE;
}

bool8 AtlasSpatialFootprint_Get(const struct AtlasSpatialFootprint *pool,const struct AtlasActorSpawnKey *key,
                                unsigned index,struct AtlasSpatialFootprintCell *out)
{
    if(!out)return FALSE;
    memset(out,0,sizeof(*out));
    if(!KeyMatchesWorld(pool,key) || index>=ATLAS_SPATIAL_FOOTPRINT_CELLS)return FALSE;
    const struct AtlasSpatialFootprintIndividual *owner=FindOwner(pool,key);
    return owner && Decode(&owner->cells[index],key,out);
}

bool8 AtlasSpatialFootprint_Find(const struct AtlasSpatialFootprint *pool,const struct AtlasActorSpawnKey *key,
                                 s32 x,s32 y,struct AtlasSpatialFootprintCell *out)
{
    s8 dx,dy;
    if(!out)return FALSE;
    memset(out,0,sizeof(*out));
    if(!KeyMatchesWorld(pool,key) || !Offsets(key,x,y,&dx,&dy))return FALSE;
    const struct AtlasSpatialFootprintIndividual *owner=FindOwner(pool,key);
    if(!owner)return FALSE;
    for(unsigned p=0;p<ATLAS_SPATIAL_FOOTPRINT_CELLS;p++)
    {
        const struct AtlasSpatialFootprintRecord *r=&owner->cells[p];
        if(Strength(r) && r->dx==dx && r->dy==dy)return Decode(r,key,out);
    }
    return FALSE;
}
