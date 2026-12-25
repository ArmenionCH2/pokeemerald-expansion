#include "global.h"
#include "atlas_spatial_memory.h"

static bool8 KeyMatchesWorld(const struct AtlasSpatialMemory *m,const struct AtlasActorSpawnKey *key)
{
    return m && m->version && AtlasActor_SpawnKeyValid(key)
        && key->layer==ATLAS_LAYER_SURFACE && key->worldSeed==m->seed
        && key->generationVersion==m->version;
}

static s32 CanonicalX(s32 x)
{
    // Reduce first even for INT_MIN.
    x%=ATLAS_WORLD_WIDTH;
    return x<0?x+ATLAS_WORLD_WIDTH:x;
}

static u32 Distance(s32 ax,s32 ay,s32 bx,s32 by)
{
    // All input coordinates have already been physically bounded.
    u32 dx=ax>bx?ax-bx:bx-ax,dy=ay>by?ay-by:by-ay;
    if(dx>ATLAS_WORLD_WIDTH-dx)dx=ATLAS_WORLD_WIDTH-dx;
    return dx+dy;
}

static unsigned Strength(const struct AtlasSpatialIndividual *i)
{
    unsigned total=0;
    for(unsigned p=0;p<ATLAS_SPATIAL_PLACES;p++)total+=i->places[p].strength;
    return total;
}

void AtlasSpatialMemory_Reset(struct AtlasSpatialMemory *m,u32 seed,u16 version)
{
    if(!m)return;
    memset(m,0,sizeof(*m));
    m->seed=seed;
    m->version=version;
}

void AtlasSpatialMemory_Advance(struct AtlasSpatialMemory *m,unsigned ticks)
{
    if(!m || !m->version || !ticks)return;
    // Divide before adding to avoid overflow with large elapsed tick input.
    unsigned steps=ticks/ATLAS_SPATIAL_DECAY_TICKS;
    unsigned remainder=m->decayClock+ticks%ATLAS_SPATIAL_DECAY_TICKS;
    if(remainder>=ATLAS_SPATIAL_DECAY_TICKS){remainder-=ATLAS_SPATIAL_DECAY_TICKS;steps++;}
    m->decayClock=remainder;
    if(!steps)return;
    for(unsigned i=0;i<ATLAS_SPATIAL_INDIVIDUALS;i++)
        for(unsigned p=0;p<ATLAS_SPATIAL_PLACES;p++)
        {
            struct AtlasSpatialRecord *v=&m->individuals[i].places[p];
            if(!v->strength)continue;
            if(steps>=v->strength)memset(v,0,sizeof(*v));
            else v->strength-=steps;
        }
}

/* Free key slots first; otherwise evict the weakest aggregate memory.
 * Stable array order breaks exact ties; recency comparison is modular
 * so wrapping the visit stamp does not reverse recent/oldest order. */
static struct AtlasSpatialIndividual *FindOrAllocate(struct AtlasSpatialMemory *m,
                                                   const struct AtlasActorSpawnKey *key,
                                                   bool8 *fresh)
{
    struct AtlasSpatialIndividual *free=NULL,*weak=NULL;
    unsigned weakest=0;
    for(unsigned k=0;k<ATLAS_SPATIAL_INDIVIDUALS;k++)
    {
        struct AtlasSpatialIndividual *i=&m->individuals[k];
        if(AtlasActor_SpawnKeyEquals(&i->key,key)){*fresh=FALSE;return i;}
        if(!i->key.species){if(!free)free=i;continue;}
        unsigned sum=Strength(i);
        if(!weak || sum<weakest ||
            (sum==weakest && m->serial-i->lastUse>m->serial-weak->lastUse))
            {weak=i;weakest=sum;}
    }
    struct AtlasSpatialIndividual *i=free?free:weak;
    // There are exactly four entries; one free or occupied candidate exists.
    if(!i)return NULL;
    memset(i,0,sizeof(*i));
    i->key=*key;
    *fresh=TRUE;
    return i;
}

static void Stamp(struct AtlasSpatialMemory *m,struct AtlasSpatialIndividual *i,
                  struct AtlasSpatialRecord *v,s32 x,s32 y)
{
    // A new visit (not each tick) updates address recency and visit anchor.
    v->stamp=++m->serial;
    i->lastUse=v->stamp;
    i->anchorX=x;i->anchorY=y;i->anchorAway=FALSE;
    v->departed=FALSE;
}

bool8 AtlasSpatialMemory_Observe(struct AtlasSpatialMemory *m,const struct AtlasActorSpawnKey *key,
                                s32 x,s32 y)
{
    if(!KeyMatchesWorld(m,key) || y < -ATLAS_WORLD_HALF_HEIGHT || y >= ATLAS_WORLD_HALF_HEIGHT)
        return FALSE;
    x=CanonicalX(x);
    bool8 fresh;
    struct AtlasSpatialIndividual *i=FindOrAllocate(m,key,&fresh);
    if(!i)return FALSE;
    if(!fresh && Distance(x,y,i->anchorX,i->anchorY)>ATLAS_SPATIAL_DEPART_RADIUS)
        i->anchorAway=TRUE;

    struct AtlasSpatialRecord *exact=NULL,*free=NULL,*weak=NULL;
    bool8 nearby=FALSE;
    for(unsigned p=0;p<ATLAS_SPATIAL_PLACES;p++)
    {
        struct AtlasSpatialRecord *v=&i->places[p];
        if(!v->strength){if(!free)free=v;continue;}
        u32 d=Distance(x,y,v->x,v->y);
        if(d>ATLAS_SPATIAL_DEPART_RADIUS)v->departed=TRUE;
        if(!d)exact=v;
        if(d<ATLAS_SPATIAL_PLACE_SPACING)nearby=TRUE;
        if(!weak || v->strength<weak->strength ||
            (v->strength==weak->strength && (v->visits<weak->visits ||
              (v->visits==weak->visits && m->serial-v->stamp>m->serial-weak->stamp))))weak=v;
    }
    if(exact)
    {
        if(!exact->departed)return FALSE;
        unsigned strength=exact->strength+ATLAS_SPATIAL_REINFORCEMENT;
        exact->strength=strength>ATLAS_SPATIAL_MAX_STRENGTH?ATLAS_SPATIAL_MAX_STRENGTH:strength;
        if(exact->visits<ATLAS_SPATIAL_MAX_VISITS)exact->visits++;
        Stamp(m,i,exact,x,y);
        return TRUE;
    }
    // Spacing protects limited destinations from adjacent step churn.
    // A fully forgotten but still occupied place must not relearn itself
    // every decay cycle while the creature remains in the same vicinity.
    if(nearby || (!fresh && !i->anchorAway))return FALSE;
    struct AtlasSpatialRecord *v=free?free:weak;
    if(!v)return FALSE;
    // A new single visit must not evict a stronger familiar location.
    if(!free && v->strength>ATLAS_SPATIAL_INITIAL_STRENGTH)return FALSE;
    memset(v,0,sizeof(*v));
    v->x=x;v->y=y;v->strength=ATLAS_SPATIAL_INITIAL_STRENGTH;v->visits=1;
    Stamp(m,i,v,x,y);
    return TRUE;
}

bool8 AtlasSpatialMemory_Get(const struct AtlasSpatialMemory *m,const struct AtlasActorSpawnKey *key,
                            unsigned index,struct AtlasSpatialPlace *out)
{
    if(!out)return FALSE;
    memset(out,0,sizeof(*out));
    if(!KeyMatchesWorld(m,key) || index>=ATLAS_SPATIAL_PLACES)return FALSE;
    for(unsigned i=0;i<ATLAS_SPATIAL_INDIVIDUALS;i++)
    {
        const struct AtlasSpatialIndividual *owner=&m->individuals[i];
        if(!AtlasActor_SpawnKeyEquals(&owner->key,key))continue;
        const struct AtlasSpatialRecord *v=&owner->places[index];
        if(!v->strength)return FALSE;
        out->x=v->x;out->y=v->y;out->strength=v->strength;out->visits=v->visits;
        return TRUE;
    }
    return FALSE;
}
