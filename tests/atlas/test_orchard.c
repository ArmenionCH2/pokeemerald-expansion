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

int main(void)
{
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
