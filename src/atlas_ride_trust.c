#include "global.h"
#include "atlas_ride_trust.h"
#include "atlas_actor_admission.h"

static bool8 Valid(const struct AtlasRideTrust *m,const struct AtlasActorSpawnKey *key)
{
    return m && AtlasActor_SpawnKeyValid(key)
        && key->worldSeed==m->seed && key->generationVersion==m->version;
}

static struct AtlasRideTrustEntry *Find(struct AtlasRideTrust *m,const struct AtlasActorSpawnKey *key)
{
    if(!Valid(m,key))return NULL;
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)
        if(AtlasActor_SpawnKeyEquals(&m->entries[i].key,key))return &m->entries[i];
    return NULL;
}

/* First empty slot; otherwise the least recently touched zero-point
 * record. Only an actual new earning action may displace an earned bond
 * when all slots already contain earned points. Equal ages keep prior
 * deterministic lower-slot tie breaking; no ages change during selection. */
static unsigned Victim(const struct AtlasRideTrust *m,bool8 mayReplaceEarned)
{
    unsigned oldestZero=ATLAS_RIDE_TRUST_SLOTS, oldestEarned=ATLAS_RIDE_TRUST_SLOTS;
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)
    {
        const struct AtlasRideTrustEntry *e=&m->entries[i];
        if(!e->key.species)return i;
        unsigned *oldest=e->points?&oldestEarned:&oldestZero;
        if(*oldest==ATLAS_RIDE_TRUST_SLOTS || e->age>m->entries[*oldest].age)
            *oldest=i;
    }
    return oldestZero<ATLAS_RIDE_TRUST_SLOTS?oldestZero
        : mayReplaceEarned?oldestEarned:ATLAS_RIDE_TRUST_SLOTS;
}

static struct AtlasRideTrustEntry *Touch(struct AtlasRideTrust *m,const struct AtlasActorSpawnKey *key,
                                        bool8 mayReplaceEarned)
{
    if(!Valid(m,key))return NULL;
    struct AtlasRideTrustEntry *e=Find(m,key);
    if(!e)
    {
        unsigned victim=Victim(m,mayReplaceEarned);
        // An unknown refusal must never touch even the ages of earned
        // identities. No alias or fictional cooldown for the stranger.
        if(victim==ATLAS_RIDE_TRUST_SLOTS)return NULL;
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
    // A genuinely new calm greeting necessarily earns its first point;
    // a new rejected offer may only use free or zero-point storage.
    struct AtlasRideTrustEntry *e=Touch(m,key,calm);
    if(!e)return Valid(m,key)?ATLAS_RIDE_TRUST_UNTRACKED_REFUSED:ATLAS_RIDE_TRUST_REFUSED;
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
    // Caller already authorized an actual successful first-aid episode.
    struct AtlasRideTrustEntry *e=Touch(m,key,TRUE);
    if(!e)return;
    unsigned points=e->points+2;
    e->points=points>ATLAS_RIDE_TRUST_REQUIRED?ATLAS_RIDE_TRUST_REQUIRED:points;
    e->apart=FALSE;
    e->cooldown=ATLAS_RIDE_TRUST_COOLDOWN;
}

enum AtlasRideTrustResult AtlasRideTrust_Request(struct AtlasRideTrust *m,
                                                  const struct AtlasActorSpawnKey *key,bool8 willing)
{
    // A never-before-seen lifekey cannot already qualify for transport.
    struct AtlasRideTrustEntry *e=Touch(m,key,FALSE);
    if(!e)return Valid(m,key)?ATLAS_RIDE_TRUST_UNTRACKED_REFUSED:ATLAS_RIDE_TRUST_REFUSED;
    if(e->cooldown)return ATLAS_RIDE_TRUST_WAIT;
    e->cooldown=ATLAS_RIDE_TRUST_COOLDOWN;
    return willing && e->points>=ATLAS_RIDE_TRUST_REQUIRED
        ? ATLAS_RIDE_TRUST_READY : ATLAS_RIDE_TRUST_REFUSED;
}
