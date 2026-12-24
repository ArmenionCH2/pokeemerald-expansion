#include "global.h"
#include "atlas_ride_trust.h"
#include "atlas_actor_admission.h"

static bool8 Valid(const struct AtlasRideTrust *m,const struct AtlasActorSpawnKey *key)
{
    return m && AtlasActor_SpawnKeyValid(key) && key->layer==ATLAS_LAYER_SURFACE
        && key->worldSeed==m->seed && key->generationVersion==m->version;
}

static struct AtlasRideTrustEntry *Find(struct AtlasRideTrust *m,const struct AtlasActorSpawnKey *key)
{
    if(!Valid(m,key))return NULL;
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)
        if(AtlasActor_SpawnKeyEquals(&m->entries[i].key,key))return &m->entries[i];
    return NULL;
}

static struct AtlasRideTrustEntry *Touch(struct AtlasRideTrust *m,const struct AtlasActorSpawnKey *key)
{
    if(!Valid(m,key))return NULL;
    struct AtlasRideTrustEntry *e=Find(m,key);
    if(!e)
    {
        unsigned victim=0;
        for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)
        {
            if(!m->entries[i].key.species){victim=i;break;}
            if(m->entries[i].age>m->entries[victim].age)victim=i;
        }
        e=&m->entries[victim];
        *e=(struct AtlasRideTrustEntry){.key=*key,.apart=TRUE};
    }
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)
        if(m->entries[i].key.species && m->entries[i].age<255)m->entries[i].age++;
    e->age=0;
    return e;
}

void AtlasRideTrust_SetWorld(struct AtlasRideTrust *m,u32 seed,u16 version)
{
    if(m && (m->seed!=seed || m->version!=version))
        *m=(struct AtlasRideTrust){.seed=seed,.version=version};
}

void AtlasRideTrust_Tick(struct AtlasRideTrust *m,
                         const struct AtlasActorSpawnKey *const *near,unsigned count)
{
    if(!m || count>ATLAS_ACTOR_ROSTER_CAPACITY || (count && !near))return;
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)
    {
        struct AtlasRideTrustEntry *e=&m->entries[i];
        if(!e->key.species)continue;
        if(e->cooldown)e->cooldown--;
        bool8 close=FALSE;
        for(unsigned j=0;j<count;j++)
            if(Valid(m,near[j]) && AtlasActor_SpawnKeyEquals(&e->key,near[j])){close=TRUE;break;}
        if(!close)e->apart=TRUE;
    }
}

unsigned AtlasRideTrust_Points(const struct AtlasRideTrust *m,const struct AtlasActorSpawnKey *key)
{
    if(!Valid(m,key))return 0;
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)
        if(AtlasActor_SpawnKeyEquals(&m->entries[i].key,key))return m->entries[i].points;
    return 0;
}

enum AtlasRideTrustResult AtlasRideTrust_Greet(struct AtlasRideTrust *m,
                                                const struct AtlasActorSpawnKey *key,bool8 calm)
{
    struct AtlasRideTrustEntry *e=Touch(m,key);
    if(!e)return ATLAS_RIDE_TRUST_REFUSED;
    if(e->cooldown)return ATLAS_RIDE_TRUST_WAIT;
    e->cooldown=ATLAS_RIDE_TRUST_COOLDOWN;
    if(!calm)return ATLAS_RIDE_TRUST_REFUSED;
    if(!e->apart)return ATLAS_RIDE_TRUST_SAME_VISIT;
    e->apart=FALSE;
    if(e->points<ATLAS_RIDE_TRUST_REQUIRED)e->points++;
    return ATLAS_RIDE_TRUST_GREETING;
}

void AtlasRideTrust_Care(struct AtlasRideTrust *m,const struct AtlasActorSpawnKey *key)
{
    struct AtlasRideTrustEntry *e=Touch(m,key);
    if(!e)return;
    unsigned points=e->points+2;
    e->points=points>ATLAS_RIDE_TRUST_REQUIRED?ATLAS_RIDE_TRUST_REQUIRED:points;
    e->apart=FALSE;
    e->cooldown=ATLAS_RIDE_TRUST_COOLDOWN;
}

enum AtlasRideTrustResult AtlasRideTrust_Request(struct AtlasRideTrust *m,
                                                  const struct AtlasActorSpawnKey *key,bool8 willing)
{
    struct AtlasRideTrustEntry *e=Touch(m,key);
    if(!e)return ATLAS_RIDE_TRUST_REFUSED;
    if(e->cooldown)return ATLAS_RIDE_TRUST_WAIT;
    e->cooldown=ATLAS_RIDE_TRUST_COOLDOWN;
    return willing && e->points>=ATLAS_RIDE_TRUST_REQUIRED
        ? ATLAS_RIDE_TRUST_READY : ATLAS_RIDE_TRUST_REFUSED;
}
