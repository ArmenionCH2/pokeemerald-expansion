#include "global.h"
#include "atlas_ride_trust.h"
#include <assert.h>
#include <stdio.h>

static struct AtlasActorSpawnKey Key(unsigned species,s32 x,unsigned layer)
{
    struct AtlasActorSpawnKey k={0};
    assert(AtlasActor_MakeSpawnKeyLayer(&k,42,x,20,species,34,layer));
    return k;
}

static void Wait(struct AtlasRideTrust *m,const struct AtlasActorSpawnKey *near)
{
    const struct AtlasActorSpawnKey *keys[]={near};
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_COOLDOWN;i++)
        AtlasRideTrust_Tick(m,near?keys:NULL,near?1:0);
}

#include "trust_retention_matrix.inc"

int main(void)
{
    struct AtlasRideTrust m={0};
    AtlasRideTrust_SetWorld(&m,42,34);
    struct AtlasActorSpawnKey a=Key(77,12,0),b=Key(77,13,0),water=Key(77,12,1);
    assert(AtlasRideTrust_Request(&m,&a,TRUE)==ATLAS_RIDE_TRUST_REFUSED);
    assert(AtlasRideTrust_Points(&m,&a)==0);
    assert(AtlasRideTrust_Greet(&m,&a,TRUE)==ATLAS_RIDE_TRUST_WAIT);
    Wait(&m,&a);
    assert(AtlasRideTrust_Greet(&m,&a,FALSE)==ATLAS_RIDE_TRUST_REFUSED);
    assert(AtlasRideTrust_Points(&m,&a)==0);
    Wait(&m,&a);
    assert(AtlasRideTrust_Greet(&m,&a,TRUE)==ATLAS_RIDE_TRUST_GREETING);
    for(unsigned i=0;i<12;i++)
    {
        Wait(&m,&a);
        assert(AtlasRideTrust_Greet(&m,&a,TRUE)==ATLAS_RIDE_TRUST_SAME_VISIT);
        assert(AtlasRideTrust_Points(&m,&a)==1);
    }
    // Separate departure must coexist with cooldown; another resident
    // with identical species and different birthplace never inherits trust.
    const struct AtlasActorSpawnKey *nearB[]={&b};
    AtlasRideTrust_Tick(&m,nearB,1);
    assert(AtlasRideTrust_Greet(&m,&a,TRUE)==ATLAS_RIDE_TRUST_WAIT);
    assert(AtlasRideTrust_Points(&m,&b)==0);
    Wait(&m,&b);
    assert(AtlasRideTrust_Greet(&m,&a,TRUE)==ATLAS_RIDE_TRUST_GREETING);
    Wait(&m,NULL);
    assert(AtlasRideTrust_Greet(&m,&a,TRUE)==ATLAS_RIDE_TRUST_GREETING);
    Wait(&m,&a);
    assert(AtlasRideTrust_Request(&m,&a,TRUE)==ATLAS_RIDE_TRUST_READY);
    assert(AtlasRideTrust_Request(&m,&a,TRUE)==ATLAS_RIDE_TRUST_WAIT);
    Wait(&m,&a);
    assert(AtlasRideTrust_Request(&m,&a,FALSE)==ATLAS_RIDE_TRUST_REFUSED);
    assert(AtlasRideTrust_Points(&m,&a)==3);
    // Successful care is a stronger interaction, but never instant trust.
    AtlasRideTrust_Care(&m,&b);
    Wait(&m,&b);
    assert(AtlasRideTrust_Points(&m,&b)==2);
    assert(AtlasRideTrust_Request(&m,&b,TRUE)==ATLAS_RIDE_TRUST_REFUSED);
    Wait(&m,NULL);
    assert(AtlasRideTrust_Greet(&m,&b,TRUE)==ATLAS_RIDE_TRUST_GREETING);
    Wait(&m,&b);
    assert(AtlasRideTrust_Request(&m,&b,TRUE)==ATLAS_RIDE_TRUST_READY);
    // Same birthplace/species on another layer is not the same resident.
    assert(AtlasRideTrust_Points(&m,&water)==0);
    assert(AtlasRideTrust_Greet(&m,&water,TRUE)==ATLAS_RIDE_TRUST_GREETING);
    Wait(&m,&water);
    assert(AtlasRideTrust_Greet(&m,&water,TRUE)==ATLAS_RIDE_TRUST_SAME_VISIT);
    assert(AtlasRideTrust_Points(&m,&water)==1);
    Wait(&m,&a);
    assert(AtlasRideTrust_Greet(&m,&water,TRUE)==ATLAS_RIDE_TRUST_GREETING);
    Wait(&m,NULL);
    assert(AtlasRideTrust_Greet(&m,&water,TRUE)==ATLAS_RIDE_TRUST_GREETING);
    Wait(&m,&water);
    assert(AtlasRideTrust_Request(&m,&water,TRUE)==ATLAS_RIDE_TRUST_READY);
    assert(AtlasRideTrust_Points(&m,&a)==3);
    struct AtlasActorSpawnKey invalid=water; invalid.layer=2;
    assert(AtlasRideTrust_Greet(&m,&invalid,TRUE)==ATLAS_RIDE_TRUST_REFUSED);
    struct AtlasActorSpawnKey old=a;old.worldSeed++;
    assert(AtlasRideTrust_Greet(&m,&old,TRUE)==ATLAS_RIDE_TRUST_REFUSED);
    for(unsigned i=0;i<4;i++)
    {
        struct AtlasActorSpawnKey other=Key(77,100+i,0);
        assert(AtlasRideTrust_Greet(&m,&other,TRUE)==ATLAS_RIDE_TRUST_GREETING);
    }
    assert(!AtlasRideTrust_Points(&m,&a) && !AtlasRideTrust_Points(&m,&b));
    AtlasRideTrust_SetWorld(&m,43,34);
    assert(!AtlasRideTrust_Points(&m,&a));
    for(unsigned i=0;i<ATLAS_RIDE_TRUST_SLOTS;i++)assert(!m.entries[i].key.species);
    RetentionMatrix();
    puts("PASS exact resident trust, separate visits, cooldown, care, refusal, layer/world identity and bounded eviction");
}
