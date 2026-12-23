#include "behavior_fixture.h"

static struct AtlasRoam pool;
static struct AtlasBonds history;

static bool8 Allow(const struct AtlasTrack *t, s32 x, s32 y, bool8 trail, void *context)
{
    return TRUE;
}

static struct AtlasTrack *Resident(int x, int y)
{
    struct AtlasActorSpawnKey key;
    assert(AtlasActor_MakeSpawnKey(&key,0,x,y,SPECIES_ZIGZAGOON,34));
    struct AtlasTrack *t=AtlasRoam_Attach(&pool,&key,x,y);
    assert(t);
    t->live=FALSE;
    return t;
}

static void Poll(struct AtlasTrack *t)
{
    t->wait=0;
    AtlasBehavior_Offscreen(&pool,t,&history,t->x,t->y,Allow,NULL);
}

static void Grow(unsigned ticks)
{
    while (ticks--) AtlasOrchard_Tick(&sOrchard);
}

/* Compare cached and uncached appetite against the original expression.
 * The invalid-id cases deliberately leave the cache untouched. */
static void AppetiteEquivalence(void)
{
    const struct AtlasActorSpawnKey key={.worldSeed=0xABCDEFu,.worldX=40074999,.worldY=-9999999,.species=SPECIES_ZIGZAGOON};
    const u32 hash=key.worldSeed ^ (u32)key.worldX*2654435761u ^ (u32)key.worldY*2246822519u ^ key.species;
    const unsigned times[]={0,1,179,180,1000,0xffffffffu};
    for (unsigned id=0;id<=ATLAS_TRACKS+1;id++)
    for (unsigned h=0;h<=1201;h+=13)
    for (unsigned t=0;t<sizeof(times)/sizeof(*times);t++)
    {
        struct AtlasOrchard farm={0};
        bool8 valid=id && id<=ATLAS_TRACKS;
        if (valid) farm.hunger[id-1]=h;
        unsigned want=valid && h ? h-1 : 540+((hash>>12)%661);
        want=times[t]>=BERRY_FULL_HUNGER-want ? BERRY_FULL_HUNGER : want+times[t];
        assert(AtlasOrchard_Appetite(&farm,id,&key,times[t])==want);
        if (valid) assert(farm.hunger[id-1]==want+1);
    }
}
int main(void)
{
    AppetiteEquivalence();
    struct AtlasTrack *t=Resident(8,10);
    flower=1;
    sOrchard.hunger[0]=1201;
    Poll(t);
    assert(t->x==9);
    Poll(t);
    assert(t->x==10);
    wall=1;
    Poll(t);
    assert(!Depleted(11,10));
    wall=0;
    t->x=t->y=10;
    sForage.active=TRUE;
    sForage.x=11;
    sForage.y=10;
    Poll(t);
    assert(!Depleted(11,10));
    sForage.active=FALSE;
    t->x=t->y=10;
    Poll(t);
    assert(Depleted(11,10) && sOrchard.hunger[0]==1);
    assert(!AtlasOrchard_Pick(&sOrchard,11,10,FALSE));
    s16 dx,dy;
    assert(AtlasBehavior_Crop(0,16,10,&dx,&dy)==1 && dx==-5 && !dy);
    Grow(119);
    assert(!AtlasOrchard_Tend(&sOrchard,11,10));
    Grow(1);
    Poll(t);
    assert(AtlasBehavior_Crop(0,16,10,&dx,&dy)==2);
    assert(!AtlasOrchard_Tend(&sOrchard,11,10));
    Grow(329);
    assert(Depleted(11,10));
    Grow(1);
    assert(AtlasBehavior_Crop(0,16,10,&dx,&dy)==3);
    assert(AtlasOrchard_Stock(&sOrchard,11,10)==2);
    assert(AtlasOrchard_Pick(&sOrchard,11,10,FALSE));
    assert(AtlasOrchard_Pick(&sOrchard,11,10,TRUE));
    assert(!AtlasOrchard_Pick(&sOrchard,11,10,FALSE));

    Resident(10,11);
    u8 ids[ATLAS_ACTOR_ROSTER_CAPACITY]={1,2};
    for (unsigned n=0;n<FAMILIAR;n++)
    {
        t->wait=150;
        AtlasBehavior_Offscreen(&pool,t,&history,10,10,Allow,NULL);
    }
    AtlasBonds_Sync(&history,&sRelations,ids,FALSE);
    assert(AtlasField_Calm(0,1)==FAMILIAR && !AtlasField_Calm(1,0));
    AtlasBehavior_NewResident(1);
    assert(!sOrchard.hunger[0]);

    AtlasBehavior_ResetFarm();
    assert(AtlasOrchard_Pick(&sOrchard,-1,0,TRUE));
    Grow(599);
    assert(!AtlasOrchard_Pick(&sOrchard,ATLAS_WORLD_WIDTH-1,0,FALSE));
    Grow(1);
    assert(AtlasOrchard_Stock(&sOrchard,-1,0)==1);
    for (int i=0;i<ATLAS_BEDS-2;i++) assert(AtlasOrchard_Pick(&sOrchard,i,0,TRUE));
    assert(!AtlasOrchard_Pick(&sOrchard,20,0,TRUE));
    assert(AtlasOrchard_Pick(&sOrchard,20,0,FALSE));
    assert(AtlasOrchard_Pick(&sOrchard,21,0,FALSE));
    assert(!AtlasOrchard_Pick(&sOrchard,22,0,FALSE));
    assert(!AtlasOrchard_Stock(&sOrchard,0,0));
    return 0;
}
