#include "global.h"
#include "atlas_spatial_footprint.h"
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

static void Zero(const struct AtlasSpatialFootprintCell *c)
{
    assert(!c->x&&!c->y&&!c->terrain&&!c->strength&&!c->visits&&!c->age);
}

static void Absent(const struct AtlasSpatialFootprint *pool,const struct AtlasActorSpawnKey *key,s32 x,s32 y)
{
    struct AtlasSpatialFootprintCell c={.x=1,.y=2,.terrain=3,.strength=4,.visits=5,.age=6};
    assert(!AtlasSpatialFootprint_Find(pool,key,x,y,&c));
    Zero(&c);
}

static struct AtlasSpatialFootprintCell Find(const struct AtlasSpatialFootprint *pool,
                                            const struct AtlasActorSpawnKey *key,s32 x,s32 y,
                                            unsigned terrain,unsigned strength,unsigned visits)
{
    struct AtlasSpatialFootprintCell c;
    assert(AtlasSpatialFootprint_Find(pool,key,x,y,&c));
    x%=ATLAS_WORLD_WIDTH;if(x<0)x+=ATLAS_WORLD_WIDTH;
    assert(c.x==x&&c.y==y&&c.terrain==terrain&&c.strength==strength&&c.visits==visits);
    return c;
}

static void VisitsAndFade(void)
{
    struct AtlasSpatialFootprint m;
    struct AtlasActorSpawnKey key=Key(1000,1000,12);
    AtlasSpatialFootprint_Reset(&m,42,54);
    Absent(&m,&key,1000,1000);
    assert(AtlasSpatialFootprint_Observe(&m,&key,1010,1010,ATLAS_FOOTPRINT_GREEN));
    Find(&m,&key,1010,1010,ATLAS_FOOTPRINT_GREEN,4,1);
    // Only the exact seen cell exists. Birth, sides and an imagined path
    // never appear as observed terrain or teleportable destinations.
    Absent(&m,&key,1000,1000);Absent(&m,&key,1010,1011);
    for(unsigned n=0;n<100;n++)
        assert(!AtlasSpatialFootprint_Observe(&m,&key,1010,1010,ATLAS_FOOTPRINT_ROCK));
    Find(&m,&key,1010,1010,ATLAS_FOOTPRINT_GREEN,4,1);
    assert(AtlasSpatialFootprint_Observe(&m,&key,1011,1010,ATLAS_FOOTPRINT_SAND));
    Find(&m,&key,1011,1010,ATLAS_FOOTPRINT_SAND,4,1);
    // A one-step oscillation is not departure.
    assert(!AtlasSpatialFootprint_Observe(&m,&key,1010,1010,ATLAS_FOOTPRINT_GREEN));
    assert(!AtlasSpatialFootprint_Observe(&m,&key,1011,1010,ATLAS_FOOTPRINT_SAND));
    Find(&m,&key,1010,1010,ATLAS_FOOTPRINT_GREEN,4,1);
    assert(AtlasSpatialFootprint_Observe(&m,&key,1012,1010,ATLAS_FOOTPRINT_SNOW));
    assert(AtlasSpatialFootprint_Observe(&m,&key,1010,1010,ATLAS_FOOTPRINT_ROCK));
    Find(&m,&key,1010,1010,ATLAS_FOOTPRINT_ROCK,8,2);
    Find(&m,&key,1011,1010,ATLAS_FOOTPRINT_SAND,4,1);
    Absent(&m,&key,1011,1011);
    for(unsigned visit=3;visit<=30;visit++)
    {
        assert(AtlasSpatialFootprint_Observe(&m,&key,1012,1010,ATLAS_FOOTPRINT_SNOW));
        assert(AtlasSpatialFootprint_Observe(&m,&key,1010,1010,ATLAS_FOOTPRINT_ROCK));
        Find(&m,&key,1010,1010,ATLAS_FOOTPRINT_ROCK,visit==3?12:15,visit>15?15:visit);
    }
    // Actual captured colors fade in stages; eligibility of faded
    // remembered cells is checked separately by the caller's anchor.
    assert((unsigned)ATLAS_SPATIAL_FOOTPRINT_MIN_SELECT==(unsigned)ATLAS_SPATIAL_MIN_DESTINATION_STRENGTH);
    for(unsigned n=0;n<32;n++)
        assert(AtlasSpatialFootprint_Phase(n)==(n>15?0:n>=4?4:n));
    AtlasSpatialFootprint_Advance(&m,ATLAS_SPATIAL_FOOTPRINT_DECAY_TICKS-1);
    Find(&m,&key,1011,1010,ATLAS_FOOTPRINT_SAND,4,1);
    for(unsigned n=3;n>=1;n--)
    {
        AtlasSpatialFootprint_Advance(&m,n==3?1:ATLAS_SPATIAL_FOOTPRINT_DECAY_TICKS);
        Find(&m,&key,1011,1010,ATLAS_FOOTPRINT_SAND,n,1);
        Find(&m,&key,1010,1010,ATLAS_FOOTPRINT_ROCK,11+n,15);
    }
    AtlasSpatialFootprint_Advance(&m,ATLAS_SPATIAL_FOOTPRINT_DECAY_TICKS);
    Absent(&m,&key,1011,1010);
    Find(&m,&key,1010,1010,ATLAS_FOOTPRINT_ROCK,11,15);
    AtlasSpatialFootprint_Advance(&m,UINT_MAX);
    assert(m.decayClock<ATLAS_SPATIAL_FOOTPRINT_DECAY_TICKS);
    Absent(&m,&key,1010,1010);
    // Still occupied, no magically refreshed expired map.
    assert(!AtlasSpatialFootprint_Observe(&m,&key,1010,1010,ATLAS_FOOTPRINT_ROCK));
    Absent(&m,&key,1010,1010);
    assert(AtlasSpatialFootprint_Observe(&m,&key,1011,1010,ATLAS_FOOTPRINT_SAND));
    Find(&m,&key,1011,1010,ATLAS_FOOTPRINT_SAND,4,1);
}

static void ExactIdentityAndBounds(void)
{
    struct AtlasSpatialFootprint m,before;
    struct AtlasActorSpawnKey key=Key(ATLAS_WORLD_WIDTH-1,-ATLAS_WORLD_HALF_HEIGHT,12);
    struct AtlasActorSpawnKey other=Key(ATLAS_WORLD_WIDTH-1,-ATLAS_WORLD_HALF_HEIGHT+1,12);
    AtlasSpatialFootprint_Reset(&m,42,54);
    assert(AtlasSpatialFootprint_Observe(&m,&key,-1,-ATLAS_WORLD_HALF_HEIGHT,ATLAS_FOOTPRINT_GREEN));
    Find(&m,&key,ATLAS_WORLD_WIDTH-1,-ATLAS_WORLD_HALF_HEIGHT,ATLAS_FOOTPRINT_GREEN,4,1);
    assert(AtlasSpatialFootprint_Observe(&m,&key,126,-ATLAS_WORLD_HALF_HEIGHT+127,ATLAS_FOOTPRINT_WOODED));
    Find(&m,&key,126,-ATLAS_WORLD_HALF_HEIGHT+127,ATLAS_FOOTPRINT_WOODED,4,1);
    assert(AtlasSpatialFootprint_Observe(&m,&key,-128,-ATLAS_WORLD_HALF_HEIGHT,ATLAS_FOOTPRINT_ROCK));
    Find(&m,&key,-128,-ATLAS_WORLD_HALF_HEIGHT,ATLAS_FOOTPRINT_ROCK,4,1);
    assert(AtlasSpatialFootprint_Observe(&m,&other,126,-ATLAS_WORLD_HALF_HEIGHT+127,ATLAS_FOOTPRINT_SAND));
    Find(&m,&other,126,-ATLAS_WORLD_HALF_HEIGHT+127,ATLAS_FOOTPRINT_SAND,4,1);
    Absent(&m,&other,-128,-ATLAS_WORLD_HALF_HEIGHT);

    before=m;
    struct AtlasActorSpawnKey bad[]={key,key,key,key,key,key,key};
    bad[0].worldSeed=43;bad[1].generationVersion=55;bad[2].layer=ATLAS_LAYER_UNDERWATER;
    bad[3].species=0;bad[4].worldX=-1;bad[5].worldY=ATLAS_WORLD_HALF_HEIGHT;bad[6].layer=3;
    for(unsigned i=0;i<sizeof(bad)/sizeof(bad[0]);i++)
    {
        assert(!AtlasSpatialFootprint_Observe(&m,&bad[i],-1,-ATLAS_WORLD_HALF_HEIGHT,2));
        Absent(&m,&bad[i],-1,-ATLAS_WORLD_HALF_HEIGHT);
        assert(!memcmp(&m,&before,sizeof(m)));
    }
    for(unsigned terrain=0;terrain<256;terrain++)
        if(terrain<2||terrain>=ATLAS_FOOTPRINT_TERRAIN_COUNT)
            assert(!AtlasSpatialFootprint_Observe(&m,&key,-1,-ATLAS_WORLD_HALF_HEIGHT,terrain));
    const s32 xs[]={127,-129,-1,-1,-1,INT_MAX};
    const s32 ys[]={-ATLAS_WORLD_HALF_HEIGHT,-ATLAS_WORLD_HALF_HEIGHT,-ATLAS_WORLD_HALF_HEIGHT+128,
                    -ATLAS_WORLD_HALF_HEIGHT-1,ATLAS_WORLD_HALF_HEIGHT,INT_MIN};
    for(unsigned i=0;i<sizeof(xs)/sizeof(xs[0]);i++)
    {
        assert(!AtlasSpatialFootprint_Observe(&m,&key,xs[i],ys[i],2));
        Absent(&m,&key,xs[i],ys[i]);
    }
    assert(!AtlasSpatialFootprint_Observe(NULL,&key,-1,-ATLAS_WORLD_HALF_HEIGHT,2));
    assert(!AtlasSpatialFootprint_Observe(&m,NULL,-1,-ATLAS_WORLD_HALF_HEIGHT,2));
    assert(!AtlasSpatialFootprint_Find(&m,&key,-1,-ATLAS_WORLD_HALF_HEIGHT,NULL));
    assert(!AtlasSpatialFootprint_Get(&m,&key,0,NULL));
    struct AtlasSpatialFootprintCell c;
    assert(!AtlasSpatialFootprint_Get(&m,&key,48,&c));Zero(&c);
    assert(!AtlasSpatialFootprint_Get(&m,&key,UINT_MAX,&c));Zero(&c);
    assert(!AtlasSpatialFootprint_Get(NULL,&key,0,&c));Zero(&c);
    AtlasSpatialFootprint_Advance(&m,0);
    AtlasSpatialFootprint_Advance(NULL,UINT_MAX);
    AtlasSpatialFootprint_Reset(NULL,42,54);
    assert(!memcmp(&m,&before,sizeof(m)));

    AtlasSpatialFootprint_Reset(&m,43,54);
    Absent(&m,&key,-1,-ATLAS_WORLD_HALF_HEIGHT);
    AtlasSpatialFootprint_Reset(&m,42,0);
    assert(!AtlasSpatialFootprint_Observe(&m,&key,-1,-ATLAS_WORLD_HALF_HEIGHT,2));
    AtlasSpatialFootprint_Reset(&m,42,54);
    Absent(&m,&key,-1,-ATLAS_WORLD_HALF_HEIGHT);
    struct AtlasActorSpawnKey edge=Key(INT_MIN,ATLAS_WORLD_HALF_HEIGHT-1,13);
    assert(AtlasSpatialFootprint_Observe(&m,&edge,INT_MIN,ATLAS_WORLD_HALF_HEIGHT-1,2));
    Find(&m,&edge,INT_MIN,ATLAS_WORLD_HALF_HEIGHT-1,2,4,1);
    assert(!AtlasSpatialFootprint_Observe(&m,&edge,INT_MIN,ATLAS_WORLD_HALF_HEIGHT,2));
}

static void BoundedEviction(void)
{
    struct AtlasSpatialFootprint m;
    struct AtlasActorSpawnKey key=Key(1000,1000,12);
    AtlasSpatialFootprint_Reset(&m,42,54);
    for(unsigned x=0;x<48;x++)assert(AtlasSpatialFootprint_Observe(&m,&key,1000+x,1000,2));
    assert(AtlasSpatialFootprint_Observe(&m,&key,1000,1000,3));
    Find(&m,&key,1000,1000,3,8,2);
    assert(AtlasSpatialFootprint_Observe(&m,&key,1048,1000,4));
    Absent(&m,&key,1001,1000);
    Find(&m,&key,1000,1000,3,8,2);
    Find(&m,&key,1048,1000,4,4,1);
    // Every retained cell becomes genuinely reinforced. An additional
    // weak one-time observation must not erase these familiar addresses.
    for(unsigned x=2;x<48;x++)
    {
        (void)AtlasSpatialFootprint_Observe(&m,&key,1000,1000,3);
        (void)AtlasSpatialFootprint_Observe(&m,&key,1000+x,1000,2);
    }
    (void)AtlasSpatialFootprint_Observe(&m,&key,1000,1000,3);
    (void)AtlasSpatialFootprint_Observe(&m,&key,1048,1000,4);
    for(unsigned p=0;p<48;p++)
    {
        struct AtlasSpatialFootprintCell c;
        assert(AtlasSpatialFootprint_Get(&m,&key,p,&c));
        assert(c.strength>=8);
    }
    assert(!AtlasSpatialFootprint_Observe(&m,&key,1060,1000,6));
    Absent(&m,&key,1060,1000);
    AtlasSpatialFootprint_Advance(&m,4*ATLAS_SPATIAL_FOOTPRINT_DECAY_TICKS);
    assert(AtlasSpatialFootprint_Observe(&m,&key,1061,1000,6));
    Find(&m,&key,1061,1000,6,4,1);

    AtlasSpatialFootprint_Reset(&m,42,54);
    struct AtlasActorSpawnKey ids[5];
    for(unsigned i=0;i<5;i++)ids[i]=Key(1000+i,1000,12);
    for(unsigned i=0;i<4;i++)assert(AtlasSpatialFootprint_Observe(&m,&ids[i],1000+i,1000,2));
    assert(AtlasSpatialFootprint_Observe(&m,&ids[0],1002,1000,3));
    assert(AtlasSpatialFootprint_Observe(&m,&ids[0],1000,1000,2));
    assert(AtlasSpatialFootprint_Observe(&m,&ids[4],1004,1000,2));
    Find(&m,&ids[0],1000,1000,2,8,2);
    Absent(&m,&ids[1],1001,1000);
    for(unsigned i=2;i<5;i++)Find(&m,&ids[i],1000+i,1000,2,4,1);
}

static u32 Next(u32 *state)
{
    *state^=*state<<13;*state^=*state>>17;*state^=*state<<5;return *state;
}

static u8 seen[8][255][255];
static unsigned Fuzz(void)
{
    struct AtlasSpatialFootprint m;
    struct AtlasActorSpawnKey ids[8];
    for(unsigned i=0;i<8;i++)ids[i]=Key(1000+i,1000,12);
    AtlasSpatialFootprint_Reset(&m,42,54);
    u32 random=0x59EA7E1D;
    for(unsigned tick=0;tick<10000;tick++)
    {
        unsigned k=Next(&random)%8,dx=Next(&random)%255,dy=Next(&random)%255,t=2+Next(&random)%5;
        s32 x=ids[k].worldX+(s32)dx-127,y=ids[k].worldY+(s32)dy-127;
        seen[k][dy][dx]|=1u<<t;
        (void)AtlasSpatialFootprint_Observe(&m,&ids[k],x,y,t);
        if(tick%37==0)AtlasSpatialFootprint_Advance(&m,Next(&random)%7201);
        assert(m.decayClock<ATLAS_SPATIAL_FOOTPRINT_DECAY_TICKS);
        for(unsigned i=0;i<ATLAS_SPATIAL_FOOTPRINT_INDIVIDUALS;i++)
        {
            const struct AtlasSpatialFootprintIndividual *owner=&m.individuals[i];
            if(!owner->key.species)continue;
            unsigned id=owner->key.worldX-1000;assert(id<8);
            for(unsigned j=0;j<i;j++)
                assert(!AtlasActor_SpawnKeyEquals(&owner->key,&m.individuals[j].key));
            for(unsigned p=0;p<ATLAS_SPATIAL_FOOTPRINT_CELLS;p++)
            {
                struct AtlasSpatialFootprintCell c,d;
                if(!AtlasSpatialFootprint_Get(&m,&owner->key,p,&c)){Zero(&c);continue;}
                assert(c.terrain>=2&&c.terrain<=6&&c.strength&&c.strength<=15&&c.visits&&c.visits<=15&&c.age<=7);
                s32 dx=c.x-owner->key.worldX+127,dy=c.y-owner->key.worldY+127;
                assert(dx>=0&&dx<255&&dy>=0&&dy<255);
                assert(seen[id][dy][dx]&(1u<<c.terrain));
                // Only a real personally observed coordinate and class
                // can survive, never a synthetic neighbor/class inference.
                assert(AtlasSpatialFootprint_Find(&m,&owner->key,c.x,c.y,&d));
                assert(!memcmp(&c,&d,sizeof(c)));
            }
        }
    }
    return 10000;
}

int main(void)
{
    VisitsAndFade();ExactIdentityAndBounds();BoundedEviction();
    printf("Spatial footprint: %u randomized bounded transitions; exact seen cell/class, decay/fade, departure, wrap/poles, eviction, independent place memory; %zu bytes.\n",
           Fuzz(),sizeof(struct AtlasSpatialFootprint));
    return 0;
}
