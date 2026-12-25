#include "global.h"
#include "atlas_spatial_memory.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static struct AtlasActorSpawnKey Key(s32 x,s32 y,u16 species)
{
    struct AtlasActorSpawnKey key;
    assert(AtlasActor_MakeSpawnKey(&key,42,x,y,species,54));
    return key;
}

static void Expect(const struct AtlasSpatialMemory *m,const struct AtlasActorSpawnKey *key,
                   unsigned index,s32 x,s32 y,unsigned strength,unsigned visits)
{
    struct AtlasSpatialPlace p;
    assert(AtlasSpatialMemory_Get(m,key,index,&p));
    assert(p.x==x && p.y==y && p.strength==strength && p.visits==visits);
}

static void Absent(const struct AtlasSpatialMemory *m,const struct AtlasActorSpawnKey *key,unsigned index)
{
    struct AtlasSpatialPlace p={.x=1,.y=2,.strength=3,.visits=4};
    assert(!AtlasSpatialMemory_Get(m,key,index,&p));
    assert(!p.x&&!p.y&&!p.strength&&!p.visits);
}

static void OrdinaryVisits(void)
{
    struct AtlasSpatialMemory m;
    struct AtlasActorSpawnKey key=Key(1000,1000,12);
    AtlasSpatialMemory_Reset(&m,42,54);
    for(unsigned p=0;p<ATLAS_SPATIAL_PLACES;p++)Absent(&m,&key,p);
    // Birthplace alone cannot imply any personally observed destination.
    assert(AtlasSpatialMemory_Observe(&m,&key,30,40));
    Expect(&m,&key,0,30,40,4,1);
    for(unsigned spin=0;spin<1000;spin++)
    {
        assert(!AtlasSpatialMemory_Observe(&m,&key,30,40));
        assert(!AtlasSpatialMemory_Observe(&m,&key,32,40));
        assert(!AtlasSpatialMemory_Observe(&m,&key,31,39));
        assert(!AtlasSpatialMemory_Observe(&m,&key,30,40));
    }
    Expect(&m,&key,0,30,40,4,1);
    Absent(&m,&key,1);
    // Actual distance three departs the two-tile neighborhood, but is
    // not far enough to become a different destination.
    assert(!AtlasSpatialMemory_Observe(&m,&key,33,40));
    assert(AtlasSpatialMemory_Observe(&m,&key,30,40));
    Expect(&m,&key,0,30,40,8,2);
    Absent(&m,&key,1);
    assert(AtlasSpatialMemory_Observe(&m,&key,34,40));
    Expect(&m,&key,1,34,40,4,1);
    // Exact return, after personally observed departure, reinforces.
    assert(AtlasSpatialMemory_Observe(&m,&key,30,40));
    Expect(&m,&key,0,30,40,12,3);
    for(unsigned rep=4;rep<100;rep++)
    {
        assert(!AtlasSpatialMemory_Observe(&m,&key,30,43));
        assert(AtlasSpatialMemory_Observe(&m,&key,30,40));
        Expect(&m,&key,0,30,40,15,rep>15?15:rep);
    }
    assert(!AtlasSpatialMemory_Observe(&m,&key,30,40));
    Expect(&m,&key,1,34,40,4,1);
    // Time passes only by explicit active-field ticks; not by read or
    // unsuccessful/stationary observations.
    AtlasSpatialMemory_Advance(&m,ATLAS_SPATIAL_DECAY_TICKS-1);
    Expect(&m,&key,0,30,40,15,15);
    AtlasSpatialMemory_Advance(&m,1);
    Expect(&m,&key,0,30,40,14,15);
    Expect(&m,&key,1,34,40,3,1);
    AtlasSpatialMemory_Advance(&m,3*ATLAS_SPATIAL_DECAY_TICKS);
    Expect(&m,&key,0,30,40,11,15);
    Absent(&m,&key,1);
    // This cannot loop billions of times nor resurrect a forgotten place
    // just because the creature is still sitting at the old address.
    AtlasSpatialMemory_Advance(&m,UINT_MAX);
    assert(m.decayClock<ATLAS_SPATIAL_DECAY_TICKS);
    Absent(&m,&key,0);
    assert(!AtlasSpatialMemory_Observe(&m,&key,30,40));
    assert(!AtlasSpatialMemory_Observe(&m,&key,31,40));
    assert(!AtlasSpatialMemory_Observe(&m,&key,32,40));
    assert(AtlasSpatialMemory_Observe(&m,&key,34,40));
    Expect(&m,&key,0,34,40,4,1);
}

static void IdentityAndBounds(void)
{
    struct AtlasSpatialMemory m,before;
    struct AtlasActorSpawnKey key=Key(200,300,12),other=Key(200,301,12);
    AtlasSpatialMemory_Reset(&m,42,54);
    assert(AtlasSpatialMemory_Observe(&m,&key,100,100));
    assert(AtlasSpatialMemory_Observe(&m,&other,100,100));
    Expect(&m,&key,0,100,100,4,1);
    Expect(&m,&other,0,100,100,4,1);
    assert(!AtlasSpatialMemory_Observe(&m,&key,103,100));
    assert(AtlasSpatialMemory_Observe(&m,&key,100,100));
    Expect(&m,&key,0,100,100,8,2);
    Expect(&m,&other,0,100,100,4,1);

    before=m;
    struct AtlasActorSpawnKey bad[]={key,key,key,key,key,key,key};
    bad[0].worldSeed=43;
    bad[1].generationVersion=55;
    bad[2].layer=ATLAS_LAYER_UNDERWATER;
    bad[3].species=0;
    bad[4].worldX=-1;
    bad[5].worldY=ATLAS_WORLD_HALF_HEIGHT;
    bad[6].layer=3;
    for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);i++)
    {
        assert(!AtlasSpatialMemory_Observe(&m,&bad[i],100,100));
        Absent(&m,&bad[i],0);
        assert(!memcmp(&m,&before,sizeof(m)));
    }
    assert(!AtlasSpatialMemory_Observe(&m,&key,100,ATLAS_WORLD_HALF_HEIGHT));
    assert(!AtlasSpatialMemory_Observe(&m,&key,100,-ATLAS_WORLD_HALF_HEIGHT-1));
    assert(!AtlasSpatialMemory_Observe(&m,&key,INT_MAX,INT_MIN));
    assert(!AtlasSpatialMemory_Observe(NULL,&key,100,100));
    assert(!AtlasSpatialMemory_Observe(&m,NULL,100,100));
    assert(!AtlasSpatialMemory_Get(&m,&key,0,NULL));
    Absent(&m,&key,4);Absent(&m,&key,UINT_MAX);
    Absent(NULL,&key,0);Absent(&m,NULL,0);
    AtlasSpatialMemory_Advance(&m,0);
    AtlasSpatialMemory_Advance(NULL,UINT_MAX);
    AtlasSpatialMemory_Reset(NULL,1,54);
    assert(!memcmp(&m,&before,sizeof(m)));
    AtlasSpatialMemory_Reset(&m,44,54);
    Absent(&m,&key,0);
    assert(!AtlasSpatialMemory_Observe(&m,&key,100,100));
    AtlasSpatialMemory_Reset(&m,42,0);
    assert(!AtlasSpatialMemory_Observe(&m,&key,100,100));
    AtlasSpatialMemory_Reset(&m,42,54);
    Absent(&m,&key,0);

    // Longitude seam and both poles. A two-cell wrapped displacement
    // cannot fake departure; four cells is a genuinely different place.
    assert(AtlasSpatialMemory_Observe(&m,&key,-1,-ATLAS_WORLD_HALF_HEIGHT));
    Expect(&m,&key,0,ATLAS_WORLD_WIDTH-1,-ATLAS_WORLD_HALF_HEIGHT,4,1);
    assert(!AtlasSpatialMemory_Observe(&m,&key,1,-ATLAS_WORLD_HALF_HEIGHT));
    assert(!AtlasSpatialMemory_Observe(&m,&key,ATLAS_WORLD_WIDTH-1,-ATLAS_WORLD_HALF_HEIGHT));
    assert(!AtlasSpatialMemory_Observe(&m,&key,2,-ATLAS_WORLD_HALF_HEIGHT));
    assert(AtlasSpatialMemory_Observe(&m,&key,-1,-ATLAS_WORLD_HALF_HEIGHT));
    Expect(&m,&key,0,ATLAS_WORLD_WIDTH-1,-ATLAS_WORLD_HALF_HEIGHT,8,2);
    assert(AtlasSpatialMemory_Observe(&m,&key,3,-ATLAS_WORLD_HALF_HEIGHT));
    Expect(&m,&key,1,3,-ATLAS_WORLD_HALF_HEIGHT,4,1);
    assert(AtlasSpatialMemory_Observe(&m,&key,INT_MIN,ATLAS_WORLD_HALF_HEIGHT-1));
    s64 expected=(s64)INT_MIN%ATLAS_WORLD_WIDTH;
    if(expected<0)expected+=ATLAS_WORLD_WIDTH;
    Expect(&m,&key,2,expected,ATLAS_WORLD_HALF_HEIGHT-1,4,1);
}

static void Eviction(void)
{
    struct AtlasSpatialMemory m;
    struct AtlasActorSpawnKey key=Key(1,1,12);
    AtlasSpatialMemory_Reset(&m,42,54);
    // Exercise modular recency across serial wrap on a tiny host fixture.
    m.serial=UINT_MAX-1;
    for(unsigned i=0;i<ATLAS_SPATIAL_PLACES;i++)
        assert(AtlasSpatialMemory_Observe(&m,&key,100+4*i,100));
    assert(AtlasSpatialMemory_Observe(&m,&key,100,100));
    Expect(&m,&key,0,100,100,8,2);
    assert(AtlasSpatialMemory_Observe(&m,&key,116,100));
    // Keep strong first item; replace oldest of the weak ones in place.
    Expect(&m,&key,1,116,100,4,1);
    Expect(&m,&key,2,108,100,4,1);
    Expect(&m,&key,3,112,100,4,1);
    const unsigned x[]={100,116,108,112};
    for(unsigned i=1;i<4;i++)
    {
        assert(!AtlasSpatialMemory_Observe(&m,&key,x[i],103));
        assert(AtlasSpatialMemory_Observe(&m,&key,x[i],100));
        Expect(&m,&key,i,x[i],100,8,2);
    }
    // New weak one-time observation cannot displace four strong places.
    assert(!AtlasSpatialMemory_Observe(&m,&key,200,100));
    for(unsigned i=0;i<4;i++)Expect(&m,&key,i,x[i],100,8,2);
    AtlasSpatialMemory_Advance(&m,4*ATLAS_SPATIAL_DECAY_TICKS);
    assert(AtlasSpatialMemory_Observe(&m,&key,200,100));
    Expect(&m,&key,0,200,100,4,1);
    for(unsigned i=1;i<4;i++)Expect(&m,&key,i,x[i],100,4,2);

    AtlasSpatialMemory_Reset(&m,42,54);
    struct AtlasActorSpawnKey ids[5];
    for(unsigned i=0;i<5;i++)ids[i]=Key(10+i,10,12);
    for(unsigned i=0;i<4;i++)assert(AtlasSpatialMemory_Observe(&m,&ids[i],100+i,100));
    assert(!AtlasSpatialMemory_Observe(&m,&ids[0],100,103));
    assert(AtlasSpatialMemory_Observe(&m,&ids[0],100,100));
    assert(AtlasSpatialMemory_Observe(&m,&ids[4],104,100));
    Expect(&m,&ids[0],0,100,100,8,2);
    Absent(&m,&ids[1],0);
    for(unsigned i=2;i<5;i++)Expect(&m,&ids[i],0,100+i,100,4,1);
}

static u32 Next(u32 *state)
{
    *state^=*state<<13;*state^=*state>>17;*state^=*state<<5;return *state;
}

static unsigned Fuzz(void)
{
    struct AtlasSpatialMemory m;
    struct AtlasActorSpawnKey ids[8];
    for(unsigned i=0;i<8;i++)ids[i]=Key(1000+i,10,15);
    AtlasSpatialMemory_Reset(&m,42,54);
    u32 rand=0x57A7E1D;
    for(unsigned tick=0;tick<12000;tick++)
    {
        unsigned k=Next(&rand)%8;
        s32 x=(s32)(Next(&rand)%35)-17,y=(s32)(Next(&rand)%30)-15;
        (void)AtlasSpatialMemory_Observe(&m,&ids[k],x,y);
        if(tick%29==0)AtlasSpatialMemory_Advance(&m,Next(&rand)%10801);
        assert(m.decayClock<ATLAS_SPATIAL_DECAY_TICKS);
        for(unsigned i=0;i<ATLAS_SPATIAL_INDIVIDUALS;i++)
        {
            const struct AtlasSpatialIndividual *owner=&m.individuals[i];
            if(!owner->key.species)continue;
            for(unsigned j=0;j<i;j++)
                assert(!AtlasActor_SpawnKeyEquals(&owner->key,&m.individuals[j].key));
            for(unsigned p=0;p<ATLAS_SPATIAL_PLACES;p++)
            {
                const struct AtlasSpatialRecord *v=&owner->places[p];
                if(!v->strength){Absent(&m,&owner->key,p);continue;}
                assert(v->strength<=15 && v->visits && v->visits<=15);
                assert(v->x>=0 && v->x<ATLAS_WORLD_WIDTH);
                assert(v->y>=-ATLAS_WORLD_HALF_HEIGHT && v->y<ATLAS_WORLD_HALF_HEIGHT);
                for(unsigned q=0;q<p;q++)
                {
                    const struct AtlasSpatialRecord *w=&owner->places[q];
                    if(!w->strength)continue;
                    unsigned dx=v->x>w->x?v->x-w->x:w->x-v->x;
                    unsigned dy=v->y>w->y?v->y-w->y:w->y-v->y;
                    if(dx>ATLAS_WORLD_WIDTH-dx)dx=ATLAS_WORLD_WIDTH-dx;
                    assert(dx+dy>=ATLAS_SPATIAL_PLACE_SPACING);
                }
                Expect(&m,&owner->key,p,v->x,v->y,v->strength,v->visits);
            }
        }
    }
    return 12000;
}

int main(void)
{
    OrdinaryVisits();IdentityAndBounds();Eviction();
    printf("Spatial memory: %u bounded randomized transitions; exact identity/coordinate, visit reinforcement, decay, wrap/pole, and weakest eviction receipts; %zu bytes.\n",
        Fuzz(),sizeof(struct AtlasSpatialMemory));
    return 0;
}
